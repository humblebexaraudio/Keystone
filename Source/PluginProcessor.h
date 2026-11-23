#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "KeystoneDSP.h"

namespace ids
{
    inline const juce::String era { "era" }, genre { "genre" }, style { "style" }, amount { "amount" };
    inline const juce::String eqOn { "eqOn" }, width { "width" }, monoBass { "monoBass" };
    inline const juce::String target { "target" }, gain { "gain" }, ceiling { "ceiling" }, bypass { "bypass" };
    inline juce::String bandFreq (int b) { return "b" + juce::String (b) + "Freq"; }
    inline juce::String bandQ (int b)    { return "b" + juce::String (b) + "Q"; }
    inline juce::String bandGain (int b) { return "b" + juce::String (b) + "Gain"; }
}

// Stored in sessions as an int: only ever append new finishes, never reorder.
enum class Finish { Silver = 0, GunmetalBlue, BurntOrange, Vintage, GlacierBlue, Pecan, EnamelCream, EnamelBlack };
constexpr int kNumFinishes = 8;
inline const char* finishName (Finish f)
{
    static const char* n[] = { "Silver", "Gunmetal Blue", "Burnt Orange", "Vintage",
                               "Glacier Blue", "Pecan", "Polished Enamel Cream", "Polished Enamel Black" };
    return n[juce::jlimit (0, kNumFinishes - 1, (int) f)];
}

class KeystoneProcessor : public juce::AudioProcessor, private juce::Timer
{
public:
    KeystoneProcessor();
    ~KeystoneProcessor() override;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    void processBlockBypassed (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Keystone"; }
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
    juce::AudioProcessorParameter* getBypassParameter() const override { return apvts.getParameter (ids::bypass); }

    // ---- for the editor
    juce::AudioProcessorValueTreeState apvts;
    keystone::MasteringCore core;
    keystone::Params currentParams() const;

    void startMatch();
    void stopMatch();
    bool isMatching() const { return core.getMatchState() != keystone::MasteringCore::Idle; }
    void resetIntegrated() { core.resetIntegrated(); }

    // Applies the suggestions of the chosen profile (target loudness, mono bass).
    void applyProfileSuggestions();

    Finish getFinish() const;
    void setFinish (Finish f, bool makeDefault);

    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

private:
    void timerCallback() override;
    void runCore (juce::AudioBuffer<float>&, bool forceBypass);
    void setParam (const juce::String& id, float value);
    static juce::PropertiesFile::Options settingsOptions();

    std::array<std::atomic<float>*, keystone::kNumBands> pFreq {}, pQ {}, pGain {};
    std::atomic<float>* pEra = nullptr; std::atomic<float>* pGenre = nullptr; std::atomic<float>* pStyle = nullptr;
    std::atomic<float>* pAmount = nullptr; std::atomic<float>* pEqOn = nullptr; std::atomic<float>* pWidth = nullptr;
    std::atomic<float>* pMono = nullptr; std::atomic<float>* pTarget = nullptr; std::atomic<float>* pGainDb = nullptr;
    std::atomic<float>* pCeiling = nullptr; std::atomic<float>* pBypass = nullptr;

    juce::AudioBuffer<float> monoScratch;
    bool matchGestureOpen = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (KeystoneProcessor)
};
