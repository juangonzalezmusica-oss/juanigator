#include "Water.h"

using namespace juce;

namespace
{
    float ease (float x) { x = jlimit (0.0f, 1.0f, x); return x * x * (3.0f - 2.0f * x); }

    Path fishShape (Point<float> c, float size, bool right)
    {
        Path p;
        p.addEllipse (-size, -size * 0.45f, size * 2.0f, size * 0.9f);
        p.addTriangle (-size * 0.8f, 0.0f, -size * 1.7f, -size * 0.6f, -size * 1.7f, size * 0.6f);
        p.applyTransform (AffineTransform::scale (right ? 1.0f : -1.0f, 1.0f).translated (c));
        return p;
    }
}

WaterOverlay::WaterOverlay()
{
    setInterceptsMouseClicks (false, false);
    setOpaque (false);
}

void WaterOverlay::update (double t)
{
    now = t;
    const float dt = (float) jlimit (0.0, 0.1, now - lastNow);
    lastNow = now;
    const float before = amount;
    amount = jlimit (0.0f, 1.0f, amount + (active ? dt / 1.8f : -dt / 1.5f));
    if (amount > 0.0f || before > 0.0f)
        repaint();
}

void WaterOverlay::paint (Graphics& g)
{
    if (amount <= 0.0f) return;

    const auto full = getLocalBounds().toFloat();
    const float t = (float) now;
    const float a = ease (amount);

    // Superficie del agua: sube desde abajo hasta pasar por encima del todo
    const float surfaceY = full.getBottom() - a * (full.getHeight() + 60.0f);

    Path water;
    water.startNewSubPath (full.getX(), full.getBottom());
    for (float x = full.getX(); x <= full.getRight() + 8.0f; x += 8.0f)
        water.lineTo (x, surfaceY + std::sin (x * 0.018f + t * 2.2f) * 7.0f + std::sin (x * 0.041f - t * 1.3f) * 4.0f);
    water.lineTo (full.getRight(), full.getBottom());
    water.closeSubPath();

    Graphics::ScopedSaveState ss (g);
    g.reduceClipRegion (water);

    // Tinte azul (mas oscuro cuanto mas hundido)
    g.setGradientFill (ColourGradient (Colour (0xff3fc8ff).withAlpha (0.22f + 0.08f * depth), 0.0f, full.getY(),
                                       Colour (0xff0a3a8a).withAlpha (0.30f + 0.22f * depth), 0.0f, full.getBottom(), false));
    g.fillRect (full);

    // Rayos de luz desde arriba
    for (int i = 0; i < 6; ++i)
    {
        const float x0 = full.getWidth() * ((float) i / 6.0f) + std::sin (t * 0.25f + (float) i) * 40.0f;
        Path ray;
        ray.startNewSubPath (x0, full.getY());
        ray.lineTo (x0 + 70.0f, full.getY());
        ray.lineTo (x0 + 260.0f, full.getBottom());
        ray.lineTo (x0 + 150.0f, full.getBottom());
        ray.closeSubPath();
        g.setGradientFill (ColourGradient (Colours::white.withAlpha (0.10f), x0, full.getY(),
                                           Colours::white.withAlpha (0.0f), x0 + 200.0f, full.getBottom(), false));
        g.fillPath (ray);
    }

    // Causticas: lineas de luz que ondulan
    g.setColour (Colours::white.withAlpha (0.07f));
    for (int k = 0; k < 9; ++k)
    {
        Path wave;
        const float baseY = full.getY() + 40.0f + (float) k * 85.0f;
        wave.startNewSubPath (full.getX(), baseY);
        for (float x = full.getX(); x <= full.getRight(); x += 12.0f)
            wave.lineTo (x, baseY + std::sin (x * 0.03f + t * (1.0f + (float) k * 0.13f) + (float) k) * 10.0f);
        g.strokePath (wave, PathStrokeType (2.5f));
    }

    // Peces que pasan por delante de todo (siluetas)
    for (int i = 0; i < 5; ++i)
    {
        const bool right = i % 2 == 0;
        const float speed = 40.0f + (float) i * 13.0f;
        const float span = full.getWidth() + 300.0f;
        float x = std::fmod (t * speed + (float) i * 410.0f, span) - 150.0f;
        if (! right) x = full.getWidth() - x;
        const float y = full.getY() + 120.0f + (float) i * 120.0f + std::sin (t * 1.3f + (float) i) * 12.0f;
        g.setColour (Colour (0xff0a3a6a).withAlpha (0.22f));
        g.fillPath (fishShape ({ x, y }, 10.0f + (float) (i % 3) * 6.0f, right));
    }

    // Burbujas
    Random r (321);
    for (int i = 0; i < 45; ++i)
    {
        const float bx = r.nextFloat() * full.getWidth();
        const float speed = 30.0f + r.nextFloat() * 60.0f;
        const float size = 3.0f + r.nextFloat() * 9.0f;
        const float y = full.getBottom() - std::fmod (t * speed + r.nextFloat() * 900.0f, full.getHeight() + 40.0f);
        const float x = bx + std::sin (t * 2.0f + (float) i) * 6.0f;
        g.setColour (Colours::white.withAlpha (0.55f));
        g.drawEllipse (x, y, size, size, 1.2f);
        g.setColour (Colours::white.withAlpha (0.7f));
        g.fillEllipse (x + size * 0.2f, y + size * 0.2f, size * 0.3f, size * 0.3f);
    }

    // Linea de espuma en la superficie mientras sube o baja
    if (a < 1.0f)
    {
        Path surface;
        bool first = true;
        for (float x = full.getX(); x <= full.getRight() + 8.0f; x += 8.0f)
        {
            const float y = surfaceY + std::sin (x * 0.018f + t * 2.2f) * 7.0f + std::sin (x * 0.041f - t * 1.3f) * 4.0f;
            if (first) { surface.startNewSubPath (x, y); first = false; }
            else surface.lineTo (x, y);
        }
        g.setColour (Colours::white.withAlpha (0.8f));
        g.strokePath (surface, PathStrokeType (3.0f));
    }
}
