#pragma once

#include <juce_dsp/juce_dsp.h>
#include <atomic>
#include <memory>
#include <vector>

/*  Convolución por bloques uniformes en el dominio de la frecuencia (overlap-save).

    - Latencia fija = blockSize muestras (la absorbe la anticipación del módulo reverse).
    - Cambio de respuesta al impulso sin bloqueos: el hilo de trabajo prepara la IR y la
      deja en "pending"; el hilo de audio la recoge y hace un crossfade de un bloque.
    - Solo se procesan las particiones de la IR que no son silencio, así el coste
      depende de la duración real del efecto y no de la anticipación máxima.
*/
class PartitionedConvolver
{
public:
    struct IR
    {
        int numChannels = 0, numParts = 0, bins = 0;
        int firstPart = 0, lastPart = -1;   // rango de particiones no vacías (inclusive)
        std::vector<float> re, im;          // [canal][partición][bin]

        const float* partRe (int ch, int p) const noexcept { return re.data() + ((size_t) ch * (size_t) numParts + (size_t) p) * (size_t) bins; }
        const float* partIm (int ch, int p) const noexcept { return im.data() + ((size_t) ch * (size_t) numParts + (size_t) p) * (size_t) bins; }
    };

    PartitionedConvolver() = default;
    ~PartitionedConvolver();

    // No apto para tiempo real (reserva memoria).
    void prepare (int numChannels, int blockSize, int maxIRLength);
    void reset() noexcept;

    int getBlockSize() const noexcept      { return blockSize; }
    int getMaxIRLength() const noexcept    { return numParts * blockSize; }

    // Convierte una IR temporal a particiones en frecuencia. No usar desde el hilo de audio.
    std::unique_ptr<IR> makeIR (const juce::AudioBuffer<float>& ir) const;

    // Entrega una IR nueva (hilo de trabajo). Se aplicará con crossfade.
    void setIR (std::unique_ptr<IR> ir);
    // Fija la IR directamente, sin crossfade. Solo cuando no hay audio procesándose.
    void setIRImmediate (std::unique_ptr<IR> ir);
    // Libera IRs antiguas (hilo de trabajo).
    void collectGarbage();

    // Procesa en el sitio. channels.size() debe ser == numChannels del prepare.
    void process (float* const* channels, int numSamples) noexcept;

private:
    void computeBlock() noexcept;
    void accumulate (const IR& ir, int ch, float* accRe, float* accIm) const noexcept;

    int numChannels = 0, blockSize = 0, fftSize = 0, bins = 0, numParts = 0;
    std::unique_ptr<juce::dsp::FFT> fft;
    std::unique_ptr<juce::dsp::FFT> irFft;   // solo para makeIR (otro hilo)

    std::vector<std::vector<float>> inFrame;   // [ch][fftSize]
    std::vector<std::vector<float>> outBlock;  // [ch][blockSize]
    std::vector<std::vector<float>> fdlRe, fdlIm; // [ch][numParts*bins]
    std::vector<float> work, accRe, accIm, accRe2, accIm2, fadeOld;
    int fill = 0, fdlPos = 0;

    IR* current = nullptr;
    IR* fadingFrom = nullptr;
    bool fadeActive = false;
    std::atomic<IR*> pending { nullptr };
    std::atomic<IR*> retired { nullptr };
};
