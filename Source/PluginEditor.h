#pragma once
#include "PluginProcessor.h"

class MetalEQEditor final : public juce::AudioProcessorEditor, private juce::Timer {
public:
    explicit MetalEQEditor(MetalEQProcessor&);
    ~MetalEQEditor() override;
    void paint(juce::Graphics&) override;
    void resized() override;
private:
    using SliderAttachment=juce::AudioProcessorValueTreeState::SliderAttachment;
    using ButtonAttachment=juce::AudioProcessorValueTreeState::ButtonAttachment;
    using ComboAttachment=juce::AudioProcessorValueTreeState::ComboBoxAttachment;
    class HardwareLook : public juce::LookAndFeel_V4 {
    public:
        HardwareLook();
        void drawRotarySlider(juce::Graphics&,int,int,int,int,float,float,float,juce::Slider&) override;
    };
    class Plot : public juce::Component {
    public:
        Plot(MetalEQProcessor&);
        void paint(juce::Graphics&) override;
        void tick();
        void setBank(int b) { bank=b; repaint(); }
        void mouseDown(const juce::MouseEvent&) override;
        void mouseDrag(const juce::MouseEvent&) override;
        void mouseUp(const juce::MouseEvent&) override { drag=-1; }
    private:
        MetalEQProcessor& p; int bank=0,drag=-1,ringPos=0;
        static constexpr int order=11, size=1<<order;
        juce::dsp::FFT fft{order};
        juce::dsp::WindowingFunction<float> window{size,juce::dsp::WindowingFunction<float>::hann};
        std::array<float,size> ring{},smooth{};
        std::array<float,size*2> data{};
        juce::Rectangle<float> chart() const;
        float xAt(double,juce::Rectangle<float>) const;
        float yAt(double,juce::Rectangle<float>) const;
    };
    struct BandPanel {
        juce::Label name;
        juce::TextButton active{"ON"};
        juce::Slider freq,gain,q;
        std::array<juce::Label,3> labels;
        std::unique_ptr<ButtonAttachment> onAtt;
        std::unique_ptr<SliderAttachment> fAtt,gAtt,qAtt;
    };
    MetalEQProcessor& p;
    HardwareLook look;
    Plot plot;
    std::array<BandPanel,6> bands;
    juce::ComboBox category,preset,mode,bank;
    juce::TextButton prev{"<"},next{">"},save{"SAVE"},load{"LOAD"},a{"A"},b{"B"},bypass{"BYPASS"},autoGain{"AUTO GAIN"},smart{"ANALYSE"};
    juce::Slider input,output,intensity,smartAmount;
    std::array<juce::Label,4> globals;
    juce::Label status;
    std::unique_ptr<ComboAttachment> modeAtt;
    std::unique_ptr<ButtonAttachment> bypassAtt,autoAtt;
    std::array<std::unique_ptr<SliderAttachment>,4> globalAtt;
    juce::StringArray categories;
    std::vector<int> filtered;
    std::unique_ptr<juce::FileChooser> chooser;
    std::array<float,2> inMeters{},outMeters{};
    int currentBank=0,lastPreset=-2,activeCompare=0;
    void timerCallback() override;
    void populatePresets(int current=-1);
    void syncPreset();
    void rebind();
    void compareTo(int slot);
    void fileDialog(bool writing);
    void meter(juce::Graphics&,juce::Rectangle<int>,const std::array<float,2>&,const juce::String&);
    void configSlider(juce::Slider&,const juce::String&);
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MetalEQEditor)
};
