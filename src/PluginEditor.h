#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include "PluginProcessor.h"

struct GoldLook : juce::LookAndFeel_V4 {
    GoldLook();
    void drawRotarySlider (juce::Graphics&, int, int, int, int, float, float, float, juce::Slider&) override;
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool, bool) override;
    void drawButtonText (juce::Graphics&, juce::TextButton&, bool, bool) override;
    void drawComboBox (juce::Graphics&, int, int, bool, int, int, int, int, juce::ComboBox&) override;
    void positionComboBoxText (juce::ComboBox&, juce::Label&) override;
    juce::Font getComboBoxFont (juce::ComboBox&) override;
};

// Todo se dibuja sobre un lienzo de 1476 x 924 (como la referencia) y se escala.
class JLCanvas : public juce::Component, private juce::Timer {
public:
    explicit JLCanvas (JLProcessor&);
    ~JLCanvas() override;
    void paint (juce::Graphics&) override;
    void resized() override;
    std::function<void()> onCollapse;
private:
    void timerCallback() override;
    void sync();
    void openFile();
    void showSettings();

    JLProcessor& proc;
    GoldLook look;
    juce::ComboBox presets, quality;
    std::array<juce::TextButton, 4> quick;
    juce::Slider voces, coros, intensity;
    juce::TextButton process, settings, reset, open, listen, save, minimise, info;
    std::array<float, JLProcessor::kBands> bands {};
    std::unique_ptr<juce::FileChooser> chooser;
};

class JLEditor : public juce::AudioProcessorEditor, public juce::FileDragAndDropTarget {
public:
    explicit JLEditor (JLProcessor&);
    void resized() override;
    bool isInterestedInFileDrag (const juce::StringArray&) override { return true; }
    void filesDropped (const juce::StringArray& f, int, int) override { proc.loadFile (juce::File (f[0])); }
private:
    JLProcessor& proc;
    JLCanvas canvas;
    bool collapsed = false;
};
