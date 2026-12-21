#include "Processor.h"
#include "Editor.h"

namespace
{
constexpr const char* ids[] { "preset", "mix", "drive", "tone", "motion", "gain", "chord", "bypass" };
}
juce::AudioProcessorValueTreeState::ParameterLayout NocturnProcessor::layout()
{
    using namespace juce;
    AudioProcessorValueTreeState::ParameterLayout l;
    StringArray choices; for (auto* name : names) choices.add (name);
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "preset",1 }, "Preset", choices, 0));
    constexpr const char* knobs[] { "mix","drive","tone","motion","gain" };
    constexpr const char* labels[] { "Mix","Drive","Tone","Motion","Output" };
    constexpr float initial[] { 78,48,45,20,0 };
    for (int i=0;i<5;++i)
    {
        auto range = i==4 ? NormalisableRange<float> { -24,6,.1f } : NormalisableRange<float> { 0,100,1 };
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { knobs[i],1 }, labels[i], range, initial[i]));
    }
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "chord",1 }, "Carrier chord",
           StringArray { "C minor","C major","D minor","F minor","G major" }, 0));
    l.add (std::make_unique<AudioParameterBool> (ParameterID { "bypass",1 }, "Bypass", false));
    return l;
}
NocturnProcessor::NocturnProcessor()
    : AudioProcessor (BusesProperties().withInput ("Input",juce::AudioChannelSet::stereo(),true)
                                       .withOutput ("Output",juce::AudioChannelSet::stereo(),true)),
      state (*this,nullptr,"NOCTURN",layout())
{
    for (size_t i=0;i<raw.size();++i) raw[i]=state.getRawParameterValue (ids[i]);
}
bool NocturnProcessor::isBusesLayoutSupported (const BusesLayout& layout) const
{
    const auto out=layout.getMainOutputChannelSet();
    return layout.getMainInputChannelSet()==out && (out==juce::AudioChannelSet::mono()
           || out==juce::AudioChannelSet::stereo());
}
void NocturnProcessor::prepareToPlay (double sr,int block)
{
    dsp.prepare (sr,block);
    for (auto& s:scope) s.store (0,std::memory_order_relaxed);
    peak.store (0,std::memory_order_relaxed);
}
void NocturnProcessor::processBlock (juce::AudioBuffer<float>& b,juce::MidiBuffer&)
{
    juce::ScopedNoDenormals guard;
    auto p=[this] (size_t i) { return raw[i]->load (std::memory_order_relaxed); };
    FxControls c { p(1)*.01f,p(2)*.01f,p(3)*.01f,p(4)*.01f,p(5),
                   juce::roundToInt(p(0)),juce::roundToInt(p(6)),p(7)>.5f };
    dsp.process (b,c);
    const int n=b.getNumSamples();
    if (n<=0 || b.getNumChannels()==0) return;
    float maximum=0;
    for (int i=0;i<n;++i)
        maximum=std::max (maximum,std::abs (b.getSample(0,i)));
    peak.store (maximum,std::memory_order_relaxed);
    for (size_t i=0;i<scopeSize;++i)
        scope[i].store (b.getSample(0,std::min(n-1,int(i*size_t(n)/scopeSize))),std::memory_order_relaxed);
}
void NocturnProcessor::getStateInformation (juce::MemoryBlock& data)
{
    if (auto xml=state.copyState().createXml()) copyXmlToBinary (*xml,data);
}
void NocturnProcessor::setStateInformation (const void* data,int size)
{
    if (auto xml=getXmlFromBinary (data,size))
        if (xml->hasTagName (state.state.getType())) state.replaceState (juce::ValueTree::fromXml (*xml));
}
juce::AudioProcessorEditor* NocturnProcessor::createEditor() { return new NocturnEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new NocturnProcessor(); }
