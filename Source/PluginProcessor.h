#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "Core/CollectionModel.h"

/** Das Audio-Signal wird unveraendert durchgereicht. Das Plugin dient nur als
    Oberflaeche in FL Studio (z. B. auf einem freien Mixer-Slot). */
class PluginValueManagerProcessor : public juce::AudioProcessor
{
public:
    PluginValueManagerProcessor();
    ~PluginValueManagerProcessor() override = default;

    void prepareToPlay (double, int) override {}
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    pvm::CollectionModel& getModel() { return model.getObject(); }

    int lastPage = 0;
    int lastWidth = 1240, lastHeight = 780;

private:
    juce::SharedResourcePointer<pvm::CollectionModel> model;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PluginValueManagerProcessor)
};
