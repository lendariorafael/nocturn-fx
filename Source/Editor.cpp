#include "Editor.h"
#include <algorithm>
#include <cmath>

namespace
{
const juce::Colour bg { 0xff100f18 }, panel { 0xff1b1926 }, edge { 0xff383344 };
const juce::Colour ink { 0xfff0ebf5 }, muted { 0xffa79bb6 };
juce::Colour tint (int i) { return juce::Colour (0xff000000u | colours[size_t (std::clamp (i,0,23))]); }
juce::Font font (float size, bool bold=false)
{
    return juce::Font (juce::FontOptions (size, bold ? juce::Font::bold : juce::Font::plain));
}
void card (juce::Graphics& g, juce::Rectangle<float> r)
{
    g.setColour (juce::Colours::black.withAlpha (.3f)); g.fillRoundedRectangle (r.translated (0,3), 11);
    g.setColour (panel); g.fillRoundedRectangle (r, 11);
    g.setColour (edge); g.drawRoundedRectangle (r.reduced (.5f), 11, 1);
}
void caption (juce::Graphics& g, const juce::String& text, juce::Rectangle<int> r)
{
    g.setColour (muted); g.setFont (font (11,true));
    g.drawText (text,r,juce::Justification::centredLeft,true);
}
}

NocturnLook::NocturnLook()
{
    setColour (juce::ComboBox::backgroundColourId, panel);
    setColour (juce::ComboBox::outlineColourId, edge);
    setColour (juce::ComboBox::textColourId, ink);
    setColour (juce::ComboBox::arrowColourId, muted);
    setColour (juce::PopupMenu::backgroundColourId, panel);
    setColour (juce::PopupMenu::textColourId, ink);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, edge);
    setColour (juce::Slider::textBoxTextColourId, ink);
    setColour (juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
    setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    setColour (juce::TextButton::buttonColourId, panel);
    setColour (juce::TextButton::buttonOnColourId, juce::Colour (0xff654253));
    setColour (juce::TextButton::textColourOffId, ink);
    setColour (juce::TextButton::textColourOnId, ink);
}

void NocturnLook::drawRotarySlider (juce::Graphics& g,int x,int y,int w,int h,float value,
                                      float start,float end,juce::Slider&)
{
    auto bounds=juce::Rectangle<float> (float(x),float(y),float(w),float(h)).reduced (5);
    const float radius=std::min (bounds.getWidth(),bounds.getHeight())*.5f;
    if (radius<15) return;
    const auto c=bounds.getCentre();
    auto circle=[&] (float r) { return juce::Rectangle<float> (2*r,2*r).withCentre (c); };
    juce::Path track, arc;
    const float angle=start+value*(end-start);
    track.addCentredArc (c.x,c.y,radius,radius,0,start,end,true);
    arc.addCentredArc (c.x,c.y,radius,radius,0,start,angle,true);
    const juce::PathStrokeType stroke (3,juce::PathStrokeType::curved,juce::PathStrokeType::rounded);
    g.setColour (edge); g.strokePath (track,stroke);
    g.setColour (accent); g.strokePath (arc,stroke);
    const auto rim=circle (radius-6);
    g.setColour (juce::Colours::black.withAlpha (.65f)); g.fillEllipse (rim.translated (0,3));
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xffa89bad),rim.getTopLeft(),
                                             juce::Colour (0xff292232),rim.getBottomRight(),false));
    g.fillEllipse (rim);
    const auto face=circle (radius-10);
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff514757),face.getTopLeft(),
                                             juce::Colour (0xff201b2a),face.getBottomRight(),false));
    g.fillEllipse (face);
    for (int i=0;i<48;++i)
    {
        const float a=float(i)*juce::MathConstants<float>::twoPi/48;
        const float s=std::sin(a), t=-std::cos(a);
        g.setColour (juce::Colours::black.withAlpha (.22f));
        g.drawLine (c.x+s*(radius-12),c.y+t*(radius-12),c.x+s*(radius-15),c.y+t*(radius-15),.7f);
    }
    const auto d=juce::Point<float> (std::sin(angle),-std::cos(angle));
    g.setColour (accent); g.drawLine ({ c+d*(radius*.29f),c+d*(radius*.62f) },3);
}

