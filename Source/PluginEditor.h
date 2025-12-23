#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"

// ==============================================================================
// 1. 커스텀 디자인 클래스 (PRISM 스타일 - 메탈릭 노브)
// ==============================================================================
class MemoryLaneLookAndFeel : public juce::LookAndFeel_V4
{
public:
    MemoryLaneLookAndFeel()
    {
        // 컬러 팔레트 정의
        setColour(juce::Label::textColourId, juce::Colours::white);
        setColour(juce::Label::backgroundColourId, juce::Colour(0xFF1A1A1A));
        
        // 슬라이더 기본 색상
        setColour(juce::Slider::thumbColourId, juce::Colour(0xFF2A2A2A));
        setColour(juce::Slider::rotarySliderOutlineColourId, juce::Colour(0xFF1A1A1A));
        
        // 버튼 스타일
        setColour(juce::TextButton::buttonColourId, juce::Colour(0xFF151515));
        setColour(juce::TextButton::buttonOnColourId, juce::Colour(0xFF9D00FF));
        setColour(juce::TextButton::textColourOnId, juce::Colours::white);
        setColour(juce::TextButton::textColourOffId, juce::Colours::grey);
    }

    // [PRISM과 동일한 노브 그리기 함수]
    void drawRotarySlider(juce::Graphics& g, int x, int y, int width, int height, float sliderPos,
                          const float rotaryStartAngle, const float rotaryEndAngle, juce::Slider& slider) override
    {
        auto mainColor = slider.findColour(juce::Slider::rotarySliderFillColourId);
        
        auto radius = (float)juce::jmin(width / 2, height / 2) - 4.0f;
        auto centreX = (float)x + (float)width * 0.5f;
        auto centreY = (float)y + (float)height * 0.5f;
        auto rx = centreX - radius;
        auto ry = centreY - radius;
        auto rw = radius * 2.0f;
        auto angle = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);

        // 1. 배경 트랙
        g.setColour(findColour(juce::Slider::rotarySliderOutlineColourId));
        g.drawEllipse(rx, ry, rw, rw, 1.0f);
        juce::Path backgroundArc;
        backgroundArc.addCentredArc(centreX, centreY, radius, radius, 0.0f, rotaryStartAngle, rotaryEndAngle, true);
        g.setColour(juce::Colour(0xff111111));
        g.strokePath(backgroundArc, juce::PathStrokeType(radius * 0.15f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        // 2. 값 게이지
        if (slider.isEnabled())
        {
            juce::Path valueArc;
            valueArc.addCentredArc(centreX, centreY, radius, radius, 0.0f, rotaryStartAngle, angle, true);
            g.setColour(mainColor);
            g.strokePath(valueArc, juce::PathStrokeType(radius * 0.15f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }

        // 3. 노브 몸통 (메탈릭 그라데이션)
        auto knobRadius = radius * 0.75f;
        juce::ColourGradient gradient(juce::Colour(0xff444444), centreX, centreY - knobRadius,
                                      juce::Colour(0xff111111), centreX, centreY + knobRadius, false);
        g.setGradientFill(gradient);
        g.fillEllipse(centreX - knobRadius, centreY - knobRadius, knobRadius * 2.0f, knobRadius * 2.0f);
        
        // 노브 테두리
        g.setColour(juce::Colours::black.withAlpha(0.5f));
        g.drawEllipse(centreX - knobRadius, centreY - knobRadius, knobRadius * 2.0f, knobRadius * 2.0f, 1.0f);

        // 4. 포인터
        juce::Path p;
        auto pointerLength = knobRadius * 0.7f;
        auto pointerThickness = 3.0f;
        p.addRectangle(-pointerThickness * 0.5f, -radius, pointerThickness, pointerLength);
        p.applyTransform(juce::AffineTransform::rotation(angle).translated(centreX, centreY));
        
        g.setColour(mainColor.brighter(0.2f));
        g.fillPath(p);
    }
    
    // 텍스트 박스 스타일
    void drawLabel(juce::Graphics& g, juce::Label& label) override
    {
        g.fillAll(label.findColour(juce::Label::backgroundColourId));
        
        if (auto* slider = dynamic_cast<juce::Slider*>(label.getParentComponent()))
            g.setColour(slider->findColour(juce::Slider::rotarySliderFillColourId));
        else
            g.setColour(label.findColour(juce::Label::outlineColourId));

        g.drawRect(label.getLocalBounds(), 1);
        
        if (!label.isBeingEdited())
        {
            auto alpha = label.isEnabled() ? 1.0f : 0.5f;
            g.setColour(label.findColour(juce::Label::textColourId).withAlpha(alpha));
            g.setFont(juce::Font("Futura", 14.0f, juce::Font::bold));
            g.drawFittedText(label.getText(), label.getLocalBounds().reduced(2),
                             juce::Justification::centred, 1);
        }
    }
};

// ==============================================================================
// 2. 에디터 클래스
// ==============================================================================
class MemoryLaneAudioProcessorEditor  : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    MemoryLaneAudioProcessorEditor (MemoryLaneAudioProcessor&);
    ~MemoryLaneAudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;
    void timerCallback() override;

private:
    MemoryLaneAudioProcessor& audioProcessor;
    MemoryLaneLookAndFeel memoryLaneLookAndFeel;

    // 노브 3개
    juce::Slider rateSlider, depthSlider, widthSlider;
    juce::Label rateLabel, depthLabel, widthLabel;
    
    // 모드 버튼 4개
    juce::TextButton modeButtons[4];
    juce::String modeNames[4] = { "CLASSIC", "VINTAGE", "MODERN", "WOBBLE" };

    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    std::unique_ptr<SliderAttachment> rateAttachment;
    std::unique_ptr<SliderAttachment> depthAttachment;
    std::unique_ptr<SliderAttachment> widthAttachment;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MemoryLaneAudioProcessorEditor)
};
