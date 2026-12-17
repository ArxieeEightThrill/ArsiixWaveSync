#include "PluginEditor.h"
#include "Presets.h"
#include <array>

using namespace juce;

WaveVizEditor::WaveVizEditor (WaveVizProcessor& p)
    : AudioProcessorEditor (&p), proc (p), viz (p)
{
    laf.setColourScheme (LookAndFeel_V4::getMidnightColourScheme());
    laf.setColour (Slider::rotarySliderFillColourId, Colour (0xffff2bd6));
    laf.setColour (Slider::thumbColourId, Colour (0xff22d3ff));
    laf.setColour (ToggleButton::tickColourId, Colour (0xffff2bd6));
    setLookAndFeel (&laf);

    addAndMakeVisible (viz);
    viz.onToggleUI = [this] { panelVisible = ! panelVisible; resized(); };

    auto& a = proc.apvts;

    // ---- header: preset & tema
    for (auto& pr : getPresets()) presetBox.addItem (pr.name, presetBox.getNumItems() + 1);
    presetBox.setSelectedId (proc.getCurrentPreset() + 1, dontSendNotification);
    presetBox.onChange = [this] { selectPreset (presetBox.getSelectedId() - 1); };
    for (auto* b : { &prevBtn, &nextBtn, &randBtn, &saveBtn, &loadBtn }) addAndMakeVisible (*b);
    addAndMakeVisible (presetBox); addAndMakeVisible (themeBox);
    addAndMakeVisible (uiBtn);

    presetLabel.setText ("Preset", dontSendNotification);  addAndMakeVisible (presetLabel);
    themeLabel.setText ("Theme", dontSendNotification);    addAndMakeVisible (themeLabel);
    themeBox.addItemList (themeNames, 1);
    themeAtt = std::make_unique<AudioProcessorValueTreeState::ComboBoxAttachment> (a, ID::theme, themeBox);

    prevBtn.onClick = [this] { const int n = (int) getPresets().size(); selectPreset ((proc.getCurrentPreset() + n - 1) % n); };
    nextBtn.onClick = [this] { selectPreset ((proc.getCurrentPreset() + 1) % (int) getPresets().size()); };
    randBtn.onClick = [this] { randomize(); };
    saveBtn.onClick = [this] { savePreset(); };
    loadBtn.onClick = [this] { loadPreset(); };
    uiBtn.onClick   = [this] { panelVisible = ! panelVisible; resized(); };

    // ---- halaman kontrol
    pageLayers.combo  (a, ID::modeA,  "Layer A");
    pageLayers.combo  (a, ID::modeB,  "Layer B");
    pageLayers.combo  (a, ID::channel,"Channel");
    pageLayers.knob   (a, ID::blendB, "B Mix");
    pageLayers.knob   (a, ID::size,   "Size");
    pageLayers.knob   (a, ID::win,    "Window");
    pageLayers.knob   (a, ID::symm,   "Symmetry");
    pageLayers.knob   (a, ID::bars,   "Bars");
    pageLayers.knob   (a, ID::gap,    "Bar Gap");
    pageLayers.knob   (a, ID::parts,  "Particles");
    pageLayers.knob   (a, ID::pspeed, "Speed");
    pageLayers.toggle (a, ID::mirror, "Mirror");
    pageLayers.toggle (a, ID::peaks,  "Peak caps");
    pageLayers.toggle (a, ID::curve,  "Smooth curves");

    pageBeat.combo  (a, ID::beatSrc, "Beat source");
    pageBeat.knob   (a, ID::beatSens,  "Beat Sens");
    pageBeat.knob   (a, ID::beatReact, "Beat React");
    pageBeat.knob   (a, ID::sens,      "Gain");
    pageBeat.knob   (a, ID::smooth,    "Smoothing");
    pageBeat.knob   (a, ID::fmin,      "Freq Min");
    pageBeat.knob   (a, ID::fmax,      "Freq Max");
    pageBeat.toggle (a, ID::logScale,  "Log frequency");

    pageLook.combo  (a, ID::colMode, "Color mode");
    pageLook.knob   (a, ID::cycle,  "Color Cycle");
    pageLook.knob   (a, ID::lineW,  "Line Width");
    pageLook.knob   (a, ID::glow,   "Glow");
    pageLook.knob   (a, ID::fill,   "Fill");
    pageLook.knob   (a, ID::trail,  "Trail");
    pageLook.knob   (a, ID::vign,   "Vignette");
    pageLook.toggle (a, ID::hud,    "Show HUD");

    pageMotion.combo  (a, ID::bg, "Background");
    pageMotion.knob   (a, ID::bgPulse, "BG Pulse");
    pageMotion.knob   (a, ID::rot,     "Rotation");
    pageMotion.knob   (a, ID::zoom,    "Zoom Pulse");
    pageMotion.knob   (a, ID::shake,   "Shake");
    pageMotion.toggle (a, ID::rotBeat, "Rotate on beat");

    const Colour tabCol (0xff1b1b2b);
    tabs.addTab ("Layers", tabCol, &pageLayers, false);
    tabs.addTab ("Beat",   tabCol, &pageBeat,   false);
    tabs.addTab ("Look",   tabCol, &pageLook,   false);
    tabs.addTab ("Motion", tabCol, &pageMotion, false);
    tabs.setTabBarDepth (28);
    addAndMakeVisible (tabs);

    setResizable (true, true);
    setResizeLimits (720, 460, 2600, 1500);
    setSize (1120, 680);
}

