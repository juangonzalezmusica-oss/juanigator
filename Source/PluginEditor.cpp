#include "PluginEditor.h"

using namespace juce;
using Theme::u8;

namespace
{
    constexpr int editorW = 1180, editorH = 640;
    const Rectangle<int> panelsArea { 26, 146, 1128, 448 };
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
    r.removeFromTop (54);

    const int cols = 3;
    const int rowH = 92;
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

    addAndMakeVisible (mascot);   // siempre la última: va por encima de todo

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
    backgroundScale = scale;
    background = Image (Image::ARGB, roundToInt (editorW * scale), roundToInt (editorH * scale), true);
    Graphics g (background);
    g.addTransform (AffineTransform::scale (scale));

    const auto full = Rectangle<float> (0, 0, (float) editorW, (float) editorH);

    // Papel pintado rosa con lunares y corazoncitos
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

    // Carcasa del móvil
    auto shell = shellArea.toFloat();
    g.setColour (Colour (0x50a0306a));
    g.fillRoundedRectangle (shell.translated (0.0f, 5.0f), 40.0f);
    g.setGradientFill (ColourGradient (Theme::shellTop, 0.0f, shell.getY(), Theme::shellBottom, 0.0f, shell.getBottom(), false));
    g.fillRoundedRectangle (shell, 40.0f);

    // Purpurina
    Random glitter (2000);
    for (int i = 0; i < 900; ++i)
    {
        const float x = shell.getX() + glitter.nextFloat() * shell.getWidth();
        const float y = shell.getY() + glitter.nextFloat() * shell.getHeight();
        g.setColour (Colours::white.withAlpha (0.12f + glitter.nextFloat() * 0.35f));
        g.fillEllipse (x, y, 1.6f, 1.6f);
    }

    // Brillo de plástico
    auto gloss = shell.reduced (16.0f, 6.0f).removeFromTop (70.0f);
    g.setGradientFill (ColourGradient (Colours::white.withAlpha (0.45f), 0.0f, gloss.getY(),
                                       Colours::white.withAlpha (0.0f), 0.0f, gloss.getBottom(), false));
    g.fillRoundedRectangle (gloss, 30.0f);
    g.setColour (Theme::shellEdge);
    g.drawRoundedRectangle (shell.reduced (1.0f), 40.0f, 2.5f);

    // Pedrería alrededor de la carcasa
    for (float x = shell.getX() + 54.0f; x < shell.getRight() - 50.0f; x += 30.0f)
        for (float y : { shell.getY() + 9.0f, shell.getBottom() - 9.0f })
        {
            g.setColour (Colours::white.withAlpha (0.9f));
            g.fillEllipse (x - 3.0f, y - 3.0f, 6.0f, 6.0f);
            g.setColour (Theme::shellEdge.withAlpha (0.6f));
            g.drawEllipse (x - 3.0f, y - 3.0f, 6.0f, 6.0f, 0.8f);
        }

    // Logo
    Theme::stickerText (g, "Juanigator", { 34.0f, 30.0f, 230.0f, 52.0f }, Theme::cute (40.0f),
                        Colours::white, Theme::shellEdge.darker (0.2f), 6.0f);
    g.setColour (Colours::white);
    g.setFont (Theme::cute (13.0f));
    g.drawText (u8 ("mini fx phone  \xc2\xb7  v" JucePlugin_VersionString), Rectangle<float> (38.0f, 80.0f, 220.0f, 18.0f),
                Justification::centredLeft);
    g.fillPath (Theme::heart ({ 236.0f, 36.0f, 16.0f, 14.0f }));
    g.fillPath (Theme::sparkle ({ 262.0f, 30.0f }, 6.0f));

    // Pantalla LCD
    auto lcd = lcdArea.toFloat();
    g.setColour (Theme::lcdBezel);
    g.fillRoundedRectangle (lcd, 18.0f);
    g.setColour (Colours::white.withAlpha (0.25f));
    g.drawRoundedRectangle (lcd.reduced (1.5f), 17.0f, 1.2f);
    auto screen = lcd.reduced (8.0f);
    g.setGradientFill (ColourGradient (Theme::lcdScreen, 0.0f, screen.getY(), Theme::lcdScreen.darker (0.04f), 0.0f, screen.getBottom(), false));
    g.fillRoundedRectangle (screen, 12.0f);
    g.setColour (Theme::lcdGrid);
    for (float y = screen.getY() + 2.0f; y < screen.getBottom() - 1.0f; y += 3.0f)
        g.drawHorizontalLine ((int) y, screen.getX() + 4.0f, screen.getRight() - 4.0f);

