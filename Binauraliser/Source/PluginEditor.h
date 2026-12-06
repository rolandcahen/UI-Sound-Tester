#pragma once

#include <juce_audio_utils/juce_audio_utils.h>
#include "PluginProcessor.h"

//==============================================================================
// Vue de dessus : le centre est le zénith, le cercle épais l'horizon, le bord
// extérieur le nadir. L'avant est en haut, la gauche à gauche.
class SpaceView : public juce::Component
{
public:
    explicit SpaceView (BinauraliserProcessor&);

    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;

    std::array<float, bn::maxSources> levels {};
    int selected = -1;
    std::function<void (int)> onSelect;

private:
    juce::Point<float> toScreen (float az, float el) const;
    void fromScreen (juce::Point<float>, float& az, float& el) const;
    int  hitSource (juce::Point<float>) const;
    float radius() const;

    BinauraliserProcessor& proc;
    int dragging = -1;
    float dragEl = 0.0f;
};

//==============================================================================
class SourceRow : public juce::Component
{
public:
    SourceRow (BinauraliserProcessor&, int index);
    void resized() override;
    void paint (juce::Graphics&) override;
    void refreshName();

    bool highlighted = false;

private:
    using Att = juce::AudioProcessorValueTreeState::SliderAttachment;
    BinauraliserProcessor& proc;
    int index;
    juce::Label name;
    juce::Slider az, el, dist, gain;
    std::unique_ptr<Att> azAtt, elAtt, distAtt, gainAtt;
};

//==============================================================================
class BinauraliserEditor : public juce::AudioProcessorEditor,
                           private juce::Timer
{
public:
    explicit BinauraliserEditor (BinauraliserProcessor&);
    ~BinauraliserEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void rebuildRows();
    void chooseSofa();

    BinauraliserProcessor& proc;
    SpaceView space;
    juce::OwnedArray<SourceRow> rows;

    juce::Label layoutLabel, hrtfLabel, hrtfName, rotLabel, masterLabel, headerAz, headerEl, headerDist, headerGain;
    juce::Label floorLabel, ceilLabel, reflLevelHeader, reflHeightHeader, reflDampHeader;
    juce::Slider floorGainSlider, floorHeightSlider, floorDampSlider, ceilGainSlider, ceilHeightSlider, ceilDampSlider;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> floorGainAtt, floorHeightAtt, floorDampAtt,
                                                                          ceilGainAtt, ceilHeightAtt, ceilDampAtt;
    juce::ComboBox layoutBox;
    juce::TextButton applyLayoutBtn, loadSofaBtn, defaultHrtfBtn;
    juce::Slider rotSlider, masterSlider;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> rotAtt, masterAtt;
    std::unique_ptr<juce::FileChooser> chooser;

    juce::Label status;
    std::unique_ptr<juce::TooltipWindow> tooltipWindow;
    std::array<float, 2> outLevels {};
    int lastStamp = -1, lastSources = -1;

    juce::LookAndFeel_V4 lnf { juce::LookAndFeel_V4::getMidnightColourScheme() };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (BinauraliserEditor)
};
