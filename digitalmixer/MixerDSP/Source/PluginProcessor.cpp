/*
  ==============================================================================

    This file contains the basic framework code for a JUCE plugin processor.

  ==============================================================================
*/

#include "PluginProcessor.h"
#include "PluginEditor.h"

//==============================================================================
NewProjectAudioProcessor::NewProjectAudioProcessor()
#ifndef JucePlugin_PreferredChannelConfigurations
     : AudioProcessor (BusesProperties()
//#ifdef JucePlugin_Build_Standalone
//                       .withInput("Input", juce::AudioChannelSet::stereo(), true)
//                       .withOutput("Output", juce::AudioChannelSet::stereo(), true)
//#else
                       .withInput("IN", juce::AudioChannelSet::mono(), true)
                       .withInput("RECV", juce::AudioChannelSet::mono(), true)
                       .withOutput("SEND", juce::AudioChannelSet::mono(), true)
                       .withOutput("OUT", juce::AudioChannelSet::mono(), true)
//#endif
                    ),

    apvts (*this, nullptr, "Parameters", createParameterLayout())
#endif
{
}

NewProjectAudioProcessor::~NewProjectAudioProcessor()
{
}

//==============================================================================
const juce::String NewProjectAudioProcessor::getName() const
{
    return JucePlugin_Name;
}

bool NewProjectAudioProcessor::acceptsMidi() const
{
   #if JucePlugin_WantsMidiInput
    return true;
   #else
    return false;
   #endif
}

bool NewProjectAudioProcessor::producesMidi() const
{
   #if JucePlugin_ProducesMidiOutput
    return true;
   #else
    return false;
   #endif
}

bool NewProjectAudioProcessor::isMidiEffect() const
{
   #if JucePlugin_IsMidiEffect
    return true;
   #else
    return false;
   #endif
}

double NewProjectAudioProcessor::getTailLengthSeconds() const
{
    return 0.0;
}

int NewProjectAudioProcessor::getNumPrograms()
{
    return 1;   // NB: some hosts don't cope very well if you tell them there are 0 programs,
                // so this should be at least 1, even if you're not really implementing programs.
}

int NewProjectAudioProcessor::getCurrentProgram()
{
    return 0;
}

void NewProjectAudioProcessor::setCurrentProgram (int index)
{
}

const juce::String NewProjectAudioProcessor::getProgramName (int index)
{
    return {};
}

void NewProjectAudioProcessor::changeProgramName (int index, const juce::String& newName)
{
}

//==============================================================================
void NewProjectAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    // Use this method as the place to do any pre-playback
    // initialisation that you need..
    app_.prepare(sampleRate, samplesPerBlock);
}

void NewProjectAudioProcessor::releaseResources()
{
    // When playback stops, you can use this as an opportunity to free up any
    // spare memory, etc.
    app_.cleanup();
}

#ifndef JucePlugin_PreferredChannelConfigurations
bool NewProjectAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
  #if JucePlugin_IsMidiEffect
    juce::ignoreUnused (layouts);
    return true;
  #else
    // This is the place where you check if the layout is supported.
    // In this template code we only support mono or stereo.
    // Some plugin hosts, such as certain GarageBand versions, will only
    // load plugins that support stereo bus layouts.
    if (layouts.getMainOutputChannelSet() != juce::AudioChannelSet::mono()
     && layouts.getMainOutputChannelSet() != juce::AudioChannelSet::stereo())
        return false;

    // This checks if the input layout matches the output layout
   #if ! JucePlugin_IsSynth
    if (layouts.getMainOutputChannelSet() != layouts.getMainInputChannelSet())
        return false;
   #endif

    return true;
  #endif
}
#endif

void NewProjectAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    juce::ScopedNoDenormals noDenormals;
    auto totalNumInputChannels  = getTotalNumInputChannels();
    auto totalNumOutputChannels = getTotalNumOutputChannels();
    
    // TODO: hold pointers instead
    float mix = apvts.getRawParameterValue ("mix")->load();
    Mode mode = (Mode) apvts.getRawParameterValue ("mode")->load();
    
    float cutoff = apvts.getRawParameterValue("cutoff")->load();
    ToneMixerDirection direction = (ToneMixerDirection) apvts.getRawParameterValue ("direction")->load();
    
    app_.setMix(mix);
    app_.setMode(mode);
    app_.setCutoff(cutoff);
    app_.setToneDirection(direction);
    
    app_.processBlock(
                                buffer.getReadPointer(0 % totalNumInputChannels),
                                buffer.getWritePointer(0 % totalNumOutputChannels),
                                buffer.getReadPointer(1 % totalNumInputChannels),
                                buffer.getWritePointer(1 % totalNumOutputChannels),
                                buffer.getNumSamples());
}

//==============================================================================
bool NewProjectAudioProcessor::hasEditor() const
{
    return true; // (change this to false if you choose to not supply an editor)
}

juce::AudioProcessorEditor* NewProjectAudioProcessor::createEditor()
{
    return new NewProjectAudioProcessorEditor (*this);
}

//==============================================================================
void NewProjectAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    // You should use this method to store your parameters in the memory block.
    // You could do that either as raw data, or use the XML or ValueTree classes
    // as intermediaries to make it easy to save and load complex data.
}

void NewProjectAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    // You should use this method to restore your parameters from this memory block,
    // whose contents will have been created by the getStateInformation() call.
}

//==============================================================================
// This creates new instances of the plugin..
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new NewProjectAudioProcessor();
}


juce::AudioProcessorValueTreeState::ParameterLayout NewProjectAudioProcessor::createParameterLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;

    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "mix", 1 }, // Parameter ID + version hint
        "Mix",                          // Display name
        0.0f,                            // Minimum value
        1.0f,                            // Maximum value
        0.5f                             // Default value
    ));
    
    layout.add (std::make_unique<juce::AudioParameterInt> (
        juce::ParameterID { "mode", 1 }, // Parameter ID + version hint
        "Mode",                          // Display name
        1,                            // Minimum value
        3,                            // Maximum value
        2                             // Default value
    ));
    
    layout.add (std::make_unique<juce::AudioParameterInt> (
        juce::ParameterID { "direction", 1 }, // Parameter ID + version hint
        "Tone Direction",                          // Display name
        1,                            // Minimum value
        2,                            // Maximum value
        1                             // Default value
    ));
    
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "cutoff", 1 }, // Parameter ID + version hint
        "Cutoff",                          // Display name
        10.0f,                            // Minimum value
        1000.0f,                            // Maximum value
        100.0f                             // Default value
    ));
    

    return layout;
}
