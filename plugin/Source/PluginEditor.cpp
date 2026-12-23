#include "PluginEditor.h"

// -------------------------------------------------------------- look and feel
DialLookAndFeel::DialLookAndFeel()
{
    setColour (juce::Slider::textBoxTextColourId, fpc::text);
    setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    setColour (juce::Label::textColourId, fpc::text);
    setColour (juce::TextButton::buttonColourId, fpc::panel);
    setColour (juce::TextButton::textColourOffId, fpc::text);
    setColour (juce::ComboBox::backgroundColourId, fpc::panel.brighter (0.05f));
    setColour (juce::ComboBox::textColourId, fpc::text);
    setColour (juce::ComboBox::outlineColourId, fpc::line);
    setColour (juce::ComboBox::arrowColourId, fpc::dim);
    setColour (juce::PopupMenu::backgroundColourId, fpc::panel);
    setColour (juce::PopupMenu::textColourId, fpc::text);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, fpc::room.withAlpha (0.35f));
    setColour (juce::PopupMenu::highlightedTextColourId, fpc::text);
    setColour (juce::TooltipWindow::backgroundColourId, fpc::panel.brighter (0.1f));
    setColour (juce::TooltipWindow::textColourId, fpc::text);
    setColour (juce::TooltipWindow::outlineColourId, fpc::line);
}

void DialLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float start, float end, juce::Slider& s)
{
    const auto area = juce::Rectangle<float> ((float) x, (float) y, (float) w, (float) h).reduced (6.f);
    const float r = std::min (area.getWidth(), area.getHeight()) * 0.5f;
    const auto c = area.getCentre();
    const float angle = start + pos * (end - start);
    const auto col = s.findColour (juce::Slider::rotarySliderFillColourId);
    g.setColour (fpc::panel.brighter (0.06f));
    g.fillEllipse (c.x - r, c.y - r, r * 2, r * 2);
    juce::Path track;
    track.addCentredArc (c.x, c.y, r, r, 0.f, start, end, true);
    g.setColour (fpc::line);
    g.strokePath (track, juce::PathStrokeType (3.f));
    const bool bipolar = s.getMinimum() < 0.0 && s.getMaximum() > 0.0 && std::abs (s.getMinimum() + s.getMaximum()) < 1e-6;
    const float from = bipolar ? (start + end) * 0.5f : start;
    juce::Path arc;
    arc.addCentredArc (c.x, c.y, r, r, 0.f, std::min (from, angle), std::max (from, angle), true);
    g.setColour (col);
    g.strokePath (arc, juce::PathStrokeType (3.f));
    juce::Path p;
    p.addRoundedRectangle (-1.5f, -r + 5.f, 3.f, r * 0.4f, 1.5f);
    g.setColour (fpc::text);
    g.fillPath (p, juce::AffineTransform::rotation (angle).translated (c.x, c.y));
}

void DialLookAndFeel::drawToggleButton (juce::Graphics& g, juce::ToggleButton& b, bool over, bool)
{
    const auto r = b.getLocalBounds().toFloat().reduced (1.f);
    const bool on = b.getToggleState();
    const auto col = b.findColour (juce::ToggleButton::tickColourId);
    g.setColour (on ? col : (over ? fpc::panel.brighter (0.08f) : fpc::panel));
    g.fillRoundedRectangle (r, 5.f);
    g.setColour (fpc::line);
    g.drawRoundedRectangle (r, 5.f, 1.f);
    g.setColour (on ? juce::Colours::black : fpc::text.withAlpha (0.85f));
    g.setFont (juce::FontOptions (12.f, juce::Font::bold));
    g.drawText (b.getButtonText(), r, juce::Justification::centred);
}

juce::Font DialLookAndFeel::getTextButtonFont (juce::TextButton&, int)
{
    return juce::FontOptions (12.f, juce::Font::bold).withKerningFactor (0.04f);
}

void DialLookAndFeel::drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour&, bool over, bool down)
{
    const auto r = b.getLocalBounds().toFloat().reduced (1.f);
    g.setColour (down ? fpc::accent.darker (0.3f) : (over ? fpc::panel.brighter (0.1f) : fpc::panel.brighter (0.04f)));
    g.fillRoundedRectangle (r, 5.f);
    g.setColour (b.isEnabled() ? fpc::line.brighter (0.3f) : fpc::line);
    g.drawRoundedRectangle (r, 5.f, 1.f);
}

