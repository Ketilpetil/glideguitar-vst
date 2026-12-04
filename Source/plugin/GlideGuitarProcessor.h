#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "../core/GlideGuitar.h"

namespace tr {

//==============================================================================
struct GlideParamSpec
{
    const char* id;
    const char* name;
    float lo, hi, def, step;
    bool isBool;
};

//==============================================================================
// GlideGuitarVstAudioProcessor — VST3/AU/Standalone-plugin av Transformators
// GlideGuitar-effekt (samme tr::GlideGuitar-kjerne som i DAW-en, tast K).
//
//  - Alle GlideGuitar-parametre er host-automaterbare VST3-parametre med samme
//    id-er som core-klassen (inGainDb, fuzz_drive, glide_bend, ... blokk
//    _on/_wet/_out/_mode, order_0..6).
//  - 5 programmer = core-presetsene (Glide Guitar, Soon, To Here Knows When,
//    Only Shallow, Reverse Wash).
//  - Latens rapporteres til host (konstant, tørrsti er latenskompensert).
//  - Editor er JUCE GenericAudioProcessorEditor (alle parametre synlige).
//==============================================================================
class GlideGuitarVstAudioProcessor : public juce::AudioProcessor
{
public:
    GlideGuitarVstAudioProcessor();
    ~GlideGuitarVstAudioProcessor() override;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "GlideGuitar"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 2.0; }

    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    float param (const juce::String& id) const noexcept;
    bool paramBool (const juce::String& id) const noexcept { return param (id) > 0.5f; }

    std::unique_ptr<juce::AudioProcessorValueTreeState> apvts;
    GlideGuitar gg; // samme DSP-kjerne som i DAW-en

private:
    static const GlideParamSpec* specs();
    static int numSpecs();
    static juce::AudioProcessorValueTreeState::ParameterLayout makeLayout();
    void pushParamsToCore();          // APVTS -> gg (kalles hver blokk)
    void applyPresetToApvts (int index);

    std::atomic<int> currentProgram { 0 };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (GlideGuitarVstAudioProcessor)
};

} // namespace tr
