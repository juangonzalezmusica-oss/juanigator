#include "Convolver.h"

PartitionedConvolver::~PartitionedConvolver()
{
    delete current;
    delete fadingFrom;
    delete pending.exchange (nullptr);
    delete retired.exchange (nullptr);
}

void PartitionedConvolver::prepare (int numCh, int block, int maxIRLength)
{
    jassert (juce::isPowerOfTwo (block));
    numChannels = numCh;
    blockSize = block;
    fftSize = 2 * block;
    bins = block + 1;
    numParts = juce::jmax (1, (maxIRLength + block - 1) / block);

    const int order = juce::roundToInt (std::log2 ((double) fftSize));
    fft   = std::make_unique<juce::dsp::FFT> (order);
    irFft = std::make_unique<juce::dsp::FFT> (order);

    inFrame.assign ((size_t) numCh, std::vector<float> ((size_t) fftSize, 0.0f));
    outBlock.assign ((size_t) numCh, std::vector<float> ((size_t) blockSize, 0.0f));
    fdlRe.assign ((size_t) numCh, std::vector<float> ((size_t) (numParts * bins), 0.0f));
    fdlIm.assign ((size_t) numCh, std::vector<float> ((size_t) (numParts * bins), 0.0f));
    work.assign ((size_t) (2 * fftSize), 0.0f);
    accRe.assign ((size_t) bins, 0.0f);  accIm.assign ((size_t) bins, 0.0f);
    accRe2.assign ((size_t) bins, 0.0f); accIm2.assign ((size_t) bins, 0.0f);
    fadeOld.assign ((size_t) blockSize, 0.0f);

    // Las IR previas ya no encajan con el nuevo tamaño.
    delete current;    current = nullptr;
    delete fadingFrom; fadingFrom = nullptr;
    delete pending.exchange (nullptr);
    delete retired.exchange (nullptr);
    fadeActive = false;
    reset();
}

void PartitionedConvolver::reset() noexcept
{
    for (auto& v : inFrame)  std::fill (v.begin(), v.end(), 0.0f);
    for (auto& v : outBlock) std::fill (v.begin(), v.end(), 0.0f);
    for (auto& v : fdlRe)    std::fill (v.begin(), v.end(), 0.0f);
    for (auto& v : fdlIm)    std::fill (v.begin(), v.end(), 0.0f);
    fill = 0;
    fdlPos = 0;
}

std::unique_ptr<PartitionedConvolver::IR> PartitionedConvolver::makeIR (const juce::AudioBuffer<float>& h) const
{
    auto ir = std::make_unique<IR>();
    ir->numChannels = juce::jmax (1, h.getNumChannels());
    ir->bins = bins;
    ir->numParts = juce::jlimit (1, numParts, (h.getNumSamples() + blockSize - 1) / blockSize);
    ir->re.assign ((size_t) ir->numChannels * (size_t) ir->numParts * (size_t) bins, 0.0f);
    ir->im.assign (ir->re.size(), 0.0f);

    std::vector<float> buf ((size_t) (2 * fftSize));
    int first = ir->numParts, last = -1;

    for (int ch = 0; ch < ir->numChannels; ++ch)
    {
        const float* src = h.getNumChannels() > 0 ? h.getReadPointer (ch) : nullptr;

        for (int p = 0; p < ir->numParts; ++p)
        {
            std::fill (buf.begin(), buf.end(), 0.0f);
            const int start = p * blockSize;
            const int n = src ? juce::jmin (blockSize, h.getNumSamples() - start) : 0;
            float peak = 0.0f;

            for (int i = 0; i < n; ++i)
            {
                buf[(size_t) i] = src[start + i];
                peak = juce::jmax (peak, std::abs (src[start + i]));
            }

            if (peak <= 0.0f)
                continue;

            first = juce::jmin (first, p);
            last  = juce::jmax (last, p);

            irFft->performRealOnlyForwardTransform (buf.data(), true);
            auto* re = const_cast<float*> (ir->partRe (ch, p));
            auto* im = const_cast<float*> (ir->partIm (ch, p));

            for (int k = 0; k < bins; ++k)
            {
                re[k] = buf[(size_t) (2 * k)];
                im[k] = buf[(size_t) (2 * k + 1)];
            }
        }
    }

    ir->firstPart = first;
    ir->lastPart = last;
    return ir;
}

void PartitionedConvolver::setIR (std::unique_ptr<IR> ir)
{
    delete pending.exchange (ir.release());
}

void PartitionedConvolver::setIRImmediate (std::unique_ptr<IR> ir)
{
    delete current;
    current = ir.release();
    delete fadingFrom;
    fadingFrom = nullptr;
    fadeActive = false;
}

void PartitionedConvolver::collectGarbage()
{
    delete retired.exchange (nullptr);
}

