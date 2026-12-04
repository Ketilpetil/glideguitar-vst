#include "GlideGuitarEditor.h"
#include <cmath>

namespace tr {

//==============================================================================
// Palett: Transformator-tema (TrTheme) + MBV/Loveless-rosa.
//==============================================================================
static const juce::Colour cBgDeep   (0xff14171b);
static const juce::Colour cPanel    (0xff2f363c);
static const juce::Colour cPanelAlt (0xff3b434d);
static const juce::Colour cLine     (0xff4d5661);
static const juce::Colour cText     (0xffdcd8c8);
static const juce::Colour cTextDim  (0xff8e939c);
static const juce::Colour cAmber    (0xffd9962e);
static const juce::Colour cAmberHot (0xffffb347);
static const juce::Colour cBrick    (0xffb0532f);
static const juce::Colour cLovelessPink  (0xffff5fa2);
static const juce::Colour cLovelessRed   (0xffc81e3a);
static const juce::Colour cCream    (0xffffe9d6);

//==============================================================================
struct GlideGuitarLaf : juce::LookAndFeel_V4
{
    void drawLinearSlider (juce::Graphics& g, int x, int y, int w, int h,
                           float pos, float, float, juce::Slider::SliderStyle style,
                           juce::Slider& s) override
    {
        auto bounds = juce::Rectangle<int> (x, y, w, h).toFloat();
        if (style == juce::Slider::LinearHorizontal)
        {
            auto track = bounds.reduced (2.0f, h * 0.35f);
            g.setColour (cPanelAlt.withAlpha (0.85f));
            g.fillRoundedRectangle (track, 3.0f);
            auto fill = track.removeFromLeft (juce::jlimit (0.0f, track.getWidth(), pos - x - 2.0f));
            g.setColour (cLovelessPink);
            if (fill.getWidth() > 0.5f)
                g.fillRoundedRectangle (fill, 3.0f);
            g.setColour (cCream);
            g.fillEllipse (juce::Rectangle<float> (8.0f, 8.0f).withCentre ({ pos, y + h * 0.5f }));
        }
        else if (style == juce::Slider::LinearVertical)
        {
            auto track = bounds.reduced (w * 0.32f, 2.0f);
            g.setColour (cPanelAlt.withAlpha (0.85f));
            g.fillRoundedRectangle (track, 3.0f);
            auto fill = track.removeFromBottom (juce::jlimit (0.0f, track.getHeight(), y + h - 2.0f - pos));
            g.setColour (cAmberHot);
            if (fill.getHeight() > 0.5f)
                g.fillRoundedRectangle (fill, 3.0f);
            g.setColour (cCream);
            g.fillEllipse (juce::Rectangle<float> (8.0f, 8.0f).withCentre ({ x + w * 0.5f, pos }));
        }
    }



    // Jazzmaster-aktig knob: kremhvit rund knott med mørk kant + indikatorstrek,
    // amber bue viser verdi
    void drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h,
                           float posProportional, float startAngle, float endAngle,
                           juce::Slider& s) override
    {
        auto bounds = juce::Rectangle<int> (x, y, w, h).toFloat().reduced (2.0f);
        const float radius = juce::jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f;
        auto centre = bounds.getCentre();
        // verdi-bue
        g.setColour (cLovelessPink.withAlpha (0.9f));
        juce::Path arc;
        arc.addCentredArc (centre.x, centre.y, radius, radius, 0.0f,
                           startAngle, startAngle + (endAngle - startAngle) * posProportional, true);
        g.strokePath (arc, juce::PathStrokeType (2.0f));
        // knott
        auto knob = juce::Rectangle<float> (radius * 2.0f, radius * 2.0f).withCentre (centre);
        g.setColour (cPanelAlt);
        g.fillEllipse (knob);
        g.setColour (cCream);
        g.fillEllipse (knob.reduced (radius * 0.22f));
        g.setColour (cLine);
        g.drawEllipse (knob, 1.0f);
        // indikatorstrek
        const float angle = startAngle + (endAngle - startAngle) * posProportional;
        juce::Point<float> tip (centre.x + std::sin (angle) * radius * 0.78f,
                                centre.y - std::cos (angle) * radius * 0.78f);
        g.setColour (cBrick);
        g.drawLine (centre.x, centre.y, tip.x, tip.y, 2.0f);
        s.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    }

