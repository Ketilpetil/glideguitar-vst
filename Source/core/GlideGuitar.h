#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include <atomic>
#include <array>
#include <vector>
#include <map>
#include "Effects.h"

namespace tr {

//==============================================================================
// GlideGuitar — MBV/Kevin Shields-inspirert effektkjede ("glide guitar" à la
// Loveless / Isn't Anything). Kjører som insert på et spor (tast K i GUI).
//
// Syv effektblokker, hver med av/på, wet/dry og utgangsnivå, som kan kobles i
// serie eller parallell i valgfri rekkefølge (signalflyt-matrise i GUI):
//   0 Fuzz     — myk, asymmetrisk diode-softclip + tone-tilt (fløyelsmyk)
//   1 BigMuff  — beinhard sovtech bigbuff: hard clip + mid-scoop tone
//   2 Glide    — pitch shifter med prestasjons-bend (±12 halvtoner), portamento
//                og to lett avstemte parallelle stemmer
//   3 RevRev   — reverse reverb: hale snus og spilles inn FØR tørrsignalet
//                (50 ms – 2 s buffer, tetthet, bloom)
//   4 Trem     — AM-tremolo/shimmer: sinus/firkant/harmonisk LFO 0.1–20 Hz
//                + langsom "pustende" shimmer-LFO
//   5 Vibrato  — pitchmodulasjon med periodisk + tilfeldig (wow/flutter),
//                stereo-detunet
//   6 Width    — stereobredde/Haas: M/S med kort forsinkelse + pitch på side
//
// Globale kontroller: inngangsgain, utgangsgain, myk limiter, global dry/wet.
// Tørrsti er latenskompensert (konstant latens uavhengig av hvilke blokker som er på).
//
// Realtidssikker: process() allokerer ikke, låser ikke og bruker kun forhånds-
// allokerte buffere. Testes headless i transformator_core_tests.
//==============================================================================
class GlideGuitar
{
public:
    enum Block { Fuzz = 0, BigMuff, Glide, RevRev, Trem, Vibrato, Width, NumBlocks };

    void prepareToPlay (double sampleRate, int maxBlockSize);
    void reset();
    // in-place på bufferet (start..start+n)
    void process (juce::AudioBuffer<float>& buffer, int start, int n);

    void setParam (const juce::String& id, double value);
    double getParam (const juce::String& id) const;
    std::map<juce::String, double> allParams() const;
    void setAllParams (const std::map<juce::String, double>& p);

    void setBlockOrder (const std::array<int, NumBlocks>& order);
    std::array<int, NumBlocks> blockOrder() const;
    void setBlockMode (int block, bool parallel); // false = serie

    bool preset (const juce::String& name); // "Glide Guitar", "Soon", "To Here Knows When", "Only Shallow", "Reverse Wash"
    static juce::StringArray presetNames();

    double latencySamples() const { return (double) latency; }

private:
    // --- pitch shifter (delay-linje, to kryssfadede lesere) ---
    struct PitchShifter
    {
        std::vector<float> buf;
        int writeIdx = 0;
        double dMin = 0.0, dMax = 0.0, sr = 44100.0, phase = 0.0;
        void prepare (double sr_, int maxBlock);
        void reset();
        float process (float x, double ratio); // ratio = ut/inn-frekvens
    };

    // --- vibrato (forsinkelsesmodulering) ---
    struct VibratoLine
    {
        std::vector<float> buf;
        int writeIdx = 0;
        double base = 0.0, sr = 44100.0, ph = 0.0;
        float rnd = 0.0f;
        void prepare (double sr_, int maxBlock);
        void reset();
        float process (float x, double rateHz, double depthCents, double wow, juce::Random& rng);
    };

    void runBlock (int block, juce::AudioBuffer<float>& buf, int start, int n);
    void fuzzBlock (juce::AudioBuffer<float>& buf, int start, int n);
    void muffBlock (juce::AudioBuffer<float>& buf, int start, int n);
    void glideBlock (juce::AudioBuffer<float>& buf, int start, int n);
    void revRevBlock (juce::AudioBuffer<float>& buf, int start, int n);
    void tremBlock (juce::AudioBuffer<float>& buf, int start, int n);
    void vibratoBlock (juce::AudioBuffer<float>& buf, int start, int n);
    void widthBlock (juce::AudioBuffer<float>& buf, int start, int n);

    double sr = 44100.0;
    int maxBlock = 256;
    int latency = 0; // samples — konstant, brukes til tørrsti-kompensasjon

    // globale
    std::atomic<double> inGainDb { 0.0 }, outGainDb { 0.0 }, dryWet { 1.0 }, limiterOn { 1.0 };
    // per blokk
    std::array<std::atomic<double>, NumBlocks> bOn { 0, 0, 0, 0, 0, 0, 0 };
    std::array<std::atomic<double>, NumBlocks> bWet { 1, 1, 1, 1, 1, 1, 1 };
    std::array<std::atomic<double>, NumBlocks> bOut { 1, 1, 1, 1, 1, 1, 1 };
    std::array<std::atomic<int>,   NumBlocks> bMode { 0, 0, 0, 0, 0, 0, 0 };   // 0=serie 1=parallell
    std::array<std::atomic<int>,   NumBlocks> bOrder { 0, 1, 2, 3, 4, 5, 6 };

    // blokk-parametre
    std::atomic<double> fuzzDrive { 0.5 }, fuzzTilt { 0.5 };
    std::atomic<double> muffGain { 0.6 }, muffTone { 0.5 };
    std::atomic<double> glideBend { 0.0 }, glideTime { 0.12 }, glideDetune { 6.0 };
    std::atomic<double> revLen { 0.5 }, revDensity { 0.6 }, revBloom { 0.5 };
    std::atomic<double> tremRate { 4.0 }, tremDepth { 0.5 }, tremWave { 0 }, shimRate { 0.15 }, shimDepth { 0.3 };
    std::atomic<double> vibDepth { 25.0 }, vibRate { 5.0 }, vibWow { 0.3 }, vibStereo { 0.7 };
    std::atomic<double> haasMs { 12.0 }, widthPitch { 4.0 }, widthAmt { 0.6 };

    // interne tilstander (kun lydtråd)
    juce::AudioBuffer<float> scratch { 2, 512 };
    std::vector<float> dryLine; int dryIdx = 0;             // latenskompensert tørrsti
    std::array<PitchShifter, 4> glideSh;                    // glide: 2 avstemte stemmer x 2 kanaler
    double curBend = 0.0;
    std::array<VibratoLine, 2> vib;                         // vibrato-blokk
    std::array<VibratoLine, 2> sideVib;                    // width: pitch på side-signalet
    std::array<std::vector<float>, 2> haas; int haasIdx = 0; // width: haas-forsinkelse per kanal
    // fuzz/muff filter-tilstander per kanal
    double fuzzLp[2] = { 0.0, 0.0 };
    Biquad muffNotch; BiquadState muffNs[2];
    // tremolo-LFO
    double tremPh = 0.0, shimPh = 0.0;
    // reverse reverb
    Reverb rev;
    std::vector<float> cap[2]; int capIdx = 0, curSeg = 0;
    std::vector<float> work[2]; int workIdx = 0; bool workPlaying = false;
    juce::Random rng;
};

} // namespace tr
