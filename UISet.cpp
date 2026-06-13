#include "UISet.h"
#include "juce_core/juce_core.h"
#include "juce_graphics/juce_graphics.h"
#include "juce_gui_basics/juce_gui_basics.h"

YLabel::YLabel() 
{
    // 在构造函数里设置默认样式
    // 使用最新的 FontOptions (JUCE 8+)
    setFont (juce::FontOptions (16.0f));
    
    setColour (juce::Label::textColourId, juce::Colours::black);
    
}

YSlider::YSlider(){
    setColour(juce::Slider::textBoxTextColourId, juce::Colours::black);
    setColour(juce::Slider::textBoxOutlineColourId, juce::Colours::black);
}

void PlayStopButton::paintButton (juce::Graphics& g, bool shouldDrawButtonAsHighlighted, bool shouldDrawButtonAsDown) 
{
    // 1. 获取按钮区域，并向内缩进一点，防止图形贴边
    auto bounds = getLocalBounds().toFloat().reduced (getWidth() / 4.0f);
    
    // 2. 设置线条颜色和粗细
    g.setColour (juce::Colours::black);
    const float lineThickness = 3.0f;

    // 3. 根据按钮的开关状态（ToggleState）绘制不同的形状
    if (getToggleState())
    {
        // 状态为 true (开启/运行中)：绘制【停止方块】
        g.drawRect (bounds, lineThickness);
    }
    else
    {
        // 状态为 false (关闭/停止中)：绘制【播放三角】
        juce::Path triangle;
        triangle.startNewSubPath (bounds.getX(), bounds.getY());             // 左上角
        triangle.lineTo (bounds.getRight(), bounds.getCentreY());            // 右侧中心点
        triangle.lineTo (bounds.getX(), bounds.getBottom());                 // 左下角
        triangle.closeSubPath();                                             // 闭合路径

        g.strokePath (triangle, juce::PathStrokeType (lineThickness));
    }
}

rotarySlider::rotarySlider(){

    setSliderStyle(juce::Slider::SliderStyle::RotaryHorizontalVerticalDrag);
    setTextBoxStyle(juce::Slider::TextBoxBelow, false, 60, 30);
}