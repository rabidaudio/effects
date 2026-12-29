/*
  ==============================================================================

    This file contains the basic framework code for a JUCE plugin editor.

  ==============================================================================
*/

#include "PluginProcessor.h"
#include "PluginEditor.h"

#include "Mixer.h"

//==============================================================================
NewProjectAudioProcessorEditor::NewProjectAudioProcessorEditor (NewProjectAudioProcessor& p)
    : AudioProcessorEditor (&p), audioProcessor (p)
{
    mixSlider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    mixSlider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 60, 20);
    addAndMakeVisible (mixSlider);
    mixAttachment = std::make_unique<SliderAttachment> (audioProcessor.apvts, "mix", mixSlider);
    
    effectSlider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    effectSlider.setRange(10.0f, 10000.0f);
    effectSlider.setSkewFactorFromMidPoint(1000.0f);
    effectSlider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 60, 20);
    addAndMakeVisible (effectSlider);
    effectAttachment = std::make_unique<SliderAttachment> (audioProcessor.apvts, "cutoff", effectSlider);
    
    volumeSlider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    volumeSlider.setRange(0.0f, 2.0f);
    volumeSlider.setSkewFactorFromMidPoint(0.5f);
    volumeSlider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 60, 20);
    addAndMakeVisible (volumeSlider);
    volumeAttachment = std::make_unique<SliderAttachment> (audioProcessor.apvts, "volume", volumeSlider);

    modeSelect.addItem("Bypass", (int) Mode::BYPASS);
    modeSelect.addItem("Normal", (int) Mode::NORMAL);
    modeSelect.addItem("Tone", (int) Mode::TONE);
    modeSelect.setSelectedId((int) Mode::NORMAL);
    addAndMakeVisible (modeSelect);
    modeAttachment = std::make_unique<ComboBoxAttachment> (audioProcessor.apvts, "mode", modeSelect);

    directionSelect.addItem("HighWet", (int) ToneMode::HIGHPASS_WET);
    directionSelect.addItem("LowWet", (int) ToneMode::LOWPASS_WET);
    directionSelect.setSelectedId((int) ToneMode::HIGHPASS_WET);
    addAndMakeVisible (directionSelect);
    directionAttachment = std::make_unique<ComboBoxAttachment> (audioProcessor.apvts, "direction", directionSelect);
    
    addAndMakeVisible (invertedButton);
    invertedAttachment = std::make_unique<ButtonAttachment> (audioProcessor.apvts, "inverted", invertedButton);
    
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
    int offsetx = 50;
    int offsety = 50;
    
    int sliderw = 100;
    int sliderh = 120;
    mixSlider.setBounds (offsetx + 0*sliderw, offsety, sliderw, sliderh);
    effectSlider.setBounds (offsetx + 1*sliderw, offsety, sliderw, sliderh);
    volumeSlider.setBounds (offsetx + 2*sliderw, offsety, sliderw, sliderh);
    
    int combox = 100;
    int comboy = 30;
    modeSelect.setBounds (offsetx + 0*combox, offsety + sliderh, combox, comboy);
    directionSelect.setBounds (offsetx + 1*combox, offsety + sliderh, combox, comboy);
    invertedButton.setBounds (offsetx + 2*combox, offsety + sliderh, combox, comboy);
}
