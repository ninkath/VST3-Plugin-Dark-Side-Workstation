#include "PluginEditor.h"

#include <cmath>

using namespace juce;

namespace
{
    constexpr float pi = MathConstants<float>::pi;
    constexpr float knobStart = pi * 1.25f, knobEnd = pi * 2.75f;

    const Rectangle<float> topBar    { 62.0f, 44.0f, 1176.0f, 78.0f };
    const Rectangle<float> leftPanel { 62.0f, 148.0f, 393.0f, 537.0f };
    const Rectangle<float> rightPanel{ 845.0f, 148.0f, 393.0f, 537.0f };
    const Rectangle<float> prismArea { 458.0f, 140.0f, 384.0f, 430.0f };
    const Point<float> modLed { 421.0f, 180.0f }, fuzzLed { 1204.0f, 180.0f };
    constexpr float row1 = 268.0f, row2 = 438.0f;

    Point<float> polar (Point<float> c, float a, float r) { return { c.x + r * std::sin (a), c.y - r * std::cos (a) }; }

    void drawScrew (Graphics& g, Point<float> c, float r, float slot)
    {
        g.setColour (Colours::black.withAlpha (0.7f));
        g.fillEllipse (Rectangle<float> (r * 2.0f + 4.0f, r * 2.0f + 4.0f).withCentre (c.translated (0.5f, 1.5f)));
        g.setGradientFill (ColourGradient (Colour (0xffeceef1), c.x - r * 0.6f, c.y - r * 0.8f, Colour (0xff5a5e65), c.x + r, c.y + r, true));
        g.fillEllipse (Rectangle<float> (r * 2.0f, r * 2.0f).withCentre (c));
        const auto d = Point<float> (std::cos (slot), std::sin (slot)) * (r * 0.78f);
        g.setColour (Colour (0xff2a2c30));
        g.drawLine (Line<float> (c - d, c + d), r * 0.26f);
    }

    void drawSubPanel (Graphics& g, Rectangle<float> r)
    {
        DropShadow (Colours::black.withAlpha (0.8f), 18, { 0, 6 }).drawForRectangle (g, r.toNearestInt());
        g.setGradientFill (ColourGradient (Stomp::subPanelHi, r.getX(), r.getY(), Stomp::subPanel, r.getX(), r.getBottom(), false));
        g.fillRoundedRectangle (r, 14.0f);
        g.setColour (Colours::white.withAlpha (0.09f));
        g.drawRoundedRectangle (r.reduced (1.0f), 13.0f, 1.2f);
        g.setColour (Colours::black.withAlpha (0.8f));
        g.drawRoundedRectangle (r, 14.0f, 1.0f);
    }

    void drawPlaque (Graphics& g, Point<float> c, const String& text)
    {
        const float w = text.length() * 10.5f + 26.0f;
        const auto r = Rectangle<float> (w, 24.0f).withCentre (c);
        g.setGradientFill (ColourGradient (Colour (0xffc9ccd1), r.getX(), r.getY(), Colour (0xff7f838a), r.getX(), r.getBottom(), false));
        g.fillRoundedRectangle (r, 4.0f);
        g.setColour (Colours::black.withAlpha (0.6f));
        g.drawRoundedRectangle (r, 4.0f, 1.0f);
        g.setColour (Colour (0xff1c1e22));
        g.setFont (Stomp::font (16.0f));
        g.drawText (text, r, Justification::centred, false);
    }
}

