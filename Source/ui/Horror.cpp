#include "Horror.h"

using namespace juce;

namespace
{
    float ease (float x) { x = jlimit (0.0f, 1.0f, x); return x * x * (3.0f - 2.0f * x); }

    Font creepyFont (float size)
    {
        return Font (FontOptions ("Times New Roman", size, Font::bold | Font::italic));
    }

    const char* phrasesApproach[] = {
        "Te estoy viendo...",
        "No cierres el plugin...",
        "Mas cerca...",
        "Por que tiemblas?",
        "Tu mezcla ahora es mia",
        "Sube la distorsion...",
        "Puedo oir tu voz...",
        "No me apagues...",
        "Ya no soy tan cute, eh?",
        "Detras de ti...",
    };

    const char* phrasesHit[] = {
        "Eso es todo?",
        "Me has hecho pupa...",
        "Volvere...",
        "Grrrrr...",
    };

    // Punto en coordenadas normalizadas de la cabeza
    Point<float> at (Rectangle<float> r, float u, float v) { return { r.getX() + u * r.getWidth(), r.getY() + v * r.getHeight() }; }
}

HorrorOverlay::HorrorOverlay()
{
    setInterceptsMouseClicks (true, false);
    setOpaque (false);
}

File HorrorOverlay::skinsFolder()
{
    return File::getSpecialLocation (File::userMusicDirectory).getChildFile ("Juanigator Skins");
}

void HorrorOverlay::loadSkins()
{
    if (skinsLoaded) return;
    skinsLoaded = true;

    auto find = [] (const String& base) -> Image
    {
        for (auto ext : { ".png", ".jpg", ".jpeg", ".PNG", ".JPG", ".JPEG" })
        {
            auto f = skinsFolder().getChildFile (base + ext);
            if (f.existsAsFile())
                if (auto img = ImageFileFormat::loadFrom (f); img.isValid())
                    return img;
        }
        return {};
    };
    customFace = find ("demonio");
    customCemetery = find ("cementerio");
}

void HorrorOverlay::setActive (bool shouldBeActive)
{
    if (shouldBeActive == active) return;
    active = shouldBeActive;
    glitchUntil = now + 0.15;

    if (active)
    {
        loadSkins();
        activatedAt = now;
        elapsed = 0;
        approach = 0.0f;
        recoil = leave = flinch = hitFlash = shake = 0.0f;
        cracks.clear();
        phrase = {};
        nextPhrase = 2.5;
        phraseIndex = Random::getSystemRandom().nextInt (10);
    }
}

void HorrorOverlay::say (const String& text)
{
    phrase = text;
    phraseUntil = now + 3.2;
}

void HorrorOverlay::update (double time, Point<float> mouse)
{
    now = time;
    const float dt = (float) jlimit (0.0, 0.1, now - lastNow);
    lastNow = now;
    mousePos = mouse;

    // La maldicion llega poco a poco y se rompe algo mas rapido
    const float before = level;
    level = jlimit (0.0f, 1.0f, level + (active ? dt / (float) curseSeconds : -dt / 3.0f));
    if (before > 0.0f && level <= 0.0f)
        turnedOffFlag = true;
    if (before < faceThreshold && level >= faceThreshold)
        glitchUntil = now + 0.6;   // aparece la cara de golpe tras la transformacion

    if (level <= 0.0f)
    {
        if (before > 0.0f) repaint();
        return;
    }

    if (active)
    {
        elapsed = now - activatedAt;

        // Cuando la maldicion es completa, se acerca poco a poco
        if (level >= 1.0f)
            approach = jmin (1.0f, approach + dt / 18.0f);

        if (elapsed >= leaveAfter)
        {
            const float before2 = leave;
            leave = jmin (1.0f, (float) (elapsed - leaveAfter) / 2.5f);
            if (before2 <= 0.0f && leave > 0.0f)
                say (String::fromUTF8 ("Me voy... pero sigo aqui"));
            if (before2 < 1.0f && leave >= 1.0f)
                glitchUntil = now + 0.4;
        }

        // Frases
        if (level >= 1.0f && leave <= 0.0f && elapsed > nextPhrase && now > phraseUntil)
        {
            say (String::fromUTF8 (phrasesApproach[phraseIndex++ % 10]));
            nextPhrase = elapsed + 6.0 + Random::getSystemRandom().nextFloat() * 4.0;
        }
    }

    // Parpadeos de ojos
    if (elapsed > nextBlink)
    {
        blink = 1.0f;
        nextBlink = elapsed + 2.5 + Random::getSystemRandom().nextFloat() * 4.0;
    }
    blink = jmax (0.0f, blink - dt * 6.0f);

    // Parpadeos de luz aleatorios
    if (elapsed > nextFlicker && level > 0.3f && Random::getSystemRandom().nextFloat() < level)
    {
        flickerUntil = now + 0.06 + Random::getSystemRandom().nextFloat() * 0.12;
        nextFlicker = elapsed + 1.5 + Random::getSystemRandom().nextFloat() * 5.0;
    }

    shake = jmax (0.0f, shake - dt * 30.0f);
    hitFlash = jmax (0.0f, hitFlash - dt * 2.5f);
    flinch = jmax (0.0f, flinch - dt * 1.6f);

    // Mira hacia el ratón
    const auto fb = faceBounds();
    if (! fb.isEmpty())
    {
        auto d = mouse - fb.getCentre();
        const float len = jmax (1.0f, d.getDistanceFromOrigin());
        auto target = d / len * jmin (1.0f, len / 300.0f);
        look += (target - look) * jmin (1.0f, dt * 8.0f);
    }

    repaint();
}

