#include "GlideGuitar.h"
#include <cmath>
#include <algorithm>

namespace tr {

static constexpr double kPi = 3.14159265358979323846;

static const char* blockId (int b)
{
    switch (b)
    {
        case GlideGuitar::Fuzz:    return "fuzz";
        case GlideGuitar::BigMuff: return "muff";
        case GlideGuitar::Glide:   return "glide";
        case GlideGuitar::RevRev:  return "revrev";
        case GlideGuitar::Trem:    return "trem";
        case GlideGuitar::Vibrato: return "vibr";
        case GlideGuitar::Width:   return "width";
        default: return "?";
    }
}

static const char* blockName (int b)
{
    switch (b)
    {
        case GlideGuitar::Fuzz:    return "FUZZ (myk)";
        case GlideGuitar::BigMuff: return "BIGBUFF";
        case GlideGuitar::Glide:   return "GLIDE";
        case GlideGuitar::RevRev:  return "REV-REV";
        case GlideGuitar::Trem:    return "TREM/SHIMMER";
        case GlideGuitar::Vibrato: return "VIBRATO";
        case GlideGuitar::Width:   return "WIDTH/HAAS";
        default: return "?";
    }
}

//==============================================================================
void GlideGuitar::PitchShifter::prepare (double sr_, int maxBlock)
{
    sr = sr_;
    dMin = 0.005 * sr; // 5 ms
    dMax = 0.030 * sr; // 30 ms
    buf.assign ((size_t) (dMax + maxBlock + 8), 0.0f);
    writeIdx = 0;
    phase = 0.0;
}

void GlideGuitar::PitchShifter::reset()
{
    std::fill (buf.begin(), buf.end(), 0.0f);
    writeIdx = 0;
    phase = 0.0;
}

float GlideGuitar::PitchShifter::process (float x, double ratio)
{
    const int size = (int) buf.size();
    buf[(size_t) writeIdx] = x;
    const double period = dMax - dMin;
    // delay skal endres med (1-r) samples per sample: ved r>1 leser vi raskere
    // (delay minker), ved r<1 saktere (delay øker) — én felles sagtenn
    phase += (ratio - 1.0) / period;
    phase -= std::floor (phase);
    const double delay = dMax - phase * period;
    double d2 = delay + period * 0.5;
    if (d2 > dMax) d2 -= period;
    const double w = 0.5 - 0.5 * std::cos (2.0 * kPi * phase); // kryssfade
    int r1 = writeIdx - (int) delay; while (r1 < 0) r1 += size;
    int r2 = writeIdx - (int) d2;     while (r2 < 0) r2 += size;
    writeIdx = (writeIdx + 1) % size;
    return (float) (w * buf[(size_t) r1] + (1.0 - w) * buf[(size_t) r2]);
}

//==============================================================================
void GlideGuitar::VibratoLine::prepare (double sr_, int maxBlock)
{
    sr = sr_;
    base = 0.008 * sr; // 8 ms
    buf.assign ((size_t) (base * 2 + maxBlock + 8), 0.0f);
    writeIdx = 0;
    ph = 0.0;
    rnd = 0.0f;
}

void GlideGuitar::VibratoLine::reset()
{
    std::fill (buf.begin(), buf.end(), 0.0f);
    writeIdx = 0;
    ph = 0.0;
    rnd = 0.0f;
}

float GlideGuitar::VibratoLine::process (float x, double rateHz, double depthCents, double wow, juce::Random& rng)
{
    const int size = (int) buf.size();
    buf[(size_t) writeIdx] = x;
    ph += rateHz / sr;
    if (ph >= 1.0) ph -= 1.0;
    rnd += 0.003f * ((rng.nextFloat() * 2.0f - 1.0f) - rnd); // myk tilfeldig (wow/flutter)
    const double lfo = std::sin (2.0 * kPi * ph) + wow * 3.0 * rnd;
    const double cents = depthCents * 0.5 * lfo;
    double delay = base * (1.0 - 0.5 * (std::pow (2.0, cents / 1200.0) - 1.0) * 2.0);
    if (delay < 2.0) delay = 2.0;
    if (delay > base * 2.0) delay = base * 2.0;
    int r = writeIdx - (int) delay; while (r < 0) r += size;
    writeIdx = (writeIdx + 1) % size;
    return buf[(size_t) r];
}

//==============================================================================
void GlideGuitar::prepareToPlay (double sampleRate, int maxBlockSize)
{
    sr = sampleRate;
    maxBlock = juce::jmax (16, maxBlockSize);
    latency = (int) ((0.030 + 0.008 + 0.040) * sr) + 16; // glide + vibrato + haas
    dryLine.assign ((size_t) (latency + maxBlock + 64) * 2, 0.0f);
    dryIdx = 0;
    if (scratch.getNumSamples() < maxBlock)
        scratch.setSize (2, maxBlock);
    scratch.clear();
    for (auto& s : glideSh) s.prepare (sr, maxBlock);
    for (auto& v : vib) v.prepare (sr, maxBlock);
    for (auto& v : sideVib) v.prepare (sr, maxBlock);
    for (auto& h : haas)
        h.assign ((size_t) (0.040 * sr + maxBlock + 8), 0.0f);
    haasIdx = 0;
    for (auto& c : cap) c.assign ((size_t) (2.0 * sr + maxBlock + 8), 0.0f);   // maks 2 s
    for (auto& w : work) w.assign ((size_t) (2.0 * sr + maxBlock + 8), 0.0f);
    capIdx = 0; curSeg = 0; workIdx = 0; workPlaying = false;
    rev.setSampleRate (sr);
    rev.setPreDelayMs (5.0);
    muffNotch.setPeak (800.0, sr, -8.0, 1.0);
    reset();
}

void GlideGuitar::reset()
{
    scratch.clear();
    std::fill (dryLine.begin(), dryLine.end(), 0.0f);
    dryIdx = 0;
    for (auto& s : glideSh) s.reset();
    for (auto& v : vib) v.reset();
    for (auto& v : sideVib) v.reset();
    for (auto& h : haas) std::fill (h.begin(), h.end(), 0.0f);
    haasIdx = 0;
    for (auto& c : cap) std::fill (c.begin(), c.end(), 0.0f);
    for (auto& w : work) std::fill (w.begin(), w.end(), 0.0f);
    capIdx = 0; curSeg = 0; workIdx = 0; workPlaying = false;
    curBend = 0.0;
    fuzzLp[0] = fuzzLp[1] = 0.0f;
    muffNs[0] = BiquadState(); muffNs[1] = BiquadState();
    tremPh = 0.0; shimPh = 0.0;
    rev.reset();
}

//==============================================================================
void GlideGuitar::process (juce::AudioBuffer<float>& buffer, int start, int n)
{
    const int chs = juce::jmin (2, buffer.getNumChannels());
    buffer.applyGain (start, n, juce::Decibels::decibelsToGain ((float) inGainDb.load()));

    // tørr sti skrives alltid (latenskompensasjon), leses kun ved dry/wet < 1
    const int dlSize = (int) dryLine.size() / 2;
    for (int i = 0; i < n; ++i)
    {
        const int wi = (dryIdx + i) % dlSize;
        for (int c = 0; c < chs; ++c)
            dryLine[(size_t) wi * 2 + c] = buffer.getSample (c, start + i);
    }

    // effektkjede i valgt rekkefølge
    for (int bi = 0; bi < NumBlocks; ++bi)
    {
        const int b = bOrder[(size_t) bi].load();
        if (b < 0 || b >= NumBlocks || bOn[(size_t) b].load() < 0.5)
            continue;
        if (scratch.getNumSamples() < n)
            continue;
        const double wet = bWet[(size_t) b].load();
        const double outLv = bOut[(size_t) b].load();
        const bool parallel = bMode[(size_t) b].load() != 0;
        scratch.clear();
        for (int c = 0; c < chs; ++c)
            scratch.copyFrom (c, 0, buffer, c, start, n);
        runBlock (b, scratch, 0, n);
        const float w = (float) (wet * outLv);
        const float dryK = (float) (1.0 - wet);
        for (int c = 0; c < chs; ++c)
            for (int i = 0; i < n; ++i)
            {
                const float dry = buffer.getSample (c, start + i);
                const float fx = scratch.getSample (c, i) * w;
                buffer.setSample (c, start + i, parallel ? dry + fx : dry * dryK + fx);
            }
    }

    // global dry/wet mot latenskompensert tørr
    const double dw = dryWet.load();
    if (dw < 0.9999)
        for (int c = 0; c < chs; ++c)
            for (int i = 0; i < n; ++i)
            {
                const int ri = (dryIdx + i + dlSize - latency) % dlSize; // latens = les L samples tilbake
                const float dry = dryLine[(size_t) ri * 2 + c];
                const float wet = buffer.getSample (c, start + i);
                buffer.setSample (c, start + i, (float) (dry * (1.0 - dw) + wet * dw));
            }
    dryIdx = (dryIdx + n) % dlSize;

    buffer.applyGain (start, n, juce::Decibels::decibelsToGain ((float) outGainDb.load()));
    if (limiterOn.load() > 0.5) // myk limiter — tanh holder alltid |ut| ≤ 1
        for (int c = 0; c < buffer.getNumChannels(); ++c)
            for (int i = 0; i < n; ++i)
            {
                const float x = buffer.getSample (c, start + i);
                buffer.setSample (c, start + i, std::tanh (x * 1.2f));
            }
}

//==============================================================================
void GlideGuitar::runBlock (int block, juce::AudioBuffer<float>& buf, int start, int n)
{
    switch (block)
    {
        case Fuzz:    fuzzBlock (buf, start, n); break;
        case BigMuff: muffBlock (buf, start, n); break;
        case Glide:   glideBlock (buf, start, n); break;
        case RevRev:  revRevBlock (buf, start, n); break;
        case Trem:    tremBlock (buf, start, n); break;
        case Vibrato: vibratoBlock (buf, start, n); break;
        case Width:   widthBlock (buf, start, n); break;
        default: break;
    }
}

// 1. Myk fuzz: asymmetrisk diode-softclip + tone-tilt (mørk↔lys), høyt headroom
void GlideGuitar::fuzzBlock (juce::AudioBuffer<float>& buf, int start, int n)
{
    const double drive = fuzzDrive.load();
    const double tilt = juce::jlimit (0.0, 1.0, fuzzTilt.load());
    const double g = 1.0 + drive * 9.0;
    const double norm = 1.0 / (1.0 - std::exp (-1.4));
    const double a = 0.22; // one-pole LP-koeffisient
    const double makeup = 1.0 + drive * 2.5;
    const int chs = juce::jmin (2, buf.getNumChannels());
    for (int c = 0; c < chs; ++c)
    {
        double& lp = fuzzLp[c];
        for (int i = 0; i < n; ++i)
        {
            const double x = buf.getSample (c, start + i) * g * 0.08; // headroom før shaping
            const double y = (x >= 0.0) ? (1.0 - std::exp (-x * 1.4))   // diode, asymmetrisk
                                        : -(1.0 - std::exp (x * 0.9)) * norm;
            const double yy = (x >= 0.0) ? y * norm : y;
            lp += a * (yy - lp);
            const double hp = yy - lp;
            buf.setSample (c, start + i, (float) ((tilt * hp + (1.0 - tilt) * lp) * makeup));
        }
    }
}

// 2. BigBUFF: beinhard klipping + mid-scoop (notch) tone
void GlideGuitar::muffBlock (juce::AudioBuffer<float>& buf, int start, int n)
{
    const double gain = muffGain.load();
    const double tone = juce::jlimit (0.0, 1.0, muffTone.load());
    const double g = 1.0 + gain * 40.0;
    const double makeup = 1.0 + gain * 3.0;
    muffNotch.setPeak (800.0, sr, -14.0, 2.5); // dypere, smalere scoop — tydelig hørbar tone
    const int chs = juce::jmin (2, buf.getNumChannels());
    for (int c = 0; c < chs; ++c)
        for (int i = 0; i < n; ++i)
        {
            const double xn = buf.getSample (c, start + i) * g * 0.05;
            const double y = std::tanh (xn * 3.0);           // hard clip
            const double scooped = muffNotch.process ((float) y, muffNs[c]);
            const double out = y * (1.0 - tone) + scooped * tone;
            buf.setSample (c, start + i, (float) (out * makeup));
        }
}

// 3. Glide: pitch shifter med portamento + to avstemte stemmer
void GlideGuitar::glideBlock (juce::AudioBuffer<float>& buf, int start, int n)
{
    const double target = juce::jlimit (-12.0, 12.0, glideBend.load());
    const double gt = juce::jmax (0.005, glideTime.load());
    const double coef = 1.0 - std::exp (-1.0 / (gt * sr)); // per sample
    const double det = glideDetune.load();
    const int chs = juce::jmin (2, buf.getNumChannels());
    for (int c = 0; c < chs; ++c)
        for (int i = 0; i < n; ++i)
        {
            curBend += (target - curBend) * coef; // portamento per sample
            const double r1 = std::pow (2.0, (curBend + det * 0.5) / 12.0);
            const double r2 = std::pow (2.0, (curBend - det * 0.5) / 12.0);
            const float x = buf.getSample (c, start + i);
            const float v1 = glideSh[(size_t) (c * 2)].process (x, r1);
            const float v2 = glideSh[(size_t) (c * 2 + 1)].process (x, r2);
            buf.setSample (c, start + i, 0.5f * (v1 + v2));
        }
}

// 4. Reverse reverb: buffer fanges, snus, kjøres gjennom reverb og mikses inn
void GlideGuitar::revRevBlock (juce::AudioBuffer<float>& buf, int start, int n)
{
    const int segLen = juce::jmax (1, (int) (juce::jlimit (0.05, 2.0, revLen.load()) * sr));
    curSeg = segLen;
    rev.setSize (juce::jlimit (0.0, 1.0, revDensity.load()));
    rev.setDamping (1.0 - juce::jlimit (0.0, 1.0, revBloom.load()) * 0.75);
    const int chs = juce::jmin (2, buf.getNumChannels());
    for (int i = 0; i < n; ++i)
    {
        for (int c = 0; c < chs; ++c)
            cap[(size_t) c][(size_t) capIdx] = buf.getSample (c, start + i);
        if (++capIdx >= segLen)
        {
            // snu og reverb hele segmentet (bufferet er forhåndsallokert)
            for (int c = 0; c < chs; ++c)
            {
                auto& cp = cap[(size_t) c];
                auto& wk = work[(size_t) c];
                for (int k = 0; k < segLen; ++k)
                    wk[(size_t) k] = cp[(size_t) (segLen - 1 - k)];
                float* ptr = wk.data();
                juce::AudioBuffer<float> view (&ptr, 1, segLen);
                rev.process (view);
            }
            capIdx = 0;
            workIdx = 0;
            workPlaying = true;
        }
        if (workPlaying)
        {
            for (int c = 0; c < chs; ++c)
            {
                const float wet = work[(size_t) c][(size_t) workIdx];
                buf.setSample (c, start + i, buf.getSample (c, start + i) + wet);
            }
            if (++workIdx >= segLen)
                workPlaying = false;
        }
    }
}

// 5. Tremolo/shimmer: AM med valgfri bølge + langsom pustende LFO
void GlideGuitar::tremBlock (juce::AudioBuffer<float>& buf, int start, int n)
{
    const double rate = juce::jlimit (0.1, 20.0, tremRate.load());
    const double depth = juce::jlimit (0.0, 1.0, tremDepth.load());
    const int wave = (int) tremWave.load();
    const double shimR = juce::jlimit (0.05, 2.0, shimRate.load());
    const double shimD = juce::jlimit (0.0, 1.0, shimDepth.load());
    const double phStep = rate / sr, shStep = shimR / sr;
    for (int i = 0; i < n; ++i)
    {
        tremPh += phStep; if (tremPh >= 1.0) tremPh -= 1.0;
        shimPh += shStep; if (shimPh >= 1.0) shimPh -= 1.0;
        double lfo = std::sin (2.0 * kPi * tremPh);
        if (wave == 1)      lfo = tremPh < 0.5 ? 1.0 : -1.0;                          // firkant (hakkete)
        else if (wave == 2) lfo = std::sin (2.0 * kPi * tremPh) + 0.35 * std::sin (4.0 * kPi * tremPh); // harmonisk
        double g = 1.0 - depth * (0.5 - 0.5 * lfo);
        g *= 1.0 - shimD * (0.5 - 0.5 * std::sin (2.0 * kPi * shimPh));               // pustende shimmer
        for (int c = 0; c < buf.getNumChannels(); ++c)
            buf.setSample (c, start + i, buf.getSample (c, start + i) * (float) g);
    }
}

// 6. Vibrato / tape-uro: periodisk + tilfeldig pitchmod, stereo-detunet
void GlideGuitar::vibratoBlock (juce::AudioBuffer<float>& buf, int start, int n)
{
    const double depth = vibDepth.load(), rate = juce::jlimit (0.1, 20.0, vibRate.load());
    const double wow = vibWow.load(), stereo = vibStereo.load();
    const int chs = juce::jmin (2, buf.getNumChannels());
    for (int c = 0; c < chs; ++c)
    {
        if (c == 1) vib[1].ph += stereo * 0.5; // faseforskyvning mellom kanalene
        for (int i = 0; i < n; ++i)
        {
            const float x = buf.getSample (c, start + i);
            buf.setSample (c, start + i, vib[(size_t) c].process (x, rate, depth, wow, rng));
        }
    }
}

// 7. Width/Haas: M/S, side forsinket (Haas) + pitch på side = smeared stereo
void GlideGuitar::widthBlock (juce::AudioBuffer<float>& buf, int start, int n)
{
    const int chs = juce::jmin (2, buf.getNumChannels());
    if (chs < 2)
        return; // mono — ingen stereobredde
    const double haasSmp = juce::jlimit (0.0, 0.040, haasMs.load() / 1000.0) * sr;
    const double amt = juce::jlimit (0.0, 1.0, widthAmt.load());
    const double pc = widthPitch.load();
    const int hSize = (int) haas[0].size();
    for (int i = 0; i < n; ++i)
    {
        const float l = buf.getSample (0, start + i);
        const float r = buf.getSample (1, start + i);
        const float mid = 0.5f * (l + r);
        const float side = 0.5f * (l - r);
        haas[0][(size_t) haasIdx] = side;
        int rd = haasIdx - (int) haasSmp; while (rd < 0) rd += hSize;
        const float sideL = haas[0][(size_t) rd];   // venstre side forsinket (Haas)
        const float sideR = side;                    // høyre ikke
        haasIdx = (haasIdx + 1) % hSize;
        const float sl = sideVib[0].process (sideL, 0.7, pc, 0.0, rng); // pitch på side
        const float sr2 = sideVib[1].process (sideR, 0.7, pc * (1.0 - 0.5 * 0.0), 0.0, rng);
        buf.setSample (0, start + i, mid + (float) amt * sl);
        buf.setSample (1, start + i, mid + (float) amt * sr2);
    }
}

//==============================================================================
void GlideGuitar::setParam (const juce::String& id, double value)
{
    auto setA = [] (std::atomic<double>& a, double v) { a.store (v); };
    if (id == "inGainDb") setA (inGainDb, value);
    else if (id == "outGainDb") setA (outGainDb, value);
    else if (id == "dryWet") setA (dryWet, value);
    else if (id == "limiter") setA (limiterOn, value);
    else if (id == "fuzz_drive") setA (fuzzDrive, value);
    else if (id == "fuzz_tilt") setA (fuzzTilt, value);
    else if (id == "muff_gain") setA (muffGain, value);
    else if (id == "muff_tone") setA (muffTone, value);
    else if (id == "glide_bend") setA (glideBend, value);
    else if (id == "glide_time") setA (glideTime, value);
    else if (id == "glide_detune") setA (glideDetune, value);
    else if (id == "rev_len") setA (revLen, value);
    else if (id == "rev_density") setA (revDensity, value);
    else if (id == "rev_bloom") setA (revBloom, value);
    else if (id == "trem_rate") setA (tremRate, value);
    else if (id == "trem_depth") setA (tremDepth, value);
    else if (id == "trem_wave") setA (tremWave, value);
    else if (id == "trem_shimRate") setA (shimRate, value);
    else if (id == "trem_shimDepth") setA (shimDepth, value);
    else if (id == "vib_depth") setA (vibDepth, value);
    else if (id == "vib_rate") setA (vibRate, value);
    else if (id == "vib_wow") setA (vibWow, value);
    else if (id == "vib_stereo") setA (vibStereo, value);
    else if (id == "width_haas") setA (haasMs, value);
    else if (id == "width_pitch") setA (widthPitch, value);
    else if (id == "width_amt") setA (widthAmt, value);
    else
    {
        for (int b = 0; b < NumBlocks; ++b)
        {
            const juce::String bid = blockId (b);
            if (id == bid + "_on")   { bOn[(size_t) b].store (value); return; }
            if (id == bid + "_wet")  { bWet[(size_t) b].store (value); return; }
            if (id == bid + "_out")  { bOut[(size_t) b].store (value); return; }
            if (id == bid + "_mode") { bMode[(size_t) b].store ((int) value); return; }
        }
        for (int bi = 0; bi < NumBlocks; ++bi)
            if (id == "order_" + juce::String (bi)) { bOrder[(size_t) bi].store ((int) value); return; }
    }
}

double GlideGuitar::getParam (const juce::String& id) const
{
    if (id == "inGainDb") return inGainDb.load();
    if (id == "outGainDb") return outGainDb.load();
    if (id == "dryWet") return dryWet.load();
    if (id == "limiter") return limiterOn.load();
    if (id == "fuzz_drive") return fuzzDrive.load();
    if (id == "fuzz_tilt") return fuzzTilt.load();
    if (id == "muff_gain") return muffGain.load();
    if (id == "muff_tone") return muffTone.load();
    if (id == "glide_bend") return glideBend.load();
    if (id == "glide_time") return glideTime.load();
    if (id == "glide_detune") return glideDetune.load();
    if (id == "rev_len") return revLen.load();
    if (id == "rev_density") return revDensity.load();
    if (id == "rev_bloom") return revBloom.load();
    if (id == "trem_rate") return tremRate.load();
    if (id == "trem_depth") return tremDepth.load();
    if (id == "trem_wave") return tremWave.load();
    if (id == "trem_shimRate") return shimRate.load();
    if (id == "trem_shimDepth") return shimDepth.load();
    if (id == "vib_depth") return vibDepth.load();
    if (id == "vib_rate") return vibRate.load();
    if (id == "vib_wow") return vibWow.load();
    if (id == "vib_stereo") return vibStereo.load();
    if (id == "width_haas") return haasMs.load();
    if (id == "width_pitch") return widthPitch.load();
    if (id == "width_amt") return widthAmt.load();
    for (int b = 0; b < NumBlocks; ++b)
    {
        const juce::String bid = blockId (b);
        if (id == bid + "_on")   return bOn[(size_t) b].load();
        if (id == bid + "_wet")  return bWet[(size_t) b].load();
        if (id == bid + "_out")  return bOut[(size_t) b].load();
        if (id == bid + "_mode") return (double) bMode[(size_t) b].load();
    }
    for (int bi = 0; bi < NumBlocks; ++bi)
        if (id == "order_" + juce::String (bi)) return (double) bOrder[(size_t) bi].load();
    return 0.0;
}

std::map<juce::String, double> GlideGuitar::allParams() const
{
    std::map<juce::String, double> m;
    for (const char* id : { "inGainDb", "outGainDb", "dryWet", "limiter",
                            "fuzz_drive", "fuzz_tilt", "muff_gain", "muff_tone",
                            "glide_bend", "glide_time", "glide_detune",
                            "rev_len", "rev_density", "rev_bloom",
                            "trem_rate", "trem_depth", "trem_wave", "trem_shimRate", "trem_shimDepth",
                            "vib_depth", "vib_rate", "vib_wow", "vib_stereo",
                            "width_haas", "width_pitch", "width_amt" })
        m[id] = getParam (id);
    for (int b = 0; b < NumBlocks; ++b)
    {
        const juce::String bid = blockId (b);
        m[bid + "_on"] = getParam (bid + "_on");
        m[bid + "_wet"] = getParam (bid + "_wet");
        m[bid + "_out"] = getParam (bid + "_out");
        m[bid + "_mode"] = getParam (bid + "_mode");
    }
    for (int bi = 0; bi < NumBlocks; ++bi)
        m["order_" + juce::String (bi)] = getParam ("order_" + juce::String (bi));
    return m;
}

void GlideGuitar::setAllParams (const std::map<juce::String, double>& p)
{
    for (const auto& [k, v] : p)
        setParam (k, v);
}

void GlideGuitar::setBlockOrder (const std::array<int, NumBlocks>& order)
{
    for (int i = 0; i < NumBlocks; ++i)
        bOrder[(size_t) i].store (order[(size_t) i]);
}

std::array<int, GlideGuitar::NumBlocks> GlideGuitar::blockOrder() const
{
    std::array<int, NumBlocks> o;
    for (int i = 0; i < NumBlocks; ++i)
        o[(size_t) i] = bOrder[(size_t) i].load();
    return o;
}

void GlideGuitar::setBlockMode (int block, bool parallel)
{
    if (block >= 0 && block < NumBlocks)
        bMode[(size_t) block].store (parallel ? 1 : 0);
}

//==============================================================================
juce::StringArray GlideGuitar::presetNames()
{
    return { "Glide Guitar", "Soon", "To Here Knows When", "Only Shallow", "Reverse Wash" };
}

bool GlideGuitar::preset (const juce::String& name)
{
    auto on = [&] (int b, double wet, double out = 1.0) {
        setParam (juce::String (blockId (b)) + "_on", 1.0);
        setParam (juce::String (blockId (b)) + "_wet", wet);
        setParam (juce::String (blockId (b)) + "_out", out);
    };
    auto off = [&] (int b) { setParam (juce::String (blockId (b)) + "_on", 0.0); };

    if (name == "Glide Guitar")
    {
        off (BigMuff); off (RevRev); off (Trem); off (Vibrato);
        on (Fuzz, 0.45);  setParam ("fuzz_drive", 0.55); setParam ("fuzz_tilt", 0.65);
        on (Glide, 1.0);  setParam ("glide_bend", 0.0); setParam ("glide_time", 0.25); setParam ("glide_detune", 8.0);
        on (Width, 0.8);  setParam ("width_haas", 15.0); setParam ("width_pitch", 5.0); setParam ("width_amt", 0.7);
        setParam ("dryWet", 1.0);
    }
    else if (name == "Soon")
    {
        off (BigMuff); off (Fuzz);
        on (Glide, 1.0);  setParam ("glide_bend", 7.0); setParam ("glide_time", 0.4); setParam ("glide_detune", 10.0);
        on (RevRev, 0.9); setParam ("rev_len", 1.2); setParam ("rev_density", 0.8); setParam ("rev_bloom", 0.7);
        on (Trem, 0.4);   setParam ("trem_rate", 5.5); setParam ("trem_depth", 0.25); setParam ("trem_wave", 0.0);
        setParam ("trem_shimRate", 0.12); setParam ("trem_shimDepth", 0.5);
        on (Width, 0.7);  setParam ("width_amt", 0.8);
        setParam ("dryWet", 1.0);
    }
    else if (name == "To Here Knows When")
    {
        off (BigMuff); off (Fuzz); off (Glide); off (Trem);
        on (RevRev, 1.0); setParam ("rev_len", 2.0); setParam ("rev_density", 0.85); setParam ("rev_bloom", 0.85);
        on (Vibrato, 0.6); setParam ("vib_depth", 35.0); setParam ("vib_rate", 4.5); setParam ("vib_wow", 0.5); setParam ("vib_stereo", 0.9);
        on (Width, 1.0);  setParam ("width_haas", 25.0); setParam ("width_pitch", 8.0); setParam ("width_amt", 1.0);
        setParam ("dryWet", 1.0);
    }
    else if (name == "Only Shallow")
    {
        off (Glide); off (RevRev); off (Vibrato);
        on (Fuzz, 0.8);   setParam ("fuzz_drive", 0.7); setParam ("fuzz_tilt", 0.8);
        on (BigMuff, 0.5); setParam ("muff_gain", 0.75); setParam ("muff_tone", 0.3);
        on (Trem, 0.7);   setParam ("trem_rate", 6.0); setParam ("trem_depth", 0.85); setParam ("trem_wave", 1.0);
        setParam ("trem_shimDepth", 0.0);
        on (Width, 0.6);  setParam ("width_amt", 0.6);
        setParam ("dryWet", 1.0);
    }
    else if (name == "Reverse Wash")
    {
        off (BigMuff); off (Fuzz); off (Glide); off (Vibrato);
        on (RevRev, 1.0); setParam ("rev_len", 0.5); setParam ("rev_density", 0.7); setParam ("rev_bloom", 0.6);
        on (Trem, 0.5);   setParam ("trem_rate", 3.0); setParam ("trem_depth", 0.3); setParam ("trem_wave", 0.0);
        setParam ("trem_shimRate", 0.08); setParam ("trem_shimDepth", 0.7);
        on (Width, 0.9);  setParam ("width_haas", 20.0); setParam ("width_amt", 0.9);
        setParam ("dryWet", 0.85);
    }
    else
        return false;
    return true;
}

} // namespace tr