void DialLookAndFeel::drawComboBox (juce::Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox& box)
{
    const auto r = juce::Rectangle<float> (0.f, 0.f, (float) w, (float) h).reduced (1.f);
    g.setColour (box.findColour (juce::ComboBox::backgroundColourId));
    g.fillRoundedRectangle (r, 5.f);
    g.setColour (fpc::room.withAlpha (0.6f));
    g.drawRoundedRectangle (r, 5.f, 1.f);
    juce::Path arrow;
    const float ax = (float) w - 14.f, ay = (float) h * 0.5f;
    arrow.addTriangle (ax - 4.f, ay - 2.f, ax + 4.f, ay - 2.f, ax, ay + 3.f);
    g.setColour (fpc::dim);
    g.fillPath (arrow);
}

juce::Font DialLookAndFeel::getComboBoxFont (juce::ComboBox&)
{
    return juce::FontOptions (13.f, juce::Font::bold);
}

// -------------------------------------------------------------- EQ curve
bool EqCurve::update()
{
    float p[piano::P_NUM];
    proc.readParams (p);
    const auto s = piano::eqFromParams (p);
    if (valid && std::memcmp (&s, &last, sizeof (s)) == 0) return false;
    last = s;
    valid = true;
    repaint();
    return true;
}

void EqCurve::paint (juce::Graphics& g)
{
    const auto r = getLocalBounds().toFloat();
    g.setColour (fpc::bg.withAlpha (0.6f));
    g.fillRoundedRectangle (r, 4.f);
    const float range = 18.f;   // dB shown above and below 0
    auto xOf = [&] (double f) { return r.getX() + (float) (std::log (f / 20.0) / std::log (1000.0)) * r.getWidth(); };
    auto yOf = [&] (float db) { return r.getCentreY() - juce::jlimit (-range, range, db) / range * r.getHeight() * 0.5f; };
    g.setFont (juce::FontOptions (9.f));
    for (double f : { 50.0, 100.0, 200.0, 500.0, 1000.0, 2000.0, 5000.0, 10000.0 })
    {
        const float x = xOf (f);
        g.setColour (fpc::line.withAlpha (0.5f));
        g.drawVerticalLine ((int) x, r.getY(), r.getBottom());
        g.setColour (fpc::dim.withAlpha (0.7f));
        g.drawText (f >= 1000 ? juce::String ((int) (f / 1000)) + "k" : juce::String ((int) f), (int) x + 2, (int) r.getBottom() - 11, 30, 10,
                    juce::Justification::left);
    }
    for (float db : { -12.f, -6.f, 6.f, 12.f })
    {
        g.setColour (fpc::line.withAlpha (0.35f));
        g.drawHorizontalLine ((int) yOf (db), r.getX(), r.getRight());
    }
    g.setColour (fpc::line);
    g.drawHorizontalLine ((int) yOf (0.f), r.getX(), r.getRight());

    piano::Biquad b[4];
    const double fs = 48000.0;
    piano::eqDesign (last, fs, b);
    juce::Path path, fill;
    const int n = juce::jmax (2, (int) r.getWidth());
    for (int i = 0; i < n; ++i)
    {
        const double f = 20.0 * std::pow (1000.0, (double) i / (n - 1));
        float db = 0.f;
        for (int k = 0; k < 4; ++k) db += piano::biquadDb (b[k], juce::jmin (f, 0.499 * fs), fs);
        const float x = r.getX() + (float) i, y = yOf (db);
        if (i == 0) { path.startNewSubPath (x, y); fill.startNewSubPath (x, yOf (0.f)); }
        else path.lineTo (x, y);
        fill.lineTo (x, y);
    }
    fill.lineTo (r.getRight(), yOf (0.f));
    fill.closeSubPath();
    g.setColour (fpc::room.withAlpha (0.15f));
    g.fillPath (fill);
    g.setColour (fpc::room);
    g.strokePath (path, juce::PathStrokeType (1.6f));
    // band markers
    const juce::Colour cols[4] = { fpc::room, fpc::room.brighter (0.4f), fpc::room.brighter (0.4f), fpc::room };
    for (int k = 0; k < 4; ++k)
    {
        const float x = xOf (juce::jlimit (20.0, 20000.0, (double) last.freq[k]));
        float db = 0.f;
        for (int j = 0; j < 4; ++j) db += piano::biquadDb (b[j], juce::jmin ((double) last.freq[k], 0.499 * fs), fs);
        g.setColour (cols[k]);
        g.fillEllipse (x - 3.5f, yOf (db) - 3.5f, 7.f, 7.f);
    }
}

