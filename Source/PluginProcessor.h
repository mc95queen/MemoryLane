#pragma once

#include <JuceHeader.h>

class MemoryLaneAudioProcessor  : public juce::AudioProcessor
{
public:
    MemoryLaneAudioProcessor();
    ~MemoryLaneAudioProcessor() override;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;

   #ifndef JucePlugin_PreferredChannelConfigurations
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
   #endif

    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override;

    const juce::String getName() const override;

    bool acceptsMidi() const override;
    bool producesMidi() const override;
    bool isMidiEffect() const override;
    double getTailLengthSeconds() const override;

    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int index, const juce::String& newName) override;

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;
    
    juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();
    juce::AudioProcessorValueTreeState apvts;

private:
    juce::AudioBuffer<float> delayBuffer;
    
    double currentSampleRate = 0.0;
    float lfoPhase = 0.0f;
    int writePosition = 0;

    // [필터용 변수] Vintage/Modern 모드용
    float lpfPrev[2] = { 0.0f, 0.0f }; // L, R 채널용
    float hpfPrev[2] = { 0.0f, 0.0f };

    // [Wobble 모드용] 랜덤 타겟
    float randomTarget[2] = { 0.0f, 0.0f };
    float randomCurrent[2] = { 0.0f, 0.0f };
    int randomCounter = 0;

    // 랜덤값 생성 헬퍼
    juce::Random randomGenerator;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MemoryLaneAudioProcessor)
};
