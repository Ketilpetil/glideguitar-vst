#include "GlideGuitarProcessor.h"
#include "GlideGuitarEditor.h"

namespace tr {

//==============================================================================
// Parameter-spesifikasjon — samme id-er og default-verdier som tr::GlideGuitar.
//==============================================================================
static const GlideParamSpec kSpecs[] = {
    // globale
    { "inGainDb",  "Input gain (dB)",   -24.0f, 24.0f,  0.0f, 0.5f, false },
    { "outGainDb", "Output gain (dB)",  -24.0f, 24.0f,  0.0f, 0.5f, false },
    { "dryWet",    "Dry/Wet",             0.0f,  1.0f,  1.0f, 0.01f, false },
    { "limiter",   "Limiter",             0.0f,  1.0f,  1.0f, 1.0f, true  },
    // blokk-styring: _on/_wet/_out/_mode + rekkefølge
    { "fuzz_on",    "Fuzz on",        0.0f, 1.0f, 0.0f, 1.0f, true  },
    { "fuzz_wet",   "Fuzz wet",       0.0f, 1.0f, 1.0f, 0.01f, false },
    { "fuzz_out",   "Fuzz out",       0.0f, 1.5f, 1.0f, 0.01f, false },
    { "fuzz_mode",  "Fuzz parallel",  0.0f, 1.0f, 0.0f, 1.0f, true  },
    { "muff_on",    "BigMuff on",     0.0f, 1.0f, 0.0f, 1.0f, true  },
    { "muff_wet",   "BigMuff wet",    0.0f, 1.0f, 1.0f, 0.01f, false },
    { "muff_out",   "BigMuff out",    0.0f, 1.5f, 1.0f, 0.01f, false },
    { "muff_mode",  "BigMuff parallel", 0.0f, 1.0f, 0.0f, 1.0f, true },
    { "glide_on",   "Glide on",       0.0f, 1.0f, 0.0f, 1.0f, true  },
    { "glide_wet",  "Glide wet",      0.0f, 1.0f, 1.0f, 0.01f, false },
    { "glide_out",  "Glide out",      0.0f, 1.5f, 1.0f, 0.01f, false },
    { "glide_mode", "Glide parallel", 0.0f, 1.0f, 0.0f, 1.0f, true  },
    { "revrev_on",  "Rev-Rev on",     0.0f, 1.0f, 0.0f, 1.0f, true  },
    { "revrev_wet", "Rev-Rev wet",    0.0f, 1.0f, 1.0f, 0.01f, false },
    { "revrev_out", "Rev-Rev out",    0.0f, 1.5f, 1.0f, 0.01f, false },
    { "revrev_mode","Rev-Rev parallel", 0.0f, 1.0f, 0.0f, 1.0f, true },
    { "trem_on",    "Trem on",        0.0f, 1.0f, 0.0f, 1.0f, true  },
    { "trem_wet",   "Trem wet",       0.0f, 1.0f, 1.0f, 0.01f, false },
    { "trem_out",   "Trem out",       0.0f, 1.5f, 1.0f, 0.01f, false },
    { "trem_mode",  "Trem parallel",  0.0f, 1.0f, 0.0f, 1.0f, true  },
    { "vibr_on",    "Vibrato on",     0.0f, 1.0f, 0.0f, 1.0f, true  },
    { "vibr_wet",   "Vibrato wet",    0.0f, 1.0f, 1.0f, 0.01f, false },
    { "vibr_out",   "Vibrato out",    0.0f, 1.5f, 1.0f, 0.01f, false },
    { "vibr_mode",  "Vibrato parallel", 0.0f, 1.0f, 0.0f, 1.0f, true },
    { "width_on",   "Width on",       0.0f, 1.0f, 0.0f, 1.0f, true  },
    { "width_wet",  "Width wet",      0.0f, 1.0f, 1.0f, 0.01f, false },
    { "width_out",  "Width out",      0.0f, 1.5f, 1.0f, 0.01f, false },
    { "width_mode", "Width parallel", 0.0f, 1.0f, 0.0f, 1.0f, true  },
    { "order_0", "Block order 1", 0.0f, 6.0f, 0.0f, 1.0f, false },
    { "order_1", "Block order 2", 0.0f, 6.0f, 1.0f, 1.0f, false },
    { "order_2", "Block order 3", 0.0f, 6.0f, 2.0f, 1.0f, false },
    { "order_3", "Block order 4", 0.0f, 6.0f, 3.0f, 1.0f, false },
    { "order_4", "Block order 5", 0.0f, 6.0f, 4.0f, 1.0f, false },
    { "order_5", "Block order 6", 0.0f, 6.0f, 5.0f, 1.0f, false },
    { "order_6", "Block order 7", 0.0f, 6.0f, 6.0f, 1.0f, false },
    // blokk-parametre
    { "fuzz_drive", "Fuzz drive",        0.0f,  1.0f, 0.5f, 0.01f, false },
    { "fuzz_tilt",  "Fuzz tilt",         0.0f,  1.0f, 0.5f, 0.01f, false },
    { "muff_gain",  "BigMuff gain",      0.0f,  1.0f, 0.6f, 0.01f, false },
    { "muff_tone",  "BigMuff tone",      0.0f,  1.0f, 0.5f, 0.01f, false },
    { "glide_bend", "Glide bend (st)", -12.0f, 12.0f, 0.0f, 0.01f, false },
    { "glide_time", "Glide time (s)",    0.005f, 2.0f, 0.12f, 0.005f, false },
    { "glide_detune", "Glide detune (c)", 0.0f, 24.0f, 6.0f, 0.1f, false },
    { "rev_len",    "Rev-Rev length (s)",  0.05f, 2.0f, 0.5f, 0.01f, false },
    { "rev_density","Rev-Rev density",     0.0f,  1.0f, 0.6f, 0.01f, false },
    { "rev_bloom",  "Rev-Rev bloom",       0.0f,  1.0f, 0.5f, 0.01f, false },
    { "trem_rate",  "Trem rate (Hz)",      0.1f, 20.0f, 4.0f, 0.01f, false },
    { "trem_depth", "Trem depth",          0.0f,  1.0f, 0.5f, 0.01f, false },
    { "trem_wave",  "Trem wave (0-2)",     0.0f,  2.0f, 0.0f, 1.0f, false },
    { "trem_shimRate",  "Shimmer rate (Hz)", 0.05f, 2.0f, 0.15f, 0.01f, false },
    { "trem_shimDepth", "Shimmer depth",     0.0f,  1.0f, 0.3f, 0.01f, false },
    { "vib_depth",  "Vibrato depth (c)",   0.0f, 100.0f, 25.0f, 0.5f, false },
    { "vib_rate",   "Vibrato rate (Hz)",   0.1f, 20.0f, 5.0f, 0.01f, false },
    { "vib_wow",    "Vibrato wow/flutter", 0.0f,  1.0f, 0.3f, 0.01f, false },
    { "vib_stereo", "Vibrato stereo",      0.0f,  1.0f, 0.7f, 0.01f, false },
    { "width_haas", "Width Haas (ms)",     0.0f, 40.0f, 12.0f, 0.1f, false },
    { "width_pitch","Width side pitch (c)", 0.0f, 24.0f, 4.0f, 0.1f, false },
    { "width_amt",  "Width amount",        0.0f,  1.0f, 0.6f, 0.01f, false },
};

const GlideParamSpec* GlideGuitarVstAudioProcessor::specs() { return kSpecs; }
int GlideGuitarVstAudioProcessor::numSpecs() { return (int) (sizeof (kSpecs) / sizeof (kSpecs[0])); }

//==============================================================================
juce::AudioProcessorValueTreeState::ParameterLayout GlideGuitarVstAudioProcessor::makeLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    for (int i = 0; i < numSpecs(); ++i)
    {
        const auto& s = kSpecs[(size_t) i];
        if (s.isBool)
            layout.add (std::make_unique<juce::AudioParameterBool> (
                juce::ParameterID { s.id, 1 }, s.name, s.def > 0.5f));
        else
            layout.add (std::make_unique<juce::AudioParameterFloat> (
                juce::ParameterID { s.id, 1 }, s.name,
                juce::NormalisableRange<float> (s.lo, s.hi, s.step), s.def));
    }
    return layout;
}

