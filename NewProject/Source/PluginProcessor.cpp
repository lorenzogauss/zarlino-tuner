#include "PluginProcessor.h"
#include "PluginEditor.h"

NewProjectAudioProcessor::NewProjectAudioProcessor()
#ifndef JucePlugin_PreferredChannelConfigurations
     : AudioProcessor (BusesProperties()
                     #if ! JucePlugin_IsMidiEffect
                      .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                      .withOutput ("Output", juce::AudioChannelSet::stereo(), true)
                     #endif
                       ),
       apvts (*this, nullptr, "Parameters", createParameterLayout())
#endif
{
    for (int i = 0; i < 128; ++i) noteToChannel[i] = 0;
}

NewProjectAudioProcessor::~NewProjectAudioProcessor() {}

juce::AudioProcessorValueTreeState::ParameterLayout NewProjectAudioProcessor::createParameterLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    layout.add (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "rootNote", 1 }, "Tonica",
        juce::StringArray { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" }, 0));
    return layout;
}

double NewProjectAudioProcessor::calculateZarlinoOffset (int interval)
{
    switch (interval)
    {
        case 0:  return 0.0;    case 1:  return 11.73;  case 2:  return 3.91;
        case 3:  return 15.64;  case 4:  return -13.69; case 5:  return -1.96;
        case 6:  return -17.48; case 7:  return 1.96;   case 8:  return 13.69;
        case 9:  return -15.64; case 10: return 17.60;  case 11: return -11.73;
        default: return 0.0;
    }
}

void NewProjectAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    auto rootParam = apvts.getRawParameterValue ("rootNote");
    int currentRootIndex = static_cast<int> (rootParam->load());

    for (auto i = 0; i < getTotalNumOutputChannels(); ++i) buffer.clear (i, 0, buffer.getNumSamples());

    juce::MidiBuffer processedMidi;
    for (const auto metadata : midiMessages)
    {
        auto m = metadata.getMessage();
        auto time = metadata.samplePosition;

        if (m.isNoteOn())
        {
            lastAssignedChannel = (lastAssignedChannel % 16) + 1;
            int noteNum = m.getNoteNumber();
            noteToChannel[noteNum] = lastAssignedChannel;

            int interval = (noteNum - currentRootIndex) % 12;
            if (interval < 0) interval += 12;

            double centsOffset = calculateZarlinoOffset(interval);
            int pbValue = 8192 + static_cast<int>((centsOffset / 200.0) * 8191.0);

            m.setChannel (lastAssignedChannel);
            processedMidi.addEvent (juce::MidiMessage::pitchWheel (lastAssignedChannel, pbValue), time);
            processedMidi.addEvent (m, time);
        }
        else if (m.isNoteOff())
        {
            int noteNum = m.getNoteNumber();
            int chan = noteToChannel[noteNum];
            if (chan != 0) {
                m.setChannel (chan);
                processedMidi.addEvent (m, time);
                noteToChannel[noteNum] = 0;
            }
        }
        else { processedMidi.addEvent (m, time); }
    }
    midiMessages.swapWith (processedMidi);
}

// Boilerplate standard
const juce::String NewProjectAudioProcessor::getName() const { return JucePlugin_Name; }
bool NewProjectAudioProcessor::acceptsMidi() const { return true; }
bool NewProjectAudioProcessor::producesMidi() const { return true; }
bool NewProjectAudioProcessor::isMidiEffect() const { return true; }
double NewProjectAudioProcessor::getTailLengthSeconds() const { return 0.0; }
int NewProjectAudioProcessor::getNumPrograms() { return 1; }
int NewProjectAudioProcessor::getCurrentProgram() { return 0; }
void NewProjectAudioProcessor::setCurrentProgram (int index) {}
const juce::String NewProjectAudioProcessor::getProgramName (int index) { return {}; }
void NewProjectAudioProcessor::changeProgramName (int index, const juce::String& newName) {}
void NewProjectAudioProcessor::prepareToPlay (double, int) {}
void NewProjectAudioProcessor::releaseResources() {}
bool NewProjectAudioProcessor::hasEditor() const { return true; }
juce::AudioProcessorEditor* NewProjectAudioProcessor::createEditor() { return new NewProjectAudioProcessorEditor (*this); }
void NewProjectAudioProcessor::getStateInformation (juce::MemoryBlock& d) {
    auto s = apvts.copyState(); std::unique_ptr<juce::XmlElement> xml (s.createXml()); copyXmlToBinary (*xml, d);
}
void NewProjectAudioProcessor::setStateInformation (const void* d, int s) {
    std::unique_ptr<juce::XmlElement> xml (getXmlFromBinary (d, s));
    if (xml != nullptr && xml->hasTagName (apvts.state.getType())) apvts.replaceState (juce::ValueTree::fromXml (*xml));
}
#ifndef JucePlugin_PreferredChannelConfigurations
bool NewProjectAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const { return true; }
#endif
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new NewProjectAudioProcessor(); }