// -------------------------------------------------------------- editor
PianoEditor::PianoEditor (PianoProcessor& p)
    : AudioProcessorEditor (&p), proc (p), keyboard (p.keyboardState, juce::MidiKeyboardComponent::horizontalKeyboard)
{
    setLookAndFeel (&look);
    addAndMakeVisible (canvas);

    title.setText ("FYSISK PIANO", juce::dontSendNotification);
    title.setFont (juce::FontOptions (isUpright ? 26.f : 32.f, juce::Font::bold).withKerningFactor (0.1f));
    title.setColour (juce::Label::textColourId, fpc::accent);
    canvas.addAndMakeVisible (title);
    canvas.addAndMakeVisible (brand);
    subtitle.setText (isUpright ? "physically modelled upright piano: every string, hammer and the soundboard are computed live"
                                : "physically modelled grand piano: every string, hammer and the soundboard are computed live",
                      juce::dontSendNotification);
    subtitle.setJustificationType (juce::Justification::centred);
    subtitle.setFont (juce::FontOptions (11.f));
    subtitle.setColour (juce::Label::textColourId, fpc::dim);
    canvas.addAndMakeVisible (subtitle);

    for (int i = 0; i < (int) styles().size(); ++i)
    {
        auto* b = styleButtons.add (new juce::TextButton (styles()[(size_t) i].name));
        b->setTooltip (juce::String (styles()[(size_t) i].tip) + "  (Moves the hammer, body, tone and room knobs. Tuning is kept.)");
        b->onClick = [this, i] { proc.applyStyle (i); };
        canvas.addAndMakeVisible (b);
    }

    // knob order = section order (see resized)
    addKnob (ParamID::hardness, "HARDNESS", "Hammer felt hardness. Soft = round and warm, hard = bright and percussive. "
             "Like a technician needling or hardening the hammers.", fpc::accent);
    addKnob (ParamID::velcurve, "VELOCITY", "Velocity curve: how hard you must play for a strong hammer blow. "
             "Higher = you need to play harder for forte.", fpc::accent);
    addKnob (ParamID::actionNoise, "ACTION", "Mechanical noise of the keys, hammers and dampers (key bed thump, release).", fpc::accent);
    addKnob (ParamID::pedalNoise, "PEDAL NOISE", "Noise of the sustain pedal mechanism and the dampers lifting and landing. "
             "0 = off.", fpc::accent);
#if FYSISK_UPRIGHT
    addKnob (ParamID::felt, "FELT", "The practice pedal: a strip of felt between the hammers and the strings. "
             "Low = a little softer, high = very muted and intimate. 0 = off.", fpc::accent);
#endif
    addKnob (ParamID::decay, "SUSTAIN", "How long the strings ring. Changing it rebuilds the strings in the background "
             "(sounding notes fade out).", fpc::steel);
    addKnob (ParamID::detune, "UNISON", "Detuning between the 2-3 strings of each note: the slow beating and the long aftersound. "
             "0 = perfectly in tune, high = honky tonk. Rebuilds the strings.", fpc::steel);
    addKnob (ParamID::stringNl, "CHARACTER", "String nonlinearity: the metallic growl and phantom partials of hard played bass notes.", fpc::steel);
    addKnob (ParamID::tuning, "TUNING A4", "Concert pitch (A4 in Hz). Rebuilds the strings.", fpc::steel);
    addKnob (ParamID::stretch, "STRETCH", "Stretch tuning: how much the bass is tuned flat and the treble sharp, as a piano tuner does. "
             "0 = equal temperament, 1 = normal concert tuning. Rebuilds the strings.", fpc::steel);
    addKnob (ParamID::soundboard, "BOARD", "How much of the sound comes from the soundboard (vs. the strings alone).", fpc::wood);
    addKnob (ParamID::woodCase, "CASE", isUpright ? "The wood around the soundboard: front panels, sides, keybed and lid singing along, and the air inside. More = more body."
                                                  : "The wood around the soundboard: lid, rim, keybed and beams singing along. More = more body.", fpc::wood);
    addKnob (ParamID::sympathetic, "RESONANCE", "Sympathetic resonance: undamped strings ringing along (most with the sustain pedal down).",
             fpc::wood);
    addKnob (ParamID::lid, "LID", isUpright ? "Top lid and front panel. Closed = softer, darker treble." : "Lid opening. Closed = softer, darker treble.", fpc::wood);
    addKnob (ParamID::width, "WIDTH", "Stereo width of the keyboard (bass left, treble right). Rebuilds the strings.", fpc::wood);
    addKnob (ParamID::micDist, "DISTANCE", "How far from the piano you are listening. Near = right over the strings, direct and detailed. "
             "Further out = the whole instrument with the lid, floor and case, and more of the room.", fpc::wood);
#if FYSISK_UPRIGHT
    addKnob (ParamID::wall, "WALL", "Distance to the wall behind the piano (5-120 cm). The back of the soundboard radiates towards the wall, "
             "and the reflection colours the sound.", fpc::wood);
#endif
    addKnob (ParamID::bass, "LOW", "Low band gain (shelf, or bell with LOW BELL).", fpc::room);
    addKnob (ParamID::bassFreq, "FREQ", "Low band frequency.", fpc::room);
    addKnob (ParamID::bassQ, "Q", "Low band Q. As a shelf: 0.71 = plain shelf, higher = a dip above the shelf and a sharper knee. "
             "As a bell: higher = narrower.", fpc::room);
    addKnob (ParamID::lmGain, "LOW MID", "Low-mid bell gain (body, warmth or boxiness).", fpc::room);
    addKnob (ParamID::lmFreq, "FREQ", "Low-mid bell frequency.", fpc::room);
    addKnob (ParamID::lmQ, "Q", "Low-mid bell width (higher = narrower).", fpc::room);
    addKnob (ParamID::hmGain, "HIGH MID", "High-mid bell gain (presence, attack, clarity).", fpc::room);
    addKnob (ParamID::hmFreq, "FREQ", "High-mid bell frequency.", fpc::room);
    addKnob (ParamID::hmQ, "Q", "High-mid bell width (higher = narrower).", fpc::room);
    addKnob (ParamID::bright, "HIGH", "High band gain: brightness and air (shelf, or bell with HIGH BELL).", fpc::room);
    addKnob (ParamID::brightFreq, "FREQ", "High band frequency.", fpc::room);
    addKnob (ParamID::brightQ, "Q", "High band Q. As a shelf: 0.71 = plain shelf, higher = a dip below the shelf and a sharper knee. "
             "As a bell: higher = narrower.", fpc::room);
    addKnob (ParamID::room, "AMOUNT", "How much room reverb.", fpc::room);
    addKnob (ParamID::roomDecay, "DECAY", "Room reverb time, relative to the chosen room type.", fpc::room);
    addKnob (ParamID::volume, "VOLUME", "Output level.", fpc::text);

    const int u = isUpright ? 1 : 0;   // the upright has one more hammer knob (FELT) and one more body knob (WALL)
    sections = {
        { "HAMMER & ACTION", fpc::accent, {}, 0, 4 + u },
        { "STRINGS", fpc::steel, {}, 4 + u, 9 + u },
        { "BODY & LISTENER", fpc::wood, {}, 9 + u, 15 + 2 * u },
        { "EQ", fpc::room, {}, 15 + 2 * u, 27 + 2 * u },
        { "ROOM", fpc::room, {}, 27 + 2 * u, 29 + 2 * u },
        { "OUTPUT", fpc::line, {}, 29 + 2 * u, 30 + 2 * u },
    };
    for (auto& s : sections)
    {
        auto* t = sectionTitles.add (new juce::Label ({}, s.name));
        t->setFont (juce::FontOptions (12.f, juce::Font::bold).withKerningFactor (0.08f));
        t->setColour (juce::Label::textColourId, fpc::text);
        canvas.addAndMakeVisible (t);
    }

    canvas.addAndMakeVisible (eqCurve);
    eqOnB.setColour (juce::ToggleButton::tickColourId, fpc::room);
    eqOnB.setTooltip ("EQ on/off (for comparing). The EQ glides when you turn a knob, so it never clicks.");
    eqOnAttach = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (proc.apvts, ParamID::eqOn, eqOnB);
    bassBellB.setColour (juce::ToggleButton::tickColourId, fpc::room);
    bassBellB.setTooltip ("Low band as a bell instead of a shelf.");
    bassBellAttach = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (proc.apvts, ParamID::bassBell, bassBellB);
    trebleBellB.setColour (juce::ToggleButton::tickColourId, fpc::room);
    trebleBellB.setTooltip ("High band as a bell instead of a shelf.");
    trebleBellAttach = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (proc.apvts, ParamID::trebleBell, trebleBellB);
    for (auto* b : { &eqOnB, &bassBellB, &trebleBellB }) canvas.addAndMakeVisible (b);

    roomTypeBox.addItemList (roomTypeNames(), 1);
    roomTypeBox.setTooltip ("Room type: Studio (small, dry), Room, Chamber (small, live), Hall, Church (long), Plate (dense, bright).");
    roomTypeAttach = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (proc.apvts, ParamID::roomType, roomTypeBox);
    canvas.addAndMakeVisible (roomTypeBox);

    polarityLabel.setText ("SUSTAIN PEDAL POLARITY (CC64)", juce::dontSendNotification);
    polarityLabel.setFont (juce::FontOptions (11.f, juce::Font::bold));
    polarityLabel.setColour (juce::Label::textColourId, fpc::dim);
    canvas.addAndMakeVisible (polarityLabel);
    const char* polTips[] = { "A normal sustain pedal: pressed = sustain.",
                              "For pedals that work backwards (sustain when released): this flips them.",
                              "Ignore the sustain pedal (CC64) completely." };
    for (int i = 0; i < 3; ++i)
    {
        polarityB[i].setColour (juce::ToggleButton::tickColourId, i == 2 ? fpc::dim : fpc::accent);
        polarityB[i].setRadioGroupId (64);
        polarityB[i].setTooltip (polTips[i]);
        canvas.addAndMakeVisible (polarityB[i]);
    }
    if (auto* prm = proc.apvts.getParameter (ParamID::sustainMode))
    {
        polarityAttach = std::make_unique<juce::ParameterAttachment> (*prm, [this] (float v)
        {
            for (int i = 0; i < 3; ++i) polarityB[i].setToggleState (juce::roundToInt (v) == i, juce::dontSendNotification);
        });
        polarityAttach->sendInitialUpdate();
        for (int i = 0; i < 3; ++i)
            polarityB[i].onClick = [this, i] { if (polarityB[i].getToggleState()) polarityAttach->setValueAsCompleteGesture ((float) i); };
    }
    holdB.setColour (juce::ToggleButton::tickColourId, fpc::accent);
    holdB.setTooltip ("Keeps the sustain pedal down without a pedal (adds to the real pedal).");
    holdAttach = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (proc.apvts, ParamID::sustainHold, holdB);
    canvas.addAndMakeVisible (holdB);
    softB.setColour (juce::ToggleButton::tickColourId, fpc::steel);
    softB.setTooltip (isUpright ? "Soft pedal: the hammers rest closer to the strings and hit them more slowly. Also CC67."
                                 : "Una corda (soft pedal): the hammers shift and hit fewer strings with less used felt. Also CC67.");
    softAttach = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (proc.apvts, ParamID::softHold, softB);
    canvas.addAndMakeVisible (softB);

    keyboard.setAvailableRange (piano::FIRST_MIDI, piano::FIRST_MIDI + piano::NUM_KEYS - 1);
    keyboard.setOctaveForMiddleC (4);   // piano convention: middle C = C4
    keyboard.setColour (juce::MidiKeyboardComponent::whiteNoteColourId, juce::Colour (0xffe9e4da));
    keyboard.setColour (juce::MidiKeyboardComponent::blackNoteColourId, juce::Colour (0xff111214));
    keyboard.setColour (juce::MidiKeyboardComponent::keySeparatorLineColourId, juce::Colour (0xff6b665e));
    keyboard.setColour (juce::MidiKeyboardComponent::keyDownOverlayColourId, fpc::accent.withAlpha (0.7f));
    keyboard.setColour (juce::MidiKeyboardComponent::mouseOverKeyOverlayColourId, fpc::accent.withAlpha (0.25f));
    keyboard.setColour (juce::MidiKeyboardComponent::shadowColourId, juce::Colours::black.withAlpha (0.3f));
    keyboard.setVelocity (0.7f, true);
    keyboard.setWantsKeyboardFocus (false);
    canvas.addAndMakeVisible (keyboard);

    statusLabel.setFont (juce::FontOptions (12.f));
    statusLabel.setColour (juce::Label::textColourId, fpc::dim);
    statusLabel.setJustificationType (juce::Justification::centredLeft);
    canvas.addAndMakeVisible (statusLabel);

    const float s = proc.getUiScale();
    setResizable (true, true);
    setResizeLimits (baseW / 2, baseH / 2, baseW * 2, baseH * 2);
    if (auto* c = getConstrainer()) c->setFixedAspectRatio ((double) baseW / baseH);
    setSize (juce::roundToInt (baseW * s), juce::roundToInt (baseH * s));
    startTimerHz (30);
    timerCallback();
}

