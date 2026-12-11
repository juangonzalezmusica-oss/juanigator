#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

// Estética "móvil rosa dosmilero": colores, tipografías y dibujos reutilizables.
namespace Theme
{
    using juce::Colour;

    // Paleta
    inline const Colour wallpaper     { 0xffffc6e2 };
    inline const Colour wallpaperDots { 0xffffb0d6 };
    inline const Colour shellTop      { 0xffff9fd0 };
    inline const Colour shellBottom   { 0xffff6fb4 };
    inline const Colour shellEdge     { 0xffd94690 };
    inline const Colour card          { 0xfffff5fa };
    inline const Colour cardEdge      { 0xffffc2df };
    inline const Colour lcdBezel      { 0xff5a1f45 };
    inline const Colour lcdScreen     { 0xffffe6f2 };
    inline const Colour lcdGrid       { 0x14b0306e };
    inline const Colour lcdText       { 0xff8a1d55 };
    inline const Colour ink           { 0xff7a1f4f };   // texto principal (ciruela)
    inline const Colour softInk       { 0xffc0628f };   // texto secundario
    inline const Colour white         { 0xffffffff };

    // Color de cada módulo
    inline const Colour rrAccent { 0xffff4f9e };  // rosa chicle
    inline const Colour dlAccent { 0xffb77bff };  // lila
    inline const Colour lfAccent { 0xffff6f8f };  // coral
    inline const Colour grAccent { 0xff5fbcff };  // azul bebé

    // Tipografías: "Arial Rounded MT Bold" viene con todos los Mac.
    inline juce::Font cute (float size)
    {
        return juce::Font (juce::FontOptions ("Arial Rounded MT Bold", size, juce::Font::plain));
    }

    inline juce::Font lcd (float size)
    {
        return juce::Font (juce::FontOptions (juce::Font::getDefaultMonospacedFontName(), size, juce::Font::bold));
    }

    inline juce::String u8 (const char* s) { return juce::String::fromUTF8 (s); }

    // Corazón dentro del rectángulo dado.
    inline juce::Path heart (juce::Rectangle<float> r)
    {
        juce::Path p;
        const float x = r.getX(), y = r.getY(), w = r.getWidth(), h = r.getHeight();
        p.startNewSubPath (x + w * 0.5f, y + h);
        p.cubicTo (x - w * 0.15f, y + h * 0.55f, x + w * 0.02f, y - h * 0.08f, x + w * 0.5f, y + h * 0.25f);
        p.cubicTo (x + w * 0.98f, y - h * 0.08f, x + w * 1.15f, y + h * 0.55f, x + w * 0.5f, y + h);
        p.closeSubPath();
        return p;
    }

    // Destello de 4 puntas.
    inline juce::Path sparkle (juce::Point<float> c, float r)
    {
        juce::Path p;
        const float k = r * 0.28f;
        p.startNewSubPath (c.x, c.y - r);
        p.quadraticTo (c.x + k * 0.4f, c.y - k * 0.4f, c.x + r, c.y);
        p.quadraticTo (c.x + k * 0.4f, c.y + k * 0.4f, c.x, c.y + r);
        p.quadraticTo (c.x - k * 0.4f, c.y + k * 0.4f, c.x - r, c.y);
        p.quadraticTo (c.x - k * 0.4f, c.y - k * 0.4f, c.x, c.y - r);
        p.closeSubPath();
        return p;
    }

    // Botón/superficie brillante tipo "jelly".
    inline void glossyRoundedRect (juce::Graphics& g, juce::Rectangle<float> r, float radius, Colour base, float shine = 0.55f)
    {
        g.setGradientFill (juce::ColourGradient (base.brighter (0.35f), r.getX(), r.getY(),
                                                 base.darker (0.12f), r.getX(), r.getBottom(), false));
        g.fillRoundedRectangle (r, radius);

        auto hi = r.reduced (r.getWidth() * 0.06f, r.getHeight() * 0.08f).removeFromTop (r.getHeight() * 0.42f);
        g.setGradientFill (juce::ColourGradient (juce::Colours::white.withAlpha (shine), hi.getX(), hi.getY(),
                                                 juce::Colours::white.withAlpha (0.0f), hi.getX(), hi.getBottom(), false));
        g.fillRoundedRectangle (hi, juce::jmin (radius, hi.getHeight() * 0.5f));

        g.setColour (base.darker (0.35f));
        g.drawRoundedRectangle (r.reduced (0.5f), radius, 1.2f);
    }

    // Texto con contorno (estilo pegatina).
    inline void stickerText (juce::Graphics& g, const juce::String& text, juce::Rectangle<float> area,
                             const juce::Font& font, Colour fill, Colour outline, float outlineWidth,
                             juce::Justification just = juce::Justification::centredLeft)
    {
        juce::GlyphArrangement ga;
        ga.addFittedText (font, text, area.getX(), area.getY(), area.getWidth(), area.getHeight(), just, 1);
        juce::Path p;
        ga.createPath (p);
        g.setColour (outline);
        g.strokePath (p, juce::PathStrokeType (outlineWidth, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setColour (fill);
        g.fillPath (p);
    }
}