    void drawToggleButton (juce::Graphics& g, juce::ToggleButton& b, bool hover, bool down) override
    {
        auto r = b.getLocalBounds().toFloat().reduced (1.0f);
        const bool on = b.getToggleState();
        g.setColour (on ? cLovelessRed : cPanelAlt);
        g.fillRoundedRectangle (r, 4.0f);
        g.setColour (on ? cLovelessPink : cLine);
        g.drawRoundedRectangle (r, 4.0f, 1.0f);
        g.setColour (on ? cCream : (hover ? cText : cTextDim));
        g.setFont (juce::Font (juce::FontOptions (juce::jmin (14.0f, r.getHeight() * 0.38f)).withStyle ("Bold")));
        g.drawText (b.getButtonText(), r, juce::Justification::centred);
    }

    void drawComboBox (juce::Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox& cb) override
    {
        auto r = juce::Rectangle<int> (0, 0, w, h).toFloat();
        g.setColour (cPanelAlt);
        g.fillRoundedRectangle (r, 4.0f);
        g.setColour (cAmber);
        g.drawRoundedRectangle (r, 4.0f, 1.0f);
        // teksten tegnes av ComboBox sin interne Label — ikke tegn den her også
    }

    juce::Font getLabelFont (juce::Label&) override { return juce::Font (juce::FontOptions (10.0f)); }
    juce::Font getComboBoxFont (juce::ComboBox&) override { return juce::Font (juce::FontOptions (11.0f)); }
    juce::Font getSliderPopupFont (juce::Slider&) override { return juce::Font (juce::FontOptions (11.0f)); }
};

//==============================================================================
// Generer et uskarpt, psykedelisk bakgrunnsbilde (Loveless-aktig):
// små radielle gradienter i rosa/rød/krem/amber på mørk vin, tegnet på et
// lite bilde og skalert opp med interpolering -> myk/utydelig.
//==============================================================================
juce::Image GlideGuitarEditor::makePsychedelicBackground (int w, int h)
{
    juce::Image small (juce::Image::ARGB, 220, 140, true);
    {
        juce::Graphics g (small);
        juce::ColourGradient grad (juce::Colour (0xff1a0b12), 0.0f, 0.0f,
                                    juce::Colour (0xff3d0f1e), 0.0f, (float) small.getHeight(), false);
        g.setGradientFill (grad);
        g.fillAll();

        juce::Random rng (1988); // fast seed — samme «cover» hver gang
        const juce::Colour blobs[] = { cLovelessPink, cLovelessRed, cCream, cAmber,
                                       juce::Colour (0xff7a1fa2), cLovelessPink, juce::Colour (0xffff2e88) };
        for (int i = 0; i < 44; ++i)
        {
            const float cx = rng.nextFloat() * small.getWidth();
            const float cy = rng.nextFloat() * small.getHeight();
            const float r = 14.0f + rng.nextFloat() * 80.0f;
            const juce::Colour c = blobs[(size_t) rng.nextInt (7)].withAlpha (0.20f + rng.nextFloat() * 0.30f);
            juce::ColourGradient rg (c, cx, cy, juce::Colour::fromRGBA (0, 0, 0, 0), cx + r, cy, true);
            g.setGradientFill (rg);
            g.fillEllipse (cx - r, cy - r, r * 2.0f, r * 2.0f);
        }
    }
    juce::Image big (juce::Image::ARGB, w, h, true);
    juce::Graphics g (big);
    g.drawImage (small, 0, 0, w, h, 0, 0, small.getWidth(), small.getHeight(), false);
    // ekstra mykhet: tegn på nytt med litt større skala og lav alpha
    g.setOpacity (0.55f);
    g.drawImage (small, -w * 0.06f, -h * 0.06f, w * 1.12f, h * 1.12f, 0, 0, small.getWidth(), small.getHeight(), false);
    return big;
}