Rectangle<float> HorrorOverlay::faceBounds() const
{
    if (faceAlpha() <= 0.0f || leave >= 1.0f || screenArea.isEmpty())
        return {};

    const float a = std::pow (approach, 1.4f);
    const float size = (190.0f + 380.0f * a) * (1.0f - 0.75f * leave);
    const float t = (float) now;
    const float cx = screenArea.getX() + screenArea.getWidth() * 0.36f + std::sin (t * 0.7f) * 14.0f;
    const float cy = screenArea.getY() + screenArea.getHeight() * (0.56f + 0.12f * (1.0f - a)) + std::sin (t * 1.3f) * 5.0f
                     + leave * 220.0f;
    Random r ((int64) (now * 60.0));
    const float sx = (r.nextFloat() - 0.5f) * shake, sy = (r.nextFloat() - 0.5f) * shake;
    return Rectangle<float> (size, size * 1.02f).withCentre ({ cx + sx, cy + sy });
}

bool HorrorOverlay::hitTest (int x, int y)
{
    if (! active || faceAlpha() < 0.5f) return false;
    const auto fb = faceBounds();
    if (fb.isEmpty()) return false;
    // Solo la cabeza (elipse interior), el resto del plugin sigue clicable
    const auto c = fb.getCentre();
    const float dx = ((float) x - c.x) / (fb.getWidth() * 0.45f);
    const float dy = ((float) y - c.y) / (fb.getHeight() * 0.48f);
    return dx * dx + dy * dy <= 1.0f;
}

void HorrorOverlay::mouseDown (const MouseEvent& e)
{
    // ¡Golpe! Se aparta, se estremece y la pantalla se agrieta.
    approach = jmax (0.0f, approach - 0.32f);
    shake = 26.0f;
    hitFlash = 1.0f;
    flinch = 1.0f;
    glitchUntil = now + 0.25;
    if (cracks.size() > 6) cracks.erase (cracks.begin());
    cracks.push_back (e.position);
    say (String::fromUTF8 (phrasesHit[Random::getSystemRandom().nextInt (4)]));
    repaint();
}