//==============================================================================
GlideGuitarVstAudioProcessor::GlideGuitarVstAudioProcessor()
    : juce::AudioProcessor (BusesProperties()
                            .withInput  ("In",  juce::AudioChannelSet::stereo(), true)
                            .withOutput ("Out", juce::AudioChannelSet::stereo(), true)),
      apvts (std::make_unique<juce::AudioProcessorValueTreeState> (*this, nullptr, "PARAMS", makeLayout()))
{
    applyPresetToApvts (0); // "Glide Guitar" — ellers er alle blokker AV ved første åpning
}

GlideGuitarVstAudioProcessor::~GlideGuitarVstAudioProcessor() = default;

//==============================================================================
float GlideGuitarVstAudioProcessor::param (const juce::String& id) const noexcept
{
    if (auto* v = apvts->getRawParameterValue (id))
        return v->load (std::memory_order_relaxed);
    return 0.0f;
}

bool GlideGuitarVstAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto& in  = layouts.getMainInputChannelSet();
    const auto& out = layouts.getMainOutputChannelSet();
    if (out.isDisabled() || in != out)
        return false;
    return in == juce::AudioChannelSet::mono() || in == juce::AudioChannelSet::stereo();
}

void GlideGuitarVstAudioProcessor::prepareToPlay (double sr, int maxBlock)
{
    gg.prepareToPlay (sr, maxBlock);
    setLatencySamples ((int) gg.latencySamples());
    pushParamsToCore();
}

