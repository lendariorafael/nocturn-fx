#include "DSP.h"
#include <cmath>
#include <iostream>
#include <stdexcept>

static void require (bool ok,const char* message)
{
    if (!ok) throw std::runtime_error (message);
}
int main()
{
    try
    {
        for (double sr : { 44100.,48000.,96000. })
            for (int channels : { 1,2 })
                for (int preset=0;preset<24;++preset)
                {
                    NocturnDSP dsp; dsp.prepare(sr,256);
                    FxControls c; c.preset=preset; c.mix=1; c.drive=.55f; c.motion=.65f;
                    juce::AudioBuffer<float> b(channels,256);
                    double energy=0;
                    for (int block=0;block<180;++block)
                    {
                        for (int ch=0;ch<channels;++ch)
                            for (int i=0;i<256;++i)
                            {
                                const double t=(block*256+i)/sr;
                                b.setSample(ch,i,float(.22*std::sin(6.28318530718*220*t)
                                    +.08*std::sin(6.28318530718*660*t+ch)));
                            }
                        dsp.process(b,c);
                        for (int ch=0;ch<channels;++ch)
                            for (int i=0;i<256;++i)
                            {
                                const float x=b.getSample(ch,i);
                                require (std::isfinite(x) && std::abs(x)<30,"Invalid output");
                                energy+=x*x;
                            }
                    }
                    require (energy>1e-8,"Silent effect");
                }
        NocturnDSP dsp; dsp.prepare(48000,128);
        juce::AudioBuffer<float> b(2,128);
        FxControls c; c.bypass=true; c.gain=6; c.mix=1;
        for(int ch=0;ch<2;++ch) for(int i=0;i<128;++i) b.setSample(ch,i,.25f);
        dsp.process(b,c);
        for(int ch=0;ch<2;++ch) for(int i=0;i<128;++i)
            require (b.getSample(ch,i)==.25f,"Bypass changed dry signal");
        c.bypass=false;
        for(int preset=0;preset<24;++preset)
        {
            c.preset=preset;
            for(int k=0;k<5;++k) { b.clear(); dsp.process(b,c); }
        }
        std::cout << "NOCTURN DSP tests passed\n";
        return 0;
    }
    catch (const std::exception& e) { std::cerr << e.what() << "\n"; return 1; }
}