//==============================================================================
void HorrorOverlay::drawDemonFace (Graphics& g, Rectangle<float> r, float squint) const
{
    const float t = (float) now;
    const float W = r.getWidth(), H = r.getHeight();

    // Halo rojo detrás
    {
        const float pulse = 0.6f + 0.4f * std::sin (t * 2.2f);
        g.setGradientFill (ColourGradient (Colour (0x90ff0000).withMultipliedAlpha (pulse), r.getCentreX(), r.getCentreY(),
                                           Colour (0x00ff0000), r.getCentreX() + W * 0.95f, r.getCentreY(), true));
        g.fillEllipse (r.expanded (W * 0.45f));
    }

    if (customFace.isValid())
    {
        // Imagen propia del usuario: recorte centrado, tinte rojo y bordes oscuros
        Graphics::ScopedSaveState ss (g);
        Path clip;
        clip.addEllipse (r.expanded (W * 0.08f));
        g.reduceClipRegion (clip);
        g.drawImage (customFace, r.expanded (W * 0.08f), RectanglePlacement::centred | RectanglePlacement::fillDestination);
        g.setColour (Colour (0x40ff0000));
        g.fillRect (r.expanded (W * 0.1f));
        g.setGradientFill (ColourGradient (Colours::transparentBlack, r.getCentreX(), r.getCentreY(),
                                           Colours::black, r.getCentreX() + W * 0.6f, r.getCentreY(), true));
        g.fillRect (r.expanded (W * 0.1f));
        return;
    }

    // ---- Cuernos (detrás de la cabeza)
    for (int side = -1; side <= 1; side += 2)
    {
        const float s = (float) side;
        Path horn;
        const auto base0 = at (r, 0.5f + s * 0.20f, 0.10f), base1 = at (r, 0.5f + s * 0.33f, 0.16f);
        const auto tip = at (r, 0.5f + s * 0.62f, -0.30f);
        horn.startNewSubPath (base0);
        horn.quadraticTo (at (r, 0.5f + s * 0.30f, -0.18f), tip);
        horn.quadraticTo (at (r, 0.5f + s * 0.52f, -0.02f), base1);
        horn.closeSubPath();
        g.setGradientFill (ColourGradient (Colour (0xff3a0a08), base0.x, base0.y, Colour (0xff050303), tip.x, tip.y, false));
        g.fillPath (horn);
        g.setColour (Colour (0x55ff6040));
        for (int i = 1; i < 6; ++i)
        {
            const float k = (float) i / 6.0f;
            const auto a0 = base0 + (tip - base0) * k, a1 = base1 + (tip - base1) * k;
            g.drawLine ({ a0, a1 }, 1.2f);
        }
    }

    // ---- Mandíbula inferior y boca abierta
    const float open = H * (0.07f + 0.025f * std::sin (t * 1.6f)) + flinch * H * 0.04f;
    const float lipY = 0.74f;
    {
        Path jaw;
        jaw.startNewSubPath (at (r, 0.10f, lipY - 0.02f));
        jaw.quadraticTo (at (r, 0.5f, 1.04f).translated (0.0f, open), at (r, 0.90f, lipY - 0.02f));
        jaw.closeSubPath();
        g.setGradientFill (ColourGradient (Colour (0xff27301c), 0.0f, r.getY() + H * lipY, Colour (0xff0a0d07), 0.0f, r.getBottom() + open, false));
        g.fillPath (jaw);

        // Interior de la boca
        auto mouth = Rectangle<float> (W * 0.66f, open + H * 0.10f).withCentre ({ r.getCentreX(), r.getY() + H * (lipY + 0.035f) + open * 0.5f });
        g.setGradientFill (ColourGradient (Colour (0xff8a1020), mouth.getCentreX(), mouth.getY(),
                                           Colour (0xff1a0004), mouth.getCentreX(), mouth.getBottom(), false));
        g.fillEllipse (mouth);
        // Lengua
        g.setColour (Colour (0xffb0404a));
        g.fillEllipse (mouth.reduced (mouth.getWidth() * 0.22f, mouth.getHeight() * 0.25f).translated (0.0f, mouth.getHeight() * 0.18f));

        // Dientes de abajo
        const float lowY = r.getY() + H * (lipY + 0.05f) + open;
        Random tr (77);
        for (float u = 0.16f; u <= 0.84f; u += 0.045f)
        {
            const float curve = std::pow ((u - 0.5f) * 2.0f, 2.0f) * H * 0.06f;
            const float x = r.getX() + u * W;
            const float len = H * (0.035f + tr.nextFloat() * 0.035f);
            Path tooth;
            tooth.addTriangle (x - W * 0.014f, lowY - curve, x + W * 0.014f, lowY - curve, x + (tr.nextFloat() - 0.5f) * 3.0f, lowY - curve - len);
            g.setGradientFill (ColourGradient (Colour (0xffb39a62), 0.0f, lowY, Colour (0xfff2ead0), 0.0f, lowY - len, false));
            g.fillPath (tooth);
        }
    }

    // ---- Cabeza (cráneo + hocico)
    Path head;
    head.startNewSubPath (at (r, 0.20f, 0.12f));
    head.quadraticTo (at (r, 0.50f, -0.03f), at (r, 0.80f, 0.12f));
    head.quadraticTo (at (r, 0.90f, 0.30f), at (r, 0.91f, 0.52f));
    head.quadraticTo (at (r, 0.98f, 0.71f), at (r, 0.86f, lipY + 0.01f));
    head.lineTo (at (r, 0.14f, lipY + 0.01f));
    head.quadraticTo (at (r, 0.02f, 0.71f), at (r, 0.09f, 0.52f));
    head.quadraticTo (at (r, 0.10f, 0.30f), at (r, 0.20f, 0.12f));
    head.closeSubPath();

    g.setGradientFill (ColourGradient (Colour (0xff4a5634), r.getX() + W * 0.3f, r.getY() + H * 0.1f,
                                       Colour (0xff11170c), r.getRight(), r.getBottom(), false));
    g.fillPath (head);

    {
        Graphics::ScopedSaveState ss (g);
        g.reduceClipRegion (head);

        // Escamas (placas) con variación
        Random sr (12345);
        const float sh = H * 0.045f, sw = W * 0.06f;
        for (float y = r.getY() + H * 0.08f; y < r.getY() + H * lipY; y += sh)
            for (float x = r.getX() + (std::fmod ((y - r.getY()) / sh, 2.0f) < 1.0f ? 0.0f : sw * 0.5f); x < r.getRight(); x += sw)
            {
                const float v = sr.nextFloat();
                auto scute = Rectangle<float> (sw * 0.86f, sh * 0.8f).withPosition (x + sr.nextFloat() * 2.0f, y);
                g.setColour ((v > 0.5f ? Colour (0x22000000) : Colour (0x18b8c890)));
                g.fillRoundedRectangle (scute, sh * 0.35f);
                g.setColour (Colour (0x30000000));
                g.drawRoundedRectangle (scute, sh * 0.35f, 0.8f);
            }

        // Poros del hocico
        for (int i = 0; i < 160; ++i)
        {
            const auto p = at (r, 0.15f + sr.nextFloat() * 0.7f, 0.45f + sr.nextFloat() * 0.28f);
            g.setColour (Colour (0x66050805));
            g.fillEllipse (p.x, p.y, 1.8f + W * 0.003f, 1.8f + W * 0.003f);
        }

        // Cresta central y relieve
        g.setColour (Colour (0x35000000));
        g.drawLine ({ at (r, 0.44f, 0.18f), at (r, 0.42f, 0.62f) }, W * 0.012f);
        g.drawLine ({ at (r, 0.56f, 0.18f), at (r, 0.58f, 0.62f) }, W * 0.012f);

        // Brillos húmedos
        for (int i = 0; i < 18; ++i)
        {
            const auto p = at (r, 0.15f + sr.nextFloat() * 0.7f, 0.12f + sr.nextFloat() * 0.55f);
            g.setColour (Colours::white.withAlpha (0.06f + sr.nextFloat() * 0.1f));
            g.fillEllipse (p.x, p.y, W * (0.02f + sr.nextFloat() * 0.04f), H * 0.008f);
        }

        // Cicatrices con puntos de sutura
        for (int k = 0; k < 2; ++k)
        {
            const auto a = at (r, k == 0 ? 0.22f : 0.62f, k == 0 ? 0.36f : 0.46f);
            const auto b = at (r, k == 0 ? 0.38f : 0.80f, k == 0 ? 0.58f : 0.30f);
            g.setColour (Colour (0xaa8a5a50));
            g.drawLine ({ a, b }, W * 0.008f);
            for (int s = 1; s < 6; ++s)
            {
                const auto m = a + (b - a) * ((float) s / 6.0f);
                const auto n = Point<float> (-(b - a).y, (b - a).x) / (b - a).getDistanceFromOrigin() * (W * 0.018f);
                g.drawLine ({ m - n, m + n }, W * 0.004f);
            }
        }

        // Salpicaduras de sangre
        Random br (909);
        for (int i = 0; i < 6; ++i)
        {
            const auto p = at (r, 0.2f + br.nextFloat() * 0.6f, 0.3f + br.nextFloat() * 0.4f);
            const float s = W * (0.01f + br.nextFloat() * 0.03f);
            g.setColour (Colour (0xcc5a0006));
            g.fillEllipse (p.x, p.y, s, s * 1.3f);
        }

        // Sombreado de volumen
        g.setGradientFill (ColourGradient (Colours::transparentBlack, r.getCentreX(), r.getY() + H * 0.35f,
                                           Colour (0xcc000000), r.getRight() + W * 0.05f, r.getY() + H * 0.35f, true));
        g.fillRect (r.expanded (W * 0.1f));
    }

    // ---- Dientes de arriba (sobresalen del labio)
    {
        Random tr (31);
        const float y0 = r.getY() + H * (lipY - 0.005f);
        for (float u = 0.15f; u <= 0.85f; u += 0.042f)
        {
            const bool fang = std::abs (u - 0.29f) < 0.02f || std::abs (u - 0.71f) < 0.02f;
            const float x = r.getX() + u * W;
            const float len = H * (fang ? 0.13f : 0.04f + tr.nextFloat() * 0.035f) + (fang ? open * 0.4f : 0.0f);
            const float hw = W * (fang ? 0.022f : 0.014f);
            Path tooth;
            tooth.startNewSubPath (x - hw, y0);
            tooth.quadraticTo (x - hw * 0.4f, y0 + len * 0.6f, x + (tr.nextFloat() - 0.5f) * 2.0f, y0 + len);
            tooth.quadraticTo (x + hw * 0.4f, y0 + len * 0.6f, x + hw, y0);
            tooth.closeSubPath();
            g.setGradientFill (ColourGradient (Colour (0xff9c8450), 0.0f, y0, Colour (0xfff5efd8), 0.0f, y0 + len, false));
            g.fillPath (tooth);
            g.setColour (Colour (0x66000000));
            g.strokePath (tooth, PathStrokeType (0.8f));
        }
        // Encías
        g.setColour (Colour (0xff4a0a10));
        g.drawLine ({ at (r, 0.14f, lipY), at (r, 0.86f, lipY) }, W * 0.008f);

        // Babas
        for (int i = 0; i < 4; ++i)
        {
            const float u = 0.30f + (float) i * 0.13f;
            const float sway = std::sin (t * 1.7f + (float) i) * W * 0.008f;
            const auto top = at (r, u, lipY + 0.02f);
            const auto bot = Point<float> (top.x + sway, r.getY() + H * (lipY + 0.07f) + open + H * 0.02f * (float) (i % 2));
            Path drool;
            drool.startNewSubPath (top);
            drool.quadraticTo ({ top.x + sway * 2.0f, (top.y + bot.y) * 0.5f }, bot);
            g.setColour (Colour (0x88e8f0e0));
            g.strokePath (drool, PathStrokeType (W * 0.004f + 0.8f));
            g.fillEllipse (bot.x - 2.0f, bot.y - 1.0f, 4.0f, 5.0f);
        }
    }

    // ---- Fosas nasales con vaho
    for (int side = -1; side <= 1; side += 2)
    {
        const auto n = at (r, 0.5f + (float) side * 0.08f, 0.64f);
        g.setColour (Colour (0xff050604));
        g.fillEllipse (Rectangle<float> (W * 0.045f, H * 0.03f).withCentre (n));
        const float puff = std::fmod (t * 0.8f + (side > 0 ? 0.5f : 0.0f), 1.0f);
        g.setColour (Colours::white.withAlpha (0.18f * (1.0f - puff)));
        g.fillEllipse (Rectangle<float> (W * (0.05f + puff * 0.1f), H * (0.03f + puff * 0.05f))
                           .withCentre (n.translated ((float) side * W * 0.04f * puff, -H * 0.06f * puff)));
    }

    // ---- Ojos (torretas + iris que brilla + pupila que te sigue)
    for (int side = -1; side <= 1; side += 2)
    {
        const auto c = at (r, 0.5f + (float) side * 0.2f, 0.19f);
        auto turret = Rectangle<float> (W * 0.2f, H * 0.15f).withCentre (c);
        g.setGradientFill (ColourGradient (Colour (0xff56633c), turret.getX(), turret.getY(), Colour (0xff141a0c), turret.getRight(), turret.getBottom(), false));
        g.fillEllipse (turret);

        const float open01 = jlimit (0.05f, 1.0f, (1.0f - blink) * (1.0f - 0.75f * squint));
        auto eye = Rectangle<float> (W * 0.13f, H * 0.075f * open01).withCentre (c.translated (0.0f, H * 0.005f));

        // Resplandor
        const float pulse = 0.7f + 0.3f * std::sin (t * 3.0f + (float) side);
        g.setGradientFill (ColourGradient (Colour (0xb0ff2000).withMultipliedAlpha (pulse), c.x, c.y,
                                           Colour (0x00ff0000), c.x + W * 0.16f, c.y, true));
        g.fillEllipse (Rectangle<float> (W * 0.34f, W * 0.3f).withCentre (c));

        g.setGradientFill (ColourGradient (Colour (0xffffe070), eye.getCentreX(), eye.getCentreY(),
                                           Colour (0xffb01005), eye.getRight(), eye.getCentreY(), true));
        g.fillEllipse (eye);

        // Venitas
        g.setColour (Colour (0x88600000));
        for (int v = 0; v < 4; ++v)
        {
            const float a = (float) v * 1.6f + (float) side;
            g.drawLine ({ eye.getCentre() + Point<float> (std::cos (a), std::sin (a)) * eye.getWidth() * 0.22f,
                          eye.getCentre() + Point<float> (std::cos (a), std::sin (a)) * eye.getWidth() * 0.48f }, 0.8f);
        }

        // Pupila rasgada
        const auto pc = eye.getCentre() + look * Point<float> (eye.getWidth() * 0.22f, eye.getHeight() * 0.18f);
        const float pw = eye.getWidth() * (0.09f + 0.05f * flinch);
        g.setColour (Colours::black);
        g.fillEllipse (Rectangle<float> (pw, eye.getHeight() * 0.95f).withCentre (pc));
        g.setColour (Colours::white.withAlpha (0.8f));
        g.fillEllipse (eye.getX() + eye.getWidth() * 0.25f, eye.getY() + eye.getHeight() * 0.2f, W * 0.012f, W * 0.009f);

        // Párpado
        g.setColour (Colour (0xff1b2212));
        g.drawEllipse (eye.expanded (1.5f), W * 0.008f);
    }
}

