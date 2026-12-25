#include "PluginEditor.h"

namespace {
const juce::Colour gold (0xffffc81e), goldHi (0xffffee9a), goldLo (0xff8a5a00), ink (0xff0b0a08);
juce::String U (const char* s) { return juce::String::fromUTF8 (s); }
juce::Font bold (float h) { return juce::Font (juce::FontOptions (h, juce::Font::bold)); }

// Marco metalico con resplandor LED.
void frame (juce::Graphics& g, juce::Rectangle<float> r, float radius, float thickness, bool glow = true) {
    juce::Path p; p.addRoundedRectangle (r, radius);
    if (glow)
        for (int i = 4; i > 0; --i) {
            g.setColour (gold.withAlpha (0.055f));
            g.strokePath (p, juce::PathStrokeType (thickness + i * 4.0f));
        }
    juce::ColourGradient m (goldHi, r.getX(), r.getY(), goldLo, r.getRight(), r.getBottom(), false);
    m.addColour (0.3, gold); m.addColour (0.55, goldLo); m.addColour (0.8, goldHi);
    g.setGradientFill (m);
    g.strokePath (p, juce::PathStrokeType (thickness));
}
void panel (juce::Graphics& g, juce::Rectangle<float> r, float radius) {
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff23211d), r.getX(), r.getY(), ink, r.getX(), r.getBottom(), false));
    g.fillRoundedRectangle (r, radius);
}
void person (juce::Graphics& g, float x, float y, float s) {
    g.fillEllipse (x - s * 0.5f, y, s, s);
    juce::Path b; b.addRoundedRectangle (x - s * 0.8f, y + s * 1.1f, s * 1.6f, s * 1.1f, s * 0.6f, s * 0.6f, true, true, false, false);
    g.fillPath (b);
}
void mic (juce::Graphics& g, float cx, float top, float h) {
    const float w = h * 0.34f;
    g.fillRoundedRectangle (cx - w / 2, top, w, h * 0.62f, w / 2);
    juce::Path p; p.addCentredArc (cx, top + h * 0.42f, w * 0.85f, w * 0.85f, 0, juce::MathConstants<float>::halfPi, 1.5f * juce::MathConstants<float>::pi, true);
    g.strokePath (p, juce::PathStrokeType (h * 0.05f));
    g.fillRect (cx - h * 0.025f, top + h * 0.7f, h * 0.05f, h * 0.24f);
    g.fillRoundedRectangle (cx - w * 0.6f, top + h * 0.92f, w * 1.2f, h * 0.07f, 3.0f);
}
void wave (juce::Graphics& g, float x, float cy, int n, float gap, float h, int seed) {
    juce::Random r (seed);
    for (int i = 0; i < n; ++i) {
        const float a = h * (0.2f + 0.8f * r.nextFloat()) * std::sin ((i + 1) * juce::MathConstants<float>::pi / (n + 1));
        g.fillRoundedRectangle (x + i * gap, cy - a / 2, gap * 0.45f, a, 1.5f);
    }
}
} // namespace

GoldLook::GoldLook() {
    setColour (juce::PopupMenu::backgroundColourId, ink);
    setColour (juce::PopupMenu::textColourId, juce::Colours::white);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, gold);
    setColour (juce::PopupMenu::highlightedTextColourId, ink);
    setColour (juce::ComboBox::textColourId, juce::Colours::white);
    setColour (juce::Slider::textBoxTextColourId, juce::Colours::white);
}

