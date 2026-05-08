#include "PluginProcessor.h"
#include "PluginEditor.h"

NewProjectAudioProcessorEditor::NewProjectAudioProcessorEditor (NewProjectAudioProcessor& p)
    : AudioProcessorEditor (&p), audioProcessor (p)
{
    // Setup UI
    rootSelector.addItemList (juce::StringArray { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" }, 1);
    addAndMakeVisible (rootSelector);

    // Attachment CORRETTO: usiamo p.getAPVTS() per accedere allo stato dei parametri
    rootAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(
        p.getAPVTS(), "rootNote", rootSelector);

    setSize (400, 200);
}

NewProjectAudioProcessorEditor::~NewProjectAudioProcessorEditor() {}

void NewProjectAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colours::darkgrey);
    g.setColour (juce::Colours::white);
    g.setFont (20.0f);
    g.drawFittedText ("Zarlino Just Intonation", getLocalBounds().removeFromTop(40), juce::Justification::centred, 1);
    g.setFont (14.0f);
    g.drawFittedText ("Seleziona la Tonica di riferimento:", getLocalBounds().withHeight(150), juce::Justification::centred, 1);
}

void NewProjectAudioProcessorEditor::resized()
{
    rootSelector.setBounds (100, 110, 200, 30);
}
