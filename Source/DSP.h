#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include <array>
#include <algorithm>
#include <cmath>
#include <vector>
#include <cstdint>

struct FxControls
{
    float mix = .78f, drive = .48f, tone = .45f, motion = .20f, gain = 0;
    int preset = 0, chord = 0;
    bool bypass = false;
};

class NocturnDSP
{
    static constexpr float pi = 3.14159265359f;
    struct Delay
    {
        std::vector<float> data;
        int pos = 0, valid = 0;
        void prepare (int n) { data.assign (static_cast<size_t> (n), 0.f); pos = valid = 0; }
        void clearHistory() noexcept { valid = 0; }
        float read (float delay) const noexcept
        {
            delay = std::clamp (delay, 1.f, float (data.size()-2));
            const int d = int (delay);
            if (d+1 > valid) return 0;
            int a = pos-d; if (a < 0) a += int (data.size());
            int b = a-1; if (b < 0) b += int (data.size());
            const float f = delay-float (d);
            return data[size_t (a)]*(1-f) + data[size_t (b)]*f;
        }
        void write (float x) noexcept
        {
            data[size_t (pos)] = x;
            if (++pos == int (data.size())) pos = 0;
            valid = std::min (valid+1, int (data.size())-1);
        }
    };
    struct Channel
    {
        Delay delay;
        float low = 0, high = 0, envelope = 0, phaseFeedback = 0, bass = 0, swell = 0;
        std::array<float, 6> allpass {};
        void clear()
        {
            delay.clearHistory(); low = high = envelope = phaseFeedback = bass = swell = 0; allpass.fill (0);
        }
    };
    struct Band
    {
        float b = 0, a1 = 0, a2 = 0, mx1 = 0, mx2 = 0, my1 = 0, my2 = 0;
        float cx1 = 0, cx2 = 0, cy1 = 0, cy2 = 0, env = 0;
        void prepare (double sr, float hz)
        {
            const float w = 2*pi*std::min (hz, float (sr*.43))/float (sr);
            const float alpha = std::sin (w)/7.f, a0 = 1+alpha;
            b = alpha/a0; a1 = -2*std::cos (w)/a0; a2 = (1-alpha)/a0;
            mx1 = mx2 = my1 = my2 = cx1 = cx2 = cy1 = cy2 = env = 0;
        }
        float process (float mod, float carrier, float attack, float release) noexcept
        {
            const float m = b*(mod-mx2)-a1*my1-a2*my2;
            mx2 = mx1; mx1 = mod; my2 = my1; my1 = m;
            const float e = std::abs (m);
            env += (e-env)*(e > env ? attack : release);
            const float c = b*(carrier-cx2)-a1*cy1-a2*cy2;
            cx2 = cx1; cx1 = carrier; cy2 = cy1; cy1 = c;
            return c*env;
        }
    };

public:
    void prepare (double sampleRate, int)
    {
        sr = std::clamp (sampleRate, 8000., 384000.);
        for (auto& c : channels) { c.delay.prepare (int (sr*2.1)+8); c.clear(); }
        constexpr float hz[] { 120, 180, 270, 400, 590, 850, 1200, 1700, 2400, 3400, 4700, 6500 };
        for (size_t i = 0; i < bands.size(); ++i) bands[i].prepare (sr, hz[i]);
        for (size_t i = 0; i < lpTable.size(); ++i)
        {
            const float t = float (i)/float (lpTable.size()-1);
            const float cutoff = 250.f+std::pow (t,1.55f)*std::min (15000.f,float (sr*.42));
            lpTable[i] = 1-std::exp (-2*pi*cutoff/float (sr));
            hpTable[i] = 1-std::exp (-2*pi*(230.f+t*320)/float (sr));
            downTable[i] = std::pow (2.f,-(.3f+t*1.1f));
            upTable[i] = std::pow (2.f,.3f+t*1.1f);
        }
        phoneHp = 1-std::exp (-2*pi*420/float (sr));
        reverb.setSampleRate (sr); reverb.reset();
        phase = grain = 0; carrierPhase.fill (0);
        active = requested = 0; fade = 1; started = false;
        smoothing = float (1-std::exp (-1/(sr*.025)));
        fadeStep = float (1/(sr*.008));
        attack = float (1-std::exp (-1/(sr*.005)));
        release = float (1-std::exp (-1/(sr*.045)));
        noise = 0x1234567u;
    }
    void reset()
    {
        for (auto& c : channels) c.clear();
        reverb.reset(); phase = grain = 0; carrierPhase.fill (0); started = false;
    }

