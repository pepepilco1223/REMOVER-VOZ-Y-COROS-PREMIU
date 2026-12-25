// Prueba de extremo a extremo: abrir -> preset -> procesar -> WAV, y captura de la interfaz.
#include "../src/PluginEditor.h"
#include <cstdio>
int main (int, char** a) {   // app <audio> <modelos> <salida> <png>
    juce::ScopedJuceInitialiser_GUI init;
    JLProcessor p; p.prepareToPlay (44100, 512); p.modelDir = a[2]; p.outputDir = a[3];
    if (! p.loadFile (juce::File (a[1]))) return 1;
    for (int i = 0; i < 10; ++i) p.applyPreset (i);
    p.applyPreset (0); p.quality = 0; p.allStems = true;
    p.startProcessing(); while (p.busy()) juce::Thread::sleep (200);
    std::printf ("%s  resultado=%d\n", p.status().toRawUTF8(), (int) p.hasResult());
    p.allStems = false;
    for (int i : { 2, 3, 4, 6 }) { p.applyPreset (i); p.exportResult(); juce::File (a[3]).getChildFile ("song_" + juce::String (p.mode == kOnlyLead ? "solo_voz" : p.mode == kOnlyChoir ? "solo_coros" : "musica") + " (2).wav"); }
    p.applyPreset (0); p.listen = true; p.rewind();
    juce::AudioBuffer<float> b (2, 512); juce::MidiBuffer m; float peak = 0;
    for (int n = 0; n < 400; ++n) { b.clear(); p.processBlock (b, m); peak = juce::jmax (peak, b.getMagnitude (0, 512)); }
    std::printf ("escuchar pico=%.3f\n", peak);
    std::unique_ptr<juce::AudioProcessorEditor> e (p.createEditor());
    for (int n = 0; n < 6; ++n) { b.clear(); p.processBlock (b, m); }
    juce::MessageManager::getInstance()->runDispatchLoopUntil (120);
    auto img = e->createComponentSnapshot (e->getLocalBounds(), true, 2.0f);
    juce::File png (a[4]); png.deleteFile(); juce::FileOutputStream os (png); juce::PNGImageFormat().writeImageToStream (img, os);
    return 0;
}
