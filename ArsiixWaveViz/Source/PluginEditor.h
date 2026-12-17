#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "PluginProcessor.h"
#include "Visualizer.h"

namespace ui
{
    // Satu knob berlabel yang terhubung ke parameter
    struct Knob : juce::Component
    {
        Knob (juce::AudioProcessorValueTreeState& a, const char* id, const juce::String& name)
            : att (a, id, slider)
        {
            slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
            slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 64, 14);
            label.setText (name, juce::dontSendNotification);
            label.setJustificationType (juce::Justification::centred);
            label.setFont (juce::FontOptions (12.f));
            addAndMakeVisible (slider); addAndMakeVisible (label);
        }
        void resized() override { auto r = getLocalBounds(); label.setBounds (r.removeFromTop (16)); slider.setBounds (r); }
        juce::Slider slider; juce::Label label;
        juce::AudioProcessorValueTreeState::SliderAttachment att;
    };

    struct Combo : juce::Component
    {
        Combo (juce::AudioProcessorValueTreeState& a, const char* id, const juce::String& name)
        {
            label.setText (name, juce::dontSendNotification);
            label.setFont (juce::FontOptions (12.f));
            if (auto* pc = dynamic_cast<juce::AudioParameterChoice*> (a.getParameter (id)))
                box.addItemList (pc->choices, 1);
            att = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (a, id, box);
            addAndMakeVisible (label); addAndMakeVisible (box);
        }
        void resized() override { auto r = getLocalBounds(); label.setBounds (r.removeFromLeft (getWidth() / 3)); box.setBounds (r.reduced (0, 2)); }
        juce::Label label; juce::ComboBox box;
        std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> att;
    };

    struct Toggle : juce::Component
    {
        Toggle (juce::AudioProcessorValueTreeState& a, const char* id, const juce::String& name)
            : button (name), att (a, id, button)
        { addAndMakeVisible (button); }
        void resized() override { button.setBounds (getLocalBounds()); }
        juce::ToggleButton button;
        juce::AudioProcessorValueTreeState::ButtonAttachment att;
    };

    // Halaman kontrol yang bisa di-scroll
    struct Page : juce::Viewport
    {
        struct Item { std::unique_ptr<juce::Component> c; int kind; };   // 0 knob, 1 combo, 2 toggle
        struct Content : juce::Component {} content;
        std::vector<Item> items;

        Page() { setViewedComponent (&content, false); setScrollBarsShown (true, false); }

        void knob   (juce::AudioProcessorValueTreeState& a, const char* id, const juce::String& n) { add (std::make_unique<Knob> (a, id, n), 0); }
        void combo  (juce::AudioProcessorValueTreeState& a, const char* id, const juce::String& n) { add (std::make_unique<Combo> (a, id, n), 1); }
        void toggle (juce::AudioProcessorValueTreeState& a, const char* id, const juce::String& n) { add (std::make_unique<Toggle> (a, id, n), 2); }

        void add (std::unique_ptr<juce::Component> c, int kind)
        {
            content.addAndMakeVisible (*c);
            items.push_back ({ std::move (c), kind });
        }

        int layout (int width, bool apply)
        {
            int y = 4, col = 0;
            const int cw = width / 3, kh = 94;
            for (auto& it : items)
            {
                if (it.kind == 0)
                {
                    if (apply) it.c->setBounds (col * cw, y, cw, kh);
                    if (++col == 3) { col = 0; y += kh; }
                }
                else
                {
                    if (col != 0) { col = 0; y += kh; }
                    if (apply) it.c->setBounds (8, y, width - 16, 26);
                    y += 30;
                }
            }
            if (col != 0) y += kh;
            return y + 6;
        }

        void resized() override
        {
            Viewport::resized();
            const int w = juce::jmax (100, getWidth() - 10);
            content.setSize (w, layout (w, false));
            layout (w, true);
        }
    };
}

class WaveVizEditor : public juce::AudioProcessorEditor
{
public:
    explicit WaveVizEditor (WaveVizProcessor&);
    ~WaveVizEditor() override;
    void resized() override;

private:
    void selectPreset (int index);
    void randomize();
    void savePreset();
    void loadPreset();

    WaveVizProcessor& proc;
    juce::LookAndFeel_V4 laf;

    Visualizer viz;
    juce::TextButton prevBtn { "<" }, nextBtn { ">" }, randBtn { "Random" }, saveBtn { "Save" }, loadBtn { "Load" }, uiBtn { "UI" };
    juce::ComboBox presetBox, themeBox;
    juce::Label presetLabel, themeLabel;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> themeAtt;

    ui::Page pageLayers, pageBeat, pageLook, pageMotion;
    juce::TabbedComponent tabs { juce::TabbedButtonBar::TabsAtTop };

    std::unique_ptr<juce::FileChooser> chooser;
    juce::Random rng;
    bool panelVisible = true;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (WaveVizEditor)
};