//==============================================================================
GlideGuitarEditor::GlideGuitarEditor (GlideGuitarVstAudioProcessor& p)
    : juce::AudioProcessorEditor (&p), proc (p)
{
    setLookAndFeel (laf);
    bgImage = makePsychedelicBackground (getWidth(), getHeight());

    title.setColour (juce::Label::textColourId, cCream);
    title.setFont (juce::Font (juce::FontOptions (26.0f).withStyle ("Bold")));
    title.setJustificationType (juce::Justification::centredLeft);
    addAndMakeVisible (title);

    presetBox.setLookAndFeel (laf);
    presetBox.setColour (juce::ComboBox::textColourId, cText);
    for (int i = 0; i < proc.getNumPrograms(); ++i)
        presetBox.addItem (proc.getProgramName (i), i + 1);
    presetBox.setSelectedId (proc.getCurrentProgram() + 1, juce::dontSendNotification);
    presetBox.onChange = [this] { proc.setCurrentProgram (presetBox.getSelectedId() - 1); };
    addAndMakeVisible (presetBox);

    auto mkSlider = [this] (juce::Slider& s, const juce::String& id, const juce::String& suffix)
    {
        s.setLookAndFeel (laf);
        s.setSliderStyle (juce::Slider::LinearHorizontal);
        s.setTextBoxStyle (juce::Slider::TextBoxRight, false, 52, 16);
        s.setColour (juce::Slider::textBoxTextColourId, cText);
        s.setColour (juce::Slider::textBoxBackgroundColourId, cPanelAlt);
        s.setColour (juce::Slider::textBoxOutlineColourId, cLine);
        s.setTextValueSuffix (suffix);
        addAndMakeVisible (s);
        return std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (*proc.apvts, id, s);
    };
    inGainA  = mkSlider (inGain,  "inGainDb",  " dB");
    outGainA = mkSlider (outGain, "outGainDb", " dB");
    dryWetA  = mkSlider (dryWet,  "dryWet",    "");
    for (auto* l : { &inGainL, &outGainL, &dryWetL })
    {
        l->setColour (juce::Label::textColourId, cTextDim);
        l->setFont (juce::Font (juce::FontOptions (9.0f)));
        addAndMakeVisible (*l);
    }
    limiterBtn.setLookAndFeel (laf);
    limiterBtn.setColour (juce::ToggleButton::textColourId, cTextDim);
    addAndMakeVisible (limiterBtn);
    limiterA = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (*proc.apvts, "limiter", limiterBtn);

    // blokk-paneler
    buildBlockPanel (blocks[GlideGuitar::Fuzz],    GlideGuitar::Fuzz,    { { "fuzz_drive", "DRV" }, { "fuzz_tilt", "TLT" } });
    buildBlockPanel (blocks[GlideGuitar::BigMuff], GlideGuitar::BigMuff, { { "muff_gain", "GN" }, { "muff_tone", "TON" } });
    buildBlockPanel (blocks[GlideGuitar::Glide],   GlideGuitar::Glide,   { { "glide_bend", "BEND" }, { "glide_time", "TIME" }, { "glide_detune", "DET" } });
    buildBlockPanel (blocks[GlideGuitar::RevRev],  GlideGuitar::RevRev,  { { "rev_len", "LEN" }, { "rev_density", "DNS" }, { "rev_bloom", "BLM" } });
    buildBlockPanel (blocks[GlideGuitar::Trem],    GlideGuitar::Trem,    { { "trem_rate", "RAT" }, { "trem_depth", "DEP" }, { "trem_wave", "WAV" }, { "trem_shimRate", "SDP" }, { "trem_shimDepth", "SDP" } });
    buildBlockPanel (blocks[GlideGuitar::Vibrato], GlideGuitar::Vibrato, { { "vib_depth", "DEP" }, { "vib_rate", "RAT" }, { "vib_wow", "WOW" }, { "vib_stereo", "ST" } });
    buildBlockPanel (blocks[GlideGuitar::Width],   GlideGuitar::Width,   { { "width_haas", "HAS" }, { "width_pitch", "PIT" }, { "width_amt", "AMT" } });
    for (auto& b : blocks)
        addAndMakeVisible (b);

    setSize (1000, 660); // til slutt — ellers fyrer resized() før kontrollene finnes
    startTimerHz (12);
}