void GoldLook::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float a0, float a1, juce::Slider& s) {
    const auto c = juce::Rectangle<int> (x, y, w, h).toFloat().getCentre();
    const float R = juce::jmin (w, h) * 0.5f;
    for (int i = 0; i <= 44; ++i) {
        const float a = a0 + (a1 - a0) * i / 44.0f;
        g.setColour (juce::Colours::white.withAlpha (0.75f));
        g.drawLine ({ c.getPointOnCircumference (R * 0.91f, a), c.getPointOnCircumference (R * 0.99f, a) }, 2.0f);
    }
    auto arc = [&] (float from, float to, juce::Colour col, float t) {
        juce::Path p; p.addCentredArc (c.x, c.y, R * 0.81f, R * 0.81f, 0, from, to, true);
        g.setColour (col); g.strokePath (p, juce::PathStrokeType (t));
    };
    arc (a0, a1, juce::Colour (0xff3a3326), 9);
    if (pos > 0.001f) { arc (a0, a0 + (a1 - a0) * pos, gold.withAlpha (0.25f), 17); arc (a0, a0 + (a1 - a0) * pos, gold, 9); }
    const float k = R * 0.64f;
    g.setColour (juce::Colours::black); g.fillEllipse (c.x - k - 6, c.y - k - 2, 2 * k + 12, 2 * k + 14);
    g.setGradientFill (juce::ColourGradient (goldHi, c.x - k, c.y - k, goldLo, c.x + k, c.y + k, false));
    g.fillEllipse (c.x - k, c.y - k, 2 * k, 2 * k);
    const float f = k * 0.84f;
    juce::ColourGradient face (juce::Colour (0xffd9a520), c.x, c.y - f, juce::Colour (0xffb57d0a), c.x, c.y + f, false);
    face.addColour (0.5, juce::Colour (0xfff5cc55));
    g.setGradientFill (face); g.fillEllipse (c.x - f, c.y - f, 2 * f, 2 * f);
    for (int i = 0; i < 90; ++i) {       // acabado cepillado
        const float a = i * juce::MathConstants<float>::twoPi / 90;
        g.setColour ((i % 2 ? juce::Colours::white : juce::Colours::black).withAlpha (0.07f));
        g.drawLine ({ c, c.getPointOnCircumference (f, a) }, 1.0f);
    }
    const float a = a0 + (a1 - a0) * pos;
    g.setColour (s.isEnabled() ? ink : juce::Colours::grey);
    g.drawLine ({ c.getPointOnCircumference (f * 0.62f, a), c.getPointOnCircumference (f * 0.95f, a) }, 6.0f);
}

void GoldLook::drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour&, bool over, bool down) {
    auto r = b.getLocalBounds().toFloat().reduced (5);
    const bool on = b.getToggleState(), big = b.getName() == "procesar";
    const float rad = big ? 20.0f : 11.0f;
    juce::ColourGradient fill (on ? goldHi : juce::Colour (0xff2a261d), 0, r.getY(), on ? juce::Colour (0xffb8860b) : ink, 0, r.getBottom(), false);
    if (down) std::swap (fill.point1, fill.point2);
    g.setGradientFill (fill); g.fillRoundedRectangle (r, rad);
    if (over) { g.setColour (gold.withAlpha (0.12f)); g.fillRoundedRectangle (r, rad); }
    frame (g, r, rad, big ? 5.0f : 2.5f, big || over || on);
}

void GoldLook::drawButtonText (juce::Graphics& g, juce::TextButton& b, bool, bool) {
    const auto name = b.getName();
    auto r = b.getLocalBounds().toFloat().reduced (14, 6);
    const bool big = name == "procesar";
    const juce::Colour fg = b.getToggleState() ? ink : big ? gold : juce::Colours::white;
    const float fs = big ? 44.0f : juce::jmin (27.0f, r.getHeight() * 0.62f);
    const auto text = b.getButtonText();
    const bool hasIcon = name.isNotEmpty();
    const float iw = hasIcon ? (big ? 88.0f : 44.0f) : 0.0f;
    const float tw = juce::jmin (r.getWidth() - iw, juce::GlyphArrangement::getStringWidth (bold (fs), text) + 4);
    float x = r.getCentreX() - (tw + iw) / 2; const float cy = r.getCentreY();
    g.setColour (b.getToggleState() ? ink : gold);
    if (name == "nota") {
        g.fillEllipse (x, cy + 5, 13, 10); g.fillEllipse (x + 20, cy + 1, 13, 10);
        g.fillRect (x + 10, cy - 15, 3.0f, 25.0f); g.fillRect (x + 30, cy - 19, 3.0f, 25.0f);
        g.drawLine (x + 11, cy - 13, x + 32, cy - 18, 6.0f);
    } else if (name == "mic") mic (g, x + 16, cy - 19, 38);
    else if (name == "coro") { person (g, x + 17, cy - 17, 15); person (g, x + 3, cy - 9, 11); person (g, x + 31, cy - 9, 11); }
    else if (name == "estrella") { juce::Path p; p.addStar ({ x + 17, cy }, 5, 8, 19); g.fillPath (p); }
    else if (name == "engrane") { juce::Path p; p.addStar ({ x + 16, cy }, 8, 11, 16); g.fillPath (p); g.setColour (ink); g.fillEllipse (x + 10, cy - 6, 12, 12); }
    else if (name == "circular") {
        juce::Path p; p.addCentredArc (x + 16, cy, 13, 13, 0, 0.6f, 5.8f, true); g.strokePath (p, juce::PathStrokeType (4));
        juce::Path t; t.addTriangle (x + 12, cy - 21, x + 25, cy - 13, x + 11, cy - 6); g.fillPath (t);
    }
    else if (big) wave (g, x, cy, 9, 8.0f, 52, 3);
    g.setColour (b.isEnabled() ? fg : fg.withAlpha (0.35f));
    g.setFont (bold (fs));
    g.drawFittedText (text, juce::Rectangle<float> (x + iw, r.getY(), tw, r.getHeight()).toNearestInt(), juce::Justification::centred, 1, 0.8f);
}