void PartitionedConvolver::process (float* const* channels, int numSamples) noexcept
{
    int done = 0;

    while (done < numSamples)
    {
        const int n = juce::jmin (numSamples - done, blockSize - fill);

        for (int ch = 0; ch < numChannels; ++ch)
        {
            float* io = channels[ch] + done;
            float* in = inFrame[(size_t) ch].data() + blockSize + fill;
            const float* out = outBlock[(size_t) ch].data() + fill;

            for (int i = 0; i < n; ++i)
            {
                in[i] = io[i];
                io[i] = out[i];
            }
        }

        fill += n;
        done += n;

        if (fill == blockSize)
        {
            computeBlock();
            fill = 0;
        }
    }
}

void PartitionedConvolver::accumulate (const IR& ir, int ch, float* aRe, float* aIm) const noexcept
{
    std::fill (aRe, aRe + bins, 0.0f);
    std::fill (aIm, aIm + bins, 0.0f);

    const int irCh = juce::jmin (ch, ir.numChannels - 1);
    const float* xRe = fdlRe[(size_t) ch].data();
    const float* xIm = fdlIm[(size_t) ch].data();

    for (int p = ir.firstPart; p <= ir.lastPart; ++p)
    {
        int slot = fdlPos - p;
        if (slot < 0) slot += numParts;

        const float* __restrict ar = xRe + (size_t) slot * (size_t) bins;
        const float* __restrict ai = xIm + (size_t) slot * (size_t) bins;
        const float* __restrict br = ir.partRe (irCh, p);
        const float* __restrict bi = ir.partIm (irCh, p);
        float* __restrict cr = aRe;
        float* __restrict ci = aIm;

        for (int k = 0; k < bins; ++k)
        {
            cr[k] += ar[k] * br[k] - ai[k] * bi[k];
            ci[k] += ar[k] * bi[k] + ai[k] * br[k];
        }
    }
}

void PartitionedConvolver::computeBlock() noexcept
{
    // ¿Hay una IR nueva? Solo se acepta si la anterior ya se pudo retirar.
    if (! fadeActive && retired.load (std::memory_order_acquire) == nullptr)
    {
        if (auto* next = pending.exchange (nullptr, std::memory_order_acq_rel))
        {
            fadingFrom = current;
            current = next;
            fadeActive = true;
        }
    }

    for (int ch = 0; ch < numChannels; ++ch)
    {
        // 1. FFT del marco de entrada (2 bloques) -> línea de retardo en frecuencia.
        auto& frame = inFrame[(size_t) ch];
        std::copy (frame.begin(), frame.end(), work.begin());
        std::fill (work.begin() + fftSize, work.end(), 0.0f);
        fft->performRealOnlyForwardTransform (work.data(), true);

        float* dRe = fdlRe[(size_t) ch].data() + (size_t) fdlPos * (size_t) bins;
        float* dIm = fdlIm[(size_t) ch].data() + (size_t) fdlPos * (size_t) bins;

        for (int k = 0; k < bins; ++k)
        {
            dRe[k] = work[(size_t) (2 * k)];
            dIm[k] = work[(size_t) (2 * k + 1)];
        }

        std::copy (frame.begin() + blockSize, frame.end(), frame.begin());

        auto& out = outBlock[(size_t) ch];

        auto render = [&] (const IR* ir, float* aRe, float* aIm, float* dest)
        {
            if (ir == nullptr || ir->lastPart < ir->firstPart)
            {
                std::fill (dest, dest + blockSize, 0.0f);
                return;
            }

            accumulate (*ir, ch, aRe, aIm);

            for (int k = 0; k < bins; ++k)
            {
                work[(size_t) (2 * k)]     = aRe[k];
                work[(size_t) (2 * k + 1)] = aIm[k];
            }

            std::fill (work.begin() + 2 * bins, work.end(), 0.0f);
            fft->performRealOnlyInverseTransform (work.data());
            std::copy (work.begin() + blockSize, work.begin() + fftSize, dest);
        };

        render (current, accRe.data(), accIm.data(), out.data());

        if (fadeActive)
        {
            render (fadingFrom, accRe2.data(), accIm2.data(), fadeOld.data());
            const float step = 1.0f / (float) blockSize;

            for (int i = 0; i < blockSize; ++i)
            {
                const float g = (float) i * step;
                out[(size_t) i] = out[(size_t) i] * g + fadeOld[(size_t) i] * (1.0f - g);
            }
        }
    }

    if (fadeActive)
    {
        fadeActive = false;

        if (fadingFrom != nullptr)
            retired.store (std::exchange (fadingFrom, nullptr), std::memory_order_release);
    }

    if (++fdlPos >= numParts)
        fdlPos = 0;
}
