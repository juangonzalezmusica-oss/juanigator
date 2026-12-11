#include "FlipIntro.h"

using namespace juce;

namespace
{
    float easeInOut (float x) { x = jlimit (0.0f, 1.0f, x); return x * x * (3.0f - 2.0f * x); }
    float easeOutBack (float x)
    {
        x = jlimit (0.0f, 1.0f, x);
        const float c1 = 1.70158f, c3 = c1 + 1.0f;
        return 1.0f + c3 * std::pow (x - 1.0f, 3.0f) + c1 * std::pow (x - 1.0f, 2.0f);
    }

    // Proporciones del móvil cerrado
    constexpr float phoneW = 250.0f, phoneH = 360.0f;
    // Pantalla interior dentro de la tapa (relativa a la tapa)
    Rectangle<float> innerScreenOf (Rectangle<float> lid) { return lid.reduced (lid.getWidth() * 0.1f, lid.getHeight() * 0.1f); }
}

FlipIntro::FlipIntro (Rectangle<float> screen, const Image* w, std::function<void()> done)
    : finalScreen (screen), world (w), onFinished (std::move (done))
{
    setOpaque (false);
    startTime = Time::getMillisecondCounterHiRes() * 0.001;
    startTimerHz (60);
}

void FlipIntro::timerCallback()
{
    t = Time::getMillisecondCounterHiRes() * 0.001 - startTime;
    if (t >= duration)
        finish();
    else
        repaint();
}

void FlipIntro::finish()
{
    if (finished) return;
    finished = true;
    stopTimer();
    setVisible (false);
    if (onFinished) onFinished();
}

void FlipIntro::drawBase (Graphics& g, Rectangle<float> base) const
{
    Theme::glossyRoundedRect (g, base, 36.0f, Theme::shellBottom, 0.35f);

    // Cruceta
    auto pad = Rectangle<float> (base.getWidth() * 0.34f, base.getWidth() * 0.34f)
                   .withCentre ({ base.getCentreX(), base.getY() + base.getHeight() * 0.2f });
    Theme::glossyRoundedRect (g, pad, pad.getWidth() * 0.5f, Colour (0xffffd6ea), 0.8f);
    g.setColour (Theme::rrAccent);
    g.fillPath (Theme::heart (pad.withSizeKeepingCentre (pad.getWidth() * 0.35f, pad.getWidth() * 0.32f)));

    // Teclas
    const float kw = base.getWidth() * 0.22f, kh = base.getHeight() * 0.09f;
    for (int r = 0; r < 4; ++r)
        for (int c = 0; c < 3; ++c)
        {
            auto key = Rectangle<float> (kw, kh).withCentre ({ base.getCentreX() + (float) (c - 1) * kw * 1.25f,
                                                               base.getY() + base.getHeight() * (0.42f + (float) r * 0.13f) });
            Theme::glossyRoundedRect (g, key, kh * 0.5f, Colour (0xfffff0f7), 0.8f);
        }
}

void FlipIntro::drawLidOuter (Graphics& g, Rectangle<float> lid) const
{
    if (lid.getHeight() < 1.0f) return;
    Theme::glossyRoundedRect (g, lid, jmin (36.0f, lid.getHeight() * 0.5f), Theme::shellTop.darker (0.05f), 0.5f);

    // Pantallita exterior con corazón
    auto mini = Rectangle<float> (lid.getWidth() * 0.46f, lid.getHeight() * 0.24f)
                    .withCentre ({ lid.getCentreX(), lid.getY() + lid.getHeight() * 0.3f });
    g.setColour (Theme::lcdBezel);
    g.fillRoundedRectangle (mini, jmin (14.0f, mini.getHeight() * 0.4f));
    auto miniScreen = mini.reduced (5.0f, jmin (5.0f, mini.getHeight() * 0.15f));
    g.setColour (Theme::lcdScreen);
    g.fillRoundedRectangle (miniScreen, jmin (9.0f, miniScreen.getHeight() * 0.4f));
    g.setColour (Theme::rrAccent);
    g.fillPath (Theme::heart (miniScreen.withSizeKeepingCentre (miniScreen.getHeight() * 0.55f, miniScreen.getHeight() * 0.5f)));

    // Pedrería alrededor
    for (int i = 0; i < 14; ++i)
    {
        const float a = (float) i / 14.0f * MathConstants<float>::twoPi;
        const float rx = mini.getWidth() * 0.62f, ry = mini.getHeight() * 0.75f;
        const Point<float> p (mini.getCentreX() + std::cos (a) * rx, mini.getCentreY() + std::sin (a) * ry);
        g.setColour (Colours::white);
        g.fillEllipse (p.x - 3.0f, p.y - 3.0f * lid.getHeight() / phoneH, 6.0f, 6.0f * lid.getHeight() / phoneH);
    }

    // Nombre
    if (lid.getHeight() > 60.0f)
        Theme::stickerText (g, "Juanigator",
                            Rectangle<float> (lid.getX(), lid.getY() + lid.getHeight() * 0.62f, lid.getWidth(), lid.getHeight() * 0.14f),
                            Theme::cute (jmax (8.0f, lid.getHeight() * 0.1f)), Colours::white, Theme::shellEdge, 4.0f,
                            Justification::centred);

    g.setColour (Colours::white.withAlpha (0.9f));
    g.fillPath (Theme::sparkle ({ lid.getRight() - 40.0f, lid.getY() + lid.getHeight() * 0.12f }, 9.0f));
    g.fillPath (Theme::sparkle ({ lid.getX() + 34.0f, lid.getY() + lid.getHeight() * 0.85f }, 6.0f));
}

