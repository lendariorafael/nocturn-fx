#include "DSP.h"
#include "PhotoAssets.h"
#include <juce_gui_extra/juce_gui_extra.h>

static const std::array<const char*,24> names={
 "Telefone antigo","8-bit","Underwater","Radio vintage","Radio da policia","Cassete",
 "Box","Megaphone","Walkie-Talkie","Tremolo / Auto-Pan","Deep Voice / Monster","Chipmunk",
 "Robot / Vocoder","Slapback Delay","Wash Out / Riser","Reverse Reverb","Plate Reverb",
 "Guitar Amp","Phaser","Drum Crush","Stereo Chorus","Bass Resonance","Bit Glitch","Large Hall"};
static const std::array<const char*,24> aliases={
 "Linha 1908","Pixel Dust","Abyss","Velvet Radio","Dispatch 77","Tape Memory",
 "Cabinet Room","Stage Horn","Field Link","Pulse Orbit","Abyss Voice","Glass Sprite",
 "Neon Choir","Echo Brick","Cloud Lift","Ghost Intake","Plate Noir","Amp Ember",
 "Phase Garden","Drum Forge","Chorus Haze","Sub Tunnel","Broken Circuit","Arena Air"};
static const std::array<unsigned,24> colours={
 0xffbf70,0x8eeaff,0x55e4e9,0xffc887,0xff7776,0xffae73,0xe8b879,0xffe47c,
 0x8ee6a6,0xc6a2ff,0xed76bc,0xffd278,0x68f4d8,0xff9b61,0x80d6ff,0xa4a7ff,
 0xf4a9ff,0xffc16f,0x71f3e6,0xff727a,0x8ac5ff,0xb3f67c,0xe7ff78,0xffd09b};
static juce::Colour tint(int i) {return juce::Colour(0xff000000u | colours[size_t(juce::jlimit(0,23,i))]);}
class NocturnEditor;
class NocturnProcessor final : public juce::AudioProcessor {
public:
    juce::AudioProcessorValueTreeState state;
    NocturnDSP dsp;
    static juce::AudioProcessorValueTreeState::ParameterLayout layout() {
        using namespace juce;
        AudioProcessorValueTreeState::ParameterLayout l;
        StringArray presets; for(auto n:names)presets.add(n);
        l.add(std::make_unique<AudioParameterChoice>(ParameterID{"preset",1},"Preset",presets,0));
        const int defaults[5]={78,48,45,20,0};
        const char* ids[]={"mix","drive","tone","motion","gain"};
        const char* labels[]={"Mix","Drive","Tone","Motion","Output"};
        for(int i=0;i<5;++i) {
            auto range=i==4?NormalisableRange<float>(-24,6,.1f):NormalisableRange<float>(0,100,1);
            l.add(std::make_unique<AudioParameterFloat>(ParameterID{ids[i],1},labels[i],range,float(defaults[i])));
        }
        l.add(std::make_unique<AudioParameterChoice>(ParameterID{"chord",1},"Carrier chord",
            StringArray{"C minor","C major","D minor","F minor","G major"},0));
        l.add(std::make_unique<AudioParameterBool>(ParameterID{"bypass",1},"Bypass",false));
        return l;
    }
    NocturnProcessor():AudioProcessor(BusesProperties().withInput("Input",juce::AudioChannelSet::stereo(),true)
      .withOutput("Output",juce::AudioChannelSet::stereo(),true)),
      state(*this,nullptr,"NOCTURN",layout()) {}
    const juce::String getName() const override {return "NOCTURN FX";}
    bool isBusesLayoutSupported(const BusesLayout& l) const override {
        auto in=l.getMainInputChannelSet(),out=l.getMainOutputChannelSet();
        return in==out && (out==juce::AudioChannelSet::mono()||out==juce::AudioChannelSet::stereo());
    }
    void prepareToPlay(double sr,int block) override {dsp.prepare(sr,block);}
    void releaseResources() override {dsp.reset();}
    void processBlock(juce::AudioBuffer<float>& b,juce::MidiBuffer&) override {
        juce::ScopedNoDenormals noDenormals;
        if(state.getRawParameterValue("bypass")->load()>.5f)return;
        auto p=[this](const char* id){return state.getRawParameterValue(id)->load();};
        dsp.process(b,int(p("preset")),p("drive")*.01f,p("tone")*.01f,p("motion")*.01f,
                    p("mix")*.01f,juce::Decibels::decibelsToGain(p("gain")),int(p("chord")));
    }
    bool acceptsMidi() const override{return false;}
    bool producesMidi() const override{return false;}
    bool isMidiEffect() const override{return false;}
    double getTailLengthSeconds() const override{return 5;}
    int getNumPrograms() override{return 1;}
    int getCurrentProgram() override{return 0;}
    void setCurrentProgram(int) override{}
    const juce::String getProgramName(int) override{return {};}
    void changeProgramName(int,const juce::String&) override{}
    void getStateInformation(juce::MemoryBlock& dest) override {
        if(auto xml=state.copyState().createXml())copyXmlToBinary(*xml,dest);
    }
    void setStateInformation(const void* data,int size) override {
        if(auto xml=getXmlFromBinary(data,size)) if(xml->hasTagName(state.state.getType()))state.replaceState(juce::ValueTree::fromXml(*xml));
    }
    bool hasEditor() const override{return true;}
    juce::AudioProcessorEditor* createEditor() override;
};

