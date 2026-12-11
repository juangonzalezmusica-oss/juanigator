#include "Mascot.h"

using namespace juce;

namespace
{
    const Colour body     { 0xff8fe0a8 };
    const Colour belly    { 0xffeafff0 };
    const Colour outline  { 0xff2c6e49 };
    const Colour blush    { 0xffff8fb8 };
    const Colour bowPink  { 0xffff4fa0 };

    // Frases motivacionales (se eligen al azar, sin repetir la última).
    const char* const phrases[] = {
        "\xc2\xa1Vaya temazo!",
        "Esto suena a n\xc3\xbamero 1",
        "\xc2\xa1" "Ese swell es pura magia!",
        "Hoy se cocina un hit",
        "Conf\xc3\xad" "a en tu o\xc3\xad" "do",
        "\xc2\xa1M\xc3\xa1s reverb, m\xc3\xa1s amor!",
        "As\xc3\xad suenan los grandes",
        "No pares, vas on fire",
        "Esa voz merece un Grammy",
        "Menos pensar, m\xc3\xa1s crear",
        "\xc2\xa1" "Ese drop va a romper!",
        "Guarda la sesi\xc3\xb3n, por si acaso",
        "Descansa los o\xc3\xad" "dos y vuelve fresc@",
        "Lo imperfecto tambi\xc3\xa9n tiene flow",
        "\xc2\xa1" "Esto pide un bounce YA!",
        "Tu yo del futuro te lo agradecer\xc3\xa1",
        "Cada sesi\xc3\xb3n te hace mejor",
        "Ese groove me hace bailar",
        "\xc2\xa1" "Crack total!",
        "Si te pone la piel de gallina, es por ah\xc3\xad",
    };
    constexpr int numPhrases = (int) (sizeof (phrases) / sizeof (phrases[0]));

    constexpr float gatorHalfWidth = 46.0f, gatorHeight = 82.0f;
}

Mascot::Mascot()
{
    setInterceptsMouseClicks (false, false);
    setOpaque (false);
    lastTick = Time::getMillisecondCounterHiRes() * 0.001;

    for (int i = 0; i < 7; ++i)
    {
        Particle pt;
        pt.age = rng.nextFloat() * 8.0f;
        pt.life = 0.0f;
        particles.push_back (pt);
    }
    lastParticleAreas.resize (particles.size());

    startTimerHz (40);
}

void Mascot::setHome (Point<float> feet)
{
    const bool first = home.isOrigin();
    home = feet;
    if (first)
    {
        pos = target = home;
        repaint();
    }
}

void Mascot::goTo (Rectangle<float> control, bool isButton)
{
    controlCentre = control.getCentre();
    targetIsButton = isButton;

    // Se coloca al lado del control, en el lado por el que llega.
    const bool fromLeft = pos.x < controlCentre.x;
    const float sideX = fromLeft ? control.getX() - 14.0f : control.getRight() + 14.0f;
    const float feetY = jmin (control.getBottom() + 2.0f, (float) getHeight() - 4.0f);
    target = { jlimit (gatorHalfWidth, (float) getWidth() - gatorHalfWidth, sideX),
               jmax (gatorHeight + 4.0f, feetY) };

    idleTime = 0;

    if (pos.getDistanceFrom (target) < 3.0f)
    {
        mode = Mode::acting;
        actTimeLeft = isButton ? 0.55 : 0.8;
    }
    else if (mode != Mode::walking)
    {
        mode = Mode::walking;
        modeTime = 0;
    }
}

void Mascot::say (const String& text, double seconds)
{
    bubbleText = text;
    bubbleUntil = time + seconds;
    scheduleNextPhrase();
}

void Mascot::scheduleNextPhrase()
{
    nextPhraseAt = time + 30.0 + rng.nextDouble() * 30.0;
}

Rectangle<float> Mascot::bubbleArea() const
{
    if (bubbleText.isEmpty())
        return {};

    GlyphArrangement ga;
    ga.addLineOfText (Theme::cute (14.0f), bubbleText, 0, 0);
    const float w = ga.getBoundingBox (0, -1, true).getWidth() + 26.0f;
    const float h = 32.0f;
    Rectangle<float> r (pos.x - w * 0.5f, pos.y - gatorHeight - h - 8.0f, w, h);

    // Que no se salga de la ventana.
    r.setX (jlimit (4.0f, jmax (4.0f, (float) getWidth() - w - 4.0f), r.getX()));
    if (r.getY() < 4.0f)
        r.setY (pos.y + 8.0f);
    return r;
}