PianoEditor::~PianoEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

PianoEditor::Knob& PianoEditor::addKnob (const juce::String& id, const juce::String& text, const juce::String& tip, juce::Colour col)
{
    auto k = std::make_unique<Knob>();
    k->slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    k->slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 66, 18);
    k->slider.setRotaryParameters (juce::MathConstants<float>::pi * 1.2f, juce::MathConstants<float>::pi * 2.8f, true);
    k->slider.setColour (juce::Slider::rotarySliderFillColourId, col);
    k->slider.setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    k->slider.setColour (juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
    k->slider.setTooltip (tip);
    k->label.setText (text, juce::dontSendNotification);
    k->label.setJustificationType (juce::Justification::centred);
    k->label.setFont (juce::FontOptions (10.5f, juce::Font::bold));
    k->label.setColour (juce::Label::textColourId, fpc::dim);
    k->label.setTooltip (tip);
    k->attach = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, id, k->slider);
    if (auto* prm = proc.apvts.getParameter (id))
        k->slider.setDoubleClickReturnValue (true, prm->convertFrom0to1 (prm->getDefaultValue()));
    canvas.addAndMakeVisible (k->slider);
    canvas.addAndMakeVisible (k->label);
    knobs.push_back (std::move (k));
    return *knobs.back();
}