void ArtworkView::select (int index)
{
    current=std::clamp (index,0,23);
    image=juce::ImageCache::getFromMemory (NocturnAssets::data[size_t(current)],NocturnAssets::sizes[size_t(current)]);
    repaint();
}
void ArtworkView::paint (juce::Graphics& g)
{
    const auto bounds=getLocalBounds().toFloat().reduced (1);
    juce::Path clip; clip.addRoundedRectangle (bounds,12);
    juce::Graphics::ScopedSaveState saved (g);
    g.reduceClipRegion (clip);
    g.fillAll (panel);
    if (image.isValid())
        g.drawImageWithin (image,0,0,getWidth(),getHeight(),juce::RectanglePlacement::fillDestination);
    const auto accent=tint(current);
    const float h=float(getHeight()), w=float(getWidth());
    g.setGradientFill (juce::ColourGradient (bg.withAlpha (.88f),0,h,
                                             bg.withAlpha (.04f),0,h*.15f,false));
    g.fillRect (bounds);
    g.setGradientFill (juce::ColourGradient (bg.withAlpha (.58f),0,0,bg.withAlpha (0.f),w*.6f,0,false));
    g.fillRect (bounds);
    g.setColour (bg.withAlpha (.76f)); g.fillRoundedRectangle (12,12,98,23,6);
    g.setColour (accent); g.setFont (font(10,true));
    g.drawText ("FX  "+juce::String(current+1).paddedLeft('0',2)+" / 24",19,12,87,23,juce::Justification::centredLeft);
    const int scopeH=43, textBottom=getHeight()-scopeH-8;
    g.setColour (accent); g.setFont (font (12,true));
    g.drawText (aliases[size_t(current)],18,textBottom-59,getWidth()-36,19,juce::Justification::centredLeft,true);
    g.setColour (ink); g.setFont (font (std::min (31.f,w/20),true));
    g.drawText (names[size_t(current)],17,textBottom-40,getWidth()-34,38,juce::Justification::centredLeft,true);
    g.setColour (bg.withAlpha (.83f)); g.fillRect (0,getHeight()-scopeH,getWidth(),scopeH);
    g.setColour (muted); g.setFont (font (10,true));
    g.drawText ("SAÍDA",15,getHeight()-scopeH,48,scopeH,juce::Justification::centredLeft);
    juce::Path wave;
    const float x0=70, width=std::max (1.f,w-x0-16), mid=h-scopeH*.5f;
    for (size_t i=0;i<NocturnProcessor::scopeSize;++i)
    {
        const float x=x0+width*float(i)/float(NocturnProcessor::scopeSize-1);
        const float sample=std::clamp (p.scope[i].load(std::memory_order_relaxed),-1.f,1.f);
        const float y=mid-sample*scopeH*.38f;
        if (i==0) wave.startNewSubPath(x,y); else wave.lineTo(x,y);
    }
    g.setColour (accent.withAlpha (.85f)); g.strokePath (wave,juce::PathStrokeType (1.4f));
    g.setColour (accent.withAlpha (.48f)); g.drawRoundedRectangle (bounds.reduced (.5f),12,1);
}

