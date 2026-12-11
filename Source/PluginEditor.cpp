#include "PluginEditor.h"

using namespace juce;
using Theme::u8;

namespace
{
    constexpr int editorW = 1240, editorH = 740;

    // Móvil de tapa abierto: cuerpo, marco y pantalla (donde vive el plugin)
    const Rectangle<float> bodyRect   { 16.0f, 12.0f, 1208.0f, 664.0f };
    const Rectangle<float> bezelRect  { 38.0f, 32.0f, 1164.0f, 624.0f };
    const Rectangle<int>   screenRect { 48, 42, 1144, 608 };      // = mundo 286x152 x4
    constexpr int worldScale = 4;

    // Zonas de la pantalla donde el mundo se mueve (el resto queda tapado por los paneles)
    const Rectangle<int> headerBand { 48, 42, 1144, 134 };
    const Rectangle<int> groundBand { 48, 580, 1144, 70 };
    const Rectangle<int> panelsArea { 66, 176, 1108, 404 };
    const Rectangle<int> lcdBox     { 318, 50, 592, 116 };
}

namespace UI
{
//==============================================================================
LookAndFeel::LookAndFeel()
{
    setColour (Slider::textBoxTextColourId, Theme::lcdText);
    setColour (Slider::textBoxBackgroundColourId, Theme::lcdScreen);
    setColour (Slider::textBoxOutlineColourId, Colours::transparentBlack);
    setColour (Label::textColourId, Theme::ink);
    setColour (ComboBox::backgroundColourId, Theme::white);
    setColour (ComboBox::outlineColourId, Theme::cardEdge);
    setColour (ComboBox::textColourId, Theme::ink);
    setColour (ComboBox::arrowColourId, Theme::rrAccent);
    setColour (PopupMenu::backgroundColourId, Theme::card);
    setColour (PopupMenu::textColourId, Theme::ink);
    setColour (PopupMenu::highlightedBackgroundColourId, Theme::rrAccent);
    setColour (PopupMenu::highlightedTextColourId, Theme::white);
    setColour (TooltipWindow::backgroundColourId, Theme::card);
    setColour (TooltipWindow::textColourId, Theme::ink);
}

void LookAndFeel::drawRotarySlider (Graphics& g, int x, int y, int w, int h, float pos,
                                    float start, float end, Slider& s)
{
    auto bounds = Rectangle<int> (x, y, w, h).toFloat().reduced (3.0f);
    const float radius = jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f;
    const auto c = bounds.getCentre();
    const float angle = start + pos * (end - start);
    const auto accent = s.findColour (Slider::rotarySliderFillColourId);

    // Anillo de valor
    const float ringW = jmax (4.0f, radius * 0.2f);
    const float ringR = radius - ringW * 0.5f;
    Path track, value;
    track.addCentredArc (c.x, c.y, ringR, ringR, 0.0f, start, end, true);
    value.addCentredArc (c.x, c.y, ringR, ringR, 0.0f, start, angle, true);
    g.setColour (Theme::cardEdge);
    g.strokePath (track, PathStrokeType (ringW, PathStrokeType::curved, PathStrokeType::rounded));
    g.setColour (accent);
    g.strokePath (value, PathStrokeType (ringW, PathStrokeType::curved, PathStrokeType::rounded));

    // Botón "jelly"
    const float kr = ringR - ringW * 0.95f;
    auto knob = Rectangle<float> (kr * 2.0f, kr * 2.0f).withCentre (c);
    g.setColour (Colour (0x30a0306a));
    g.fillEllipse (knob.translated (0.0f, 2.0f));
    g.setGradientFill (ColourGradient (Colours::white, knob.getX(), knob.getY(),
                                       accent.withSaturation (0.35f).brighter (0.25f), knob.getRight(), knob.getBottom(), false));
    g.fillEllipse (knob);
    auto shine = knob.reduced (kr * 0.25f, kr * 0.12f).removeFromTop (kr * 0.75f);
    g.setGradientFill (ColourGradient (Colours::white.withAlpha (0.9f), shine.getX(), shine.getY(),
                                       Colours::white.withAlpha (0.0f), shine.getX(), shine.getBottom(), false));
    g.fillEllipse (shine);
    g.setColour (accent.darker (0.25f));
    g.drawEllipse (knob, 1.3f);

    // Indicador: corazoncito
    const float hr = kr * 0.62f;
    const Point<float> hp (c.x + hr * std::sin (angle), c.y - hr * std::cos (angle));
    const float hs = jmax (6.0f, kr * 0.42f);
    g.setColour (accent.darker (0.1f));
    g.fillPath (Theme::heart ({ hp.x - hs * 0.5f, hp.y - hs * 0.45f, hs, hs * 0.9f }));
}

void LookAndFeel::drawButtonBackground (Graphics& g, Button& b, const Colour&, bool over, bool down)
{
    auto r = b.getLocalBounds().toFloat().reduced (1.5f);
    const float radius = r.getHeight() * 0.5f;
    const bool on = b.getToggleState() || ! b.isToggleable();
    auto base = on ? b.findColour (TextButton::buttonOnColourId) : Colour (0xfffff0f7);

    if (! b.isEnabled())   base = base.withSaturation (0.2f);
    if (over)              base = base.brighter (0.08f);
    if (down)              r = r.translated (0.0f, 1.0f);

    g.setColour (Colour (0x28a0306a));
    g.fillRoundedRectangle (r.translated (0.0f, 2.0f), radius);
    Theme::glossyRoundedRect (g, r, radius, base, on ? 0.55f : 0.8f);

    if (! on)
    {
        g.setColour (Theme::cardEdge);
        g.drawRoundedRectangle (r.reduced (0.5f), radius, 1.2f);
    }
}

void LookAndFeel::drawButtonText (Graphics& g, TextButton& b, bool, bool down)
{
    const bool on = b.getToggleState() || ! b.isToggleable();
    auto r = b.getLocalBounds().toFloat().translated (0.0f, down ? 1.0f : 0.0f);
    const float size = jmin (15.0f, r.getHeight() * 0.55f);

    if (on && b.isToggleable())   // corazón de "encendido"
    {
        const float hs = jmin (12.0f, r.getHeight() * 0.4f);
        g.setColour (Colours::white.withAlpha (0.95f));
        g.fillPath (Theme::heart ({ r.getX() + 8.0f, r.getCentreY() - hs * 0.45f, hs, hs * 0.9f }));
        r.removeFromLeft (hs + 6.0f);
    }

    g.setFont (Theme::cute (size));
    g.setColour (on ? Colours::white : Theme::softInk);
    g.drawFittedText (b.getButtonText(), r.reduced (4.0f, 0.0f).toNearestInt(), Justification::centred, 1, 0.55f);
}

void LookAndFeel::drawComboBox (Graphics& g, int w, int h, bool, int, int, int, int, ComboBox& box)
{
    auto r = Rectangle<int> (w, h).toFloat().reduced (1.5f);
    const float radius = r.getHeight() * 0.5f;
    g.setColour (Colour (0x28a0306a));
    g.fillRoundedRectangle (r.translated (0.0f, 2.0f), radius);
    Theme::glossyRoundedRect (g, r, radius, Colour (0xfffff0f7), 0.8f);
    g.setColour (box.findColour (ComboBox::arrowColourId));
    g.drawRoundedRectangle (r.reduced (0.5f), radius, 1.6f);

    const float s = r.getHeight() * 0.36f;
    Path arrow;
    arrow.addTriangle (0.0f, 0.0f, s, 0.0f, s * 0.5f, s * 0.6f);
    g.fillPath (arrow, AffineTransform::translation (r.getRight() - radius - s * 0.7f, r.getCentreY() - s * 0.25f));
}

void LookAndFeel::positionComboBoxText (ComboBox& box, Label& label)
{
    label.setBounds (box.getLocalBounds().reduced (12, 1).withTrimmedRight (14));
    label.setFont (getComboBoxFont (box));
    label.setJustificationType (Justification::centred);
}

Font LookAndFeel::getLabelFont (Label& l)
{
    if (dynamic_cast<Slider*> (l.getParentComponent()) != nullptr)
        return Theme::lcd (12.5f);
    return l.getFont();
}

void LookAndFeel::drawLabel (Graphics& g, Label& l)
{
    // Las cajas de valor de los potenciómetros parecen pantallitas LCD.
    if (dynamic_cast<Slider*> (l.getParentComponent()) != nullptr && ! l.isBeingEdited())
    {
        auto r = l.getLocalBounds().toFloat().reduced (8.0f, 0.5f);
        g.setColour (Theme::lcdScreen);
        g.fillRoundedRectangle (r, 6.0f);
        g.setColour (Theme::cardEdge);
        g.drawRoundedRectangle (r, 6.0f, 1.0f);
        g.setColour (Theme::lcdText);
        g.setFont (getLabelFont (l));
        g.drawFittedText (l.getText(), r.toNearestInt(), Justification::centred, 1, 0.8f);
        return;
    }

    LookAndFeel_V4::drawLabel (g, l);
}

//==============================================================================
Knob::Knob (AudioProcessorValueTreeState& state, const String& paramID, const String& name, Colour accent)
{
    slider.setSliderStyle (Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle (Slider::TextBoxBelow, false, 84, 18);
    slider.setColour (Slider::rotarySliderFillColourId, accent);
    auto* p = state.getParameter (paramID);
    slider.setDoubleClickReturnValue (true, p->convertFrom0to1 (p->getDefaultValue()));
    addAndMakeVisible (slider);

    label.setText (name, dontSendNotification);
    label.setJustificationType (Justification::centred);
    label.setFont (Theme::cute (12.5f));
    label.setColour (Label::textColourId, Theme::softInk);
    label.setInterceptsMouseClicks (false, false);
    addAndMakeVisible (label);

    attachment = std::make_unique<SliderAttachment> (state, paramID, slider);
}

void Knob::resized()
{
    auto r = getLocalBounds();
    label.setBounds (r.removeFromTop (16));
    slider.setBounds (r);
}

//==============================================================================
Toggle::Toggle (AudioProcessorValueTreeState& state, const String& paramID, const String& buttonText, Colour accent)
    : TextButton (buttonText)
{
    setClickingTogglesState (true);
    setColour (TextButton::buttonOnColourId, accent);
    attachment = std::make_unique<ButtonAttachment> (state, paramID, *this);
}

//==============================================================================
ModulePanel::ModulePanel (AudioProcessorValueTreeState& s, const String& t, const String& sub,
                          const String& powerParamID, Colour a)
    : state (s), title (t), subtitle (sub), accent (a), power (s, powerParamID, "ON", a)
{
    addAndMakeVisible (power);
}

Component& ModulePanel::addKnob (const String& paramID, const String& name, int col, int row)
{
    auto k = std::make_unique<Knob> (state, paramID, name, accent);
    auto& ref = *k;
    addAndMakeVisible (ref);
    cells.push_back ({ &ref, col, row, false });
    owned.push_back (std::move (k));
    return ref;
}

Component& ModulePanel::addToggle (const String& paramID, const String& buttonText, int col, int row)
{
    auto t = std::make_unique<Toggle> (state, paramID, buttonText, accent);
    auto& ref = *t;
    addAndMakeVisible (ref);
    cells.push_back ({ &ref, col, row, true });
    owned.push_back (std::move (t));
    return ref;
}

Component& ModulePanel::addCombo (const String& paramID, int col, int row)
{
    auto c = std::make_unique<ComboBox>();
    if (auto* choice = dynamic_cast<AudioParameterChoice*> (state.getParameter (paramID)))
        c->addItemList (choice->choices, 1);
    c->setColour (ComboBox::arrowColourId, accent);
    auto& ref = *c;
    addAndMakeVisible (ref);
    comboAttachments.push_back (std::make_unique<ComboAttachment> (state, paramID, ref));
    cells.push_back ({ &ref, col, row, true });
    owned.push_back (std::move (c));
    return ref;
}

void ModulePanel::drawBackground (Graphics& g) const
{
    auto r = getLocalBounds().toFloat();

    // Tarjeta con sombra
    g.setColour (Colour (0x40b0306e));
    g.fillRoundedRectangle (r.translated (0.0f, 4.0f), 24.0f);
    g.setGradientFill (ColourGradient (Colours::white, 0.0f, r.getY(), Theme::card, 0.0f, r.getBottom(), false));
    g.fillRoundedRectangle (r, 24.0f);

    // Costura de puntos (como las fundas bordadas)
    Path border;
    border.addRoundedRectangle (r.reduced (7.0f), 18.0f);
    const float dashes[] { 5.0f, 4.0f };
    Path dashed;
    PathStrokeType (1.6f).createDashedStroke (dashed, border, dashes, 2);
    g.setColour (accent.withAlpha (0.55f));
    g.fillPath (dashed);

    // Insignia del título
    Rectangle<float> badge (16.0f, 14.0f, r.getWidth() - 90.0f, 26.0f);
    GlyphArrangement ga;
    ga.addLineOfText (Theme::cute (15.0f), title, 0, 0);
    badge.setWidth (jmin (badge.getWidth(), ga.getBoundingBox (0, -1, true).getWidth() + 30.0f));
    Theme::glossyRoundedRect (g, badge, 13.0f, accent);
    g.setColour (Colours::white);
    g.setFont (Theme::cute (15.0f));
    g.drawFittedText (title, badge.reduced (10.0f, 0.0f).toNearestInt(), Justification::centred, 1, 0.8f);

    g.setColour (Theme::softInk);
    g.setFont (Theme::cute (12.0f));
    g.drawText (subtitle, Rectangle<float> (20.0f, 42.0f, r.getWidth() - 40.0f, 16.0f), Justification::centredLeft);

    // Brillitos decorativos
    g.setColour (accent.withAlpha (0.35f));
    g.fillPath (Theme::sparkle ({ r.getRight() - 22.0f, r.getBottom() - 22.0f }, 7.0f));
    g.fillPath (Theme::sparkle ({ r.getRight() - 36.0f, r.getBottom() - 14.0f }, 4.0f));
    g.fillPath (Theme::heart ({ 18.0f, r.getBottom() - 26.0f, 11.0f, 10.0f }));
}

void ModulePanel::resized()
{
    auto r = getLocalBounds().reduced (12, 10);
    power.setBounds (Rectangle<int> (getWidth() - 74, 13, 60, 28));
    r.removeFromTop (50);

    const int cols = 3;
    const int rowH = 82;
    const int colW = r.getWidth() / cols;

    for (auto& c : cells)
    {
        Rectangle<int> cell (r.getX() + c.col * colW, r.getY() + c.row * rowH, colW, rowH);
        if (c.compact)
            c.comp->setBounds (cell.reduced (3).withSizeKeepingCentre (cell.getWidth() - 8, 30).translated (0, -6));
        else
            c.comp->setBounds (cell.reduced (2));
    }
}

//==============================================================================
void DragZone::paint (Graphics& g)
{
    const bool ready = file.existsAsFile();
    auto r = getLocalBounds().toFloat().reduced (1.5f);

    if (ready)
    {
        Theme::glossyRoundedRect (g, r, 10.0f, Theme::rrAccent);

        // Sobre de "MMS" con corazón
        auto env = r.withSizeKeepingCentre (34.0f, 24.0f).withX (r.getX() + 10.0f);
        g.setColour (Colours::white);
        g.fillRoundedRectangle (env, 3.0f);
        Path flap;
        flap.startNewSubPath (env.getX(), env.getY() + 1.0f);
        flap.lineTo (env.getCentreX(), env.getCentreY() + 2.0f);
        flap.lineTo (env.getRight(), env.getY() + 1.0f);
        g.setColour (Theme::rrAccent);
        g.strokePath (flap, PathStrokeType (1.5f));
        g.fillPath (Theme::heart (env.withSizeKeepingCentre (10.0f, 9.0f).translated (0.0f, 5.0f)));

        g.setColour (Colours::white);
        g.setFont (Theme::cute (14.0f));
        g.drawFittedText (u8 ("\xc2\xa1" "ARR\xc3\x81STRAME!"), r.withTrimmedLeft (50.0f).toNearestInt(), Justification::centred, 2);
    }
    else
    {
        Path border;
        border.addRoundedRectangle (r, 10.0f);
        const float dashes[] { 4.0f, 3.0f };
        Path dashed;
        PathStrokeType (1.3f).createDashedStroke (dashed, border, dashes, 2);
        g.setColour (Theme::lcdText.withAlpha (0.35f));
        g.fillPath (dashed);
        g.setColour (Theme::lcdText.withAlpha (0.55f));
        g.setFont (Theme::lcd (11.5f));
        g.drawFittedText (u8 ("MMS VAC\xc3\x8dO\n(aqu\xc3\xad sale tu WAV)"), r.reduced (6.0f).toNearestInt(), Justification::centred, 2);
    }
}

void DragZone::mouseDrag (const MouseEvent&)
{
    if (dragging || ! file.existsAsFile())
        return;

    dragging = true;
    DragAndDropContainer::performExternalDragDropOfFiles ({ file.getFullPathName() }, false, this,
                                                          [this] { dragging = false; });
}
}

//==============================================================================
JuanigatorEditor::JuanigatorEditor (JuanigatorProcessor& p)
    : AudioProcessorEditor (&p), proc (p),
      rrPanel (p.apvts, "1 REVERSE REVERB", u8 ("Swell de reverb que entra en la voz"), PID::rrOn, Theme::rrAccent),
      dlPanel (p.apvts, "2 REVERSE DELAY", u8 ("Ecos que crecen hacia la voz"), PID::dlOn, Theme::dlAccent),
      lfPanel (p.apvts, "3 LO-FI", u8 ("Cinta, wobble, distorsi\xc3\xb3n y chorus"), PID::lfOn, Theme::lfAccent),
      grPanel (p.apvts, "4 GRANULAR ATMOS", u8 ("Nubes de granos atmosf\xc3\xa9ricas"), PID::grOn, Theme::grAccent),
      inKnob (p.apvts, PID::inGain, "INPUT", Theme::rrAccent),
      outKnob (p.apvts, PID::outGain, "OUTPUT", Theme::rrAccent),
      wetOnlyToggle (p.apvts, PID::printWetOnly, "SOLO EFECTO", Theme::rrAccent)
{
    setLookAndFeel (&lnf);
    setOpaque (true);

    // 1. Reverse Reverb
    registerControl (PID::rrDecay,    rrPanel.addKnob (PID::rrDecay, "DECAY", 0, 0), false);
    registerControl (PID::rrPreDelay, rrPanel.addKnob (PID::rrPreDelay, "PRE-DELAY", 1, 0), false);
    registerControl (PID::rrMix,      rrPanel.addKnob (PID::rrMix, "MIX", 2, 0), false);
    registerControl (PID::rrLowCut,   rrPanel.addKnob (PID::rrLowCut, "LOW CUT", 0, 1), false);
    registerControl (PID::rrHighCut,  rrPanel.addKnob (PID::rrHighCut, "HIGH CUT", 1, 1), false);
    registerControl (PID::rrOn,       rrPanel.getPower(), true);

    // 2. Reverse Delay
    registerControl (PID::dlRate,     dlPanel.addCombo (PID::dlRate, 0, 0), true);
    registerControl (PID::dlPingPong, dlPanel.addToggle (PID::dlPingPong, "PING-PONG", 1, 0), true);
    registerControl (PID::dlMix,      dlPanel.addKnob (PID::dlMix, "MIX", 2, 0), false);
    registerControl (PID::dlFeedback, dlPanel.addKnob (PID::dlFeedback, "FEEDBACK", 0, 1), false);
    registerControl (PID::dlLowCut,   dlPanel.addKnob (PID::dlLowCut, "LOW CUT", 1, 1), false);
    registerControl (PID::dlHighCut,  dlPanel.addKnob (PID::dlHighCut, "HIGH CUT", 2, 1), false);
    registerControl (PID::dlOn,       dlPanel.getPower(), true);

    // 3. Lo-Fi
    registerControl (PID::tapeOn,    lfPanel.addToggle (PID::tapeOn, "TAPE", 0, 0), true);
    registerControl (PID::tapeDrive, lfPanel.addKnob (PID::tapeDrive, "DRIVE", 1, 0), false);
    registerControl (PID::lfMix,     lfPanel.addKnob (PID::lfMix, "MIX", 2, 0), false);
    registerControl (PID::wobOn,     lfPanel.addToggle (PID::wobOn, "WOBBLE", 0, 1), true);
    registerControl (PID::wobDepth,  lfPanel.addKnob (PID::wobDepth, "DEPTH", 1, 1), false);
    registerControl (PID::wobRate,   lfPanel.addKnob (PID::wobRate, "RATE", 2, 1), false);
    registerControl (PID::distOn,    lfPanel.addToggle (PID::distOn, "DISTORT", 0, 2), true);
    registerControl (PID::distDrive, lfPanel.addKnob (PID::distDrive, "DRIVE", 1, 2), false);
    registerControl (PID::distTone,  lfPanel.addKnob (PID::distTone, "TONE", 2, 2), false);
    registerControl (PID::choOn,     lfPanel.addToggle (PID::choOn, "CHORUS", 0, 3), true);
    registerControl (PID::choRate,   lfPanel.addKnob (PID::choRate, "RATE", 1, 3), false);
    registerControl (PID::choDepth,  lfPanel.addKnob (PID::choDepth, "DEPTH", 2, 3), false);
    registerControl (PID::lfOn,      lfPanel.getPower(), true);

    // 4. Granular
    registerControl (PID::grSize,    grPanel.addKnob (PID::grSize, "SIZE", 0, 0), false);
    registerControl (PID::grDensity, grPanel.addKnob (PID::grDensity, "DENSITY", 1, 0), false);
    registerControl (PID::grMix,     grPanel.addKnob (PID::grMix, "MIX", 2, 0), false);
    registerControl (PID::grSpray,   grPanel.addKnob (PID::grSpray, "SPRAY", 0, 1), false);
    registerControl (PID::grPitch,   grPanel.addKnob (PID::grPitch, "PITCH", 1, 1), false);
    registerControl (PID::grReverse, grPanel.addKnob (PID::grReverse, "REVERSE", 2, 1), false);
    registerControl (PID::grSpace,   grPanel.addKnob (PID::grSpace, "SPACE", 0, 2), false);
    registerControl (PID::grFreeze,  grPanel.addToggle (PID::grFreeze, "FREEZE", 1, 2), true);
    registerControl (PID::grOn,      grPanel.getPower(), true);

    // Globales
    registerControl (PID::inGain, inKnob, false);
    registerControl (PID::outGain, outKnob, false);
    registerControl (PID::printWetOnly, wetOnlyToggle, true);

    for (auto* c : std::initializer_list<Component*> { &rrPanel, &dlPanel, &lfPanel, &grPanel, &inKnob, &outKnob,
                                                       &captureButton, &revealButton, &wetOnlyToggle,
                                                       &statusLabel, &latencyLabel, &dragZone })
        addAndMakeVisible (c);

    // Tecla de "llamada" = CAPTURE
    captureButton.setColour (TextButton::buttonOnColourId, Colour (0xffff2f7d));
    captureButton.onClick = [this]
    {
        using S = JuanigatorProcessor::PrintState;
        const auto s = proc.getPrintState();
        if (s == S::armed || s == S::recording) proc.stopCapture();
        else proc.armCapture();
        mascot.goTo (getLocalArea (&captureButton, captureButton.getLocalBounds()).toFloat(), true);
        updateStatus();
    };

    revealButton.setButtonText ("FINDER");
    revealButton.setColour (TextButton::buttonOnColourId, Theme::dlAccent);
    revealButton.onClick = [this]
    {
        auto f = proc.getLastResult().file;
        if (f.existsAsFile())
            f.revealToUser();
        else
        {
            auto folder = Printer::defaultFolder();
            folder.createDirectory();
            folder.revealToUser();
        }
    };

    statusLabel.setFont (Theme::lcd (13.0f));
    statusLabel.setColour (Label::textColourId, Theme::lcdText);
    statusLabel.setJustificationType (Justification::centredLeft);
    statusLabel.setMinimumHorizontalScale (0.7f);

    latencyLabel.setFont (Theme::cute (12.0f));
    latencyLabel.setColour (Label::textColourId, Colours::white);
    latencyLabel.setJustificationType (Justification::centredRight);

    addAndMakeVisible (mascot);   // por encima de todo (salvo la intro)
    mascot.setRunsAtHome (true);
    mascot.setVisible (false);

    // Animación de apertura del móvil de tapa
    world.update (0.0);
    intro = std::make_unique<FlipIntro> (screenRect.toFloat(), &world.getImage(), [this]
    {
        mascot.setVisible (true);
        mascot.say (u8 ("\xc2\xa1" "Hola! \xc2\xbf" "Hacemos un temazo?"), 4.0);
    });
    addAndMakeVisible (*intro);

    for (int i = 0; i < paramIDs.size(); ++i)
        proc.apvts.addParameterListener (paramIDs[i], this);

    setSize (editorW, editorH);
    updateStatus();
    lastPrintState = proc.getPrintState();
    startTimerHz (30);
}

JuanigatorEditor::~JuanigatorEditor()
{
    for (auto& id : paramIDs)
        proc.apvts.removeParameterListener (id, this);
    setLookAndFeel (nullptr);
}

void JuanigatorEditor::registerControl (const String& paramID, Component& c, bool isButton)
{
    paramIDs.add (paramID);
    targets.push_back ({ &c, isButton });
}

void JuanigatorEditor::parameterChanged (const String& paramID, float)
{
    // Puede llegar desde cualquier hilo (incluida la automatización de Ableton).
    lastChanged.store (paramIDs.indexOf (paramID));
    changeCount.fetch_add (1);
}

//==============================================================================
void JuanigatorEditor::renderBackground (float scale)
{
    // Todo lo estático que va POR ENCIMA del mundo pixelado (la pantalla queda transparente).
    backgroundScale = scale;
    background = Image (Image::ARGB, roundToInt (editorW * scale), roundToInt (editorH * scale), true);
    Graphics g (background);
    g.addTransform (AffineTransform::scale (scale));

    const auto full = Rectangle<float> (0, 0, (float) editorW, (float) editorH);
    const auto screen = screenRect.toFloat();

    Path screenHole;
    screenHole.addRoundedRectangle (screen, 20.0f);

    // Papel pintado (todo menos la pantalla)
    {
        Graphics::ScopedSaveState ss (g);
        Path outside;
        outside.addRectangle (full);
        outside.addPath (screenHole);
        outside.setUsingNonZeroWinding (false);
        g.reduceClipRegion (outside);

        g.setColour (Theme::wallpaper);
        g.fillRect (full);
        for (int y = 0; y < editorH; y += 22)
            for (int x = (y / 22) % 2 * 11; x < editorW; x += 22)
            {
                g.setColour (Theme::wallpaperDots);
                if ((x / 22 + y / 22) % 5 == 0)
                    g.fillPath (Theme::heart ({ (float) x - 4.0f, (float) y - 4.0f, 8.0f, 7.0f }));
                else
                    g.fillEllipse ((float) x - 2.0f, (float) y - 2.0f, 4.0f, 4.0f);
            }

        // Mitad del teclado asomando por debajo de la bisagra
        auto keypad = Rectangle<float> (40.0f, 690.0f, 1160.0f, 90.0f);
        g.setColour (Colour (0x50a0306a));
        g.fillRoundedRectangle (keypad.translated (0.0f, 4.0f), 40.0f);
        g.setGradientFill (ColourGradient (Theme::shellBottom, 0.0f, keypad.getY(), Theme::shellTop, 0.0f, keypad.getBottom(), false));
        g.fillRoundedRectangle (keypad, 40.0f);
        for (int i = 0; i < 9; ++i)
        {
            auto key = Rectangle<float> (92.0f, 26.0f).withCentre ({ 240.0f + (float) i * 95.0f, 724.0f });
            Theme::glossyRoundedRect (g, key, 13.0f, i == 4 ? Theme::rrAccent : Colour (0xfffff0f7), 0.8f);
        }

        // Cuerpo del móvil
        g.setColour (Colour (0x50a0306a));
        g.fillRoundedRectangle (bodyRect.translated (0.0f, 6.0f), 48.0f);
        g.setGradientFill (ColourGradient (Theme::shellTop, 0.0f, bodyRect.getY(), Theme::shellBottom, 0.0f, bodyRect.getBottom(), false));
        g.fillRoundedRectangle (bodyRect, 48.0f);

        // Purpurina (con algún destello de colores)
        Random glitter (2000);
        for (int i = 0; i < 2200; ++i)
        {
            const float x = bodyRect.getX() + glitter.nextFloat() * bodyRect.getWidth();
            const float y = bodyRect.getY() + glitter.nextFloat() * bodyRect.getHeight();
            const float k = glitter.nextFloat();
            auto col = k > 0.93f ? Colour (0xffb3f0ff) : (k > 0.86f ? Colour (0xfffff2a8) : Colours::white);
            g.setColour (col.withAlpha (0.15f + glitter.nextFloat() * 0.5f));
            const float sz = 1.2f + glitter.nextFloat() * 1.4f;
            g.fillEllipse (x, y, sz, sz);
        }

        // Brillo de plástico
        auto gloss = bodyRect.reduced (20.0f, 4.0f).removeFromTop (26.0f);
        g.setGradientFill (ColourGradient (Colours::white.withAlpha (0.55f), 0.0f, gloss.getY(),
                                           Colours::white.withAlpha (0.0f), 0.0f, gloss.getBottom(), false));
        g.fillRoundedRectangle (gloss, 13.0f);
        g.setColour (Theme::shellEdge);
        g.drawRoundedRectangle (bodyRect.reduced (1.0f), 48.0f, 2.5f);

        // Marco de la pantalla
        g.setColour (Theme::lcdBezel);
        g.fillRoundedRectangle (bezelRect, 30.0f);
        g.setColour (Colours::white.withAlpha (0.3f));
        g.drawRoundedRectangle (bezelRect.reduced (1.5f), 29.0f, 1.5f);

        // Pedrería alrededor del marco
        auto stone = [&g] (float x, float y, float r)
        {
            g.setColour (Theme::shellEdge.withAlpha (0.5f));
            g.fillEllipse (x - r - 0.8f, y - r + 0.8f, r * 2.0f + 1.6f, r * 2.0f + 1.6f);
            g.setGradientFill (ColourGradient (Colours::white, x - r, y - r, Colour (0xffffd6ea), x + r, y + r, true));
            g.fillEllipse (x - r, y - r, r * 2.0f, r * 2.0f);
            g.setColour (Colours::white);
            g.fillEllipse (x - r * 0.5f, y - r * 0.6f, r * 0.55f, r * 0.55f);
        };
        for (float x = bodyRect.getX() + 70.0f; x < bodyRect.getRight() - 64.0f; x += 34.0f)
        {
            stone (x, 22.0f, 3.6f);
            stone (x, 666.0f, 3.6f);
        }
        for (float y = 90.0f; y < 620.0f; y += 34.0f)
        {
            stone (27.0f, y, 3.2f);
            stone ((float) editorW - 27.0f, y, 3.2f);
        }

        // Bisagra cromada
        auto hinge = Rectangle<float> (120.0f, 668.0f, 1000.0f, 30.0f);
        g.setGradientFill (ColourGradient (Colour (0xffffeef7), 0.0f, hinge.getY(), Colour (0xffd94690), 0.0f, hinge.getBottom(), false));
        g.fillRoundedRectangle (hinge, 15.0f);
        g.setColour (Colours::white.withAlpha (0.8f));
        g.fillRoundedRectangle (hinge.reduced (20.0f, 7.0f).removeFromTop (4.0f), 2.0f);
        g.setColour (Theme::shellEdge);
        g.drawRoundedRectangle (hinge, 15.0f, 1.5f);
    }

    // Reflejo del cristal de la pantalla
    {
        Graphics::ScopedSaveState ss (g);
        g.reduceClipRegion (screenHole);
        Path glare;
        glare.startNewSubPath (screen.getX(), screen.getY());
        glare.lineTo (screen.getX() + 420.0f, screen.getY());
        glare.lineTo (screen.getX() + 140.0f, screen.getBottom());
        glare.lineTo (screen.getX(), screen.getBottom());
        glare.closeSubPath();
        g.setColour (Colours::white.withAlpha (0.07f));
        g.fillPath (glare);
    }

    // Logo
    Theme::stickerText (g, "Juanigator", { 62.0f, 52.0f, 240.0f, 56.0f }, Theme::cute (42.0f),
                        Colours::white, Theme::shellEdge.darker (0.2f), 7.0f);
    Theme::stickerText (g, u8 ("mini fx phone \xc2\xb7 v" JucePlugin_VersionString), { 66.0f, 108.0f, 230.0f, 20.0f },
                        Theme::cute (14.0f), Colours::white, Theme::shellEdge.darker (0.2f), 3.5f);

    // Pantalla LCD de estado (cajita tipo videojuego)
    auto lcd = lcdBox.toFloat();
    g.setColour (Colour (0x55301030));
    g.fillRoundedRectangle (lcd.translated (0.0f, 4.0f), 16.0f);
    g.setColour (Theme::lcdBezel);
    g.fillRoundedRectangle (lcd, 16.0f);
    auto lcdScreen = lcd.reduced (6.0f);
    g.setColour (Theme::lcdScreen);
    g.fillRoundedRectangle (lcdScreen, 11.0f);
    g.setColour (Theme::lcdGrid);
    for (float y = lcdScreen.getY() + 2.0f; y < lcdScreen.getBottom() - 1.0f; y += 3.0f)
        g.drawHorizontalLine ((int) y, lcdScreen.getX() + 4.0f, lcdScreen.getRight() - 4.0f);

    g.setColour (Theme::lcdText);
    for (int i = 0; i < 4; ++i)
        g.fillRect (lcdScreen.getX() + 14.0f + (float) i * 5.0f, lcdScreen.getY() + 16.0f - (float) i * 3.0f - 3.0f, 3.0f, 3.0f + (float) i * 3.0f);
    g.setFont (Theme::lcd (11.0f));
    g.drawText ("JUANI-FONE", Rectangle<float> (lcdScreen.getX(), lcdScreen.getY() + 4.0f, lcdScreen.getWidth(), 14.0f), Justification::centred);
    auto bat = Rectangle<float> (lcdScreen.getRight() - 40.0f, lcdScreen.getY() + 6.0f, 22.0f, 10.0f);
    g.drawRect (bat, 1.2f);
    g.fillRect (bat.getRight(), bat.getCentreY() - 2.0f, 2.0f, 4.0f);
    for (int i = 0; i < 3; ++i)
        g.fillRect (bat.getX() + 2.0f + (float) i * 6.5f, bat.getY() + 2.0f, 5.0f, 6.0f);

    // Base translúcida de los knobs de ganancia
    auto gains = Rectangle<float> (926.0f, 50.0f, 250.0f, 116.0f);
    g.setColour (Colours::white.withAlpha (0.55f));
    g.fillRoundedRectangle (gains, 18.0f);
    g.setColour (Colours::white);
    g.drawRoundedRectangle (gains, 18.0f, 1.5f);

    // Tarjetas de los módulos
    for (auto* panel : { &rrPanel, &dlPanel, &lfPanel, &grPanel })
    {
        Graphics::ScopedSaveState ss (g);
        g.addTransform (AffineTransform::translation ((float) panel->getX(), (float) panel->getY()));
        panel->drawBackground (g);
    }
}

void JuanigatorEditor::paint (Graphics& g)
{
    // 1. Mundo pixelado (ampliado sin suavizado)
    {
        Graphics::ScopedSaveState ss (g);
        g.setImageResamplingQuality (Graphics::lowResamplingQuality);
        g.drawImage (world.getImage(), screenRect.toFloat());
    }

    // 2. Todo lo estático por encima
    const float scale = jlimit (1.0f, 3.0f, Component::getApproximateScaleFactorForComponent (this));
    if (background.isNull() || std::abs (scale - backgroundScale) > 0.01f)
        renderBackground (scale);

    g.drawImageTransformed (background, AffineTransform::scale (1.0f / backgroundScale));
}

void JuanigatorEditor::resized()
{
    // Dentro de la cajita LCD
    const auto screen = lcdBox.reduced (6);
    statusLabel.setBounds (screen.getX() + 14, screen.getY() + 20, screen.getWidth() - 200, 30);
    captureButton.setBounds (screen.getX() + 12, screen.getBottom() - 44, 128, 36);
    wetOnlyToggle.setBounds (screen.getX() + 150, screen.getBottom() - 40, 124, 28);
    revealButton.setBounds (screen.getX() + 282, screen.getBottom() - 40, 92, 28);
    dragZone.setBounds (screen.getRight() - 176, screen.getY() + 22, 164, screen.getHeight() - 30);

    inKnob.setBounds (936, 56, 110, 106);
    outKnob.setBounds (1056, 56, 110, 106);

    auto body = panelsArea;
    const int gap = 14;
    const int w = (body.getWidth() - gap * 3) / 4;
    for (auto* panel : { &rrPanel, &dlPanel, &lfPanel, &grPanel })
    {
        panel->setBounds (body.removeFromLeft (w));
        body.removeFromLeft (gap);
    }

    latencyLabel.setBounds (editorW - 520, 676, 380, 16);

    mascot.setBounds (getLocalBounds());
    mascot.setHome ({ 120.0f, (float) (screenRect.getY() + world.groundRow * worldScale + 2) });

    // Destellos sobre la carcasa
    std::vector<Point<float>> tw;
    Random r (99);
    for (int i = 0; i < 22; ++i)
    {
        const int side = i % 4;
        const float u = r.nextFloat();
        if (side == 0) tw.push_back ({ 60.0f + u * 1120.0f, 21.0f });
        else if (side == 1) tw.push_back ({ 60.0f + u * 1120.0f, 666.0f });
        else if (side == 2) tw.push_back ({ 26.0f, 70.0f + u * 560.0f });
        else tw.push_back ({ (float) editorW - 26.0f, 70.0f + u * 560.0f });
    }
    mascot.setTwinkles (std::move (tw));

    if (intro) intro->setBounds (getLocalBounds());

    background = {};   // se regenera en el siguiente paint
}

//==============================================================================
void JuanigatorEditor::timerCallback()
{
    // Mundo de 8 bits: solo se repintan las franjas visibles (o todo durante la transición).
    world.update (Time::getMillisecondCounterHiRes() * 0.001 - worldStart);
    if (world.isTransitioning())
        repaint (screenRect);
    else
    {
        repaint (headerBand);
        repaint (groundBand);
    }

    if (world.sceneJustChanged() && mascot.isVisible() && ! mascot.isTalking())
        mascot.say (PixelWorld::sceneGreeting (world.getScene()), 3.5);

    // ¿Se ha tocado algún parámetro? Si cambian muchos a la vez (carga de preset) se ignora.
    const int changes = changeCount.exchange (0);
    if (changes > 0 && changes <= 4)
        pendingTarget = lastChanged.load();

    if (pendingTarget >= 0 && pendingTarget < (int) targets.size())
    {
        auto& t = targets[(size_t) pendingTarget];
        if (t.comp->isVisible())
            mascot.goTo (getLocalArea (t.comp, t.comp->getLocalBounds()).toFloat(), t.isButton);

        // Reacciones al encender módulos
        const auto& id = paramIDs[pendingTarget];
        if (auto* param = proc.apvts.getRawParameterValue (id); param != nullptr && param->load() > 0.5f)
        {
            if (id == PID::rrOn)      mascot.say (u8 ("\xc2\xa1Que entre ese swell!"), 3.0);
            else if (id == PID::dlOn) mascot.say (u8 ("\xc2\xa1" "Ecos al rev\xc3\xa9s, qu\xc3\xa9 locura!"), 3.0);
            else if (id == PID::lfOn) mascot.say (u8 ("\xc2\xa1Modo cassette ON!"), 3.0);
            else if (id == PID::grOn) mascot.say (u8 ("\xc2\xa1Nubes de granos!"), 3.0);
        }
        pendingTarget = -1;
    }

    if (++tick % 3 == 0)
        updateStatus();
}

void JuanigatorEditor::updateStatus()
{
    using S = JuanigatorProcessor::PrintState;
    const auto s = proc.getPrintState();
    const auto result = proc.getLastResult();

    switch (s)
    {
        case S::idle:
            captureButton.setButtonText ("CAPTURE");
            statusLabel.setText (u8 ("Pulsa CAPTURE y dale al PLAY"), dontSendNotification);
            break;
        case S::armed:
            captureButton.setButtonText ("CANCELAR");
            statusLabel.setText (u8 ("Armado... dale al PLAY en Ableton"), dontSendNotification);
            break;
        case S::recording:
            captureButton.setButtonText ("STOP");
            statusLabel.setText ((tick / 15) % 2 == 0 ? u8 ("\xe2\x97\x8f REC  ") + String (proc.getCapturedSeconds(), 1) + " s"
                                                      : u8 ("   REC  ") + String (proc.getCapturedSeconds(), 1) + " s",
                                 dontSendNotification);
            break;
        case S::captured:
        case S::rendering:
            captureButton.setButtonText ("...");
            statusLabel.setText (u8 ("Renderizando tu print..."), dontSendNotification);
            break;
        case S::done:
            captureButton.setButtonText ("CAPTURE");
            statusLabel.setText (u8 ("Listo! Su\xc3\xa9ltalo en el COMP\xc3\x81S ") + String (result.startBar)
                                 + (result.truncatedAtSongStart ? u8 (" (inicio recortado)") : String()),
                                 dontSendNotification);
            break;
        case S::error:
            captureButton.setButtonText ("CAPTURE");
            statusLabel.setText ("Error: " + result.error, dontSendNotification);
            break;
    }

    if (s != lastPrintState)
    {
        if (s == S::recording)
            mascot.say (u8 ("\xc2\xa1Grabando! Dale ca\xc3\xb1" "a"), 3.0);
        else if (s == S::done)
        {
            mascot.say (u8 ("\xc2\xa1Print listo! Arr\xc3\xa1stralo al comp\xc3\xa1s ") + String (result.startBar), 5.0);
            mascot.goTo (getLocalArea (&dragZone, dragZone.getLocalBounds()).toFloat(), true);
        }
        else if (s == S::error)
            mascot.say (u8 ("Ups... algo ha fallado"), 4.0);
        lastPrintState = s;
    }

    captureButton.setEnabled (s != S::captured && s != S::rendering);
    dragZone.setFile (s == S::done ? result.file : File());
    latencyLabel.setText (proc.getLatencyText(), dontSendNotification);
}