void PianoEditor::paint (juce::Graphics& g)
{
    g.fillAll (fpc::bg);
    const float s = (float) getWidth() / (float) baseW;
    auto box = [&] (juce::Rectangle<int> r, juce::Colour edge)
    {
        const auto f = r.toFloat() * s;
        g.setColour (fpc::panel);
        g.fillRoundedRectangle (f, 8.f * s);
        g.setColour (edge);
        g.drawRoundedRectangle (f, 8.f * s, 1.f);
    };
    box (topBox, fpc::line);
    for (auto& sec : sections) box (sec.box, sec.col == fpc::line ? fpc::line : sec.col.withAlpha (0.35f));
    box (pedalBox, fpc::accent.withAlpha (0.35f));

    // pedal LEDs
    auto led = [&] (float x, float y, bool on, juce::Colour c, const char* name)
    {
        g.setColour (on ? c : fpc::bg);
        g.fillEllipse (juce::Rectangle<float> (x, y, 10.f, 10.f) * s);
        g.setColour (fpc::line.brighter (0.2f));
        g.drawEllipse (juce::Rectangle<float> (x, y, 10.f, 10.f) * s, 1.f);
        g.setColour (fpc::dim);
        g.setFont (juce::FontOptions (11.f * s, juce::Font::bold));
        g.drawText (name, juce::Rectangle<float> (x + 16.f, y - 3.f, 120.f, 16.f) * s, juce::Justification::centredLeft);
    };
    led ((float) pedalBox.getX() + 640.f, (float) pedalBox.getY() + 31.f, sustainLed, fpc::accent, "SUSTAIN");
    led ((float) pedalBox.getX() + 760.f, (float) pedalBox.getY() + 31.f, softLed, fpc::steel, isUpright ? "SOFT PEDAL" : "UNA CORDA");

    // output meter (top right)
    const juce::Rectangle<float> r (840.f, 24.f, 140.f, 6.f);
    g.setColour (fpc::panel);
    g.fillRoundedRectangle (r * s, 3.f * s);
    const float v = juce::jlimit (0.f, 1.f, (meterDb + 60.f) / 60.f);
    g.setColour (meterDb > -1.f ? juce::Colour (0xffe5484d) : fpc::room);
    g.fillRoundedRectangle (r.withWidth (r.getWidth() * v) * s, 3.f * s);
    g.setColour (fpc::dim);
    g.setFont (juce::FontOptions (10.f * s, juce::Font::bold));
    g.drawText ("OUT", juce::Rectangle<float> (804.f, 18.f, 32.f, 18.f) * s, juce::Justification::centredRight);
}