NocturnEditor::NocturnEditor (NocturnProcessor& processor)
    : AudioProcessorEditor (processor), p (processor), artwork (processor)
{
    setLookAndFeel (&look);
    search.setTextToShowWhenEmpty ("Pesquisar presets",muted);
    search.setColour (juce::TextEditor::backgroundColourId,panel);
    search.setColour (juce::TextEditor::textColourId,ink);
    search.setColour (juce::TextEditor::outlineColourId,edge);
    search.setColour (juce::TextEditor::focusedOutlineColourId,tint(0));
    search.setInputRestrictions (60);
    search.onTextChange=[this] { rebuild(); };
    addAndMakeVisible (search);
    for (size_t i=0;i<groupNames.size();++i) category.addItem (groupNames[i],int(i)+1);
    category.setSelectedId (1,juce::dontSendNotification);
    category.onChange=[this] { categoryIndex=std::max(0,category.getSelectedId()-1); rebuild(); };
    addAndMakeVisible (category);
    library.setModel (this); library.setRowHeight (53);
    library.setColour (juce::ListBox::backgroundColourId,panel);
    library.setColour (juce::ScrollBar::thumbColourId,edge);
    addAndMakeVisible (library); addAndMakeVisible (artwork);

    constexpr const char* ids[] { "mix","drive","tone","motion","gain" };
    constexpr const char* titles[] { "MISTURA","DRIVE","TIMBRE","MOVIMENTO","SAÍDA" };
    for (size_t i=0;i<sliders.size();++i)
    {
        auto& s=sliders[i];
        s.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        s.setRotaryParameters (juce::MathConstants<float>::pi*1.25f,juce::MathConstants<float>::pi*2.75f,true);
        s.setTextBoxStyle (juce::Slider::TextBoxBelow,false,76,19);
        s.setTextValueSuffix (i==4 ? " dB" : " %"); s.setName (titles[i]);
        addAndMakeVisible (s);
        labels[i].setText (titles[i],juce::dontSendNotification);
        labels[i].setJustificationType (juce::Justification::centred);
        labels[i].setColour (juce::Label::textColourId,muted); labels[i].setFont (font(11,true));
        addAndMakeVisible (labels[i]);
        sliderAttachments[i]=std::make_unique<SliderAttachment> (p.state,ids[i],s);
    }
    chord.addItemList (juce::StringArray { "C minor","C major","D minor","F minor","G major" },1);
    chordLabel.setText ("PORTADORA",juce::dontSendNotification);
    chordLabel.setColour (juce::Label::textColourId,muted); chordLabel.setFont (font(11,true));
    addAndMakeVisible (chord); addAndMakeVisible (chordLabel);
    chordAttachment=std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (p.state,"chord",chord);
    bypass.setClickingTogglesState (true);
    bypassAttachment=std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (p.state,"bypass",bypass);
    ab.onClick=[this] { compare(); };
    addAndMakeVisible (bypass); addAndMakeVisible (ab);
    snapshots[0]=snapshots[1]=capture();
    rebuild(); refresh (juce::roundToInt (p.state.getRawParameterValue("preset")->load()));
    setResizable (true,true); setResizeLimits (900,600,1600,1050); setSize (1100,720);
    startTimerHz (30);
}
NocturnEditor::~NocturnEditor()
{
    stopTimer(); library.setModel (nullptr); setLookAndFeel (nullptr);
}
void NocturnEditor::setParam (const char* id,float value)
{
    if (auto* q=p.state.getParameter(id))
    {
        q->beginChangeGesture(); q->setValueNotifyingHost(q->convertTo0to1(value)); q->endChangeGesture();
    }
}
void NocturnEditor::rebuild()
{
    updating=true; rows.clear();
    const auto query=search.getText().trim();
    for (int i=0;i<24;++i)
        if ((categoryIndex==0 || groups[size_t(i)]==categoryIndex)
            && (query.isEmpty() || juce::String(names[size_t(i)]).containsIgnoreCase(query)
                || juce::String(aliases[size_t(i)]).containsIgnoreCase(query)))
            rows.push_back(i);
    library.updateContent();
    const auto it=std::find(rows.begin(),rows.end(),current);
    if (it==rows.end()) library.deselectAllRows();
    else library.selectRow (int(std::distance(rows.begin(),it)),false);
    updating=false; library.repaint();
}
void NocturnEditor::paintListBoxItem (int row,juce::Graphics& g,int w,int h,bool selected)
{
    if (row<0 || size_t(row)>=rows.size()) return;
    const int id=rows[size_t(row)]; const auto accent=tint(id);
    if (selected)
    {
        g.setColour (accent.withAlpha (.16f)); g.fillRoundedRectangle (2,2,float(w-4),float(h-4),8);
        g.setColour (accent); g.fillRoundedRectangle (2,8,3,float(h-16),1.5f);
    }
    auto thumb=juce::ImageCache::getFromMemory (NocturnAssets::data[size_t(id)],NocturnAssets::sizes[size_t(id)]);
    if (thumb.isValid()) g.drawImageWithin (thumb,10,7,57,h-14,juce::RectanglePlacement::fillDestination);
    g.setColour (selected ? ink : juce::Colour (0xffd7cfdf)); g.setFont (font (13,true));
    g.drawText (names[size_t(id)],74,3,w-78,24,juce::Justification::centredLeft,true);
    g.setColour (muted); g.setFont (font (11));
    g.drawText (aliases[size_t(id)],74,26,w-78,18,juce::Justification::centredLeft,true);
}
void NocturnEditor::selectedRowsChanged (int row)
{
    if (!updating && row>=0 && size_t(row)<rows.size() && rows[size_t(row)]!=current)
        selectPreset (rows[size_t(row)]);
}
void NocturnEditor::selectPreset (int id)
{
    setParam ("preset",float(id));
    constexpr const char* ids[] { "mix","drive","tone","motion" };
    for (int i=0;i<4;++i) setParam (ids[i],defaults[size_t(id)][size_t(i)]);
    refresh (id);
}
void NocturnEditor::refresh (int id)
{
    id=std::clamp (id,0,23);
    if (current==id) return;
    current=id; look.accent=tint(id); artwork.select(id);
    const bool vocoder=id==12;
    chord.setVisible(vocoder); chordLabel.setVisible(vocoder);
    const auto it=std::find(rows.begin(),rows.end(),id);
    updating=true;
    if (it!=rows.end()) library.selectRow (int(std::distance(rows.begin(),it)),true);
    else library.deselectAllRows();
    updating=false;
    for (auto& s:sliders) s.repaint();
    library.repaint(); repaint();
}
NocturnEditor::Snapshot NocturnEditor::capture() const
{
    constexpr const char* ids[] { "preset","mix","drive","tone","motion","gain","chord","bypass" };
    Snapshot s {};
    for (size_t i=0;i<s.size();++i) s[i]=p.state.getRawParameterValue(ids[i])->load(std::memory_order_relaxed);
    return s;
}
void NocturnEditor::compare()
{
    snapshots[size_t(activeAB)]=capture(); activeAB=1-activeAB;
    constexpr const char* ids[] { "preset","mix","drive","tone","motion","gain","chord","bypass" };
    for (size_t i=0;i<8;++i) setParam(ids[i],snapshots[size_t(activeAB)][i]);
    ab.setButtonText (activeAB==0 ? "A/B  A" : "A/B  B");
    refresh (juce::roundToInt (snapshots[size_t(activeAB)][0]));
}
void NocturnEditor::timerCallback()
{
    refresh (juce::roundToInt (p.state.getRawParameterValue("preset")->load(std::memory_order_relaxed)));
    const float target=p.peak.load(std::memory_order_relaxed);
    displayPeak+=(target-displayPeak)*(target>displayPeak ? .6f : .12f);
    artwork.repaint(); repaint (headerArea);
}
void NocturnEditor::resized()
{
    const int w=getWidth(), h=getHeight(), side=std::clamp (int(w*.245f),230,320);
    headerArea={ 0,0,w,68 };
    sideArea={ 12,78,side,h-90 };
    search.setBounds (sideArea.getX()+10,sideArea.getY()+37,side-20,31);
    category.setBounds (sideArea.getX()+10,sideArea.getY()+74,side-20,31);
    library.setBounds (sideArea.getX()+5,sideArea.getY()+113,side-10,sideArea.getHeight()-120);
    const int x=sideArea.getRight()+12, mainW=w-x-12;
    const int stageH=std::clamp (int((h-90)*.49f),215,440);
    artwork.setBounds (x,78,mainW,stageH);
    controlArea={ x,90+stageH,mainW,h-(90+stageH)-45 };
    const int knobTop=controlArea.getY()+28;
    const int knobH=std::max(75,controlArea.getBottom()-knobTop-8);
    for (int i=0;i<5;++i)
    {
        const int left=x+int(i*mainW/5), right=x+int((i+1)*mainW/5);
        labels[size_t(i)].setBounds (left,knobTop,right-left,19);
        sliders[size_t(i)].setBounds (left+4,knobTop+20,right-left-8,knobH-20);
    }
    chordLabel.setBounds (x+8,h-34,80,24); chord.setBounds (x+92,h-37,140,29);
    bypass.setBounds (w-104,19,90,32); ab.setBounds (w-184,19,70,32);
}
void NocturnEditor::paint (juce::Graphics& g)
{
    g.fillAll (bg);
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff2a2237),0,0,bg,float(getWidth()),68,false));
    g.fillRect (headerArea);
    const auto accent=tint(std::max(0,current));
    g.setColour (accent); g.fillRoundedRectangle (14,14,39,39,10);
    g.setColour (bg);
    for (int i=0;i<5;++i)
    {
        const float height=8+float((i*7)%13);
        g.fillRoundedRectangle (21.f+i*5.5f,33.5f-height*.5f,2.5f,height,1.2f);
    }
    g.setColour (ink); g.setFont (font(23,true)); g.drawText ("NOCTURN FX",62,10,220,30,juce::Justification::centredLeft);
    g.setColour (muted); g.setFont (font(10,true)); g.drawText ("AUDIO EFFECTS SUITE",63,39,225,16,juce::Justification::centredLeft);
    const int meterX=std::max(290,getWidth()-330), meterW=110;
    g.setColour (edge); g.fillRoundedRectangle (float(meterX),23,float(meterW),7,3);
    g.setColour (accent); g.fillRoundedRectangle (float(meterX),23,meterW*std::clamp(displayPeak,0.f,1.f),7,3);
    g.setColour (muted); g.setFont (font(10,true));
    g.drawText ("OUTPUT  "+(displayPeak>0.0001f ? juce::String(juce::Decibels::gainToDecibels(displayPeak),1)+" dB" : "-inf dB"),
                meterX,33,meterW+10,18,juce::Justification::centredLeft);
    card (g,sideArea.toFloat()); card (g,controlArea.toFloat());
    caption (g,"BIBLIOTECA  /  24 FX",sideArea.withX(sideArea.getX()+12).withY(sideArea.getY()+7).withHeight(25));
    caption (g,"CONTROLES DO EFEITO",controlArea.withX(controlArea.getX()+13).withY(controlArea.getY()+3).withHeight(23));
    if (current!=12)
        caption (g,"VST3  /  STEREO FX",juce::Rectangle<int>(controlArea.getX()+8,getHeight()-35,260,25));
}