//==============================================================================
StompPanel::StompPanel (DarkSideProcessor& p) : processor (p)
{
    setLookAndFeel (&lookAndFeel);
    auto& ap = processor.apvts;

    addKnob (level,     ParamIDs::level,     "LEVEL",  "Output level (echo level in TAPE DELAY)");
    addKnob (blend,     ParamIDs::blend,     "BLEND",  "Flanger/rotary or vibe/phaser blend. In TAPE DELAY: head pattern 1-12");
    addKnob (depth,     ParamIDs::depth,     "DEPTH",  "Intensity. In TAPE DELAY: delay time (when SYNC is off)");
    addKnob (rate,      ParamIDs::rate,      "RATE",   "Speed. In TAPE DELAY: feedback");
    addKnob (fuzzLevel, ParamIDs::fuzzLevel, "LEVEL",  "Fuzz output level");
    addKnob (filter,    ParamIDs::filter,    "FILTER", "Smooth low-pass tone sweep");
    addKnob (fuzz,      ParamIDs::fuzz,      "FUZZ",   "Op-amp fuzz gain and sustain");
    for (auto* k : { &level, &blend, &depth, &rate, &filter })
        k->slider.textFromValueFunction = [this, k] (double v) { return knobText (*k, v); };

    modSwitch    = std::make_unique<FootSwitch> (*ap.getParameter (ParamIDs::modOn));
    fuzzSwitch   = std::make_unique<FootSwitch> (*ap.getParameter (ParamIDs::fuzzOn));
    modeLever    = std::make_unique<ToggleLever> (*ap.getParameter (ParamIDs::mode), StringArray { "FLANGE/ROTARY", "TAPE DELAY", "VIBE/PHASE" }, Array<int> { 0, 1, 2 }, 19.0f);
    voicingLever = std::make_unique<ToggleLever> (*ap.getParameter (ParamIDs::voicing), StringArray { "FLAT", "FULL", "SCOOP" }, Array<int> { 0, 1, 2 }, 19.0f);
    orderLever   = std::make_unique<ToggleLever> (*ap.getParameter (ParamIDs::order),
                                                  StringArray { String::fromUTF8 ("FUZZ \xe2\x86\x92 MOD/DLY"), String::fromUTF8 ("MOD/DLY \xe2\x86\x92 FUZZ") }, Array<int> { 0, 1 }, 20.0f);
    syncButton   = std::make_unique<LedButton> (*ap.getParameter (ParamIDs::sync), "SYNC", Stomp::cyan);
    divisions    = std::make_unique<DivisionSelector> (*ap.getParameter (ParamIDs::division), StringArray { "1/4", "1/8.", "1/8", "TRIP" }, Stomp::cyan);

    modSwitch->setTooltip ("Mod/delay on/off. Tape echoes ring out when switched off");
    fuzzSwitch->setTooltip ("Fuzz on/off");
    modeLever->setTooltip ("Mode");
    voicingLever->setTooltip ("Mid voicing: flat, full (+6 dB mids for solos) or scooped");
    orderLever->setTooltip ("Signal order");
    syncButton->setTooltip ("Lock the tape delay to the DAW tempo");
    divisions->setTooltip ("Synced delay: 1/4, dotted 1/8, 1/8 or 1/8 triplet");

    for (auto* c : std::initializer_list<Component*> { modSwitch.get(), fuzzSwitch.get(), modeLever.get(), voicingLever.get(),
                                                        orderLever.get(), syncButton.get(), divisions.get() })
        addAndMakeVisible (c);

    for (int i = 0; i < processor.getNumPrograms(); ++i)
        presets.addItem (processor.getProgramName (i), i + 1);
    presets.setSelectedId (processor.getCurrentProgram() + 1, dontSendNotification);
    presets.onChange = [this] { if (const int idx = presets.getSelectedId() - 1; idx >= 0) processor.setCurrentProgram (idx); };
    addAndMakeVisible (presets);

    modSwitch->onChange = fuzzSwitch->onChange = [this] { repaint(); };

    for (auto* id : { ParamIDs::mode, ParamIDs::sync, ParamIDs::blend, ParamIDs::depth, ParamIDs::division })
        ap.addParameterListener (id, this);
    handleAsyncUpdate();
    startTimerHz (10);
}

StompPanel::~StompPanel()
{
    for (auto* id : { ParamIDs::mode, ParamIDs::sync, ParamIDs::blend, ParamIDs::depth, ParamIDs::division })
        processor.apvts.removeParameterListener (id, this);
    setLookAndFeel (nullptr);
}