    void process (juce::AudioBuffer<float>& buffer, const FxControls& controls)
    {
        const int n = buffer.getNumSamples(), nc = std::min (2, buffer.getNumChannels());
        if (n == 0 || nc == 0 || channels[0].delay.data.empty()) return;
        requested = std::clamp (controls.preset, 0, 23);
        if (! started)
        {
            active = requested; fade = 1; started = true;
            mix = controls.mix; drive = controls.drive; tone = controls.tone; motion = controls.motion;
            gain = juce::Decibels::decibelsToGain (controls.gain); enabled = controls.bypass ? 0.f : 1.f;
            configureReverb (controls);
        }

        constexpr int roots[5][3] { {48,51,55}, {48,52,55}, {50,53,57}, {53,56,60}, {55,59,62} };
        std::array<double, 3> freq {};
        for (int k = 0; k < 3; ++k)
            freq[size_t (k)] = 440*std::pow (2., (roots[std::clamp (controls.chord,0,4)][k]-69)/12.);
        const float targetGain = juce::Decibels::decibelsToGain (controls.gain);
        auto* left = buffer.getWritePointer (0);
        auto* right = nc == 2 ? buffer.getWritePointer (1) : nullptr;
        for (int i = 0; i < n; ++i)
        {
            mix += smoothing*(std::clamp (controls.mix,0.f,1.f)-mix);
            drive += smoothing*(std::clamp (controls.drive,0.f,1.f)-drive);
            tone += smoothing*(std::clamp (controls.tone,0.f,1.f)-tone);
            motion += smoothing*(std::clamp (controls.motion,0.f,1.f)-motion);
            gain += smoothing*(targetGain-gain);
            enabled += smoothing*((controls.bypass ? 0.f : 1.f)-enabled);
            if (active != requested)
            {
                fade = std::max (0.f, fade-fadeStep);
                if (fade <= 0)
                {
                    active = requested;
                    for (auto& c : channels) c.clear();
                    reverb.reset(); grain = 0;
                    configureReverb (controls);
                }
            }
            else fade = std::min (1.f, fade+fadeStep);

            const float xL = left[i], xR = right != nullptr ? right[i] : xL;
            const float lfo = float (std::sin (phase));
            const float lfoR = float (std::sin (phase+1.57079632679));
            const float lp = lookup (lpTable, tone);
            const float hp = active == 0 ? phoneHp : lookup (hpTable, motion);
            float voc = 0;
            if (active == 12)
            {
                float carrier = 0;
                for (size_t k = 0; k < 3; ++k)
                {
                    const double p = carrierPhase[k];
                    carrier += float (2*p-1); // saw carrier
                    carrierPhase[k] += freq[k]/sr;
                    carrierPhase[k] -= std::floor (carrierPhase[k]);
                }
                carrier /= 3;
                for (auto& band : bands) voc += band.process ((xL+xR)*.5f, carrier, attack, release);
                voc = std::tanh (voc*(12+drive*14));
            }
            float l = channel (channels[0], xL, 0, lfo, lfoR, lp, hp, voc);
            float r = channel (channels[1], xR, 1, lfoR, lfo, lp, hp, voc);
            if (active == 14 || active == 15 || active == 16 || active == 23)
                reverb.processStereo (&l, &r, 1);
            const float m = mix*enabled*fade, out = 1+(gain-1)*enabled;
            left[i] = ((1-m)*xL + m*l)*out;
            if (right != nullptr) right[i] = ((1-m)*xR + m*r)*out;
            else left[i] = ((1-m)*xL + m*(l+r)*.5f)*out;

            if (active == 10 || active == 11)
            {
                const double ratio = lookup (active == 10 ? downTable : upTable, motion);
                grain += (1-ratio)/(sr*.070);
            }
            else if (active == 15) grain += 1/(sr*.18);
            grain -= std::floor (grain);
            phase += 2*double (pi)*(.25+motion*5)/sr;
            if (phase >= 2*double (pi)) phase -= 2*double (pi);
        }
        configureReverb (controls);
    }

private:
    static float lookup (const std::array<float, 1024>& table, float value) noexcept
    {
        const float index = std::clamp (value, 0.f, 1.f)*1023;
        const auto i = static_cast<size_t> (index);
        const auto j = std::min (i+1, table.size()-1);
        return table[i] + (table[j]-table[i])*(index-float (i));
    }
    void configureReverb (const FxControls& controls)
    {
        juce::Reverb::Parameters p;
        p.roomSize = active == 16 ? .68f : active == 23 ? .94f : .87f;
        p.damping = 1-controls.tone*.75f;
        p.wetLevel = 1; p.dryLevel = 0; p.width = 1; p.freezeMode = 0;
        reverb.setParameters (p);
    }
    float channel (Channel& c, float x, int side, float lfo, float other, float lp, float hp, float voc)
    {
        c.low += lp*(x-c.low); c.high += hp*(x-c.high);
        c.envelope += (std::abs (x)-c.envelope)*attack;
        c.bass += .025f*(x-c.bass);
        const float band = x-c.high;
        const float sat = 1+drive*6;
        float y = x, stored = x;
        switch (active)
        {
            case 0: y = .70f*std::tanh ((c.low-c.high)*sat*1.8f); break;
            case 1:
            {
                const float steps = std::max (3.f, 256.f/(1+drive*55));
                y = std::round (c.low*steps)/steps; break;
            }
            case 2: y = c.low*(.78f+.22f*lfo); break;
            case 3: case 4: case 7: case 8:
            {
                noise ^= noise << 13; noise ^= noise >> 17; noise ^= noise << 5;
                const float hiss = (float (noise & 65535u)/32767.5f-1)*.012f*motion
                                   *std::min (1.f,c.envelope*20);
                const float colour = active == 4 ? 1.6f : active == 7 ? 2.2f : 1.f;
                y = .8f*std::tanh ((c.low-c.high)*sat*colour)+hiss; break;
            }
            case 5: y = .78f*std::tanh (c.low*sat)+.22f*c.delay.read (float (sr)*(.009f+.003f*motion*lfo)); break;
            case 6: y = .8f*std::tanh ((c.high-c.low)*sat*1.5f); break;
            case 9:
            {
                const float pan = side == 0 ? lfo : -other;
                y = x*(1-.35f*motion+.35f*motion*pan); break;
            }
            case 10: case 11: case 15:
            {
                float p = float (grain), q = p+.5f; if (q >= 1) q -= 1;
                const float span = float (sr)*(active == 15 ? .18f : .07f);
                const float base = float (sr)*.015f;
                const float mult = active == 15 ? 2.f : 1.f;
                const float sw = std::sin (pi*p), sz = std::sin (pi*q);
                const float w = sw*sw, z = sz*sz;
                y = c.delay.read (base+mult*span*p)*w+c.delay.read (base+mult*span*q)*z;
                break;
            }
            case 12: y = voc; break;
            case 13:
            {
                y = c.delay.read (float (sr)*(.045f+motion*.35f));
                stored = x+y*(.12f+drive*.48f); break;
            }
            case 14:
                c.swell += (std::min (1.f,c.envelope*14)-c.swell)*(attack*.025f);
                y = c.low*c.swell*(.75f+.25f*lfo); break;
            case 16: case 23: y = x; break;
            case 17:
                y = std::tanh ((x-c.high*.45f)*sat*1.6f)*.65f+c.low*.35f; break;
            case 18:
            {
                float v = x+c.phaseFeedback*(.12f+.5f*drive);
                const float a = std::clamp (.48f+.38f*motion*lfo,.05f,.93f);
                for (auto& z : c.allpass) { const float t = -a*v+z; z = v+a*t; v = t; }
                c.phaseFeedback = v; y = .5f*(x+v); break;
            }
            case 19: y = std::tanh (x*sat*2)/std::tanh (sat*2); break;
            case 20:
                y = .55f*x+.45f*c.delay.read (float (sr)*(.018f+.005f*motion*lfo)); break;
            case 21: y = x+drive*c.bass*1.2f; break;
            case 22:
            {
                const float steps = std::max (3.f, 48.f*(1-drive));
                y = std::round (x*steps)/steps*(lfo > -.4f ? 1.f : .12f); break;
            }
            default: break;
        }
        c.delay.write (stored);
        return y;
    }

    double sr = 44100, phase = 0, grain = 0;
    std::array<double, 3> carrierPhase {};
    std::array<float, 1024> lpTable {}, hpTable {}, downTable {}, upTable {};
    float phoneHp = 0;
    std::array<Channel, 2> channels;
    std::array<Band, 12> bands;
    juce::Reverb reverb;
    uint32_t noise = 1;
    int active = 0, requested = 0;
    float smoothing = .001f, fadeStep = .001f, attack = .001f, release = .001f;
    float fade = 1, mix = 0, drive = 0, tone = 0, motion = 0, gain = 1, enabled = 1;
    bool started = false;
};