void GoldLook::drawComboBox (juce::Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox&) {
    auto r = juce::Rectangle<int> (w, h).toFloat().reduced (4);
    panel (g, r, 11); frame (g, r, 11, 2.5f, false);
    juce::Path t; t.addTriangle (w - 40.0f, h * 0.43f, w - 18.0f, h * 0.43f, w - 29.0f, h * 0.62f);
    g.setColour (gold); g.fillPath (t);
}
void GoldLook::positionComboBoxText (juce::ComboBox& c, juce::Label& l) {
    l.setBounds (14, 2, c.getWidth() - 56, c.getHeight() - 4); l.setFont (getComboBoxFont (c));
}
juce::Font GoldLook::getComboBoxFont (juce::ComboBox& c) { return bold (juce::jmin (28.0f, c.getHeight() * 0.48f)); }

JLCanvas::JLCanvas (JLProcessor& p) : proc (p) {
    setLookAndFeel (&look);
    for (int i = 0; i < 10; ++i) presets.addItem (juce::String::fromUTF8 (kPresets[(size_t) i].name), i + 1);
    presets.onChange = [this] { proc.applyPreset (presets.getSelectedId() - 1); sync(); };
    quality.addItemList ({ U ("R\xc3\xa1pida"), "Alta", "Estudio" }, 1);
    quality.onChange = [this] { proc.quality = quality.getSelectedId() - 1; };

    const char* names[] = { "Solo M\xc3\xbasica", "Solo Voces", "Solo Coros", "Karaoke" };
    const char* icons[] = { "nota", "mic", "coro", "estrella" };
    const int ids[] = { 1, 2, 3, 4 };
    for (int i = 0; i < 4; ++i) {
        quick[(size_t) i].setButtonText (U (names[i])); quick[(size_t) i].setName (icons[i]);
        quick[(size_t) i].onClick = [this, id = ids[i]] { proc.applyPreset (id); sync(); };
    }
    for (auto* s : { &voces, &coros }) {
        s->setSliderStyle (juce::Slider::RotaryVerticalDrag);
        s->setTextBoxStyle (juce::Slider::NoTextBox, true, 0, 0);
        s->setRotaryParameters (juce::MathConstants<float>::pi * 1.25f, juce::MathConstants<float>::pi * 2.75f, true);
        s->setRange (0, 100, 1);
    }
    voces.onValueChange = [this] { proc.voces = (float) voces.getValue() / 100; repaint(); };
    coros.onValueChange = [this] { proc.coros = (float) coros.getValue() / 100; repaint(); };
    intensity.setSliderStyle (juce::Slider::LinearHorizontal);
    intensity.setTextBoxStyle (juce::Slider::TextBoxRight, true, 62, 30);
    intensity.setRange (0, 100, 1); intensity.setTextValueSuffix ("%");
    intensity.setColour (juce::Slider::thumbColourId, gold); intensity.setColour (juce::Slider::trackColourId, goldLo);
    intensity.setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    intensity.onValueChange = [this] { proc.intensity = (float) intensity.getValue() / 100; };

    process.setName ("procesar");
    process.onClick = [this] { if (proc.busy()) proc.cancelProcessing(); else proc.startProcessing(); };
    settings.setButtonText (U ("Configuraci\xc3\xb3n")); settings.setName ("engrane"); settings.onClick = [this] { showSettings(); };
    reset.setButtonText ("Restablecer"); reset.setName ("circular");
    reset.onClick = [this] { proc.applyPreset (0); proc.listen = false; sync(); };
    open.setButtonText ("Abrir audio"); open.onClick = [this] { openFile(); };
    listen.setButtonText ("Escuchar"); listen.setClickingTogglesState (true);
    listen.onClick = [this] { proc.rewind(); proc.listen = listen.getToggleState(); };
    save.setButtonText ("Guardar"); save.onClick = [this] { proc.exportResult(); };
    minimise.setButtonText (U ("\xe2\x80\x93")); minimise.onClick = [this] { if (onCollapse) onCollapse(); };
    info.setButtonText ("i");
    info.onClick = [] {
        juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::InfoIcon, "REMOVER VOZ Y COROS PREMIUN - J.L",
            U ("Versi\xc3\xb3n 1.0\nModelos IA: Kim Vocal 2 y UVR MDX-NET Karaoke 2 (Ultimate Vocal Remover).\n\n"
               "1. Abrir audio  2. Elegir preset  3. Procesar\n4. Escuchar (con Audition reproduciendo) o usar el WAV guardado."));
    };
    for (juce::Component* c : std::initializer_list<juce::Component*> { &presets, &quality, &voces, &coros, &intensity, &process,
             &settings, &reset, &open, &listen, &save, &minimise, &info }) addAndMakeVisible (c);
    for (auto& q : quick) addAndMakeVisible (q);
    setSize (1476, 924);
    sync();
    startTimerHz (30);
}
JLCanvas::~JLCanvas() { setLookAndFeel (nullptr); }