void PianoEditor::resized()
{
    const float s = (float) getWidth() / (float) baseW;
    proc.setUiScale (s);
    canvas.setTransform (juce::AffineTransform::scale (s));
    canvas.setBounds (0, 0, baseW, baseH);

    title.setBounds (12, 6, 300, 44);
    brand.setBounds (400, 13, 200, 10);
    subtitle.setBounds (270, 28, 460, 16);

    topBox = { 16, 56, 968, 46 };
    for (int i = 0; i < styleButtons.size(); ++i) styleButtons[i]->setBounds (26 + i * 92, 64, 88, 30);
    statusLabel.setBounds (586, 60, 390, 38);

    const int kh = 108;
    sections[0].box = { 16, 110, 254, 158 };
    sections[1].box = { 280, 110, 316, 158 };
    sections[2].box = { 606, 110, 378, 158 };
    if (isUpright)
    {
        sections[0].box = { 16, 110, 274, 158 };
        sections[1].box = { 298, 110, 300, 158 };
        sections[2].box = { 606, 110, 378, 158 };
    }
    sections[3].box = { 16, 276, 648, 232 };
    sections[4].box = { 674, 276, 220, 232 };
    sections[5].box = { 904, 276, 80, 232 };
    pedalBox = { 16, 516, 968, 58 };
    eqCurve.setBounds (28, 298, 624, 70);
    bassBellB.setBounds (16 + 648 - 300, 279, 90, 17);
    trebleBellB.setBounds (16 + 648 - 204, 279, 90, 17);
    eqOnB.setBounds (16 + 648 - 108, 279, 96, 17);

    for (size_t si = 0; si < sections.size(); ++si)
    {
        const auto& sec = sections[si];
        const int kw = si == 3 ? 52 : (si == 4 ? 54 : (! isUpright ? 62 : si == 0 ? 53 : si == 1 ? 59 : 53));
        sectionTitles[(int) si]->setBounds (sec.box.getX() + 10, sec.box.getY() + 4, sec.box.getWidth() - 20, 18);
        auto area = sec.box;
        if (si == 4)   // room: type selector on the left
        {
            roomTypeBox.setBounds (area.getX() + 10, sec.box.getY() + 120, 96, 28);
            area.removeFromLeft (104);
        }
        const int n = sec.to - sec.from, x0 = area.getX() + (area.getWidth() - n * kw) / 2;
        const int ky = sec.box.getY() + (si == 3 ? 96 : (sec.box.getHeight() > 200 ? 72 : 24));
        for (int i = sec.from; i < sec.to; ++i)
        {
            auto& k = *knobs[(size_t) i];
            const int x = x0 + (i - sec.from) * kw;
            k.label.setBounds (x - 8, ky + 6, kw + 16, 14);
            k.slider.setBounds (x, ky + 20, kw, kh);
        }
    }

    polarityLabel.setBounds (pedalBox.getX() + 10, pedalBox.getY() + 4, 260, 18);
    for (int i = 0; i < 3; ++i) polarityB[i].setBounds (pedalBox.getX() + 12 + i * 92, pedalBox.getY() + 22, 88, 28);
    holdB.setBounds (pedalBox.getX() + 300, pedalBox.getY() + 22, 150, 28);
    softB.setBounds (pedalBox.getX() + 458, pedalBox.getY() + 22, 150, 28);

    keyboard.setBounds (16, 582, 968, 160);
    keyboard.setKeyWidth (968.f / 52.f);
    keyboard.setBlackNoteLengthProportion (0.62f);
}

void PianoEditor::timerCallback()
{
    eqCurve.update();
    const bool sus = proc.sustainIsDown(), soft = proc.softIsDown();
    const float db = proc.outputPeakDb();
    meterDb = db > meterDb ? db : juce::jmax (-100.f, meterDb - 1.5f);
    juce::String msg;
    msg << "Active keys (incl. resonating strings): " << proc.activeStrings();
    if (proc.isRebuilding()) msg << "   |   Rebuilding strings ...";
    msg << (isUpright ? "\nSoft pedal" : "\nUna corda") << ": CC67.  Hover over any control for help.";
    if (statusLabel.getText() != msg) statusLabel.setText (msg, juce::dontSendNotification);
    if (sus != sustainLed || soft != softLed) { sustainLed = sus; softLed = soft; repaint(); }
    else repaint (juce::Rectangle<int> (800, 14, 190, 26) * ((float) getWidth() / baseW));
}
