#include "FlipIntro.h"

using namespace juce;

namespace
{
    float easeInOut (float x) { x = jlimit (0.0f, 1.0f, x); return x * x * (3.0f - 2.0f * x); }

    // Proporciones del móvil cerrado y margen alrededor (la ventana se ajusta al móvil)
    constexpr float phoneW = 220.0f, phoneH = 316.0f, margin = 0.0f;
    constexpr int closedW = (int) (phoneW + margin * 2), closedH = (int) (phoneH + margin * 2);
    constexpr int openH = (int) (phoneH * 2 + margin * 2);

    // Tiempos
    constexpr float tFlip0 = 0.4f, tFlip1 = 1.0f, tZoom0 = 1.15f, tZoom1 = 1.65f;

    // Pantalla interior dentro de la tapa (relativa a la tapa)
    Rectangle<float> innerScreenOf (Rectangle<float> lid) { return lid.reduced (lid.getWidth() * 0.1f, lid.getHeight() * 0.1f); }
}

Point<int> FlipIntro::initialSize() { return { closedW, closedH }; }

Point<int> FlipIntro::windowSizeAt (double time) const
{
    const float tt = (float) time;
    const float flip = easeInOut ((tt - tFlip0) / (tFlip1 - tFlip0));
    const float zoom = easeInOut ((tt - tZoom0) / (tZoom1 - tZoom0));
    // Alto = tapa visible + base: la ventana es siempre exactamente el móvil
    const float lidVisible = phoneH * jmax (0.0f, -std::cos (flip * MathConstants<float>::pi));
    const float h1 = flip < 1.0f ? jmax ((float) closedH, lidVisible + phoneH) : (float) openH;
    const float w = (float) closedW + (float) (finalSize.x - closedW) * zoom;
    const float h = h1 + ((float) finalSize.y - h1) * zoom;
    return { roundToInt (w), roundToInt (h) };
}

FlipIntro::FlipIntro (Rectangle<float> screen, Point<int> size, const Image* w,
                      std::function<void (int, int)> resize, std::function<void()> done)
    : finalScreen (screen), finalSize (size), world (w), onResize (std::move (resize)), onFinished (std::move (done))
{
    lastRequested = initialSize();
    setOpaque (false);
    startTime = Time::getMillisecondCounterHiRes() * 0.001;
    startTimerHz (60);
}

void FlipIntro::timerCallback()
{
    t = Time::getMillisecondCounterHiRes() * 0.001 - startTime;
    if (t >= duration)
    {
        finish();
        return;
    }

    // La ventana crece con el móvil (solo se pide cuando cambia de verdad)
    const auto want = windowSizeAt (t);
    if (onResize && (std::abs (want.x - lastRequested.x) >= 3 || std::abs (want.y - lastRequested.y) >= 3
                     || (want != lastRequested && t > tZoom1)))
    {
        lastRequested = want;
        onResize (want.x, want.y);
    }
    repaint();
}

void FlipIntro::finish()
{
    if (finished) return;
    finished = true;
    stopTimer();
    setVisible (false);
    if (onResize) onResize (finalSize.x, finalSize.y);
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

    // Fase final: se desvanece dejando ver el plugin real
    const float fadeStart = tZoom1;
    const float overlayAlpha = tt < fadeStart ? 1.0f : 1.0f - easeInOut ((tt - fadeStart) / ((float) duration - fadeStart));
    if (overlayAlpha <= 0.0f) return;
    g.beginTransparencyLayer (overlayAlpha);

    // Sin fondo: la ventana es solo el móvil (las esquinitas, del color de la carcasa).
    // Al ampliar aparece el papel pintado del plugin.
    const float zoomBg = easeInOut ((tt - tZoom0) / (tZoom1 - tZoom0));
    g.setColour (Theme::shellBottom.interpolatedWith (Theme::wallpaper, zoomBg));
    g.fillAll();

    // Geometría del móvil en la ventana "abierta" (ancho del móvil cerrado, alto de abierto).
    // Mientras se abre, la ventana crece hacia abajo: la bisagra baja a la vez que sube la tapa.
    const float flip = easeInOut ((tt - tFlip0) / (tFlip1 - tFlip0));
    const float zoom = easeInOut ((tt - tZoom0) / (tZoom1 - tZoom0));
    const float hingeY = margin + (flip < 1.0f ? phoneH * jmax (0.0f, -std::cos (flip * MathConstants<float>::pi)) : phoneH);
    auto base = Rectangle<float> (margin, hingeY, phoneW, phoneH);

    const float cosA = std::cos (flip * MathConstants<float>::pi);
    auto lidOuter = Rectangle<float> (base.getX(), hingeY, phoneW, phoneH * jmax (0.0f, cosA));
    auto lidInnerFull = Rectangle<float> (base.getX(), hingeY - phoneH, phoneW, phoneH);
    auto lidInner = Rectangle<float> (base.getX(), hingeY - phoneH * jmax (0.0f, -cosA), phoneW, phoneH * jmax (0.0f, -cosA));

    // Saltito inicial del móvil cerrado
    const float s0 = 1.0f;
    const auto pivot = Point<float> (margin + phoneW * 0.5f, margin + phoneH * 0.5f);

    // Zoom final: la pantalla interior pasa a ocupar la pantalla del plugin
    const auto from = innerScreenOf (lidInnerFull);
    const float sx = finalScreen.getWidth() / from.getWidth();
    const float sy = finalScreen.getHeight() / from.getHeight();
    const auto zoomXf = AffineTransform::translation (-from.getX(), -from.getY())
                            .scaled (1.0f + (sx - 1.0f) * zoom, 1.0f + (sy - 1.0f) * zoom)
                            .translated (from.getX() + (finalScreen.getX() - from.getX()) * zoom,
                                         from.getY() + (finalScreen.getY() - from.getY()) * zoom);

    {
        Graphics::ScopedSaveState ss (g);
        g.addTransform (AffineTransform::scale (s0, s0, pivot.x, pivot.y).followedBy (zoomXf));

        drawBase (g, base);

        // Bisagra
        auto hinge = Rectangle<float> (base.getX() + 26.0f, hingeY - 8.0f, phoneW - 52.0f, 16.0f);
        g.setGradientFill (ColourGradient (Colour (0xffffe6f2), 0.0f, hinge.getY(), Colour (0xffd94690), 0.0f, hinge.getBottom(), false));
        g.fillRoundedRectangle (hinge, 8.0f);

        if (cosA > 0.0f)
            drawLidOuter (g, lidOuter);
        else
        {
            const float flash = tt > 0.95f && tt < 1.4f ? 1.0f - (tt - 0.95f) / 0.45f : 0.0f;
            drawLidInner (g, lidInner, flash * 0.9f);
        }
    }

    g.endTransparencyLayer();
}
