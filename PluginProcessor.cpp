// Copyright 2026 <Justin Young>
// Software useage is from JUCE
// Some of the code is writen by gemini but changed as personalization for better code.

/*
  ==============================================================================

    This file contains the basic framework code for a JUCE plugin processor.

  ==============================================================================
*/

#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "JuceHeader.h"
#include <juce_dsp/juce_dsp.h>

//==============================================================================
BasicSynthAudioProcessor::BasicSynthAudioProcessor()
#ifndef JucePlugin_PreferredChannelConfigurations
     : AudioProcessor (BusesProperties()
                     #if ! JucePlugin_IsMidiEffect
                      #if ! JucePlugin_IsSynth
                       .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                      #endif
                       .withOutput ("Output", juce::AudioChannelSet::stereo(), true)
                     #endif
                       )
#endif
{
    // Create 8 empty voices ready to be used
    myVoices.resize(8);
}

BasicSynthAudioProcessor::~BasicSynthAudioProcessor()
{
}

//==============================================================================
const juce::String BasicSynthAudioProcessor::getName() const
{
    return JucePlugin_Name;
}

bool BasicSynthAudioProcessor::acceptsMidi() const
{
   #if JucePlugin_WantsMidiInput
    return true;
   #else
    return false;
   #endif
}

bool BasicSynthAudioProcessor::producesMidi() const
{
   #if JucePlugin_ProducesMidiOutput
    return true;
   #else
    return false;
   #endif
}

bool BasicSynthAudioProcessor::isMidiEffect() const
{
   #if JucePlugin_IsMidiEffect
    return true;
   #else
    return false;
   #endif
}

double BasicSynthAudioProcessor::getTailLengthSeconds() const
{
    return 0.0;
}

int BasicSynthAudioProcessor::getNumPrograms()
{
    return 1;   // NB: some hosts don't cope very well if you tell them there are 0 programs,
                // so this should be at least 1, even if you're not really implementing programs.
}

int BasicSynthAudioProcessor::getCurrentProgram()
{
    return 0;
}

void BasicSynthAudioProcessor::setCurrentProgram (int index)
{
}

const juce::String BasicSynthAudioProcessor::getProgramName (int index)
{
    return {};
}

void BasicSynthAudioProcessor::changeProgramName (int index, const juce::String& newName)
{
}

//==============================================================================
void BasicSynthAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    currentSampleRate = sampleRate;

    //// updates the angleDelta for a specific frequency (e.g. 440Hz = A4)
    //auto cyclesPerSample = 440.0 / currentSampleRate;
    //angleDelta1 = cyclesPerSample * 2.0 * juce::MathConstants<double>::pi;


    juce::dsp::ProcessSpec spec;
    spec.sampleRate = sampleRate;
    spec.maximumBlockSize = samplesPerBlock;
    spec.numChannels = getTotalNumOutputChannels();

    // 1. Prepare the filter
    lowPassFilter.prepare(spec);

    // 2. Set the Type (Note the new Enum location)
    lowPassFilter.setType(juce::dsp::StateVariableTPTFilterType::lowpass);

    // 3. Set the parameters DIRECTLY on the filter
    lowPassFilter.setCutoffFrequency(cutoffFrequency);
    lowPassFilter.setResonance(resonance);
}

void BasicSynthAudioProcessor::releaseResources()
{
    // When playback stops, you can use this as an opportunity to free up any
    // spare memory, etc.
}

#ifndef JucePlugin_PreferredChannelConfigurations
bool BasicSynthAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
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

// Delta for A Chord
void BasicSynthAudioProcessor::calculateChordDeltas(double f1, double f2, double f3, double& d1, double& d2, double& d3) {
    double factor = 2.0 * juce::MathConstants<double>::pi / currentSampleRate;
    d1 = f1 * factor;
    d2 = f2 * factor;
    d3 = f3 * factor;
}



float BasicSynthAudioProcessor::squareWave(auto currentAngle) {

    float squareSample = (currentAngle < juce::MathConstants<double>::pi) ? 1.0f : -1.0f;

    return squareSample;
}

void BasicSynthAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    // Clears the buffer so we don't hear garbage noise
    buffer.clear();

    // This takes any clicks from the UI keyboard and ads them to the 'midiMessages' queue
    keyboardState.processNextMidiBuffer(midiMessages, 0, buffer.getNumSamples(), true);

    // PROCESS MIDI EVENTS (Note On / Note Off)
    for (const auto metadata : midiMessages) {
        auto message = metadata.getMessage();

        if (message.isNoteOn()) {
            // Find a voice that isn't playing anything right now
            for (auto& voice : myVoices) {
                if (!voice.active) {
                    voice.startNote(message.getNoteNumber(), message.getFloatVelocity(), currentSampleRate);
                    break; // We found a voice, stop looking!
                }
            }
        }
        else if (message.isNoteOff()) {

            // Find the voice playing this specific note and turn it off
            for (auto& voice : myVoices) {
                if (voice.active && voice.noteNumber == message.getNoteNumber()) {
                    voice.stopNote();
                    break;
                }
            }
        }

    }

    // GENERATE AUDIO
    auto* leftChannel = buffer.getWritePointer(0);
    auto* rightChannel = buffer.getWritePointer(1);

    for (int sample = 0; sample < buffer.getNumSamples(); ++sample) {
        float sumOfVoices = 0.0f;

        // Loop through all 8 voices
        for (auto& voice : myVoices) {
            if (voice.active) {

                // Calculate the wave for this voice
                // (Using your square wave logic here)
                float currentSample = (voice.currentAngle < juce::MathConstants<double>::pi) ? 1.0f : -1.0f;

                // Add it to the mix, scaled by velocity
                sumOfVoices += currentSample * voice.velocity;

                // Advance the angle
                voice.currentAngle += voice.angleDelta;
                if (voice.currentAngle >= 2.0 * juce::MathConstants<double>::pi)
                    voice.currentAngle -= 2.0 * juce::MathConstants<double>::pi;
            }
        }

        // Apply Gain (prevent clipping when playing chords)
        sumOfVoices *= 0.1f;
        float driven = sumOfVoices * softDrive;
        // float driven = sumOfVoices * softDrive;
        // float driven = sumOfVoices * maxDrive;
        float clipped = std::clamp(driven, -clipThreshold, clipThreshold);
        float finalOutput = clipped / clipThreshold;

        leftChannel[sample] = finalOutput;
        rightChannel[sample] = finalOutput;
    }
    // 1. Update filter with current slider values
    lowPassFilter.setCutoffFrequency(cutoffFrequency);
    lowPassFilter.setResonance(resonance);

    // 2. Wrap the buffer we just filled into a DSP block
    juce::dsp::AudioBlock<float> block(buffer);

    // 3. Process the entire block through the filter
    juce::dsp::ProcessContextReplacing<float> context(block);
    lowPassFilter.process(context);
}

//==============================================================================
bool BasicSynthAudioProcessor::hasEditor() const
{
    return true; // (change this to false if you choose to not supply an editor)
}

juce::AudioProcessorEditor* BasicSynthAudioProcessor::createEditor()
{
    return new BasicSynthAudioProcessorEditor (*this);
}

//==============================================================================
void BasicSynthAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    // You should use this method to store your parameters in the memory block.
    // You could do that either as raw data, or use the XML or ValueTree classes
    // as intermediaries to make it easy to save and load complex data.
}

void BasicSynthAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    // You should use this method to restore your parameters from this memory block,
    // whose contents will have been created by the getStateInformation() call.
}

//==============================================================================
// This creates new instances of the plugin..
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new BasicSynthAudioProcessor();
}