String StompPanel::knobText (const Knob& k, double v) const
{
    const bool delay = mode == DarkSideEngine::tapeDelay;
    const float f = (float) v;
    if (&k == &blend)
        return delay ? TapeEcho::patternName (DarkSideEngine::patternForBlend (f))
                     : (mode == DarkSideEngine::flangeRotary ? "Rotary " : "Phaser ") + String (roundToInt (f * 10.0f)) + " %";
    if (&k == &depth)
        return delay ? String (roundToInt (DarkSideEngine::spacingMs (f))) + " ms" : String (f, 1);
    if (&k == &rate)
    {
        if (delay) return "Feedback " + String (roundToInt (f * 10.0f)) + " %";
        const float hz = mode == DarkSideEngine::flangeRotary ? DarkSideEngine::flangerHz (f) : DarkSideEngine::vibeHz (f);
        return String (hz, 2) + " Hz";
    }
    if (&k == &filter)
        return String (roundToInt (OpAmpFuzz::filterHz (f / 10.0f))) + " Hz";
    return String (f, 1);
}

void StompPanel::handleAsyncUpdate()
{
    mode = roundToInt (param (ParamIDs::mode));
    const bool delay = mode == DarkSideEngine::tapeDelay;
    const bool synced = param (ParamIDs::sync) > 0.5f;

    syncButton->setEnabled (delay);
    divisions->setEnabled (delay && synced);
    depth.slider.setEnabled (! (delay && synced));   // tempo sets the time

    timerCallback();
    repaint();
}

void StompPanel::timerCallback()
{
    if (presets.getSelectedId() != processor.getCurrentProgram() + 1)
        presets.setSelectedId (processor.getCurrentProgram() + 1, dontSendNotification);

    // Delay time readout follows the knob or the host tempo
    String text;
    if (mode == DarkSideEngine::tapeDelay)
    {
        float ms;
        if (param (ParamIDs::sync) > 0.5f)
            ms = (float) (60000.0 / jmax (20.0, processor.getHostBpm())) * DarkSideEngine::divisionBeats (roundToInt (param (ParamIDs::division)));
        else
            ms = DarkSideEngine::spacingMs (param (ParamIDs::depth));
        text = "TIME " + String (roundToInt (ms)) + " MS";
    }
    if (text != delayReadout)
    {
        delayReadout = text;
        repaint();
    }
}

void StompPanel::addKnob (Knob& k, const char* paramID, const String& title, const String& tooltip)
{
    k.title = title;
    auto& s = k.slider;
    s.setSliderStyle (Slider::RotaryHorizontalVerticalDrag);
    s.setTextBoxStyle (Slider::NoTextBox, false, 0, 0);
    s.setRotaryParameters (knobStart, knobEnd, true);
    s.setMouseDragSensitivity (240);
    s.setPopupDisplayEnabled (true, true, this);
    s.setTooltip (tooltip);
    s.setTitle (title);
    addAndMakeVisible (s);
    k.attachment = std::make_unique<AudioProcessorValueTreeState::SliderAttachment> (processor.apvts, paramID, s);
    if (auto* prm = processor.apvts.getParameter (paramID))
        s.setDoubleClickReturnValue (true, prm->convertFrom0to1 (prm->getDefaultValue()));
}

void StompPanel::resized()
{
    auto place = [] (Slider& s, float cx, float cy) { s.setBounds (Rectangle<float> (104.0f, 104.0f).withCentre ({ cx, cy }).toNearestInt()); };
    place (level.slider, 163.0f, row1);
    place (blend.slider, 350.0f, row1);
    place (depth.slider, 163.0f, row2);
    place (rate.slider,  350.0f, row2);
    place (fuzzLevel.slider, 948.0f, row1);
    place (fuzz.slider,     1135.0f, row1);
    place (filter.slider,    948.0f, row2);

    modeLever->setBounds    (80, 580, 152, 64);
    modSwitch->setBounds    (Rectangle<int> (96, 96).withCentre ({ 282, 610 }));
    syncButton->setBounds   (345, 582, 78, 28);
    divisions->setBounds    (343, 616, 82, 46);
    voicingLever->setBounds (1088, 406, 110, 64);
    fuzzSwitch->setBounds   (Rectangle<int> (96, 96).withCentre ({ 1040, 610 }));
    orderLever->setBounds   (614, 586, 190, 44);
    presets.setBounds (845, 62, 372, 42);

    background = {};
}