    // Barra de estado: cobertura, nombre y batería
    g.setColour (Theme::lcdText);
    for (int i = 0; i < 4; ++i)
        g.fillRect (screen.getX() + 14.0f + (float) i * 5.0f, screen.getY() + 16.0f - (float) i * 3.0f - 3.0f, 3.0f, 3.0f + (float) i * 3.0f);
    g.setFont (Theme::lcd (11.0f));
    g.drawText ("JUANI-FONE", Rectangle<float> (screen.getX(), screen.getY() + 4.0f, screen.getWidth(), 14.0f), Justification::centred);
    auto bat = Rectangle<float> (screen.getRight() - 40.0f, screen.getY() + 6.0f, 22.0f, 10.0f);
    g.drawRect (bat, 1.2f);
    g.fillRect (bat.getRight(), bat.getCentreY() - 2.0f, 2.0f, 4.0f);
    for (int i = 0; i < 3; ++i)
        g.fillRect (bat.getX() + 2.0f + (float) i * 6.5f, bat.getY() + 2.0f, 5.0f, 6.0f);

    // Rejilla de altavoz
    for (int i = 0; i < 9; ++i)
    {
        g.setColour (Theme::shellEdge.withAlpha (0.55f));
        g.fillEllipse ((float) editorW * 0.5f - 44.0f + (float) i * 11.0f, (float) editorH - 34.0f, 5.0f, 5.0f);
    }

    // Tarjetas de los módulos
    for (auto* panel : { &rrPanel, &dlPanel, &lfPanel, &grPanel })
    {
        Graphics::ScopedSaveState ss (g);
        g.addTransform (AffineTransform::translation ((float) panel->getX(), (float) panel->getY()));
        panel->drawBackground (g);
    }

    // Base de los knobs de ganancia
    auto gains = Rectangle<float> (922.0f, 24.0f, 228.0f, 108.0f);
    g.setColour (Colours::white.withAlpha (0.35f));
    g.fillRoundedRectangle (gains, 20.0f);
    g.setColour (Colours::white.withAlpha (0.7f));
    g.drawRoundedRectangle (gains, 20.0f, 1.2f);
}

void JuanigatorEditor::paint (Graphics& g)
{
    const float scale = jlimit (1.0f, 3.0f, Component::getApproximateScaleFactorForComponent (this));
    if (background.isNull() || std::abs (scale - backgroundScale) > 0.01f)
        renderBackground (scale);

    g.drawImageTransformed (background, AffineTransform::scale (1.0f / backgroundScale));
}

void JuanigatorEditor::resized()
{
    shellArea = getLocalBounds().reduced (10);
    lcdArea = { 296, 22, 610, 112 };

    // Dentro de la pantalla
    const auto screen = lcdArea.reduced (8);
    statusLabel.setBounds (screen.getX() + 14, screen.getY() + 20, screen.getWidth() - 200, 30);
    captureButton.setBounds (screen.getX() + 12, screen.getBottom() - 42, 128, 36);
    wetOnlyToggle.setBounds (screen.getX() + 150, screen.getBottom() - 38, 124, 28);
    revealButton.setBounds (screen.getX() + 282, screen.getBottom() - 38, 92, 28);
    dragZone.setBounds (screen.getRight() - 178, screen.getY() + 22, 166, screen.getHeight() - 30);

    inKnob.setBounds (936, 28, 96, 100);
    outKnob.setBounds (1040, 28, 96, 100);

    auto body = panelsArea;
    const int gap = 12;
    const int w = (body.getWidth() - gap * 3) / 4;
    for (auto* panel : { &rrPanel, &dlPanel, &lfPanel, &grPanel })
    {
        panel->setBounds (body.removeFromLeft (w));
        body.removeFromLeft (gap);
    }

    latencyLabel.setBounds (editorW - 460, editorH - 40, 420, 18);

    mascot.setBounds (getLocalBounds());
    mascot.setHome ({ 150.0f, 580.0f });   // hueco libre del panel 1

    background = {};   // se regenera en el siguiente paint
}

//==============================================================================
void JuanigatorEditor::timerCallback()
{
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
