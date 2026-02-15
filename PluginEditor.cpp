/*
  ==============================================================================

    This file contains the basic framework code for a JUCE plugin editor.

  ==============================================================================
*/

#include "PluginProcessor.h"
#include "PluginEditor.h"

//==============================================================================
BasicSynthAudioProcessorEditor::BasicSynthAudioProcessorEditor(BasicSynthAudioProcessor& p)
    : AudioProcessorEditor(&p), audioProcessor(p),
    keyboardComponent(p.keyboardState, juce::MidiKeyboardComponent::horizontalKeyboard)
{
    addAndMakeVisible(keyboardComponent);

    // 1. Set the range (20Hz to 2000Hz) and use a logarithmic scale (better for ears)
    //freqSlider.setRange(20.0, 2000.0);
    //freqSlider.setSkewFactorFromMidPoint(440.0);
    //freqSlider.setValue(440.0);

    //// 2. Define what happens when the slider moves
    //freqSlider.onValueChange = [this] {
    //    audioProcessor.frequency = freqSlider.getValue();
    //    };

    //// 3. Make the slider visible
    //addAndMakeVisible(freqSlider);

    // Make sure that before the constructor has finished, you've set the
    // editor's size to whatever you need it to be.
    setSize (600, 400);
}

BasicSynthAudioProcessorEditor::~BasicSynthAudioProcessorEditor()
{
}

//==============================================================================
void BasicSynthAudioProcessorEditor::paint (juce::Graphics& g)
{
    // (Our component is opaque, so we must completely fill the background with a solid colour)
    g.fillAll (getLookAndFeel().findColour (juce::ResizableWindow::backgroundColourId));

    g.setColour (juce::Colours::white);
    g.setFont (juce::FontOptions (15.0f));
    g.drawFittedText ("Hello World!", getLocalBounds(), juce::Justification::centred, 1);
}

void BasicSynthAudioProcessorEditor::resized()
{
    // Give the slider a margin of 20 pixels and center it
    //freqSlider.setBounds(20, 100, getWidth() - 40, 50);
    // This is generally where you'll want to lay out the positions of any
    // subcomponents in your editor..

    // Puts the keyboard at the bottom, 100 pixels tall
    // (x, y, width, height)
    keyboardComponent.setBounds(0, getHeight() - 100, getWidth(), 100);
}
