#include "PluginProcessor.h"
#include "PluginEditor.h"

PluginValueManagerProcessor::PluginValueManagerProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput ("Input", juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true))
{
}

bool PluginValueManagerProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    if (out != juce::AudioChannelSet::mono() && out != juce::AudioChannelSet::stereo())
        return false;
    return out == layouts.getMainInputChannelSet();
}

void PluginValueManagerProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    // Eingang = Ausgang (Bypass). Ueberzaehlige Ausgangskanaele leeren.
    for (auto ch = getTotalNumInputChannels(); ch < getTotalNumOutputChannels(); ++ch)
        buffer.clear (ch, 0, buffer.getNumSamples());
}

juce::AudioProcessorEditor* PluginValueManagerProcessor::createEditor()
{
    return new PluginValueManagerEditor (*this);
}

void PluginValueManagerProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    // Nur Fenster-Zustand. Kaufpreise usw. liegen projektunabhaengig im AppData-Ordner.
    juce::ValueTree state ("PVMState");
    state.setProperty ("page", lastPage, nullptr);
    state.setProperty ("width", lastWidth, nullptr);
    state.setProperty ("height", lastHeight, nullptr);

    juce::MemoryOutputStream stream (destData, false);
    state.writeToStream (stream);
}

void PluginValueManagerProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    auto state = juce::ValueTree::readFromData (data, (size_t) sizeInBytes);
    if (state.isValid())
    {
        lastPage = state.getProperty ("page", 0);
        lastWidth = state.getProperty ("width", 1240);
        lastHeight = state.getProperty ("height", 780);
    }
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new PluginValueManagerProcessor();
}
