/*
  ==============================================================================

    This file contains the basic framework code for a JUCE plugin editor.

  ==============================================================================
*/

#include "PluginProcessor.h"
#include "PluginEditor.h"

#include "DSP.h"

//==============================================================================
NewProjectAudioProcessorEditor::NewProjectAudioProcessorEditor (NewProjectAudioProcessor& p)
    : AudioProcessorEditor (&p), audioProcessor (p)
{
    mixSlider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    mixSlider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 60, 20);
    addAndMakeVisible (mixSlider);

    mixAttachment = std::make_unique<SliderAttachment> (audioProcessor.apvts, "mix", mixSlider);

    modeSelect.addItem("Bypass", (int) Mode::MODE_BYPASS);
    modeSelect.addItem("Normal", (int) Mode::MODE_NORMAL);
    modeSelect.addItem("Tone", (int) Mode::MODE_TONE);
    modeSelect.setSelectedId((int) Mode::MODE_NORMAL);
    addAndMakeVisible (modeSelect);
    modeAttachment = std::make_unique<ComboBoxAttachment> (audioProcessor.apvts, "mode", modeSelect);
    
    cutoffSlider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    cutoffSlider.setRange(10.0f, 10000.0f);
    cutoffSlider.setSkewFactorFromMidPoint(1000.0f);
    cutoffSlider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 60, 20);
    addAndMakeVisible (cutoffSlider);

    cutoffAttachment = std::make_unique<SliderAttachment> (audioProcessor.apvts, "cutoff", cutoffSlider);

    directionSelect.addItem("HighWet", (int) ToneMixerDirection::HIGH_PASS_WET);
    directionSelect.addItem("LowWet", (int) ToneMixerDirection::LOW_PASS_WET);
    directionSelect.setSelectedId((int) ToneMixerDirection::HIGH_PASS_WET);
    addAndMakeVisible (directionSelect);
    directionAttachment = std::make_unique<ComboBoxAttachment> (audioProcessor.apvts, "direction", directionSelect);
    
    // Make sure that before the constructor has finished, you've set the
    // editor's size to whatever you need it to be.
    setSize (400, 300);
}

NewProjectAudioProcessorEditor::~NewProjectAudioProcessorEditor()
{
}

//==============================================================================
void NewProjectAudioProcessorEditor::paint (juce::Graphics& g)
{
    // (Our component is opaque, so we must completely fill the background with a solid colour)
    g.fillAll (getLookAndFeel().findColour (juce::ResizableWindow::backgroundColourId));

//    g.setColour (juce::Colours::white);
//    g.setFont (juce::FontOptions (15.0f));
//    g.drawFittedText ("Hello World! 2", getLocalBounds(), juce::Justification::centred, 1);
}

void NewProjectAudioProcessorEditor::resized()
{
    // This is generally where you'll want to lay out the positions of any
    // subcomponents in your editor..
    mixSlider.setBounds (50, 50, 100, 120);
    modeSelect.setBounds (50, 200, 100, 30);
    cutoffSlider.setBounds(200, 50, 100, 120);
    directionSelect.setBounds(200, 200, 100, 30);
}