class DialStyle final : public juce::LookAndFeel_V4 {
public:
    juce::Colour accent=juce::Colour(0xffffbf70);
    void drawRotarySlider(juce::Graphics& g,int x,int y,int w,int h,float pos,float start,float end,juce::Slider&) override {
        auto bounds=juce::Rectangle<float>(float(x),float(y),float(w),float(h)).reduced(8);
        float d=std::min(bounds.getWidth(),bounds.getHeight());
        if(d<16)return;
        auto r=juce::Rectangle<float>(d,d).withCentre(bounds.getCentre());
        auto c=r.getCentre();float radius=d*.5f,angle=start+pos*(end-start);
        juce::Path track,arc;
        track.addCentredArc(c.x,c.y,radius,radius,0,start,end,true);
        arc.addCentredArc(c.x,c.y,radius,radius,0,start,angle,true);
        auto stroke=juce::PathStrokeType(3,juce::PathStrokeType::curved,juce::PathStrokeType::rounded);
        g.setColour(juce::Colour(0xff54475b));g.strokePath(track,stroke);
        g.setColour(accent);g.strokePath(arc,stroke);
        auto bezel=r.reduced(6);
        g.setColour(juce::Colours::black.withAlpha(.65f));g.fillEllipse(bezel.translated(0,3));
        g.setGradientFill(juce::ColourGradient(juce::Colour(0xffa69baa),bezel.getTopLeft(),juce::Colour(0xff24202a),bezel.getBottomRight(),false));
        g.fillEllipse(bezel);
        float pi=juce::MathConstants<float>::pi;
        for(int i=0;i<72;++i) {
            float a=2*pi*float(i)/72, sx=std::sin(a), sy=-std::cos(a);
            float outer=radius-7,inner=radius-12;
            g.setColour(juce::Colours::black.withAlpha(.48f));
            g.drawLine(c.x+sx*inner,c.y+sy*inner,c.x+sx*outer,c.y+sy*outer,.8f);
        }
        auto face=r.reduced(13);
        g.setGradientFill(juce::ColourGradient(juce::Colour(0xff645968),face.getTopLeft(),juce::Colour(0xff211b27),face.getBottomRight(),false));
        g.fillEllipse(face);g.setColour(juce::Colour(0xff84768a));g.drawEllipse(face,1);
        auto inner=face.reduced(3);
        g.setGradientFill(juce::ColourGradient(juce::Colour(0xff4b4050),inner.getCentreX(),inner.getY(),juce::Colour(0xff211a26),inner.getCentreX(),inner.getBottom(),false));
        g.fillEllipse(inner);
        juce::Path needle;needle.addRoundedRectangle(-1.7f,-radius+16,3.4f,std::max(5.0f,radius*.25f),1.4f);
        g.setColour(accent);g.fillPath(needle,juce::AffineTransform::rotation(angle).translated(c.x,c.y));
    }
};
class NocturnEditor final : public juce::AudioProcessorEditor, private juce::Timer, private juce::ListBoxModel {
    NocturnProcessor& proc;
    DialStyle style;
    juce::ListBox list;
    std::array<juce::Slider,5> sliders;
    std::array<juce::Label,5> labels;
    using SA=juce::AudioProcessorValueTreeState::SliderAttachment;
    std::array<std::unique_ptr<SA>,5> attachments;
    juce::ComboBox chord;
    juce::ToggleButton bypass{"Bypass"};
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> chordAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> bypassAttachment;
    juce::Image photo;
    int current=-1;
    bool updating=false;
    juce::Rectangle<int> stage;
    int getNumRows() override {return 24;}
    void paintListBoxItem(int row,juce::Graphics& g,int w,int h,bool selected) override {
        auto c=tint(row);
        if(selected){g.setColour(c.withAlpha(.18f));g.fillRoundedRectangle(2,2,float(w-4),float(h-4),7);}
        auto thumb=juce::ImageCache::getFromMemory(NocturnAssets::data[row],NocturnAssets::sizes[row]);
        if(thumb.isValid())g.drawImageWithin(thumb,7,6,47,h-12,juce::RectanglePlacement::fillDestination);
        g.setColour(c);g.fillRoundedRectangle(7,float(h-7),47,2,1);
        g.setColour(selected?juce::Colours::white:juce::Colour(0xffd7cddd));
        g.setFont(juce::Font(juce::FontOptions(13.0f).withStyle("Bold")));
        g.drawText(names[size_t(row)],61,3,w-65,23,juce::Justification::centredLeft,true);
        g.setColour(juce::Colour(0xffa99bb3));g.setFont(juce::Font(juce::FontOptions(10.5f)));
        g.drawText(aliases[size_t(row)],61,25,w-65,15,juce::Justification::centredLeft,true);
    }
    void setParam(const char* id,float value) {
        if(auto* p=proc.state.getParameter(id)){p->beginChangeGesture();p->setValueNotifyingHost(p->convertTo0to1(value));p->endChangeGesture();}
    }
    void selectedRowsChanged(int row) override {
        if(updating||row<0||row==current)return;
        static const float defaults[24][4]={
          {78,48,45,20},{82,64,62,32},{86,35,28,48},{76,50,48,22},
          {85,68,55,38},{72,48,60,40},{75,35,42,25},{82,72,65,20},
          {88,66,52,35},{80,18,65,72},{90,38,32,28},{90,25,80,72},
          {88,52,68,52},{35,18,65,36},{78,27,50,80},{77,24,62,65},
          {42,15,70,62},{80,68,54,25},{60,22,60,65},{65,72,56,28},
          {58,18,68,56},{70,44,33,32},{85,80,58,80},{55,20,58,85}};
        setParam("preset",float(row));
        const char* ids[]={"mix","drive","tone","motion"};
        for(int i=0;i<4;++i)setParam(ids[i],defaults[row][i]);
        refresh(row);
    }
    void refresh(int row) {
        if(row<0||row>=24||row==current)return;
        current=row;style.accent=tint(row);
        photo=juce::ImageCache::getFromMemory(NocturnAssets::data[row],NocturnAssets::sizes[row]);
        updating=true;list.selectRow(row);updating=false;
        for(auto& s:sliders)s.repaint();
        repaint();
    }
    void timerCallback() override {refresh(int(proc.state.getRawParameterValue("preset")->load()));}
public:
    explicit NocturnEditor(NocturnProcessor& p):AudioProcessorEditor(p),proc(p) {
        setLookAndFeel(&style);
        list.setModel(this);list.setRowHeight(45);list.setColour(juce::ListBox::backgroundColourId,juce::Colour(0xff1d1822));
        addAndMakeVisible(list);
        const char* ids[]={"mix","drive","tone","motion","gain"};
        const char* captions[]={"MISTURA","DRIVE","TIMBRE","MOVIMENTO","SAIDA"};
        for(int i=0;i<5;++i) {
            auto& s=sliders[size_t(i)];s.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
            s.setTextBoxStyle(juce::Slider::TextBoxBelow,false,62,19);
            s.setColour(juce::Slider::textBoxTextColourId,juce::Colours::white);
            s.setColour(juce::Slider::textBoxOutlineColourId,juce::Colours::transparentBlack);
            s.setTextValueSuffix(i==4?" dB":" %");addAndMakeVisible(s);
            auto& l=labels[size_t(i)];l.setText(captions[i],juce::dontSendNotification);
            l.setJustificationType(juce::Justification::centred);l.setColour(juce::Label::textColourId,juce::Colour(0xffc6b8ce));addAndMakeVisible(l);
            attachments[size_t(i)]=std::make_unique<SA>(proc.state,ids[i],s);
        }

        chord.addItemList({"C minor","C major","D minor","F minor","G major"},1);
        addAndMakeVisible(chord);addAndMakeVisible(bypass);
        chordAttachment=std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(proc.state,"chord",chord);
        bypassAttachment=std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(proc.state,"bypass",bypass);
        setResizable(true,true);setResizeLimits(820,560,1500,1000);setSize(1020,660);
        refresh(int(proc.state.getRawParameterValue("preset")->load()));startTimerHz(20);
    }
    ~NocturnEditor() override {list.setModel(nullptr);setLookAndFeel(nullptr);}
    void resized() override {
        auto r=getLocalBounds();int w=r.getWidth(),h=r.getHeight(),side=220;
        list.setBounds(12,98,side,h-156);
        chord.setBounds(20,h-49,side-16,31);
        bypass.setBounds(w-103,16,90,28);
        int left=side+28,mainW=w-left-16;
        stage={left,128,mainW,std::max(180,h-318)};
        int top=stage.getBottom()+28,available=h-top-14;
        for(int i=0;i<5;++i) {
            int x=left+i*mainW/5,ww=mainW/5;
            labels[size_t(i)].setBounds(x,top,ww,19);
            sliders[size_t(i)].setBounds(x+2,top+18,ww-4,available-18);
        }
    }
    void paint(juce::Graphics& g) override {
        auto dark=juce::Colour(0xff14111a),panel=juce::Colour(0xff211a29),edge=juce::Colour(0xff403247);
        auto c=tint(std::max(0,current));
        g.fillAll(dark);g.setColour(panel);g.fillRoundedRectangle(getLocalBounds().toFloat().reduced(5),12);
        g.setColour(juce::Colour(0xff2b2233));g.fillRoundedRectangle(12,58,220,getHeight()-70,10);
        g.setColour(c);g.fillRoundedRectangle(18,15,31,31,8);
        g.setColour(dark);g.setFont(juce::Font(juce::FontOptions(21.0f).withStyle("Bold")));g.drawText("N",18,15,31,31,juce::Justification::centred);
        g.setColour(juce::Colours::white);g.setFont(juce::Font(juce::FontOptions(22.0f).withStyle("Bold")));g.drawText("NOCTURN FX",59,11,210,30,juce::Justification::centredLeft);
        g.setColour(juce::Colour(0xffaa99b6));g.setFont(juce::Font(juce::FontOptions(10.0f)));g.drawText("AUDIO EFFECTS SUITE",60,39,220,14,juce::Justification::centredLeft);
        g.setColour(edge);g.drawHorizontalLine(56,14,float(getWidth()-14));
        g.setColour(juce::Colour(0xffb4a5bf));g.setFont(juce::Font(juce::FontOptions(11.0f).withStyle("Bold")));g.drawText("BIBLIOTECA DE PRESETS",23,68,195,24,juce::Justification::centredLeft);
        g.drawText("PORTADORA VOCODER",22,getHeight()-66,195,16,juce::Justification::centredLeft);
        int left=248;
        g.setColour(c);g.setFont(juce::Font(juce::FontOptions(11.0f).withStyle("Bold")));g.drawText(current>=0?aliases[size_t(current)]:"",left,66,getWidth()-left-20,18,juce::Justification::centredLeft);
        g.setColour(juce::Colours::white);g.setFont(juce::Font(juce::FontOptions(29.0f).withStyle("Bold")));g.drawText(current>=0?names[size_t(current)]:"",left,84,getWidth()-left-20,39,juce::Justification::centredLeft);
        auto area=stage.toFloat();
        g.setGradientFill(juce::ColourGradient(c.darker(2.0f),area.getCentre(),dark,area.getBottomRight(),true));
        g.fillRoundedRectangle(area,12);
        g.setColour(c.withAlpha(.45f));g.drawRoundedRectangle(area.reduced(.7f),12,1);
        {
            juce::Graphics::ScopedSaveState saved(g);
            juce::Path clip;clip.addRoundedRectangle(area,12);g.reduceClipRegion(clip);
            if(photo.isValid()) {
                g.setOpacity(.34f);
                g.drawImageWithin(photo,stage.getX(),stage.getY(),stage.getWidth(),stage.getHeight(),juce::RectanglePlacement::fillDestination);
                g.setOpacity(1);
                g.setColour(juce::Colour(0xff100d15).withAlpha(.48f));g.fillRect(stage);
                g.drawImageWithin(photo,stage.getX()+8,stage.getY()+8,stage.getWidth()-16,stage.getHeight()-16,juce::RectanglePlacement::centred);
            }
        }
        g.setColour(c);g.setFont(juce::Font(juce::FontOptions(10.0f).withStyle("Bold")));
        g.drawText("FX "+juce::String(std::max(0,current)+1).paddedLeft('0',2)+" / 24",stage.getRight()-83,stage.getBottom()-22,74,16,juce::Justification::centredRight);
        g.setColour(juce::Colour(0xffaf9cbb));g.drawText("CONTROLES DO EFEITO",left,stage.getBottom()+4,220,20,juce::Justification::centredLeft);
    }
};
juce::AudioProcessorEditor* NocturnProcessor::createEditor(){return new NocturnEditor(*this);}
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter(){return new NocturnProcessor();}
