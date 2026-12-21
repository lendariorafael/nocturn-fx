#pragma once
#include "Processor.h"
#include "PhotoAssets.h"
#include <memory>
#include <vector>

class NocturnLook final : public juce::LookAndFeel_V4
{
public:
    NocturnLook();
    juce::Colour accent { 0xffffbf70 };
    void drawRotarySlider (juce::Graphics&, int,int,int,int,float,float,float,juce::Slider&) override;
};

class ArtworkView final : public juce::Component
{
public:
    explicit ArtworkView (NocturnProcessor& processor) : p (processor) {}
    void select (int index);
    void paint (juce::Graphics&) override;
private:
    NocturnProcessor& p;
    juce::Image image;
    int current = 0;
};

class NocturnEditor final : public juce::AudioProcessorEditor,
                            private juce::Timer, private juce::ListBoxModel
{
public:
    explicit NocturnEditor (NocturnProcessor&);
    ~NocturnEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;
private:
    using Snapshot = std::array<float,8>;
    int getNumRows() override { return static_cast<int> (rows.size()); }
    void paintListBoxItem (int,juce::Graphics&,int,int,bool) override;
    void selectedRowsChanged (int) override;
    void timerCallback() override;
    void rebuild();
    void refresh (int);
    void selectPreset (int);
    void setParam (const char*,float);
    Snapshot capture() const;
    void compare();

    NocturnProcessor& p;
    NocturnLook look;
    ArtworkView artwork;
    juce::TextEditor search;
    juce::ComboBox category, chord;
    juce::ListBox library;
    juce::TextButton bypass { "Bypass" }, ab { "A/B  A" };
    juce::Label chordLabel;
    std::array<juce::Slider,5> sliders;
    std::array<juce::Label,5> labels;
    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    std::array<std::unique_ptr<SliderAttachment>,5> sliderAttachments;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> chordAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> bypassAttachment;
    std::vector<int> rows;
    std::array<Snapshot,2> snapshots {};
    int activeAB = 0, current = -1, categoryIndex = 0;
    bool updating = false;
    float displayPeak = 0;
    juce::Rectangle<int> sideArea, controlArea, headerArea;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (NocturnEditor)
};