GlideGuitarEditor::~GlideGuitarEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
    presetBox.setLookAndFeel (nullptr);
    limiterBtn.setLookAndFeel (nullptr);
    inGain.setLookAndFeel (nullptr); outGain.setLookAndFeel (nullptr); dryWet.setLookAndFeel (nullptr);
}

//==============================================================================
void GlideGuitarEditor::buildBlockPanel (BlockPanel& bp, int block, const std::vector<std::pair<const char*, const char*>>& params)
{
    static const char* names[] = { "FUZZ", "BIGMUFF", "GLIDE", "REV-REV", "TREM", "VIBRATO", "WIDTH" };
    static const char* ids[]   = { "fuzz", "muff", "glide", "revrev", "trem", "vibr", "width" };

    bp.nameBtn.setButtonText (names[block]);
    bp.nameBtn.setLookAndFeel (laf);
    bp.nameBtn.setClickingTogglesState (true);
    bp.addAndMakeVisible (bp.nameBtn);
    bp.onA = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (*proc.apvts, juce::String (ids[block]) + "_on", bp.nameBtn);

    bp.parBtn.setButtonText ("PAR");
    bp.parBtn.setLookAndFeel (laf);
    bp.addAndMakeVisible (bp.parBtn);
    bp.parA = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (*proc.apvts, juce::String (ids[block]) + "_mode", bp.parBtn);

    // rekkefølge: < > flytter blokken i kjeden
    for (auto* b : { &bp.leftBtn, &bp.rightBtn })
    {
        b->setLookAndFeel (laf);
        b->setColour (juce::TextButton::buttonColourId, cPanelAlt);
        b->setColour (juce::TextButton::textColourOffId, cText);
        bp.addAndMakeVisible (*b);
    }
    const int blk = block;
    bp.leftBtn.onClick  = [this, blk] { moveBlock (blk, -1); };
    bp.rightBtn.onClick = [this, blk] { moveBlock (blk, +1); };

    auto wet = std::make_unique<juce::Slider>();
    wet->setSliderStyle (juce::Slider::RotaryVerticalDrag); wet->setLookAndFeel (laf); wet->setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    bp.sliders.push_back (std::move (wet));
    bp.sliderLabels.push_back (std::make_unique<juce::Label> ("", "WET"));
    bp.sliderA.push_back (std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (*proc.apvts, juce::String (ids[block]) + "_wet", *bp.sliders.back()));

    auto out = std::make_unique<juce::Slider>();
    out->setSliderStyle (juce::Slider::RotaryVerticalDrag); out->setLookAndFeel (laf); out->setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    bp.sliders.push_back (std::move (out));
    bp.sliderLabels.push_back (std::make_unique<juce::Label> ("", "OUT"));
    bp.sliderA.push_back (std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (*proc.apvts, juce::String (ids[block]) + "_out", *bp.sliders.back()));

    for (const auto& [id, label] : params)
    {
        auto s = std::make_unique<juce::Slider>();
        s->setSliderStyle (juce::Slider::RotaryVerticalDrag); s->setLookAndFeel (laf); s->setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        bp.sliders.push_back (std::move (s));
        auto l = std::make_unique<juce::Label> ("", label);
        l->setColour (juce::Label::textColourId, cTextDim);
        l->setFont (juce::Font (juce::FontOptions (8.0f)));
        l->setJustificationType (juce::Justification::centred);
        bp.sliderLabels.push_back (std::move (l));
        bp.sliderA.push_back (std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (*proc.apvts, id, *bp.sliders.back()));
    }
    for (auto& s : bp.sliders) bp.addAndMakeVisible (*s);
    for (auto& l : bp.sliderLabels) bp.addAndMakeVisible (*l);
}

