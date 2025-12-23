#include "PluginProcessor.h"
#include "PluginEditor.h"

MemoryLaneAudioProcessorEditor::MemoryLaneAudioProcessorEditor (MemoryLaneAudioProcessor& p)
    : AudioProcessorEditor (&p), audioProcessor (p)
{
    // 창 크기는 Prism과 동일하게
    setSize (500, 350);

    juce::LookAndFeel::setDefaultLookAndFeel(&memoryLaneLookAndFeel);

    // === 슬라이더 설정 ===
    auto setupSlider = [this](juce::Slider& slider, juce::Label& label,
                              juce::String name, juce::Colour color, bool isPercent)
    {
        slider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
        slider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 60, 20);
        slider.setColour(juce::Slider::rotarySliderFillColourId, color);
        slider.setColour(juce::Slider::textBoxOutlineColourId, color);
        
        if (isPercent) {
            slider.textFromValueFunction = [](double value) {
                return juce::String(juce::roundToInt(value * (value <= 0.5 ? 200.0 : 100.0))) + "%";
            };
        }
        addAndMakeVisible(slider);

        label.setText(name, juce::dontSendNotification);
        label.setJustificationType(juce::Justification::centred);
        label.setColour(juce::Label::textColourId, color);
        label.setFont(juce::Font("Futura", 14.0f, juce::Font::bold));
        addAndMakeVisible(label);
    };

    setupSlider(rateSlider, rateLabel, "RATE", juce::Colour(0xFFFF007F), false);
    rateAttachment = std::make_unique<SliderAttachment>(audioProcessor.apvts, "rate", rateSlider);

    setupSlider(depthSlider, depthLabel, "DEPTH", juce::Colour(0xFF9D00FF), true);
    depthAttachment = std::make_unique<SliderAttachment>(audioProcessor.apvts, "depth", depthSlider);

    setupSlider(widthSlider, widthLabel, "WIDTH", juce::Colour(0xFFD487FF), true);
    widthAttachment = std::make_unique<SliderAttachment>(audioProcessor.apvts, "width", widthSlider);

    // === 모드 버튼 설정 ===
    for (int i = 0; i < 4; ++i)
    {
        modeButtons[i].setButtonText(modeNames[i]);
        modeButtons[i].setClickingTogglesState(true);
        modeButtons[i].setRadioGroupId(1001);
        modeButtons[i].setConnectedEdges(juce::Button::ConnectedOnLeft | juce::Button::ConnectedOnRight);
        
        modeButtons[i].onClick = [this, i] {
            auto* param = audioProcessor.apvts.getParameter("mode");
            if (param) {
                float value = (float)i / 3.0f;
                param->setValueNotifyingHost(value);
            }
        };
        addAndMakeVisible(modeButtons[i]);
    }
    modeButtons[0].setConnectedEdges(juce::Button::ConnectedOnRight);
    modeButtons[3].setConnectedEdges(juce::Button::ConnectedOnLeft);

    startTimer(30);
}

MemoryLaneAudioProcessorEditor::~MemoryLaneAudioProcessorEditor()
{
    juce::LookAndFeel::setDefaultLookAndFeel(nullptr);
}

void MemoryLaneAudioProcessorEditor::timerCallback()
{
    auto* param = audioProcessor.apvts.getParameter("mode");
    if (param)
    {
        int index = std::round(param->convertFrom0to1(param->getValue()));
        if (index >= 0 && index < 4) {
            if (!modeButtons[index].getToggleState())
                modeButtons[index].setToggleState(true, juce::dontSendNotification);
        }
    }
}

void MemoryLaneAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll(juce::Colour(0xff0d0d0d));

    g.setColour(juce::Colour(0xFF9D00FF));
    g.setFont(juce::Font("Futura", 24.0f, juce::Font::bold));
    g.drawFittedText("MEMORY LANE", getLocalBounds().removeFromTop(50), juce::Justification::centred, 1);
    
    g.setColour(juce::Colours::white.withAlpha(0.1f));
    g.drawHorizontalLine(120, 20.0f, getWidth() - 20.0f);
    
    g.setColour(juce::Colours::white.withAlpha(0.4f));
    g.setFont(juce::Font("Futura", 12.0f, juce::Font::bold));
    auto creditArea = getLocalBounds().removeFromBottom(25);
    g.drawText("Designed by Rosid", creditArea, juce::Justification::centred, true);
}

void MemoryLaneAudioProcessorEditor::resized()
{
    auto area = getLocalBounds().reduced(15);
    area.removeFromTop(45); // 타이틀 공간

    // === 버튼 배치 ===
    auto btnArea = area.removeFromTop(35);
    btnArea = btnArea.reduced(10, 0);
    int btnW = btnArea.getWidth() / 4;
    for (int i=0; i<4; ++i)
        modeButtons[i].setBounds(btnArea.removeFromLeft(btnW));

    area.removeFromTop(15); // 간격
    area.removeFromBottom(10); // 하단 여백

    // === 노브 배치 ===
    int knobWidth = area.getWidth() / 3;

    // [핵심 수정] .reduced(15)로 설정하여 노브의 크기를 줄였습니다 (Prism과 비슷하게)
    // 기존 reduced(5) -> reduced(15)
    
    auto rateArea = area.removeFromLeft(knobWidth);
    rateLabel.setBounds(rateArea.removeFromTop(25));
    rateSlider.setBounds(rateArea.reduced(15)); // 여기가 노브 크기를 결정합니다

    auto depthArea = area.removeFromLeft(knobWidth);
    depthLabel.setBounds(depthArea.removeFromTop(25));
    depthSlider.setBounds(depthArea.reduced(15));

    auto widthArea = area;
    widthLabel.setBounds(widthArea.removeFromTop(25));
    widthSlider.setBounds(widthArea.reduced(15));
}