Rectangle<int> Mascot::currentDirtyArea() const
{
    auto r = Rectangle<float> (pos.x - gatorHalfWidth - 6.0f, pos.y - gatorHeight - 6.0f,
                               (gatorHalfWidth + 6.0f) * 2.0f, gatorHeight + 16.0f);
    if (time < bubbleUntil)
        r = r.getUnion (bubbleArea().expanded (4.0f, 14.0f));
    return r.getSmallestIntegerContainer();
}

void Mascot::timerCallback()
{
    const double now = Time::getMillisecondCounterHiRes() * 0.001;
    const float dt = (float) jlimit (0.0, 0.1, now - lastTick);
    lastTick = now;
    time += dt;
    modeTime += dt;

    // --- Movimiento ------------------------------------------------------------
    switch (mode)
    {
        case Mode::walking:
        {
            auto delta = target - pos;
            const float dist = delta.getDistanceFromOrigin();
            const float speed = jmax (520.0f, dist * 4.0f);
            const float step = speed * dt;

            if (std::abs (delta.x) > 1.0f)
                facing = delta.x > 0 ? 1.0f : -1.0f;

            walkPhase += dt * 22.0f;

            if (dist <= step)
            {
                pos = target;
                mode = Mode::acting;
                modeTime = 0;
                actTimeLeft = targetIsButton ? 0.55 : 0.8;
            }
            else
            {
                pos += delta * (step / dist);
            }
            break;
        }

        case Mode::acting:
        {
            facing = controlCentre.x >= pos.x ? 1.0f : -1.0f;
            actTimeLeft -= dt;
            if (actTimeLeft <= 0)
            {
                mode = Mode::idle;
                modeTime = 0;
                idleTime = 0;
            }
            break;
        }

        case Mode::idle:
        {
            idleTime += dt;
            if (idleTime > 14.0 && pos.getDistanceFrom (home) > 3.0f)
            {
                target = home;
                controlCentre = home + Point<float> (40.0f, 0.0f);
                targetIsButton = true;
                mode = Mode::walking;
                modeTime = 0;
            }
            break;
        }
    }

    const float reachTarget = mode == Mode::acting ? 1.0f : 0.0f;
    armReach += (reachTarget - armReach) * jmin (1.0f, dt * 14.0f);
    hop = mode == Mode::acting && targetIsButton ? std::abs (std::sin ((float) modeTime * 11.0f)) * 7.0f : 0.0f;

    // --- Parpadeo y frases ------------------------------------------------------
    if (time > nextBlink)
    {
        blinkUntil = time + 0.13;
        nextBlink = time + 2.5 + rng.nextDouble() * 3.0;
    }

    if (time > nextPhraseAt && time > bubbleUntil)
    {
        int idx;
        do { idx = rng.nextInt (numPhrases); } while (idx == lastPhrase && numPhrases > 1);
        lastPhrase = idx;
        say (String::fromUTF8 (phrases[idx]));
    }

    if (bubbleUntil > 0 && time > bubbleUntil)
    {
        bubbleUntil = -1;
        repaint (lastDirty);
        bubbleText.clear();
    }

    // --- Partículas (corazones y brillitos que suben) ---------------------------
    for (size_t i = 0; i < particles.size(); ++i)
    {
        auto& pt = particles[i];
        pt.age += dt;

        if (pt.age >= pt.life)
        {
            pt.p = { rng.nextFloat() * (float) getWidth(), (float) getHeight() - 10.0f - rng.nextFloat() * 120.0f };
            pt.size = 7.0f + rng.nextFloat() * 6.0f;
            pt.speed = 12.0f + rng.nextFloat() * 14.0f;
            pt.life = 6.0f + rng.nextFloat() * 5.0f;
            pt.sway = rng.nextFloat() * 6.28f;
            pt.isHeart = rng.nextBool();
            pt.age = 0;
        }
        else
        {
            pt.p.y -= pt.speed * dt;
        }

        const auto area = Rectangle<float> (pt.p.x - pt.size - 8.0f, pt.p.y - pt.size, pt.size * 2.0f + 16.0f, pt.size * 2.0f)
                              .getSmallestIntegerContainer();
        repaint (lastParticleAreas[i].getUnion (area));
        lastParticleAreas[i] = area;
    }

    for (auto& tw : twinkles)
        repaint (Rectangle<float> (tw.x - 12.0f, tw.y - 12.0f, 24.0f, 24.0f).getSmallestIntegerContainer());

    if (isRunningAtHome())
    {
        walkPhase += dt * 16.0f;
        facing = 1.0f;
    }

    const auto dirty = currentDirtyArea();
    repaint (dirty.getUnion (lastDirty));
    lastDirty = dirty;
}