//==============================================================================
void HorrorOverlay::drawBlood (Graphics& g) const
{
    const float grow = jlimit (0.0f, 1.0f, (level - 0.3f) / 0.7f);
    if (grow <= 0.0f) return;
    const auto top = screenArea.getY() - 2.0f;
    Random r (4242);

    g.setColour (Colour (0xff5c0008));
    g.fillRect (screenArea.getX(), top - 4.0f, screenArea.getWidth(), 7.0f);

    for (int i = 0; i < 30; ++i)
    {
        const float x = screenArea.getX() + r.nextFloat() * screenArea.getWidth();
        const float wdt = 3.0f + r.nextFloat() * 9.0f;
        const float maxLen = 20.0f + std::pow (r.nextFloat(), 2.0f) * 200.0f;
        const float len = maxLen * ease (grow * (0.6f + r.nextFloat() * 0.8f));
        if (len < 2.0f) continue;

        Path d;
        d.addRoundedRectangle (x - wdt * 0.5f, top, wdt, len, wdt * 0.5f);
        d.addEllipse (x - wdt * 0.75f, top + len - wdt, wdt * 1.5f, wdt * 1.7f);
        g.setGradientFill (ColourGradient (Colour (0xff4a0006), x, top, Colour (0xffa0000e), x, top + len, false));
        g.fillPath (d);
        g.setColour (Colour (0x50ffb0b0));
        g.fillRect (x - wdt * 0.25f, top + 2.0f, 1.0f, len * 0.7f);
    }
}

