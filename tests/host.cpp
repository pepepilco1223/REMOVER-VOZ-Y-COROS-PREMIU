// Carga el .vst3 compilado como lo haria un anfitrion y ejecuta el plugin por la interfaz VST3.
#include <juce_audio_processors/juce_audio_processors.h>
#include <cstdio>
int main (int, char** a) {
    juce::ScopedJuceInitialiser_GUI init;
    juce::VST3PluginFormat vst3; juce::OwnedArray<juce::PluginDescription> d;
    vst3.findAllTypesForFile (d, a[1]);
    if (d.isEmpty()) { std::puts ("FALLO: no se detecta el plugin"); return 1; }
    juce::String err;
    auto p = vst3.createInstanceFromDescription (*d[0], 48000, 512, err);
    if (p == nullptr) { std::printf ("FALLO: %s\n", err.toRawUTF8()); return 1; }
    p->prepareToPlay (48000, 512);
    juce::AudioBuffer<float> b (2, 512); juce::MidiBuffer m; juce::Random r (1); float diff = 0;
    for (int n = 0; n < 200; ++n) {
        for (int c = 0; c < 2; ++c) for (int i = 0; i < 512; ++i) b.setSample (c, i, r.nextFloat() - 0.5f);
        juce::AudioBuffer<float> ref; ref.makeCopyOf (b); p->processBlock (b, m);
        for (int c = 0; c < 2; ++c) for (int i = 0; i < 512; ++i) diff = juce::jmax (diff, std::abs (b.getSample (c, i) - ref.getSample (c, i)));
    }
    std::unique_ptr<juce::AudioProcessorEditor> e (p->createEditorIfNeeded());
    std::printf ("nombre=%s  entradas=%d salidas=%d  paso_directo_dif=%g  editor=%dx%d\n", p->getName().toRawUTF8(),
        p->getTotalNumInputChannels(), p->getTotalNumOutputChannels(), diff, e ? e->getWidth() : 0, e ? e->getHeight() : 0);
    e.reset(); p->releaseResources(); return 0;
}