void Mascot::paint (Graphics& g)
{
    // Destellos de la carcasa
    for (size_t i = 0; i < twinkles.size(); ++i)
    {
        const float ph = (float) time * (1.3f + (float) (i % 5) * 0.37f) + (float) i * 1.7f;
        const float k = std::pow (jmax (0.0f, std::sin (ph)), 6.0f);
        if (k < 0.02f) continue;
        g.setColour (Colours::white.withAlpha (0.95f * k));
        g.fillPath (Theme::sparkle (twinkles[i], 3.0f + 8.0f * k), AffineTransform::rotation (ph * 0.3f, twinkles[i].x, twinkles[i].y));
        g.setColour (Colours::white.withAlpha (0.35f * k));
        g.fillEllipse (twinkles[i].x - 4.0f * k, twinkles[i].y - 4.0f * k, 8.0f * k, 8.0f * k);
    }

    // Partículas (sutiles)
    for (auto& pt : particles)
    {
        if (pt.life <= 0.0f) continue;
        const float k = pt.age / pt.life;
        const float alpha = 0.45f * std::sin (k * MathConstants<float>::pi);
        const float x = pt.p.x + std::sin ((float) time * 1.5f + pt.sway) * 6.0f;

        if (pt.isHeart)
        {
            g.setColour (Colour (0xffff4f9e).withAlpha (alpha));
            g.fillPath (Theme::heart ({ x - pt.size * 0.5f, pt.p.y - pt.size * 0.5f, pt.size, pt.size * 0.9f }));
        }
        else
        {
            g.setColour (Colours::white.withAlpha (alpha * 1.6f));
            g.fillPath (Theme::sparkle ({ x, pt.p.y }, pt.size * 0.6f));
        }
    }

    // Cocodrila
    Pose pose;
    pose.facing = facing;
    pose.walking = mode == Mode::walking || isRunningAtHome();
    pose.walkPhase = walkPhase;
    pose.bob = pose.walking ? -std::abs (std::sin (walkPhase)) * 5.0f
                            : -hop + std::sin ((float) time * 2.4f) * 1.2f;
    pose.squash = pose.walking ? 1.0f : 1.0f + std::sin ((float) time * 2.4f) * 0.015f;
    pose.blink = time < blinkUntil ? 1.0f : 0.0f;
    pose.tail = std::sin ((float) time * (pose.walking ? 12.0f : 3.0f)) * (pose.walking ? 0.25f : 0.14f);
    pose.armReach = armReach;
    pose.talk = time < bubbleUntil ? (std::sin ((float) time * 16.0f) > 0.2f ? 1.0f : 0.2f) : 0.0f;

    // Ángulo del brazo hacia el control (en espacio local, mirando a la derecha).
    {
        const auto shoulder = pos + Point<float> (8.0f * facing, -26.0f);
        auto d = controlCentre - shoulder;
        d.x *= facing;
        float a = std::atan2 (d.y, d.x);
        a += (mode == Mode::acting && ! targetIsButton) ? std::sin ((float) modeTime * 14.0f) * 0.35f : 0.0f;
        pose.armAngle = jlimit (-1.4f, 1.1f, a);
    }

    // Sombra
    g.setColour (Colour (0x33a0306a));
    g.fillEllipse (pos.x - 22.0f, pos.y - 3.0f, 44.0f, 7.0f);

    drawGator (g, pos, scale, pose);

    // Bocadillo
    if (time < bubbleUntil && bubbleText.isNotEmpty())
    {
        auto r = bubbleArea();
        const bool below = r.getY() > pos.y;
        Path bubble;
        bubble.addRoundedRectangle (r, 14.0f);
        const float tx = jlimit (r.getX() + 16.0f, r.getRight() - 16.0f, pos.x + 6.0f * facing);
        Path tail;
        if (below)
        {
            tail.startNewSubPath (tx - 7.0f, r.getY() + 1.0f);
            tail.lineTo (tx, r.getY() - 10.0f);
            tail.lineTo (tx + 7.0f, r.getY() + 1.0f);
        }
        else
        {
            tail.startNewSubPath (tx - 7.0f, r.getBottom() - 1.0f);
            tail.lineTo (tx + 2.0f, r.getBottom() + 11.0f);
            tail.lineTo (tx + 8.0f, r.getBottom() - 1.0f);
        }
        tail.closeSubPath();
        bubble.addPath (tail);

        g.setColour (Colour (0x30a0306a));
        g.fillPath (bubble, AffineTransform::translation (0.0f, 2.5f));
        g.setColour (Colours::white);
        g.fillPath (bubble);
        g.setColour (Theme::rrAccent);
        g.strokePath (bubble, PathStrokeType (2.0f));

        g.setColour (Theme::ink);
        g.setFont (Theme::cute (14.0f));
        g.drawText (bubbleText, r.reduced (8.0f, 0.0f), Justification::centred, false);
    }
}

