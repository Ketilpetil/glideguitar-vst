#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "GlideGuitarProcessor.h"

namespace tr {

//==============================================================================
// GlideGuitarEditor — spesialtilpasset GUI:
//  - Bakgrunn: generert, uskarp psykedelisk bilde i MBV/Loveless-palett
//    (rosa/rød/krem på mørk vinrød) — samme mørke tema som Transformator
//    (TrTheme: bgDeep/panel/amber) med sakte drivende glød.
//  - Øverst: tittel + preset (program)-velger.
//  - Global rekke: inngang/utgang, dry/wet, limiter.
//  - Sju blokk-paneler (FUZZ..WIDTH) med av/på, wet, ut, parallell og
//    blokk-parametre, samt rekkefølge-strip.
//==============================================================================
class GlideGuitarEditor : public juce::AudioProcessorEditor,
                          private juce::Timer
{
public:
    explicit GlideGuitarEditor (GlideGuitarVstAudioProcessor& p);
    ~GlideGuitarEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    static juce::Image makePsychedelicBackground (int w, int h);

    GlideGuitarVstAudioProcessor& proc;
    juce::Image bgImage;
    float glowPhase = 0.0f;

    juce::Label title { {}, "GLIDEGUITAR" };
    juce::ComboBox presetBox;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> presetAttachment;

    // globale kontroller
    juce::Slider inGain, outGain, dryWet;
    juce::ToggleButton limiterBtn { "LIMITER" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> inGainA, outGainA, dryWetA;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> limiterA;
    juce::Label inGainL { {}, "IN dB" }, outGainL { {}, "OUT dB" }, dryWetL { {}, "DRY/WET" };

    struct BlockPanel : juce::Component
    {
        juce::Label name;
        juce::ToggleButton bigOn { "ON" };   // stor knapp nederst — av/på + indikator
        juce::ToggleButton parBtn { "PAR" }; // liten knapp oppe — parallell/serie
        juce::TextButton leftBtn { "<" }, rightBtn { ">" };
        std::vector<std::unique_ptr<juce::Slider>> sliders;
        std::vector<std::unique_ptr<juce::Label>> sliderLabels;
        std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>> sliderA;
        std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> onA, parA;
        void layout (int y, int h);
    };
    std::array<BlockPanel, (size_t) GlideGuitar::NumBlocks> blocks;

    // rekkefølge: visuell kjede (chips) nederst + < > knapper i hver blokk
    struct OrderStrip : juce::Component
    {
        GlideGuitarVstAudioProcessor* proc = nullptr;
        void paint (juce::Graphics& g) override;
    };
    OrderStrip orderStrip;
    void moveBlock (int block, int dir); // dir = -1 / +1 i rekkefølgen
    void layoutBlocks (juce::Rectangle<int> area); // posisjoner panelene etter rekkefølge

    void buildBlockPanel (BlockPanel& bp, int block, const std::vector<std::pair<const char*, const char*>>& params);

    juce::SharedResourcePointer<struct GlideGuitarLaf>laf;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (GlideGuitarEditor)
};

} // namespace tr