void FlipIntro::drawLidInner (Graphics& g, Rectangle<float> lid, float flash) const
{
    if (lid.getHeight() < 1.0f) return;
    Theme::glossyRoundedRect (g, lid, jmin (36.0f, lid.getHeight() * 0.5f), Theme::shellTop, 0.4f);
    auto screen = innerScreenOf (lid);
    g.setColour (Theme::lcdBezel);
    g.fillRoundedRectangle (screen.expanded (4.0f), 10.0f);

    if (world != nullptr && world->isValid())
    {
        Graphics::ScopedSaveState ss (g);
        g.setImageResamplingQuality (Graphics::lowResamplingQuality);
        g.drawImage (*world, screen);
    }

    if (flash > 0.0f)
    {
        g.setColour (Colours::white.withAlpha (flash));
        g.fillRect (screen);
    }
}

void FlipIntro::paint (Graphics& g)
{
    const float tt = (float) t;
    const auto full = getLocalBounds().toFloat();
    const auto centre = full.getCentre();

    // Fase final: se desvanece dejando ver el plugin real
    const float fadeStart = 1.55f;
    const float overlayAlpha = tt < fadeStart ? 1.0f : 1.0f - easeInOut ((tt - fadeStart) / ((float) duration - fadeStart));
    if (overlayAlpha <= 0.0f) return;
    g.beginTransparencyLayer (overlayAlpha);

    // Fondo
    g.setColour (Theme::wallpaper);
    g.fillAll();
    for (int y = 0; y < getHeight(); y += 26)
        for (int x = (y / 26) % 2 * 13; x < getWidth(); x += 26)
        {
            g.setColour (Theme::wallpaperDots);
            g.fillPath (Theme::heart ({ (float) x - 5.0f, (float) y - 5.0f, 10.0f, 9.0f }));
        }

    // Geometría del móvil (sin zoom)
    const float appear = easeOutBack (tt / 0.45f);
    const float s0 = 0.6f + 0.4f * appear;
    auto base = Rectangle<float> (phoneW, phoneH).withCentre (centre).translated (0.0f, phoneH * 0.25f);
    const float hingeY = base.getY();

    const float flip = easeInOut ((tt - 0.45f) / 0.55f);     // 0..1 apertura
    const float cosA = std::cos (flip * MathConstants<float>::pi);
    auto lidOuter = Rectangle<float> (base.getX(), hingeY, phoneW, phoneH * jmax (0.0f, cosA));
    auto lidInnerFull = Rectangle<float> (base.getX(), hingeY - phoneH, phoneW, phoneH);
    auto lidInner = Rectangle<float> (base.getX(), hingeY - phoneH * jmax (0.0f, -cosA), phoneW, phoneH * jmax (0.0f, -cosA));

    // Zoom final: la pantalla interior pasa a ocupar la pantalla del plugin
    const float zoom = easeInOut ((tt - 1.0f) / 0.55f);
    const auto from = innerScreenOf (lidInnerFull);
    const float sx = finalScreen.getWidth() / from.getWidth();
    const float sy = finalScreen.getHeight() / from.getHeight();
    const auto zoomXf = AffineTransform::translation (-from.getX(), -from.getY())
                            .scaled (1.0f + (sx - 1.0f) * zoom, 1.0f + (sy - 1.0f) * zoom)
                            .translated (from.getX() + (finalScreen.getX() - from.getX()) * zoom,
                                         from.getY() + (finalScreen.getY() - from.getY()) * zoom);

    {
        Graphics::ScopedSaveState ss (g);
        g.addTransform (AffineTransform::scale (s0, s0, centre.x, centre.y).followedBy (zoomXf));

        // Sombra
        g.setColour (Colour (0x40a0306a));
        g.fillEllipse (base.getX() + 10.0f, base.getBottom() + 4.0f, phoneW - 20.0f, 16.0f);

        drawBase (g, base);

        // Bisagra
        auto hinge = Rectangle<float> (base.getX() + 30.0f, hingeY - 9.0f, phoneW - 60.0f, 18.0f);
        g.setGradientFill (ColourGradient (Colour (0xffffe6f2), 0.0f, hinge.getY(), Colour (0xffd94690), 0.0f, hinge.getBottom(), false));
        g.fillRoundedRectangle (hinge, 9.0f);

        if (cosA > 0.0f)
            drawLidOuter (g, lidOuter);
        else
        {
            const float flash = tt > 0.95f && tt < 1.35f ? 1.0f - (tt - 0.95f) / 0.4f : 0.0f;
            drawLidInner (g, lidInner, flash * 0.9f);
        }
    }

    // Brillitos alrededor durante la apertura
    if (tt < 1.4f)
    {
        Random r (7);
        for (int i = 0; i < 14; ++i)
        {
            const float a = r.nextFloat() * MathConstants<float>::twoPi;
            const float dist = 150.0f + r.nextFloat() * 220.0f + tt * 60.0f;
            const float pulse = 0.5f + 0.5f * std::sin (tt * 9.0f + (float) i);
            g.setColour ((i % 2 ? Colours::white : Theme::rrAccent).withAlpha (0.85f * pulse));
            g.fillPath (Theme::sparkle ({ centre.x + std::cos (a) * dist, centre.y + std::sin (a) * dist * 0.7f }, 6.0f + 5.0f * pulse));
        }
    }

    g.endTransparencyLayer();
}
