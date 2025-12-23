#include "PluginProcessor.h"
#include "PluginEditor.h"

MemoryLaneAudioProcessor::MemoryLaneAudioProcessor()
#ifndef JucePlugin_PreferredChannelConfigurations
     : AudioProcessor (BusesProperties()
                     #if ! JucePlugin_IsMidiEffect
                      #if ! JucePlugin_IsSynth
                       .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                      #endif
                       .withOutput ("Output", juce::AudioChannelSet::stereo(), true)
                     #endif
                       ),
       apvts (*this, nullptr, "Parameters", createParameterLayout())
#endif
{
}

MemoryLaneAudioProcessor::~MemoryLaneAudioProcessor() {}

juce::AudioProcessorValueTreeState::ParameterLayout MemoryLaneAudioProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    // 1. Rate
    juce::NormalisableRange<float> rateRange(0.1f, 20.0f, 0.01f);
    rateRange.setSkewForCentre(2.0f);
    params.push_back(std::make_unique<juce::AudioParameterFloat>("rate", "Rate", rateRange, 1.0f));

    // 2. Depth
    params.push_back(std::make_unique<juce::AudioParameterFloat>("depth", "Depth", 0.0f, 0.5f, 0.02f));

    // 3. Width
    params.push_back(std::make_unique<juce::AudioParameterFloat>("width", "Width", 0.0f, 1.0f, 0.5f));
    
    // 4. Mix
    params.push_back(std::make_unique<juce::AudioParameterFloat>("mix", "Mix", 0.0f, 1.0f, 0.5f));

    // 5. [NEW] Mode (Classic, Vintage, Modern, Wobble)
    juce::StringArray modes;
    modes.add("Classic");
    modes.add("Vintage");
    modes.add("Modern");
    modes.add("Wobble");
    params.push_back(std::make_unique<juce::AudioParameterChoice>("mode", "Mode", modes, 0));

    return { params.begin(), params.end() };
}

// ... (getName 등 기본 함수들은 동일) ...
const juce::String MemoryLaneAudioProcessor::getName() const { return JucePlugin_Name; }
bool MemoryLaneAudioProcessor::acceptsMidi() const { return false; }
bool MemoryLaneAudioProcessor::producesMidi() const { return false; }
bool MemoryLaneAudioProcessor::isMidiEffect() const { return false; }
double MemoryLaneAudioProcessor::getTailLengthSeconds() const { return 0.0; }
int MemoryLaneAudioProcessor::getNumPrograms() { return 1; }
int MemoryLaneAudioProcessor::getCurrentProgram() { return 0; }
void MemoryLaneAudioProcessor::setCurrentProgram (int index) {}
const juce::String MemoryLaneAudioProcessor::getProgramName (int index) { return {}; }
void MemoryLaneAudioProcessor::changeProgramName (int index, const juce::String& newName) {}

void MemoryLaneAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    currentSampleRate = sampleRate;
    
    int bufferSize = static_cast<int>(sampleRate * 2.0);
    delayBuffer.setSize(2, bufferSize);
    delayBuffer.clear();
    
    writePosition = 0;
    lfoPhase = 0.0f;

    // 필터 및 랜덤 초기화
    for(int i=0; i<2; ++i) {
        lpfPrev[i] = 0.0f;
        hpfPrev[i] = 0.0f;
        randomTarget[i] = 0.0f;
        randomCurrent[i] = 0.0f;
    }
}

void MemoryLaneAudioProcessor::releaseResources() {}

#ifndef JucePlugin_PreferredChannelConfigurations
bool MemoryLaneAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    if (layouts.getMainOutputChannelSet() != juce::AudioChannelSet::mono()
     && layouts.getMainOutputChannelSet() != juce::AudioChannelSet::stereo())
        return false;
   #if ! JucePlugin_IsSynth
    if (layouts.getMainOutputChannelSet() != layouts.getMainInputChannelSet())
        return false;
   #endif
    return true;
}
#endif

void MemoryLaneAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    juce::ScopedNoDenormals noDenormals;
    
    if (currentSampleRate <= 0.0) return;

    auto totalNumInputChannels  = getTotalNumInputChannels();
    auto totalNumOutputChannels = getTotalNumOutputChannels();

    for (auto i = totalNumInputChannels; i < totalNumOutputChannels; ++i)
        buffer.clear (i, 0, buffer.getNumSamples());

    float currentRate = *apvts.getRawParameterValue("rate");
    float currentDepth = *apvts.getRawParameterValue("depth");
    float currentWidth = *apvts.getRawParameterValue("width");
    float currentMix = *apvts.getRawParameterValue("mix");
    int currentMode = (int)*apvts.getRawParameterValue("mode"); // 0:Classic, 1:Vintage, 2:Modern, 3:Wobble

    int delayBufferSize = delayBuffer.getNumSamples();
    int numSamples = buffer.getNumSamples();
    
    float phaseIncrement = (juce::MathConstants<float>::twoPi * currentRate) / (float)currentSampleRate;

    for (int channel = 0; channel < totalNumInputChannels; ++channel)
    {
        auto* channelData = buffer.getWritePointer (channel);
        int delayChannel = (channel < delayBuffer.getNumChannels()) ? channel : 0;
        auto* delayData = delayBuffer.getWritePointer (delayChannel);
        
        int tempWritePosition = writePosition;

        float maxOffset = juce::MathConstants<float>::pi;
        float targetOffset = currentWidth * maxOffset;
        float channelPhaseOffset = (channel == 0) ? 0.0f : targetOffset;
        
        float tempLfoPhase = lfoPhase + channelPhaseOffset;

        // 필터 계수 설정 (Vintage: LPF, Modern: HPF)
        float lpfAlpha = 0.1f; // Vintage cutoff
        float hpfAlpha = 0.1f; // Modern cutoff

        for (int i = 0; i < numSamples; ++i)
        {
            float inputSample = channelData[i];
            delayData[tempWritePosition] = inputSample;

            float lfoOut = 0.0f;

            // === 모드별 LFO 알고리즘 ===
            if (currentMode == 0) // CLASSIC (Sine)
            {
                lfoOut = (std::sin(tempLfoPhase) + 1.0f) * 0.5f;
            }
            else if (currentMode == 1 || currentMode == 2) // VINTAGE & MODERN (Triangle)
            {
                // Triangle Wave 계산
                float tri = std::asin(std::sin(tempLfoPhase)) / (juce::MathConstants<float>::halfPi);
                lfoOut = (tri + 1.0f) * 0.5f;
            }
            else if (currentMode == 3) // WOBBLE (Random Interpolation)
            {
                // 채널별로 약간 다른 랜덤
                if (randomCounter % 200 == 0) { // 일정 간격마다 목표값 변경
                    randomTarget[channel] = randomGenerator.nextFloat();
                }
                // 부드럽게 목표값으로 이동 (Slew Limiting)
                randomCurrent[channel] += (randomTarget[channel] - randomCurrent[channel]) * 0.01f;
                lfoOut = randomCurrent[channel];
            }

            // Wobble 모드일 때는 Rate가 랜덤 변화 속도에 영향 (간접적)
            if (currentMode == 3 && randomCounter++ > (44100 / (currentRate * 50 + 1))) randomCounter = 0;

            float delaySamples = (0.005f + (lfoOut * currentDepth)) * (float)currentSampleRate;

            float readPos = (float)tempWritePosition - delaySamples;
            while (readPos < 0.0f) readPos += (float)delayBufferSize;
            while (readPos >= (float)delayBufferSize) readPos -= (float)delayBufferSize;

            int index1 = (int)readPos;
            int index2 = (index1 + 1);
            if (index2 >= delayBufferSize) index2 = 0;

            float fraction = readPos - (float)index1;
            float delayedSample = delayData[index1] + fraction * (delayData[index2] - delayData[index1]);
            
            // === 모드별 후처리 (필터링) ===
            if (currentMode == 1) // VINTAGE: Low Pass Filter (따뜻하게)
            {
                lpfPrev[channel] += lpfAlpha * (delayedSample - lpfPrev[channel]);
                delayedSample = lpfPrev[channel];
            }
            else if (currentMode == 2) // MODERN: High Pass Filter (선명하게)
            {
                // HPF = Input - LPF
                hpfPrev[channel] += hpfAlpha * (delayedSample - hpfPrev[channel]);
                delayedSample = delayedSample - hpfPrev[channel];
            }
            // Classic과 Wobble은 필터 없음

            // Mix
            channelData[i] = (inputSample * (1.0f - currentMix)) + (delayedSample * currentMix);

            tempWritePosition++;
            if (tempWritePosition >= delayBufferSize) tempWritePosition = 0;
            
            tempLfoPhase = std::fmod(tempLfoPhase + phaseIncrement, juce::MathConstants<float>::twoPi);
        }
    }
    
    writePosition += numSamples;
    writePosition %= delayBufferSize;
    lfoPhase = std::fmod(lfoPhase + (phaseIncrement * (float)numSamples), juce::MathConstants<float>::twoPi);
}

bool MemoryLaneAudioProcessor::hasEditor() const { return true; }
juce::AudioProcessorEditor* MemoryLaneAudioProcessor::createEditor() { return new MemoryLaneAudioProcessorEditor (*this); }
void MemoryLaneAudioProcessor::getStateInformation (juce::MemoryBlock& destData) {
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml (state.createXml());
    copyXmlToBinary (*xml, destData);
}
void MemoryLaneAudioProcessor::setStateInformation (const void* data, int sizeInBytes) {
    std::unique_ptr<juce::XmlElement> xmlState (getXmlFromBinary (data, sizeInBytes));
    if (xmlState.get() != nullptr)
        if (xmlState->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xmlState));
}
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new MemoryLaneAudioProcessor(); }