WaveVizEditor::~WaveVizEditor() { setLookAndFeel (nullptr); }

void WaveVizEditor::selectPreset (int index)
{
    presetBox.setSelectedId (index + 1, dontSendNotification);
    applyPresetTo (proc.apvts, index);
}

void WaveVizEditor::randomize()
{
    static const StringArray keep { ID::sens, ID::smooth, ID::beatSens, ID::beatReact, ID::beatSrc, ID::channel,
                                    ID::fmin, ID::fmax, ID::win, ID::hud, ID::logScale, ID::modeA };
    for (auto* prm : proc.getParameters())
        if (auto* wp = dynamic_cast<AudioProcessorParameterWithID*> (prm))
            if (! keep.contains (wp->paramID))
                prm->setValueNotifyingHost (0.08f + rng.nextFloat() * 0.84f);

    if (auto* m = proc.apvts.getParameter (ID::modeA))
        m->setValueNotifyingHost (m->convertTo0to1 ((float) rng.nextInt (10)));
    if (auto* sy = proc.apvts.getParameter (ID::symm))      // simetri tinggi jarang bagus -> condong ke kecil
        sy->setValueNotifyingHost (sy->convertTo0to1 ((float) (1 + rng.nextInt (rng.nextBool() ? 2 : 6))));
}

void WaveVizEditor::savePreset()
{
    chooser = std::make_unique<FileChooser> ("Save preset", File::getSpecialLocation (File::userDocumentsDirectory), "*.awvpreset");
    chooser->launchAsync (FileBrowserComponent::saveMode | FileBrowserComponent::canSelectFiles | FileBrowserComponent::warnAboutOverwriting,
                          [this] (const FileChooser& fc)
                          {
                              auto f = fc.getResult();
                              if (f == File()) return;
                              if (auto xml = proc.apvts.copyState().createXml())
                                  xml->writeTo (f.withFileExtension ("awvpreset"));
                          });
}

void WaveVizEditor::loadPreset()
{
    chooser = std::make_unique<FileChooser> ("Load preset", File::getSpecialLocation (File::userDocumentsDirectory), "*.awvpreset");
    chooser->launchAsync (FileBrowserComponent::openMode | FileBrowserComponent::canSelectFiles,
                          [this] (const FileChooser& fc)
                          {
                              auto f = fc.getResult();
                              if (! f.existsAsFile()) return;
                              if (auto xml = parseXML (f))
                                  if (xml->hasTagName (proc.apvts.state.getType()))
                                      proc.apvts.replaceState (ValueTree::fromXml (*xml));
                          });
}

void WaveVizEditor::resized()
{
    auto r = getLocalBounds();
    uiBtn.setBounds (r.getRight() - 50, 8, 42, 22);
    uiBtn.toFront (false);

    const std::array<Component*, 9> headerControls { &prevBtn, &nextBtn, &randBtn, &saveBtn, &loadBtn,
                                                     &presetBox, &themeBox, &presetLabel, &themeLabel };
    for (auto* c : headerControls)
        c->setVisible (panelVisible);
    tabs.setVisible (panelVisible);

    if (! panelVisible)
    {
        viz.setBounds (r);
        return;
    }

    auto panel = r.removeFromRight (jmin (340, r.getWidth() / 2)).reduced (6);
    viz.setBounds (r);
    uiBtn.setBounds (viz.getRight() - 50, 8, 42, 22);

    auto row1 = panel.removeFromTop (26);
    prevBtn.setBounds (row1.removeFromLeft (28));
    nextBtn.setBounds (row1.removeFromRight (28));
    presetBox.setBounds (row1.reduced (3, 0));
    panel.removeFromTop (4);

    auto row2 = panel.removeFromTop (26);
    randBtn.setBounds (row2.removeFromLeft (70));
    loadBtn.setBounds (row2.removeFromRight (56));
    saveBtn.setBounds (row2.removeFromRight (56).translated (-4, 0));
    panel.removeFromTop (4);

    auto row3 = panel.removeFromTop (26);
    themeLabel.setBounds (row3.removeFromLeft (50));
    themeBox.setBounds (row3);
    panel.removeFromTop (6);

    presetLabel.setBounds ({}); // label "Preset" tidak dipakai di layout ringkas
    tabs.setBounds (panel);
}