void GlideGuitarEditor::BlockPanel::layout (int y, int h)
{
    auto r = juce::Rectangle<int> (0, y, getWidth(), h);
    nameBtn.setBounds (r.removeFromTop (24)); // navnet = stor ON-knapp øverst
    auto parRow = r.removeFromTop (20);
    parBtn.setBounds (parRow.reduced (8, 2)); // PAR
    auto nav = r.removeFromTop (18); // < > for rekkefølge
    leftBtn.setBounds (nav.removeFromLeft (nav.getWidth() / 2).reduced (1));
    rightBtn.setBounds (nav.reduced (1));
    // knobs i 2-kolonners rutenett, etikett under hver
    const int n = (int) sliders.size();
    const int cols = 2, rows = (n + cols - 1) / cols;
    const int cellW = r.getWidth() / cols, cellH = r.getHeight() / juce::jmax (1, rows);
    for (int i = 0; i < n; ++i)
    {
        const int cx = (i % cols) * cellW, cy = (i / cols) * cellH;
        auto cell = juce::Rectangle<int> (cx, cy, cellW, cellH);
        sliderLabels[(size_t) i]->setBounds (cell.removeFromBottom (11));
        // knob øverst i cellen, rett over etiketten — ikke sentrert i hele raden
        const int side = juce::jmin (cell.getWidth(), cell.getHeight()) - 2;
        sliders[(size_t) i]->setBounds (juce::Rectangle<int> (cell.getX() + (cell.getWidth() - side) / 2,
                                                              cell.getY(), side, side));
    }
}

//==============================================================================
void GlideGuitarEditor::paint (juce::Graphics& g)
{
    g.drawImage (bgImage, getLocalBounds().toFloat());

    // mørkt, gjennomsiktig lag for lesbarhet (Transformator-panel-følelse)
    g.setColour (cBgDeep.withAlpha (0.52f)); // litt mer psykedelisk synlig
    g.fillRect (getLocalBounds());

    // drivende psykedelisk glød (myk rosa/krem, sakte bevegelse)
    const float w = (float) getWidth(), h = (float) getHeight();
    juce::ColourGradient g1 (cLovelessPink.withAlpha (0.16f), w * (0.5f + 0.3f * std::sin (glowPhase * 0.7f)), h * 0.35f,
                             juce::Colour::fromRGBA (0, 0, 0, 0), w * (0.8f + 0.2f * std::cos (glowPhase * 0.5f)), h * 0.4f, true);
    g.setGradientFill (g1);
    g.fillAll();
    juce::ColourGradient g2 (cCream.withAlpha (0.10f), w * (0.3f + 0.25f * std::cos (glowPhase * 0.4f)), h * 0.8f,
                             juce::Colour::fromRGBA (0, 0, 0, 0), w * 0.6f, h * 0.7f, true);
    g.setGradientFill (g2);
    g.fillAll();
    // tredje, kraftigere magenta-glød som driver motsatt vei
    juce::ColourGradient g3 (juce::Colour (0xffff2e88).withAlpha (0.12f), w * (0.7f - 0.2f * std::sin (glowPhase * 0.6f)), h * 0.15f,
                             juce::Colour::fromRGBA (0, 0, 0, 0), w * (0.4f + 0.2f * std::sin (glowPhase * 0.45f)), h * 0.55f, true);
    g.setGradientFill (g3);
    g.fillAll();

    // tittel-teksten tegnes kun av title-Labelen (ikke tegn den dobbelt her)

    // panelrammer rundt blokkene
    g.setColour (cLine.withAlpha (0.5f));
    auto r = getLocalBounds().reduced (8);
    r.removeFromTop (64); // header
    // (rekkefølge-stripen er fjernet — panelene viser rekkefølgen)
    for (int i = 0; i < GlideGuitar::NumBlocks; ++i)
    {
        auto b = blocks[(size_t) i].getBounds();
        g.drawRoundedRectangle (b.toFloat().reduced (2.0f), 6.0f, 1.0f);
    }
}