void HorrorOverlay::drawNoise (Graphics& g, float amount) const
{
    Random r ((int64) (now * 30.0));
    const auto b = getLocalBounds().toFloat();
    for (int i = 0; i < 260; ++i)
    {
        g.setColour (r.nextBool() ? Colour (0x30ffffff).withMultipliedAlpha (amount) : Colour (0x40000000).withMultipliedAlpha (amount));
        g.fillRect (b.getX() + r.nextFloat() * b.getWidth(), b.getY() + r.nextFloat() * b.getHeight(), 2.0f, 1.0f + r.nextFloat() * 2.0f);
    }

    // Líneas de VHS
    g.setColour (Colour (0x16000000).withMultipliedAlpha (amount));
    for (float y = 0.0f; y < b.getHeight(); y += 3.0f)
        g.fillRect (0.0f, y, b.getWidth(), 1.0f);

    // Banda que baja (tracking)
    const float bandY = std::fmod ((float) now * 90.0f, b.getHeight() + 80.0f) - 40.0f;
    g.setColour (Colour (0x10ffffff).withMultipliedAlpha (amount));
    g.fillRect (0.0f, bandY, b.getWidth(), 22.0f);
}

void HorrorOverlay::paint (Graphics& g)
{
    if (level <= 0.0f) return;
    const float c = ease (level);   // intensidad de la maldicion

    const auto full = getLocalBounds().toFloat();
    const bool cemetery = isCemetery();

    // 1. Carcasa negra/óxido fuera de la pantalla, pantalla oscurecida y roja
    {
        Path outside;
        outside.addRectangle (full);
        outside.addRoundedRectangle (screenArea, 20.0f);
        outside.setUsingNonZeroWinding (false);
        g.setColour (Colour (0xff080506).withAlpha (0.91f * c));
        g.fillPath (outside);

        Graphics::ScopedSaveState ss (g);
        g.reduceClipRegion (outside);
        Random rr (55);
        for (int i = 0; i < 90; ++i)
        {
            const float s = 6.0f + rr.nextFloat() * 40.0f;
            g.setColour (Colour (0xff3a0808).withAlpha ((0.15f + rr.nextFloat() * 0.25f) * c));
            g.fillEllipse (rr.nextFloat() * full.getWidth(), rr.nextFloat() * full.getHeight(), s, s * 0.6f);
        }
        // Remaches en lugar de pedrería
        for (float x = 70.0f; x < full.getWidth() - 60.0f; x += 34.0f)
            for (float y : { 22.0f, 666.0f })
            {
                g.setGradientFill (ColourGradient (Colour (0xff6a6a6a).withAlpha (c), x - 3.0f, y - 3.0f, Colour (0xff101010).withAlpha (c), x + 3.0f, y + 3.0f, false));
                g.fillEllipse (x - 3.5f, y - 3.5f, 7.0f, 7.0f);
            }
    }

    if (cemetery && customCemetery.isValid())
    {
        Graphics::ScopedSaveState ss (g);
        Path clip;
        clip.addRoundedRectangle (screenArea, 20.0f);
        g.reduceClipRegion (clip);
        g.drawImage (customCemetery, screenArea, RectanglePlacement::centred | RectanglePlacement::fillDestination);
    }

    g.setColour (Colour (0xff000000).withAlpha ((cemetery ? 0.25f : 0.45f) * c));
    g.fillRoundedRectangle (screenArea, 20.0f);
    g.setColour (Colour (0xff7a0010).withAlpha ((cemetery ? 0.10f : 0.20f) * c));
    g.fillRoundedRectangle (screenArea, 20.0f);

    drawBlood (g);

    // 2. Niebla
    {
        Graphics::ScopedSaveState ss (g);
        g.reduceClipRegion (screenArea.toNearestInt());
        for (int i = 0; i < 9; ++i)
        {
            const float x = std::fmod ((float) now * (12.0f + (float) i * 3.0f) + (float) i * 170.0f, screenArea.getWidth() + 400.0f) - 200.0f;
            const float y = screenArea.getBottom() - 60.0f - (float) (i % 3) * 40.0f;
            g.setColour (Colours::white.withAlpha ((cemetery ? 0.10f : 0.05f) * c));
            g.fillEllipse (screenArea.getX() + x, y, 320.0f, 70.0f);
        }
    }

    // 3. La cara
    const auto fb = faceBounds();
    if (! fb.isEmpty())
    {
        const float alpha = faceAlpha() * (1.0f - leave);
        Graphics::ScopedSaveState ss (g);
        g.reduceClipRegion (fb.expanded (fb.getWidth() * 0.9f).getSmallestIntegerContainer());
        if (alpha < 0.999f) g.beginTransparencyLayer (alpha);
        drawDemonFace (g, fb, flinch);
        if (alpha < 0.999f) g.endTransparencyLayer();
    }

    // 4. Golpe: destello rojo y grietas en el cristal
    if (hitFlash > 0.0f)
    {
        g.setColour (Colour (0xffff0000).withAlpha (0.35f * hitFlash));
        g.fillRect (full);
    }
    for (size_t i = 0; i < cracks.size(); ++i)
    {
        Random cr ((int64) i * 97 + 5);
        const auto origin = cracks[i];
        g.setColour (Colours::white.withAlpha (0.55f));
        for (int k = 0; k < 8; ++k)
        {
            float a = cr.nextFloat() * MathConstants<float>::twoPi;
            auto p = origin;
            Path crack;
            crack.startNewSubPath (p);
            const int segs = 3 + cr.nextInt (3);
            for (int s = 0; s < segs; ++s)
            {
                a += (cr.nextFloat() - 0.5f) * 0.7f;
                p += Point<float> (std::cos (a), std::sin (a)) * (12.0f + cr.nextFloat() * 22.0f);
                crack.lineTo (p);
            }
            g.strokePath (crack, PathStrokeType (1.2f));
        }
        g.drawEllipse (Rectangle<float> (14.0f, 14.0f).withCentre (origin), 1.0f);
    }

    // 5. Frase
    if (now < phraseUntil && phrase.isNotEmpty())
    {
        Random jr ((int64) (now * 20.0));
        auto area = Rectangle<float> (screenArea.getX(), screenArea.getY() + 8.0f, screenArea.getWidth(), 60.0f)
                        .translated ((jr.nextFloat() - 0.5f) * 3.0f, (jr.nextFloat() - 0.5f) * 3.0f);
        g.setFont (creepyFont (40.0f));
        g.setColour (Colours::black.withAlpha (0.8f));
        g.drawText (phrase, area.translated (2.0f, 3.0f), Justification::centred);
        g.setColour (Colour (0xffd0101a));
        g.drawText (phrase, area, Justification::centred);
    }

    if (cemetery && leave >= 1.0f)
    {
        g.setFont (creepyFont (30.0f));
        g.setColour (Colour (0xccd0d0d0));
        g.drawText (String::fromUTF8 ("Apaga la distorsion para volver..."),
                    Rectangle<float> (screenArea.getX(), screenArea.getY() + 10.0f, screenArea.getWidth(), 50.0f), Justification::centred);
    }

    // 6. Ruido, viñeta, glitch y parpadeos
    drawNoise (g, c);

    g.setGradientFill (ColourGradient (Colours::transparentBlack, full.getCentreX(), full.getCentreY(),
                                       Colour (0xff000000).withAlpha (0.87f * c), 0.0f, 0.0f, true));
    g.fillRect (full);

    if (now < glitchUntil)
    {
        Random gr ((int64) (now * 50.0));
        for (int i = 0; i < 14; ++i)
        {
            const float y = gr.nextFloat() * full.getHeight();
            const float hgt = 4.0f + gr.nextFloat() * 30.0f;
            g.setColour ((gr.nextBool() ? Colour (0xffff0030) : Colour (0xff00e0ff)).withAlpha (0.25f + gr.nextFloat() * 0.3f));
            g.fillRect (gr.nextFloat() * 200.0f - 100.0f, y, full.getWidth(), hgt);
        }
        g.setColour (Colours::white.withAlpha (gr.nextFloat() * 0.25f));
        g.fillRect (full);
    }

    if (now < flickerUntil)
    {
        g.setColour (Colours::black.withAlpha (0.65f));
        g.fillRect (full);
    }

}