void StompPanel::renderStatic()
{
    const float s = 2.0f;
    background = Image (Image::ARGB, designWidth * 2, designHeight * 2, true);
    Graphics g (background);
    g.addTransform (AffineTransform::scale (s));
    const auto b = getLocalBounds().toFloat();

    // Powder-coated enclosure
    g.setColour (Stomp::enclosure);
    g.fillRoundedRectangle (b, 28.0f);
    {
        Random rng (1973);
        for (int i = 0; i < 9000; ++i)
        {
            g.setColour ((rng.nextBool() ? Colours::white : Colours::black).withAlpha (0.035f));
            g.fillRect (rng.nextFloat() * b.getWidth(), rng.nextFloat() * b.getHeight(), 1.0f, 1.0f);
        }
    }
    g.setGradientFill (ColourGradient (Colours::white.withAlpha (0.05f), 0.0f, 0.0f, Colours::transparentWhite, 0.0f, b.getHeight() * 0.4f, false));
    g.fillRoundedRectangle (b, 28.0f);
    g.setColour (Colours::white.withAlpha (0.12f));
    g.drawRoundedRectangle (b.reduced (2.0f), 26.0f, 2.0f);
    g.setColour (Colours::black);
    g.drawRoundedRectangle (b.reduced (5.0f), 24.0f, 1.5f);

    for (auto [p, a] : { std::pair<Point<float>, float> { { 35.0f, 38.0f }, 0.5f }, { { 1265.0f, 38.0f }, 1.3f },
                         { { 35.0f, 686.0f }, 2.1f }, { { 1265.0f, 686.0f }, 0.9f } })
        drawScrew (g, p, 14.0f, a);

    // Top bar
    DropShadow (Colours::black.withAlpha (0.8f), 12, { 0, 3 }).drawForRectangle (g, topBar.toNearestInt());
    g.setGradientFill (ColourGradient (Colour (0xff1c1f26), 0.0f, topBar.getY(), Colour (0xff111318), 0.0f, topBar.getBottom(), false));
    g.fillRoundedRectangle (topBar, 10.0f);
    g.setColour (Colours::white.withAlpha (0.10f));
    g.drawRoundedRectangle (topBar.reduced (1.0f), 9.0f, 1.0f);
    g.setFont (Stomp::font (46.0f, true, 0.82f));
    g.setColour (Colours::black.withAlpha (0.6f));
    g.drawText ("DARK SIDE WORKSTATION", Rectangle<float> (86.0f, 56.0f, 700.0f, 56.0f).translated (0.0f, 2.0f), Justification::centredLeft, false);
    g.setColour (Colour (0xffe9e6de));
    g.drawText ("DARK SIDE WORKSTATION", Rectangle<float> (86.0f, 56.0f, 700.0f, 56.0f), Justification::centredLeft, false);

    // Prism graphic, behind the sub-panels' edges
    g.drawImage (renderPrism (prismArea, s), prismArea);

    drawSubPanel (g, leftPanel);
    drawSubPanel (g, rightPanel);

    g.setFont (Stomp::font (25.0f));
    g.setColour (Stomp::cyan);
    g.drawText ("MOD & TAPE DELAY", Rectangle<float> (leftPanel.getX() + 30.0f, 164.0f, 320.0f, 32.0f), Justification::centred, false);
    g.setColour (Stomp::amber);
    g.drawText ("1977 OP-AMP FUZZ", Rectangle<float> (rightPanel.getX() + 30.0f, 164.0f, 330.0f, 32.0f), Justification::centred, false);

    for (auto* k : { &level, &blend, &depth, &rate, &fuzzLevel, &fuzz, &filter })
    {
        const auto c = k->slider.getBounds().toFloat().getCentre();
        for (int i = 0; i <= 10; ++i)
        {
            const float a = knobStart + (knobEnd - knobStart) * (float) i / 10.0f;
            g.setColour (Colours::white.withAlpha (i == 5 ? 0.95f : 0.8f));
            g.drawLine (Line<float> (polar (c, a, 54.0f), polar (c, a, i == 5 ? 66.0f : 62.0f)), i == 5 ? 2.2f : 1.6f);
        }
        g.setColour (Stomp::legend);
        g.setFont (Stomp::font (19.0f));
        g.drawText (k->title, Rectangle<float> (140.0f, 22.0f).withCentre ({ c.x, c.y + 70.0f }), Justification::centred, false);
    }

    g.setFont (Stomp::font (18.0f));
    g.setColour (Stomp::legend);
    g.drawText ("MODE", Rectangle<float> (100.0f, 20.0f).withCentre ({ 104.0f, 566.0f }), Justification::centred, false);
    g.drawText ("DAW SYNC", Rectangle<float> (120.0f, 20.0f).withCentre ({ 384.0f, 566.0f }), Justification::centred, false);
    g.drawText ("MID", Rectangle<float> (100.0f, 20.0f).withCentre ({ 1110.0f, 392.0f }), Justification::centred, false);
    g.drawText ("ORDER", Rectangle<float> (100.0f, 20.0f).withCentre ({ 650.0f, 646.0f }), Justification::centred, false);
    drawPlaque (g, { 282.0f, 668.0f }, "MOD / DELAY");
    drawPlaque (g, { 1040.0f, 668.0f }, "FUZZ");
}