void GlideGuitarEditor::resized()
{
    if (blocks[0].getNumChildComponents() == 0)
        return; // kalles fra setSize() i konstruktøren før kontrollene er bygget
    bgImage = makePsychedelicBackground (getWidth(), getHeight());
    auto r = getLocalBounds().reduced (8);
    auto header = r.removeFromTop (56);
    title.setBounds (header.removeFromLeft (260).reduced (4));
    presetBox.setBounds (header.removeFromRight (200).reduced (12, 14));

    auto global = r.removeFromTop (52);
    const int gw = global.getWidth() / 4;
    auto c1 = global.removeFromLeft (gw); inGainL.setBounds (c1.removeFromTop (12)); inGain.setBounds (c1.reduced (2, 0));
    auto c2 = global.removeFromLeft (gw); outGainL.setBounds (c2.removeFromTop (12)); outGain.setBounds (c2.reduced (2, 0));
    auto c3 = global.removeFromLeft (gw); dryWetL.setBounds (c3.removeFromTop (12)); dryWet.setBounds (c3.reduced (2, 0));
    auto c4 = global.removeFromLeft (gw); limiterBtn.setBounds (c4.reduced (gw * 0.25f, 12));

    layoutBlocks (r); // hele resten går til blokk-panelene (rekkefølge-stripen er fjernet)
}

//==============================================================================
void GlideGuitarEditor::layoutBlocks (juce::Rectangle<int> area)
{
    std::array<int, (size_t) GlideGuitar::NumBlocks> ord;
    for (int i = 0; i < GlideGuitar::NumBlocks; ++i)
        ord[(size_t) i] = (int) proc.param ("order_" + juce::String (i));
    const int bw = area.getWidth() / GlideGuitar::NumBlocks;
    auto r = area;
    for (int pos = 0; pos < GlideGuitar::NumBlocks; ++pos)
    {
        auto& b = blocks[(size_t) ord[(size_t) pos]]; // panel følger rekkefølgen
        b.setBounds (r.removeFromLeft (bw).reduced (3));
        b.layout (0, b.getHeight());
    }
}

void GlideGuitarEditor::timerCallback()
{
    glowPhase += 0.06f; // sakte «drømmende» bevegelse i gløden
    // synkroniser preset-boks hvis host byttet program
    const int cur = proc.getCurrentProgram();
    if (presetBox.getSelectedId() != cur + 1)
        presetBox.setSelectedId (cur + 1, juce::dontSendNotification);
    repaint();
}

//==============================================================================
void GlideGuitarEditor::moveBlock (int block, int dir)
{
    std::array<int, (size_t) GlideGuitar::NumBlocks> ord;
    for (int i = 0; i < GlideGuitar::NumBlocks; ++i)
        ord[(size_t) i] = (int) proc.param ("order_" + juce::String (i));
    int pos = -1;
    for (int i = 0; i < GlideGuitar::NumBlocks; ++i)
        if (ord[(size_t) i] == block) { pos = i; break; }
    const int q = pos + dir;
    if (pos < 0 || q < 0 || q >= GlideGuitar::NumBlocks)
        return;
    std::swap (ord[(size_t) pos], ord[(size_t) q]);
    for (int i = 0; i < GlideGuitar::NumBlocks; ++i)
        if (auto* p = proc.apvts->getParameter ("order_" + juce::String (i)))
            p->setValueNotifyingHost (p->convertTo0to1 ((float) ord[(size_t) i]));
    // hele modulen flyttes — paneler med faderne følger rekkefølgen
    auto area = getLocalBounds().reduced (8);
    area.removeFromTop (64 + 52);
    layoutBlocks (area);
    repaint();
}

//==============================================================================
} // namespace tr
