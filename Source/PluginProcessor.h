#pragma once
#include <JuceHeader.h>
#include "EQCore.h"
#include "Presets.h"
#include <atomic>
#include <array>

class MetalEQProcessor final : public juce::AudioProcessor {
public:
    MetalEQProcessor();
    ~MetalEQProcessor() override = default;
    void prepareToPlay(double, int) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported(const BusesLayout&) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    void processBlock(juce::AudioBuffer<double>&, juce::MidiBuffer&) override;
    bool supportsDoublePrecisionProcessing() const override { return true; }
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Atranium Metal EQ Pro"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return "Current"; }
    void changeProgramName(int,const juce::String&) override {}
    void getStateInformation(juce::MemoryBlock&) override;
    void setStateInformation(const void*,int) override;

    static juce::String bandID(int bank,int band,const char* suffix);
    static juce::AudioProcessorValueTreeState::ParameterLayout layout();
    juce::AudioProcessorValueTreeState params;
    atranium::Settings settings() const;
    void setValue(const juce::String&,float);
    void loadPreset(int);
    int presetIndex() const { return preset.load(); }
    void restoreTree(const juce::ValueTree&);
    void saveCompare(int slot);
    void recallCompare(int slot);
    bool hasCompare(int slot) const { return compare[slot].isValid(); }
    void requestSmart(int bank);
    // 0 idle, 1 queued, 2 collecting, 3 ready, 4 insufficient signal.
    std::atomic<int> smartState{0};
    std::atomic<float> smartProgress{0};
    bool applySmart();
    void clearSmart() { smartState.store(0); }
    int pullSpectrum(float*,int);
    std::array<std::atomic<float>,2> inPeak{},outPeak{};
    std::atomic<double> runningRate{48000.0};

private:
    struct BandPointers { std::atomic<float>* on=nullptr,* hz=nullptr,* gain=nullptr,* q=nullptr; };
    std::array<std::array<BandPointers,6>,2> raw{};
    std::atomic<float> *input=nullptr,*output=nullptr,*intensity=nullptr,*autoGain=nullptr,*bypass=nullptr,*mode=nullptr,*smartAmount=nullptr;
    std::atomic<int> preset{-1}, smartBank{0};
    std::array<juce::ValueTree,2> compare;
    std::array<std::atomic<float>,4> expected{},smartResults{};
    atranium::SmartProfile workingTarget;
    atranium::SmartAnalyser analyser;
    atranium::Engine engine;
    static constexpr int fifoSize=16384;
    juce::AbstractFifo fifo{fifoSize};
    std::array<float,fifoSize> spectrum{};
    void refreshTarget(int);
    template<typename T> void process(juce::AudioBuffer<T>&);
    static void accumulatePeak(std::atomic<float>&,float);
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MetalEQProcessor)
};
