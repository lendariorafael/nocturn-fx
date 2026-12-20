#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include <array>
#include <vector>
#include <cmath>
#include <algorithm>

class NocturnDSP {
    struct Band {
        float b0=0,b2=0,a1=0,a2=0,x1=0,x2=0,y1=0,y2=0,env=0,c1=0,c2=0,cy1=0,cy2=0;
        void setup(double sr, float hz) {
            float w=float(2.0*juce::MathConstants<double>::pi*hz/sr), alpha=std::sin(w)/5.0f, a0=1+alpha;
            b0=alpha/a0; b2=-b0; a1=-2*std::cos(w)/a0; a2=(1-alpha)/a0;
            x1=x2=y1=y2=env=c1=c2=cy1=cy2=0;
        }
        float process(float x, bool carrier) {
            if(carrier) {
                float y=b0*x+b2*c2-a1*cy1-a2*cy2;
                c2=c1; c1=x; cy2=cy1; cy1=y; return y;
            }
            float y=b0*x+b2*x2-a1*y1-a2*y2;
            x2=x1; x1=x; y2=y1; y1=y; return y;
        }
    };
    struct Channel {
        std::vector<float> line;
        float low=0, high=0, smooth=0;
        int pos=0;
    };
    std::array<Channel,2> ch;
    std::array<Band,8> bands;
    std::array<double,3> carrierPhase{};
    juce::Reverb reverb;
    juce::AudioBuffer<float> wet;
    double sr=44100, phase=0, grain=0;
    static constexpr float pi=juce::MathConstants<float>::pi;
    float read(Channel& c, float delay) {
        float p=float(c.pos)-std::clamp(delay,1.0f,float(c.line.size()-3));
        while(p<0) p+=float(c.line.size());
        int i=int(p); float f=p-i;
        return c.line[size_t(i)]*(1-f)+c.line[size_t((i+1)%int(c.line.size()))]*f;
    }
public:
    void prepare(double rate, int block) {
        sr=rate; phase=grain=0;
        for(auto& c:ch) { c=Channel{}; c.line.assign(size_t(sr*4.1)+8,0); }
        constexpr float hz[8]={180,300,500,800,1250,2000,3200,4800};
        for(int i=0;i<8;++i) bands[size_t(i)].setup(sr,std::min(hz[i],float(sr*.44)));
        wet.setSize(2,std::max(1,block)); reverb.setSampleRate(sr); reverb.reset();
    }
    void reset() {
        for(auto& c:ch) { std::fill(c.line.begin(),c.line.end(),0); c.low=c.high=c.smooth=0; c.pos=0; }
        reverb.reset(); phase=grain=0;
    }
    void process(juce::AudioBuffer<float>& b,int id,float drive,float tone,float motion,float mix,float output,int chord) {
        const int n=b.getNumSamples(), nc=std::min(2,b.getNumChannels());
        if(!n||!nc) return;
        if(wet.getNumSamples()<n) wet.setSize(2,n,false,false,true);
        const float cutoff=250+std::pow(tone,1.55f)*std::min(14000.0f,float(sr*.4));
        const float lp=1-std::exp(-2*pi*cutoff/float(sr));
        const float hp=1-std::exp(-2*pi*(id==0?480.0f:350.0f+motion*300)/float(sr));
        const float sat=1+drive*6;
        const bool space=(id==2||id==14||id==15||id==16||id==23);
        const int roots[5][3]={{48,51,55},{48,52,55},{50,53,57},{53,56,60},{55,59,62}};
        const float freq[3]={float(440*std::pow(2.0,(roots[std::clamp(chord,0,4)][0]-69)/12.0)),float(440*std::pow(2.0,(roots[std::clamp(chord,0,4)][1]-69)/12.0)),float(440*std::pow(2.0,(roots[std::clamp(chord,0,4)][2]-69)/12.0))};
        for(int s=0;s<n;++s) {
            float lfo=float(std::sin(phase)), carrier=0;
            if(id==12) {
                float mono=0; for(int k=0;k<nc;++k) mono+=b.getSample(k,s)/nc;
                for(int k=0;k<3;++k) { carrier+=float(2*carrierPhase[size_t(k)]-1)/3; carrierPhase[size_t(k)]+=freq[k]/sr; carrierPhase[size_t(k)]-=std::floor(carrierPhase[size_t(k)]); }
                float v=0;
                for(auto& band:bands) { float m=band.process(mono,false); band.env+=0.004f*(std::abs(m)-band.env); v+=band.process(carrier,true)*band.env*9; }
                carrier=v;
            }
            for(int k=0;k<nc;++k) {
                auto& c=ch[size_t(k)]; float x=b.getSample(k,s), y=x;
                c.low+=lp*(x-c.low); c.high+=hp*(x-c.high);
                float band=x-c.high;
                c.line[size_t(c.pos)]=x;
                switch(id) {
                    case 0: y=std::tanh(band*sat*2)*0.65f; break;
                    case 1: {float steps=std::max(3.0f,256.0f/(1+drive*55)); y=std::round(c.low*steps)/steps; break;}
                    case 2: y=c.low*(0.75f+0.25f*lfo); break;
                    case 3: case 4: case 7: case 8: {
                        float noise=float(std::sin(phase*173.0)*std::sin(phase*251.0))*0.008f*motion;
                        y=std::tanh((band-c.low*0.15f)*sat*(id==7?2.0f:1.2f))+noise;
                        break;
                    }
                    case 5: y=std::tanh(c.low*sat)*0.75f+read(c, float(sr*(0.009+0.003*motion*lfo)))*0.25f; break;
                    case 6: y=std::tanh((c.high-c.low)*sat*1.5f); break;
                    case 9: {
                        float pan=nc==2?(k==0?1-lfo*motion*.7f:1+lfo*motion*.7f):1;
                        y=x*(1-motion*.7f+motion*.7f*lfo)*pan; break;
                    }
                    case 10: case 11: {
                        float ratio=std::pow(2.0f, (id==10?-1.0f:1.0f)*(.3f+motion*1.7f));
                        float p=float(grain), q=p+.5f; if(q>=1)q-=1;
                        float w=std::pow(std::sin(pi*p),2), z=std::pow(std::sin(pi*q),2);
                        y=read(c,float(sr)*(.025f+.07f*p))*w+read(c,float(sr)*(.025f+.07f*q))*z;
                        y=std::tanh(y*(1+drive*0.5f)); (void)ratio; break;
                    }
                    case 12: y=carrier; break;
                    case 13: y=read(c,float(sr)*(.045f+motion*.14f)); break;
                    case 14: y=c.low*(.65f+.35f*lfo); break;
                    case 15: {
                        float p=float(grain),q=p+.5f;if(q>=1)q-=1;
                        y=read(c,float(sr)*(.02f+.35f*p))*std::pow(std::sin(pi*p),2)
                         +read(c,float(sr)*(.02f+.35f*q))*std::pow(std::sin(pi*q),2); break;
                    }
                    case 16: case 23: y=c.low; break;
                    case 17: y=std::tanh((x-c.high*.45f)*sat*2); y=(y+c.low)*.5f; break;
                    case 18: y=x-0.7f*read(c,float(sr)*(.001f+.003f*(lfo+1)*.5f)); break;
                    case 19: y=std::tanh(x*sat*2); break;
                    case 20: y=.5f*x+.5f*read(c,float(sr)*(.018f+.004f*motion*lfo*(k==0?1:-1))); break;
                    case 21: y=x+drive*c.low*.8f; break;
                    case 22: {float steps=std::max(3.0f,40.0f*(1-drive)); y=std::round(x*steps)/steps*(lfo>-.4f?1.0f:.15f); break;}
                    default: break;
                }
                wet.setSample(k,s,y);
                c.pos=(c.pos+1)%int(c.line.size());
            }
            if(id==10||id==11) {
                double ratio=std::pow(2.0,(id==10?-1.0:1.0)*(.3+motion*1.7));
                grain+=(1-ratio)/(sr*.07);
            } else if(id==15) grain+=2/(sr*.35);
            grain-=std::floor(grain);
            phase+=2*juce::MathConstants<double>::pi*(.25+motion*5)/sr;
            if(phase>2*juce::MathConstants<double>::pi)phase-=2*juce::MathConstants<double>::pi;
        }
        if(space && nc==2) {
            juce::Reverb::Parameters p; p.roomSize=(id==23?.95f:.65f+motion*.3f);
            p.damping=1-tone*.75f;p.wetLevel=1;p.dryLevel=0;p.width=1;p.freezeMode=0;
            reverb.setParameters(p); reverb.processStereo(wet.getWritePointer(0),wet.getWritePointer(1),n);
        } else if(space && nc==1) {
            juce::Reverb::Parameters p; p.roomSize=.8f;p.damping=.4f;p.wetLevel=1;p.dryLevel=0;
            reverb.setParameters(p);reverb.processMono(wet.getWritePointer(0),n);
        }
        for(int k=0;k<nc;++k)for(int s=0;s<n;++s) {
            float dry=b.getSample(k,s);
            b.setSample(k,s,(dry*(1-mix)+wet.getSample(k,s)*mix)*output);
        }
    }
};
