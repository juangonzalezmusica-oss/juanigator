#include "PluginEditor.h"

using namespace juce;

static String u8 (const char* s) { return String::fromUTF8 (s); }

namespace UI
{
//==============================================================================
LookAndFeel::LookAndFeel()
{
    setColour (Slider::textBoxTextColourId, Palette::text);
    setColour (Slider::textBoxOutlineColourId, Palette::panel.withAlpha (0.0f));
    setColour (Label::textColourId, Palette::text);
    setColour (TextButton::buttonColourId, Palette::panelEdge);
    setColour (TextButton::textColourOffId, Palette::dimText);
    setColour (TextButton::textColourOnId, Palette::background);
    setColour (ComboBox::backgroundColourId, Palette::background);
    setColour (ComboBox::outlineColourId, Palette::panelEdge);
    setColour (ComboBox::textColourId, Palette::text);
    setColour (PopupMenu::backgroundColourId, Palette::panel);
    setColour (PopupMenu::textColourId, Palette::text);
}

void LookAndFeel::drawRotarySlider (Graphics& g, int x, int y, int w, int h, float pos,
                                    float start, float end, Slider& s)
{
    auto bounds = Rectangle<int> (x, y, w, h).toFloat().reduced (4.0f);
    const float radius = jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f;
    const auto centre = bounds.getCentre();
    const float angle = start + pos * (end - start);
    const float lineW = jmax (2.5f, radius * 0.16f);
    const float arcR = radius - lineW * 0.5f;
    const auto accent = s.findColour (Slider::rotarySliderFillColourId);

    Path track;
    track.addCentredArc (centre.x, centre.y, arcR, arcR, 0.0f, start, end, true);
    g.setColour (Palette::background);
    g.strokePath (track, PathStrokeType (lineW, PathStrokeType::curved, PathStrokeType::rounded));

    Path value;
    value.addCentredArc (centre.x, centre.y, arcR, arcR, 0.0f, start, angle, true);
    g.setColour (s.isEnabled() ? accent : accent.withSaturation (0.0f));
    g.strokePath (value, PathStrokeType (lineW, PathStrokeType::curved, PathStrokeType::rounded));

    const float knobR = arcR - lineW * 1.2f;
    g.setColour (Palette::panelEdge);
    g.fillEllipse (centre.x - knobR, centre.y - knobR, knobR * 2.0f, knobR * 2.0f);

    Path pointer;
    pointer.addRoundedRectangle (-1.5f, -knobR + 2.0f, 3.0f, knobR * 0.55f, 1.5f);
    g.setColour (Palette::text);
    g.fillPath (pointer, AffineTransform::rotation (angle).translated (centre));
}

//==============================================================================
Knob::Knob (AudioProcessorValueTreeState& state, const String& paramID, const String& name, Colour accent)
{
    slider.setSliderStyle (Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle (Slider::TextBoxBelow, false, 80, 16);
    slider.setColour (Slider::rotarySliderFillColourId, accent);
    slider.setColour (Slider::textBoxOutlineColourId, Colours::transparentBlack);
    slider.setColour (Slider::textBoxBackgroundColourId, Palette::background.withAlpha (0.6f));
    slider.setDoubleClickReturnValue (true, state.getParameter (paramID)->convertFrom0to1 (state.getParameter (paramID)->getDefaultValue()));
    addAndMakeVisible (slider);

    label.setText (name, dontSendNotification);
    label.setJustificationType (Justification::centred);
    label.setFont (FontOptions (12.0f, Font::bold));
    label.setColour (Label::textColourId, Palette::dimText);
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

Knob& ModulePanel::addKnob (const String& paramID, const String& name, int col, int row)
{
    auto k = std::make_unique<Knob> (state, paramID, name, accent);
    auto& ref = *k;
    addAndMakeVisible (ref);
    cells.push_back ({ &ref, col, row, false });
    owned.push_back (std::move (k));
    return ref;
}

Toggle& ModulePanel::addToggle (const String& paramID, const String& buttonText, int col, int row)
{
    auto t = std::make_unique<Toggle> (state, paramID, buttonText, accent);
    auto& ref = *t;
    addAndMakeVisible (ref);
    cells.push_back ({ &ref, col, row, true });
    owned.push_back (std::move (t));
    return ref;
}

ComboBox& ModulePanel::addCombo (const String& paramID, const String& name, int col, int row)
{
    auto c = std::make_unique<ComboBox> (name);
    if (auto* choice = dynamic_cast<AudioParameterChoice*> (state.getParameter (paramID)))
        c->addItemList (choice->choices, 1);
    auto& ref = *c;
    addAndMakeVisible (ref);
    comboAttachments.push_back (std::make_unique<ComboAttachment> (state, paramID, ref));
    cells.push_back ({ &ref, col, row, true });
    owned.push_back (std::move (c));
    return ref;
}

void ModulePanel::paint (Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    g.setColour (Palette::panel);
    g.fillRoundedRectangle (r, 8.0f);
    g.setColour (Palette::panelEdge);
    g.drawRoundedRectangle (r.reduced (0.5f), 8.0f, 1.0f);

    g.setColour (accent);
    g.fillRoundedRectangle (r.removeFromTop (4.0f).reduced (8.0f, 0.0f), 2.0f);

    auto header = getLocalBounds().reduced (12, 8).removeFromTop (40);
    g.setColour (Palette::text);
    g.setFont (FontOptions (17.0f, Font::bold));
    g.drawText (title, header.removeFromTop (22), Justification::centredLeft);
    g.setColour (Palette::dimText);
    g.setFont (FontOptions (11.5f));
    g.drawText (subtitle, header, Justification::centredLeft);
}

void ModulePanel::resized()
{
    auto r = getLocalBounds().reduced (10, 8);
    auto header = r.removeFromTop (44);
    power.setBounds (header.removeFromRight (46).withSizeKeepingCentre (46, 26));
    r.removeFromTop (6);

    const int cols = 3;
    const int rowH = 92;
    const int colW = r.getWidth() / cols;

    for (auto& c : cells)
    {
        Rectangle<int> cell (r.getX() + c.col * colW, r.getY() + c.row * rowH, colW, rowH);
        if (c.compact)
            c.comp->setBounds (cell.reduced (4).withSizeKeepingCentre (cell.getWidth() - 10, 26));
        else
            c.comp->setBounds (cell.reduced (2));
    }
}

//==============================================================================
void DragZone::paint (Graphics& g)
{
    const bool ready = file.existsAsFile();
    auto r = getLocalBounds().toFloat().reduced (1.0f);

    g.setColour (ready ? Colour (0xff2e7d5b) : Palette::background);
    g.fillRoundedRectangle (r, 6.0f);

    Path border;
    border.addRoundedRectangle (r, 6.0f);
    const float dashes[] { 5.0f, 4.0f };
    Path dashed;
    PathStrokeType (1.2f).createDashedStroke (dashed, border, dashes, 2);
    g.setColour (ready ? Colour (0xff7be0b0) : Palette::panelEdge);
    g.fillPath (dashed);

    g.setColour (ready ? Palette::text : Palette::dimText);
    g.setFont (FontOptions (13.0f, Font::bold));
    g.drawFittedText (ready ? u8 ("ARRASTRA EL WAV \xe2\x87\xa9") : u8 ("(aqu\xc3\xad aparecer\xc3\xa1 el WAV)"),
                      getLocalBounds().reduced (6), Justification::centred, 2);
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
      rrPanel (p.apvts, "1  REVERSE REVERB", u8 ("Swell de reverb que entra en la voz"), PID::rrOn, Colour (0xff3fc1c9)),
      dlPanel (p.apvts, "2  REVERSE DELAY", u8 ("Repeticiones que crecen hacia la voz"), PID::dlOn, Colour (0xfff2a541)),
      lfPanel (p.apvts, "3  LO-FI", u8 ("Cinta, wobble, distorsi\xc3\xb3n y chorus"), PID::lfOn, Colour (0xffe0607e)),
      grPanel (p.apvts, "4  GRANULAR ATMOS", u8 ("Texturas granulares atmosf\xc3\xa9ricas"), PID::grOn, Colour (0xff9b7bea)),
      inKnob (p.apvts, PID::inGain, "INPUT", Colour (0xffb0b6c0)),
      outKnob (p.apvts, PID::outGain, "OUTPUT", Colour (0xffb0b6c0)),
      wetOnlyToggle (p.apvts, PID::printWetOnly, "SOLO EFECTO", Colour (0xff7be0b0))
{
    setLookAndFeel (&lnf);

    // 1. Reverse Reverb
    rrPanel.addKnob (PID::rrDecay, "DECAY", 0, 0);
    rrPanel.addKnob (PID::rrPreDelay, "PRE-DELAY", 1, 0);
    rrPanel.addKnob (PID::rrMix, "MIX", 2, 0);
    rrPanel.addKnob (PID::rrLowCut, "LOW CUT", 0, 1);
    rrPanel.addKnob (PID::rrHighCut, "HIGH CUT", 1, 1);

    // 2. Reverse Delay
    dlPanel.addCombo (PID::dlRate, "RATE", 0, 0);
    dlPanel.addToggle (PID::dlPingPong, "PING-PONG", 1, 0);
    dlPanel.addKnob (PID::dlMix, "MIX", 2, 0);
    dlPanel.addKnob (PID::dlFeedback, "FEEDBACK", 0, 1);
    dlPanel.addKnob (PID::dlLowCut, "LOW CUT", 1, 1);
    dlPanel.addKnob (PID::dlHighCut, "HIGH CUT", 2, 1);

    // 3. Lo-Fi
    lfPanel.addToggle (PID::tapeOn, "TAPE", 0, 0);
    lfPanel.addKnob (PID::tapeDrive, "DRIVE", 1, 0);
    lfPanel.addKnob (PID::lfMix, "MIX", 2, 0);
    lfPanel.addToggle (PID::wobOn, "WOBBLE", 0, 1);
    lfPanel.addKnob (PID::wobDepth, "DEPTH", 1, 1);
    lfPanel.addKnob (PID::wobRate, "RATE", 2, 1);
    lfPanel.addToggle (PID::distOn, "DISTORT", 0, 2);
    lfPanel.addKnob (PID::distDrive, "DRIVE", 1, 2);
    lfPanel.addKnob (PID::distTone, "TONE", 2, 2);
    lfPanel.addToggle (PID::choOn, "CHORUS", 0, 3);
    lfPanel.addKnob (PID::choRate, "RATE", 1, 3);
    lfPanel.addKnob (PID::choDepth, "DEPTH", 2, 3);

    // 4. Granular
    grPanel.addKnob (PID::grSize, "SIZE", 0, 0);
    grPanel.addKnob (PID::grDensity, "DENSITY", 1, 0);
    grPanel.addKnob (PID::grMix, "MIX", 2, 0);
    grPanel.addKnob (PID::grSpray, "SPRAY", 0, 1);
    grPanel.addKnob (PID::grPitch, "PITCH", 1, 1);
    grPanel.addKnob (PID::grReverse, "REVERSE", 2, 1);
    grPanel.addKnob (PID::grSpace, "SPACE", 0, 2);
    grPanel.addToggle (PID::grFreeze, "FREEZE", 1, 2);

    for (auto* c : std::initializer_list<Component*> { &rrPanel, &dlPanel, &lfPanel, &grPanel, &inKnob, &outKnob,
                                                       &captureButton, &revealButton, &wetOnlyToggle,
                                                       &statusLabel, &latencyLabel, &dragZone })
        addAndMakeVisible (c);

    captureButton.setColour (TextButton::buttonColourId, Colour (0xffb83a3a));
    captureButton.setColour (TextButton::textColourOffId, UI::Palette::text);
    captureButton.onClick = [this]
    {
        using S = JuanigatorProcessor::PrintState;
        const auto s = proc.getPrintState();
        if (s == S::armed || s == S::recording) proc.stopCapture();
        else proc.armCapture();
        timerCallback();
    };

    revealButton.setButtonText ("FINDER");
    revealButton.setTooltip ("Mostrar el WAV en el Finder");
    revealButton.onClick = [this]
    {
        auto f = proc.getLastResult().file;
        if (f.existsAsFile()) f.revealToUser();
        else
        {
            auto folder = Printer::defaultFolder();
            folder.createDirectory();
            folder.revealToUser();
        }
    };

    statusLabel.setFont (FontOptions (13.0f));
    statusLabel.setColour (Label::textColourId, UI::Palette::text);
    statusLabel.setJustificationType (Justification::centredLeft);

    latencyLabel.setFont (FontOptions (11.0f));
    latencyLabel.setColour (Label::textColourId, UI::Palette::dimText);
    latencyLabel.setJustificationType (Justification::centredRight);

    setSize (1140, 560);
    timerCallback();
    startTimerHz (10);
}

JuanigatorEditor::~JuanigatorEditor()
{
    setLookAndFeel (nullptr);
}

void JuanigatorEditor::paint (Graphics& g)
{
    g.fillAll (UI::Palette::background);

    auto header = getLocalBounds().removeFromTop (84).reduced (16, 0);
    g.setColour (UI::Palette::text);
    g.setFont (FontOptions (28.0f, Font::bold));
    g.drawText ("JUANIGATOR", header.removeFromLeft (220).withTrimmedBottom (18), Justification::centredLeft);
    g.setColour (UI::Palette::dimText);
    g.setFont (FontOptions (11.0f));
    g.drawText ("v" JucePlugin_VersionString, Rectangle<int> (16, 50, 200, 16), Justification::centredLeft);

    // Marco de la zona de print
    auto printArea = Rectangle<int> (230, 10, 640, 66).toFloat();
    g.setColour (UI::Palette::panel);
    g.fillRoundedRectangle (printArea, 8.0f);
    g.setColour (UI::Palette::panelEdge);
    g.drawRoundedRectangle (printArea.reduced (0.5f), 8.0f, 1.0f);
}

void JuanigatorEditor::resized()
{
    // Cabecera: zona de print (x 230..870) y ganancias.
    captureButton.setBounds (242, 20, 110, 46);
    statusLabel.setBounds (362, 16, 320, 34);
    wetOnlyToggle.setBounds (366, 50, 104, 20);
    revealButton.setBounds (478, 50, 70, 20);
    dragZone.setBounds (690, 18, 170, 50);

    inKnob.setBounds (900, 4, 100, 78);
    outKnob.setBounds (1020, 4, 100, 78);

    auto body = getLocalBounds().withTrimmedTop (90).reduced (12, 0).withTrimmedBottom (26);
    const int gap = 10;
    const int w = (body.getWidth() - gap * 3) / 4;
    for (auto* panel : { &rrPanel, &dlPanel, &lfPanel, &grPanel })
    {
        panel->setBounds (body.removeFromLeft (w));
        body.removeFromLeft (gap);
    }

    latencyLabel.setBounds (getLocalBounds().removeFromBottom (24).reduced (16, 2));
}

void JuanigatorEditor::timerCallback()
{
    using S = JuanigatorProcessor::PrintState;
    const auto s = proc.getPrintState();
    const auto result = proc.getLastResult();

    switch (s)
    {
        case S::idle:
            captureButton.setButtonText (u8 ("\xe2\x97\x8f CAPTURE"));
            statusLabel.setText (u8 ("Pulsa CAPTURE, dale al PLAY y para el transporte al acabar la parte."), dontSendNotification);
            break;
        case S::armed:
            captureButton.setButtonText (u8 ("\xe2\x96\xa0 CANCELAR"));
            statusLabel.setText (u8 ("Armado: dale al PLAY en Ableton."), dontSendNotification);
            break;
        case S::recording:
            captureButton.setButtonText (u8 ("\xe2\x96\xa0 STOP"));
            statusLabel.setText (u8 ("Grabando\xe2\x80\xa6 ") + String (proc.getCapturedSeconds(), 1)
                                 + u8 (" s  (para el transporte o pulsa STOP)"), dontSendNotification);
            break;
        case S::captured:
        case S::rendering:
            captureButton.setButtonText (u8 ("\xe2\x80\xa6"));
            statusLabel.setText (u8 ("Renderizando\xe2\x80\xa6"), dontSendNotification);
            break;
        case S::done:
            captureButton.setButtonText (u8 ("\xe2\x97\x8f CAPTURE"));
            statusLabel.setText (u8 ("Listo. Suelta el WAV en el COMP\xc3\x81S ") + String (result.startBar)
                                 + u8 (" de una pista de audio.")
                                 + (result.truncatedAtSongStart ? u8 (" (inicio recortado)") : String()),
                                 dontSendNotification);
            break;
        case S::error:
            captureButton.setButtonText (u8 ("\xe2\x97\x8f CAPTURE"));
            statusLabel.setText ("Error: " + result.error, dontSendNotification);
            break;
    }

    captureButton.setEnabled (s != S::captured && s != S::rendering);
    dragZone.setFile (s == S::done ? result.file : File());
    latencyLabel.setText (proc.getLatencyText(), dontSendNotification);
}