void JLCanvas::sync() {
    presets.setSelectedId (proc.preset + 1, juce::dontSendNotification);
    quality.setSelectedId (proc.quality + 1, juce::dontSendNotification);
    voces.setValue (proc.voces * 100, juce::dontSendNotification);
    coros.setValue (proc.coros * 100, juce::dontSendNotification);
    intensity.setValue (proc.intensity * 100, juce::dontSendNotification);
    voces.setEnabled (proc.mode != kOnlyChoir); coros.setEnabled (proc.mode != kOnlyLead);
    listen.setToggleState (proc.listen, juce::dontSendNotification);
    repaint();
}

void JLCanvas::timerCallback() {
    proc.getBands (bands);
    const bool busy = proc.busy(), done = proc.hasResult();
    process.setButtonText (busy ? "Cancelar" : "Procesar");
    listen.setEnabled (done); save.setEnabled (done && ! busy); open.setEnabled (! busy);
    repaint (445, 345, 586, 440);
}

void JLCanvas::openFile() {
    chooser = std::make_unique<juce::FileChooser> ("Abrir audio", proc.inputFile(), "*.wav;*.aif;*.aiff;*.flac;*.mp3;*.ogg;*.m4a;*.wma");
    chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
        [safe = juce::Component::SafePointer<JLCanvas> (this)] (const juce::FileChooser& fc) {
            if (safe != nullptr && fc.getResult().existsAsFile()) safe->proc.loadFile (fc.getResult());
        });
}

void JLCanvas::showSettings() {
    juce::PopupMenu m;
    const auto models = proc.findModelDir();
    m.addSectionHeader (models == juce::File() ? "Modelos IA: NO ENCONTRADOS" : "Modelos IA: instalados");
    m.addItem (1, "Elegir carpeta de modelos...");
    m.addItem (2, "Elegir carpeta de salida...");
    m.addItem (3, "Guardar junto al audio original", true, proc.outputDir.isEmpty());
    m.addSeparator();
    m.addItem (4, "WAV 32 bits flotante", true, proc.bitDepth == 32);
    m.addItem (5, "WAV 24 bits", true, proc.bitDepth == 24);
    m.addItem (6, U ("Guardar tambi\xc3\xa9n las 3 pistas separadas"), true, proc.allStems.load());
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (settings),
        [safe = juce::Component::SafePointer<JLCanvas> (this)] (int r) {
            if (safe == nullptr || r == 0) return;
            auto& p = safe->proc;
            if (r == 3) p.outputDir.clear();
            if (r == 4) p.bitDepth = 32;
            if (r == 5) p.bitDepth = 24;
            if (r == 6) p.allStems = ! p.allStems;
            if (r == 1 || r == 2) {
                safe->chooser = std::make_unique<juce::FileChooser> ("Elegir carpeta");
                safe->chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectDirectories,
                    [safe, r] (const juce::FileChooser& fc) {
                        if (safe == nullptr || ! fc.getResult().isDirectory()) return;
                        (r == 1 ? safe->proc.modelDir : safe->proc.outputDir) = fc.getResult().getFullPathName();
                    });
            }
        });
}