void StompPanel::paint (Graphics& g)
{
    if (background.isNull())
        renderStatic();
    g.drawImage (background, getLocalBounds().toFloat());

    // Small hints under the left knobs: what each one does in the current mode
    const char* hints[3][4] = {
        { "OUTPUT", "FLANGE \xe2\x86\x94 ROTARY", "INTENSITY", "SPEED" },
        { "ECHO LEVEL", "HEADS", "", "FEEDBACK" },
        { "OUTPUT", "VIBE \xe2\x86\x94 PHASE", "INTENSITY", "SPEED" } };
    const Knob* knobs[4] = { &level, &blend, &depth, &rate };
    g.setFont (Stomp::font (13.0f));
    for (int i = 0; i < 4; ++i)
    {
        const auto c = knobs[i]->slider.getBounds().toFloat().getCentre();
        const auto area = Rectangle<float> (170.0f, 16.0f).withCentre ({ c.x, c.y + 88.0f });
        String hint = String::fromUTF8 (hints[jlimit (0, 2, mode)][i]);
        if (mode == DarkSideEngine::tapeDelay && i == 2)
            hint = delayReadout;
        g.setColour (Stomp::cyan.withAlpha (0.8f));

        if (mode == DarkSideEngine::tapeDelay && i == 1)
        {
            // Head pattern: four lamps, lit for the heads that play
            const int mask = TapeEcho::headMask (DarkSideEngine::patternForBlend (param (ParamIDs::blend)));
            g.drawText (hint, area.withTrimmedRight (60.0f), Justification::centredRight, false);
            for (int h = 0; h < 4; ++h)
                drawLed (g, { area.getRight() - 52.0f + 13.0f * (float) h, area.getCentreY() }, 3.5f, Stomp::cyan, (mask >> h) & 1);
        }
        else
            g.drawText (hint, area, Justification::centred, false);
    }

    drawLed (g, modLed, 8.0f, Stomp::cyan, modSwitch->isOn());
    drawLed (g, fuzzLed, 8.0f, Stomp::amberLed, fuzzSwitch->isOn());
}

//==============================================================================
DarkSideEditor::DarkSideEditor (DarkSideProcessor& p)
    : AudioProcessorEditor (p), panel (p)
{
    addAndMakeVisible (panel);
    panel.setBounds (0, 0, StompPanel::designWidth, StompPanel::designHeight);

    setResizable (true, false);
    setResizeLimits (StompPanel::designWidth / 2, StompPanel::designHeight / 2, StompPanel::designWidth * 2, StompPanel::designHeight * 2);
    if (auto* c = getConstrainer())
        c->setFixedAspectRatio ((double) StompPanel::designWidth / (double) StompPanel::designHeight);
    setSize (StompPanel::designWidth * 8 / 10, StompPanel::designHeight * 8 / 10);
}

void DarkSideEditor::paint (Graphics& g)
{
    g.fillAll (Colours::black);
}

void DarkSideEditor::resized()
{
    panel.setTransform (AffineTransform::scale ((float) getWidth() / (float) StompPanel::designWidth));
}