void GlideGuitarVstAudioProcessor::releaseResources()
{
    gg.reset();
}

//==============================================================================
void GlideGuitarVstAudioProcessor::pushParamsToCore()
{
    for (int i = 0; i < numSpecs(); ++i)
        gg.setParam (kSpecs[(size_t) i].id, param (kSpecs[(size_t) i].id));
}

void GlideGuitarVstAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();
    if (n <= 0 || buffer.getNumChannels() <= 0)
        return;

    pushParamsToCore();
    gg.process (buffer, 0, n); // in-place, samme kjerne som i DAW-en
}

//==============================================================================
int GlideGuitarVstAudioProcessor::getNumPrograms()
{
    return (int) GlideGuitar::presetNames().size();
}

int GlideGuitarVstAudioProcessor::getCurrentProgram()
{
    return currentProgram.load();
}

const juce::String GlideGuitarVstAudioProcessor::getProgramName (int index)
{
    const auto names = GlideGuitar::presetNames();
    if (index >= 0 && index < (int) names.size())
        return names[(size_t) index];
    return {};
}

void GlideGuitarVstAudioProcessor::setCurrentProgram (int index)
{
    if (index < 0 || index >= getNumPrograms())
        return;
    currentProgram.store (index);
    applyPresetToApvts (index);
}

void GlideGuitarVstAudioProcessor::applyPresetToApvts (int index)
{
    const auto name = getProgramName (index);
    if (! gg.preset (name))
        return;
    // speil preset inn i APVTS så host/GUI ser samme verdier
    for (const auto& [id, v] : gg.allParams())
        if (auto* p = apvts->getParameter (id))
            p->setValueNotifyingHost (p->convertTo0to1 ((float) v));
    pushParamsToCore();
}

//==============================================================================
juce::AudioProcessorEditor* GlideGuitarVstAudioProcessor::createEditor()
{
    return new GlideGuitarEditor (*this);
}

void GlideGuitarVstAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    if (auto xml = apvts->copyState().createXml())
        copyXmlToBinary (*xml, destData);
}

void GlideGuitarVstAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        apvts->replaceState (juce::ValueTree::fromXml (*xml));
    pushParamsToCore();
}

} // namespace tr

//==============================================================================
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new tr::GlideGuitarVstAudioProcessor();
}