void JLCanvas::resized() {
    presets.setBounds (220, 217, 345, 80);
    const int bx[] = { 573, 805, 1017, 1239 }, bw[] = { 226, 207, 217, 205 };
    for (int i = 0; i < 4; ++i) quick[(size_t) i].setBounds (bx[i], 217, bw[i], 80);
    voces.setBounds (95, 426, 290, 290);
    coros.setBounds (1100, 426, 290, 290);
    open.setBounds (452, 342, 180, 52); listen.setBounds (738, 342, 138, 52); save.setBounds (884, 342, 138, 52);
    process.setBounds (539, 665, 398, 110);
    settings.setBounds (40, 808, 265, 82); reset.setBounds (329, 808, 245, 82);
    intensity.setBounds (578, 838, 300, 46); quality.setBounds (884, 832, 178, 56);
    minimise.setBounds (1346, 36, 72, 60); info.setBounds (1370, 818, 70, 62);
}

void JLCanvas::paint (juce::Graphics& g) {
    g.fillAll (juce::Colour (0xff050504));
    const juce::Rectangle<float> all (12, 10, 1452, 902);
    panel (g, all, 34); frame (g, all, 34, 5);
    // cabecera
    const juce::Rectangle<float> head (24, 20, 1428, 180);
    panel (g, head, 30); frame (g, head, 30, 4);
    g.setColour (gold);
    mic (g, 150, 40, 150);
    wave (g, 42, 118, 9, 9.0f, 80, 5); wave (g, 208, 118, 13, 9.0f, 74, 9);
    juce::Path hp; hp.addCentredArc (1248, 112, 55, 62, 0, -1.65f, 1.65f, true);
    g.strokePath (hp, juce::PathStrokeType (12));
    g.fillRoundedRectangle (1178, 105, 32, 72, 14); g.fillRoundedRectangle (1286, 105, 32, 72, 14);
    auto title = [&g] (const juce::String& t, juce::Rectangle<float> r, juce::Colour top, juce::Colour bottom, float kern) {
        auto f = juce::Font (juce::FontOptions (r.getHeight() * 1.25f, juce::Font::bold | juce::Font::italic)).withExtraKerningFactor (kern);
        juce::GlyphArrangement ga; ga.addLineOfText (f, t, 0, 0);
        juce::Path p; ga.createPath (p);
        p.applyTransform (p.getTransformToScaleToFit (r, false));
        g.setColour (juce::Colours::black); g.fillPath (p, juce::AffineTransform::translation (4, 5));
        g.setGradientFill (juce::ColourGradient (top, 0, r.getY(), bottom, 0, r.getBottom(), false));
        g.fillPath (p);
    };
    title ("REMOVER VOZ Y COROS", { 342, 48, 780, 68 }, goldHi, juce::Colour (0xffd18f00), 0.0f);
    title ("PREMIUN", { 560, 136, 420, 45 }, juce::Colours::white, juce::Colour (0xffa9a9a9), 0.25f);
    g.setColour (gold); g.fillRect (370, 160, 170, 4); g.fillRect (1000, 160, 160, 4);
    g.setFont (juce::Font (juce::FontOptions (54, juce::Font::bold | juce::Font::italic)));
    g.drawText ("J.L", 1330, 118, 110, 66, juce::Justification::centred);
    // barra de presets
    const juce::Rectangle<float> bar (24, 208, 1428, 98);
    panel (g, bar, 18); frame (g, bar, 18, 3);
    g.setColour (gold); g.setFont (bold (36));
    g.drawText ("PRESETS:", 40, 217, 180, 80, juce::Justification::centred);

    // paneles laterales
    for (auto x : { 28.0f, 1046.0f }) {
        const juce::Rectangle<float> r (x, 318, 402, 470);
        panel (g, r, 18); frame (g, r, 18, 2.5f, false);
    }
    g.setColour (gold);
    g.drawEllipse (62, 340, 100, 100, 6);
    person (g, 100, 357, 30); mic (g, 140, 368, 48);
    person (g, 1180, 345, 40); person (g, 1141, 366, 30); person (g, 1219, 366, 30);
    g.setColour (juce::Colours::white); g.setFont (bold (50));
    g.drawText ("Voces", 185, 345, 200, 60, juce::Justification::centredLeft);
    g.drawText ("Coros", 1265, 345, 170, 60, juce::Justification::centredLeft);
    auto value = [&] (int cx, float v, bool enabled, bool extract) {
        g.setColour (enabled ? gold : juce::Colours::grey); g.setFont (bold (34));
        g.drawText (extract ? "Extraer" : "Eliminar", cx - 110, 708, 220, 38, juce::Justification::centred);
        const juce::Rectangle<float> box (cx - 90.0f, 748, 180, 40);
        g.setColour (ink); g.fillRoundedRectangle (box, 18);
        g.setColour (goldLo); g.drawRoundedRectangle (box, 18, 2);
        g.setColour (enabled ? juce::Colours::white : juce::Colours::grey);
        g.drawText (juce::String (juce::roundToInt (v * 100)) + "%", box.toNearestInt(), juce::Justification::centred);
    };
    value (240, proc.voces, proc.mode != kOnlyChoir, proc.mode == kOnlyLead);
    value (1245, proc.coros, proc.mode != kOnlyLead, proc.mode == kOnlyChoir);

    // visualizador
    const juce::Rectangle<float> vis (440, 326, 594, 408);
    g.setColour (juce::Colours::black); g.fillRoundedRectangle (vis, 18);
    frame (g, vis, 18, 2.5f, false);
    const float base = 586, w = 540.0f / JLProcessor::kBands;
    for (int k = 0; k < JLProcessor::kBands; ++k) {
        const float x = 467 + k * w;
        const int n = juce::roundToInt (bands[(size_t) k] * 15);
        for (int s = 0; s < 15; ++s) {
            g.setColour (s < n ? gold.interpolatedWith (goldHi, 1.0f - s / 15.0f) : juce::Colour (0xff17140c));
            g.fillRect (x, base - 10 - s * 11.0f, w - 4, 8.0f);
            g.setColour (s < n / 2 ? gold.withAlpha (0.3f) : juce::Colour (0xff100e09));
            g.fillRect (x, base + 7 + s * 5.0f, w - 4, 3.0f);
        }
    }
    g.setColour (gold.withAlpha (0.25f)); g.fillRect (456.0f, base - 6, 562.0f, 12.0f);
    g.setColour (goldHi); g.fillRect (456.0f, base - 1.5f, 562.0f, 3.0f);
    // indicadores de proceso
    g.setFont (bold (21)); g.setColour (juce::Colours::white);
    g.drawFittedText (proc.status(), 460, 401, 554, 24, juce::Justification::centred, 1, 0.7f);
    if (proc.busy()) {
        g.setColour (juce::Colour (0xff2a261d)); g.fillRoundedRectangle (520, 432, 434, 22, 11);
        g.setColour (gold); g.fillRoundedRectangle (520, 432, 434 * juce::jmax (0.02f, proc.progress()), 22, 11);
        g.setColour (juce::Colours::white);
        g.drawText (juce::String (juce::roundToInt (proc.progress() * 100)) + "%", 960, 430, 60, 26, juce::Justification::centredLeft);
    }
    // barra inferior
    const juce::Rectangle<float> foot (24, 798, 1428, 102);
    frame (g, foot, 20, 3);
    g.setColour (gold); g.setFont (bold (19));
    g.drawText (U ("INTENSIDAD DE SEPARACI\xc3\x93N"), 585, 810, 290, 24, juce::Justification::centred);
    g.drawText ("CALIDAD", 884, 808, 178, 24, juce::Justification::centred);
    g.setFont (juce::Font (juce::FontOptions (84, juce::Font::bold | juce::Font::italic)));
    g.drawText ("J.L", 1150, 800, 210, 96, juce::Justification::centred);
    juce::Path sw; sw.startNewSubPath (1080, 882); sw.quadraticTo (1130, 850, 1200, 846);
    g.strokePath (sw, juce::PathStrokeType (5));
}

JLEditor::JLEditor (JLProcessor& p) : AudioProcessorEditor (p), proc (p), canvas (p) {
    addAndMakeVisible (canvas);
    canvas.onCollapse = [this] {
        collapsed = ! collapsed;
        setSize (getWidth(), juce::roundToInt ((collapsed ? 210 : 924) * getWidth() / 1476.0f));
    };
    setSize (740, 463);
}
void JLEditor::resized() {
    canvas.setTransform (juce::AffineTransform::scale (getWidth() / 1476.0f));
    canvas.setTopLeftPosition (0, 0);
}