void Mascot::drawGator (Graphics& g, Point<float> feet, float s, const Pose& p)
{
    const auto xf = AffineTransform::scale (p.facing * s, s * p.squash)
                        .translated (feet.x, feet.y + p.bob);
    const PathStrokeType stroke (1.7f / s, PathStrokeType::curved, PathStrokeType::rounded);

    auto draw = [&] (Path path, Colour fill, bool withOutline = true)
    {
        path.applyTransform (xf);
        g.setColour (fill);
        g.fillPath (path);
        if (withOutline)
        {
            g.setColour (outline);
            g.strokePath (path, stroke);
        }
    };

    auto ellipse = [] (float cx, float cy, float w, float h)
    {
        Path e;
        e.addEllipse (cx - w * 0.5f, cy - h * 0.5f, w, h);
        return e;
    };

    // Cola
    {
        Path tail;
        tail.startNewSubPath (-10.0f, -24.0f);
        tail.cubicTo (-24.0f, -26.0f, -34.0f, -16.0f, -40.0f, -6.0f);
        tail.cubicTo (-32.0f, -10.0f, -22.0f, -9.0f, -10.0f, -8.0f);
        tail.closeSubPath();
        // Pinchitos de la cola
        for (int i = 0; i < 3; ++i)
        {
            const float x = -16.0f - (float) i * 7.0f, y = -22.0f + (float) i * 4.5f;
            tail.addTriangle (x - 3.0f, y + 1.0f, x, y - 4.5f, x + 3.0f, y + 1.0f);
        }
        tail.applyTransform (AffineTransform::rotation (p.tail, -10.0f, -16.0f));
        draw (tail, body);
    }

    // Patas
    const float legSwing = p.walking ? std::sin (p.walkPhase) * 4.0f : 0.0f;
    const float legLiftA = p.walking ? jmax (0.0f, std::sin (p.walkPhase)) * 3.0f : 0.0f;
    const float legLiftB = p.walking ? jmax (0.0f, -std::sin (p.walkPhase)) * 3.0f : 0.0f;
    draw (ellipse (-9.0f - legSwing, -4.5f - legLiftA, 12.0f, 9.0f), body.darker (0.08f));

    // Cuerpo y barriga
    draw (ellipse (0.0f, -21.0f, 36.0f, 32.0f), body);
    draw (ellipse (4.0f, -18.0f, 21.0f, 21.0f), belly, false);
    for (int i = 0; i < 3; ++i)   // rayitas de la barriga
    {
        Path line;
        const float y = -24.0f + (float) i * 5.0f;
        line.startNewSubPath (-2.0f, y);
        line.quadraticTo (4.0f, y + 1.5f, 10.0f, y);
        line.applyTransform (xf);
        g.setColour (body.withAlpha (0.8f));
        g.strokePath (line, PathStrokeType (1.2f));
    }

    draw (ellipse (9.0f + legSwing, -4.5f - legLiftB, 12.0f, 9.0f), body.darker (0.04f));

    // Bracito (se estira hacia el control)
    {
        const float len = 8.0f + p.armReach * 13.0f;
        Path arm;
        arm.addRoundedRectangle (0.0f, -3.2f, len, 6.4f, 3.2f);
        arm.addEllipse (len - 4.5f, -4.5f, 9.0f, 9.0f);
        const float angle = p.armReach > 0.01f ? p.armAngle * p.armReach + 0.9f * (1.0f - p.armReach) : 0.9f;
        arm.applyTransform (AffineTransform::rotation (angle).translated (9.0f, -27.0f));
        draw (arm, body);
    }

    // Cabeza + hocico
    {
        Path head;
        head.addEllipse (-14.0f, -58.0f, 36.0f, 30.0f);
        Path snout;
        snout.addRoundedRectangle (10.0f, -50.0f, 26.0f, 16.0f, 8.0f);
        // Relleno conjunto y contorno exterior aproximado
        auto h2 = head;  h2.applyTransform (xf);
        auto s2 = snout; s2.applyTransform (xf);
        const PathStrokeType thick (3.4f / s, PathStrokeType::curved, PathStrokeType::rounded);
        g.setColour (outline);
        g.strokePath (h2, thick);
        g.strokePath (s2, thick);
        g.setColour (body);
        g.fillPath (h2);
        g.fillPath (s2);

        // Fosas nasales
        draw (ellipse (31.0f, -47.0f, 2.6f, 2.0f), outline, false);
        draw (ellipse (26.5f, -47.5f, 2.6f, 2.0f), outline, false);

        // Boca y dientecito
        if (p.talk > 0.3f)
        {
            draw (ellipse (24.0f, -38.0f, 9.0f, 5.0f * p.talk), Colour (0xff8a1d55), false);
        }
        else
        {
            Path smile;
            smile.startNewSubPath (13.0f, -39.0f);
            smile.quadraticTo (22.0f, -35.0f, 33.0f, -39.5f);
            smile.applyTransform (xf);
            g.setColour (outline);
            g.strokePath (smile, PathStrokeType (1.5f, PathStrokeType::curved, PathStrokeType::rounded));
        }
        Path tooth;
        tooth.addTriangle (27.0f, -38.6f, 30.0f, -38.9f, 28.4f, -35.4f);
        draw (tooth, Colours::white, false);
    }

    // Ojos (sobre "bultitos" como los cocodrilos de verdad)
    {
        draw (ellipse (0.0f, -55.0f, 15.0f, 15.0f), body);
        draw (ellipse (13.0f, -56.0f, 15.0f, 15.0f), body);

        for (auto ex : { 0.6f, 13.6f })
        {
            const float ey = -55.0f;
            if (p.blink > 0.5f)
            {
                Path closed;
                closed.startNewSubPath (ex - 4.0f, ey);
                closed.quadraticTo (ex, ey + 3.0f, ex + 4.0f, ey);
                closed.applyTransform (xf);
                g.setColour (outline);
                g.strokePath (closed, PathStrokeType (1.8f, PathStrokeType::curved, PathStrokeType::rounded));
            }
            else
            {
                draw (ellipse (ex, ey, 8.5f, 10.0f), Colour (0xff2a1a26), false);
                draw (ellipse (ex + 1.6f, ey - 2.4f, 3.4f, 3.4f), Colours::white, false);
                draw (ellipse (ex - 1.6f, ey + 2.2f, 1.6f, 1.6f), Colours::white, false);
            }
        }
    }

    // Coloretes
    draw (ellipse (20.0f, -42.0f, 8.0f, 4.5f), blush.withAlpha (0.85f), false);
    draw (ellipse (-6.0f, -41.0f, 7.0f, 4.0f), blush.withAlpha (0.7f), false);

    // Lazo rosa de lunares
    {
        Path left, right;
        left.addEllipse (-22.0f, -72.0f, 14.0f, 11.0f);
        left.applyTransform (AffineTransform::rotation (-0.35f, -12.0f, -66.0f));
        right.addEllipse (-9.0f, -76.0f, 14.0f, 11.0f);
        right.applyTransform (AffineTransform::rotation (0.35f, -6.0f, -68.0f));
        draw (left, bowPink);
        draw (right, bowPink);
        draw (ellipse (-14.0f, -63.0f, 3.0f, 3.0f), Colours::white, false);
        draw (ellipse (-18.0f, -66.0f, 2.4f, 2.4f), Colours::white, false);
        draw (ellipse (-2.0f, -71.0f, 3.0f, 3.0f), Colours::white, false);
        draw (ellipse (-6.0f, -73.5f, 2.2f, 2.2f), Colours::white, false);
        draw (ellipse (-8.5f, -67.0f, 7.0f, 7.0f), bowPink.darker (0.1f));
    }
}
