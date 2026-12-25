#include "PluginProcessor.h"
#include "PluginEditor.h"
#if JUCE_WINDOWS
 #ifndef NOMINMAX
  #define NOMINMAX
 #endif
 #include <windows.h>
#endif

//                 nombre                     voces coros intens. calidad modo       guardar todo
const std::array<Preset, 10> kPresets {{
    { "Voces y Coros",             1.0f, 1.0f, 0.50f, 1, kRemove,    false },
    { u8"Solo M\u00fasica",        1.0f, 1.0f, 0.65f, 1, kRemove,    false },
    { "Solo Voces",                1.0f, 0.0f, 0.50f, 1, kOnlyLead,  false },
    { "Solo Coros",                0.0f, 1.0f, 0.50f, 1, kOnlyChoir, false },
    { "Karaoke",                   1.0f, 0.0f, 0.40f, 1, kRemove,    false },
    { "Eliminar Voz Principal",    1.0f, 0.0f, 0.50f, 1, kRemove,    false },
    { "Eliminar Coros",            0.0f, 1.0f, 0.50f, 1, kRemove,    false },
    { u8"Separaci\u00f3n Profesional", 1.0f, 1.0f, 0.50f, 2, kRemove, true },
    { u8"M\u00e1xima Eliminaci\u00f3n", 1.0f, 1.0f, 1.00f, 2, kRemove, false },
    { "Calidad de Estudio",        1.0f, 1.0f, 0.35f, 2, kRemove,    false },
}};

JLProcessor::JLProcessor()
    : AudioProcessor (BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo(), true)
                                       .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      juce::Thread ("JL separacion") {
    formats.registerBasicFormats();
}
JLProcessor::~JLProcessor() { cancelFlag = true; stopThread (-1); }

void JLProcessor::prepareToPlay (double sr, int) { hostRate = sr; }

bool JLProcessor::isBusesLayoutSupported (const BusesLayout& l) const {
    const auto out = l.getMainOutputChannelSet();
    return out == l.getMainInputChannelSet()
        && (out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo());
}

void JLProcessor::applyPreset (int i) {
    const auto& p = kPresets[(size_t) juce::jlimit (0, 9, i)];
    preset = i; voces = p.voces; coros = p.coros; intensity = p.intensity;
    quality = p.quality; mode = p.mode; allStems = p.allStems;
}

juce::String JLProcessor::status() const { const juce::ScopedLock l (textLock); return statusText; }
void JLProcessor::setStatus (const juce::String& s) { const juce::ScopedLock l (textLock); statusText = s; }
void JLProcessor::setStatus (const char* utf8) { setStatus (juce::String::fromUTF8 (utf8)); }
juce::File JLProcessor::inputFile() const { const juce::ScopedLock l (textLock); return input; }

juce::File JLProcessor::findModelDir() const {
    juce::Array<juce::File> dirs;
    if (modelDir.isNotEmpty()) dirs.add (juce::File (modelDir));
    // dentro del paquete .vst3: Contents/<arquitectura>/binario -> Contents/Resources/models
    const auto bin = juce::File::getSpecialLocation (juce::File::currentExecutableFile);
    dirs.add (bin.getParentDirectory().getSiblingFile ("Resources").getChildFile ("models"));
    dirs.add (juce::File::getSpecialLocation (juce::File::commonApplicationDataDirectory)
                  .getChildFile ("JL/RemoverVozCoros/models"));
    for (const auto& d : dirs)
        if (d.getChildFile (jl::Engine::kVocalModel).existsAsFile()
            && d.getChildFile (jl::Engine::kKaraokeModel).existsAsFile())
            return d;
    return {};
}

bool JLProcessor::loadFile (const juce::File& f) {
    if (busy()) return false;
    std::unique_ptr<juce::AudioFormatReader> r (formats.createReaderFor (f));
    if (r == nullptr) { setStatus ("Formato no compatible"); return false; }
    if (r->lengthInSamples < 1 || r->lengthInSamples > (juce::int64) (r->sampleRate * 60 * 20)) {
        setStatus (u8"El audio debe durar como m\u00e1ximo 20 minutos"); return false;
    }
    juce::AudioBuffer<float> b (2, (int) r->lengthInSamples);
    if (! r->read (&b, 0, b.getNumSamples(), 0, true, true)) { setStatus ("No se pudo leer el archivo"); return false; }
    if (r->numChannels == 1) b.copyFrom (1, 0, b, 0, 0, b.getNumSamples());
    {
        const juce::SpinLock::ScopedLockType l (audioLock);
        ready = false;
        original = std::move (b);
        fileRate = r->sampleRate;
        stems = {};
    }
    { const juce::ScopedLock l (textLock); input = f; }
    playPos = 0;
    setStatus (f.getFileName() + "  (" + juce::String (fileRate / 1000.0, 1) + " kHz)");
    return true;
}

void JLProcessor::startProcessing() {
    if (busy()) return;
    if (original.getNumSamples() == 0) { setStatus ("Primero abra un audio"); return; }
    cancelFlag = false; ready = false; progressValue = 0;
    startThread();
}

void JLProcessor::run() {
    try {
        const auto dir = findModelDir();
        if (dir == juce::File()) { setStatus (u8"Faltan los modelos de IA (ver Configuraci\u00f3n)"); return; }
       #if JUCE_WINDOWS
        // Cargar la DLL que viene con el plugin, no la version antigua de System32.
        const auto dll = juce::File::getSpecialLocation (juce::File::currentExecutableFile).getSiblingFile ("onnxruntime.dll");
        if (LoadLibraryExW (dll.getFullPathName().toWideCharPointer(), nullptr, LOAD_WITH_ALTERED_SEARCH_PATH) == nullptr) {
            setStatus ("No se encuentra onnxruntime.dll junto al plugin"); return;
        }
       #endif
        setStatus ("Cargando modelos de IA...");
        if (engine == nullptr || engineDir != dir.getFullPathName()) {
            engine.reset (new jl::Engine (dir.getFullPathName().toStdString()));
            engineDir = dir.getFullPathName();
        }
        jl::Stereo in;
        for (int c = 0; c < 2; ++c)
            in[(size_t) c].assign (original.getReadPointer (c), original.getReadPointer (c) + original.getNumSamples());
        jl::Settings s; s.quality = quality; s.intensity = intensity;
        jl::Stems out;
        setStatus ("Separando voces y coros...");
        if (! engine->separate (in, fileRate, s, out, [this] (float p) { progressValue = p; }, cancelFlag)) {
            setStatus ("Proceso cancelado"); return;
        }
        { const juce::SpinLock::ScopedLockType l (audioLock); stems = std::move (out); ready = true; }
        playPos = 0;
        exportResult();
    } catch (const std::exception& e) {
        setStatus (juce::String ("Error: ") + e.what());
    }
}

// Mezcla final segun perillas y modo (b debe tener el largo del original).
void JLProcessor::mixInto (juce::AudioBuffer<float>& b) const {
    const float v = voces, c = coros; const int m = mode;
    for (int ch = 0; ch < 2; ++ch) {
        const float* x = original.getReadPointer (ch);
        const auto& L = stems.lead[(size_t) ch]; const auto& C = stems.choir[(size_t) ch];
        float* y = b.getWritePointer (ch);
        for (int i = 0; i < b.getNumSamples(); ++i)
            y[i] = m == kOnlyLead  ? v * L[(size_t) i]
                 : m == kOnlyChoir ? c * C[(size_t) i]
                 : x[i] - v * L[(size_t) i] - c * C[(size_t) i];
    }
}

bool JLProcessor::writeWav (const juce::File& f, const juce::AudioBuffer<float>& b) const {
    f.deleteFile();
    std::unique_ptr<juce::OutputStream> os (f.createOutputStream());
    if (os == nullptr) return false;
    juce::WavAudioFormat wav;
    std::unique_ptr<juce::AudioFormatWriter> w (wav.createWriterFor (os.get(), fileRate, 2, bitDepth, {}, 0));
    if (w == nullptr) return false;
    os.release();
    return w->writeFromAudioSampleBuffer (b, 0, b.getNumSamples());
}

bool JLProcessor::exportResult() {
    if (! ready) return false;
    const auto src = inputFile();
    auto dir = outputDir.isNotEmpty() ? juce::File (outputDir) : src.getParentDirectory();
    dir.createDirectory();
    const auto base = src.getFileNameWithoutExtension();
    const int m = mode;
    const juce::String tag = m == kOnlyLead ? "solo_voz" : m == kOnlyChoir ? "solo_coros" : "musica";

    // 24 bits recorta por encima de 0 dBFS: se baja el nivel solo si hace falta.
    auto save = [&] (const juce::String& name, juce::AudioBuffer<float>& b) {
        if (bitDepth < 32) { const float pk = b.getMagnitude (0, b.getNumSamples()); if (pk > 0.999f) b.applyGain (0.999f / pk); }
        return writeWav (dir.getNonexistentChildFile (base + "_" + name, ".wav", false), b);
    };
    juce::AudioBuffer<float> b (2, original.getNumSamples());
    mixInto (b);
    bool ok = save (tag, b);
    if (ok && allStems)
        for (int which = 0; which < 3 && ok; ++which) {
            for (int ch = 0; ch < 2; ++ch)
                for (int i = 0; i < b.getNumSamples(); ++i) {
                    const float L = stems.lead[(size_t) ch][(size_t) i], C = stems.choir[(size_t) ch][(size_t) i];
                    b.setSample (ch, i, which == 0 ? original.getSample (ch, i) - L - C : which == 1 ? L : C);
                }
            ok = save (which == 0 ? "pista_instrumental" : which == 1 ? "pista_voz" : "pista_coros", b);
        }
    setStatus (ok ? "Listo. Guardado en: " + dir.getFullPathName() : juce::String ("No se pudo guardar el WAV"));
    return ok;
}

void JLProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&) {
    juce::ScopedNoDenormals nd;
    bool playing = true;
    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition()) playing = pos->getIsPlaying();
    if (! playing) playPos = 0;                // cada reproduccion empieza desde el principio

    // "Escuchar": sustituye la salida por el resultado, desde el inicio del archivo.
    if (listen && ready && playing) {
        const juce::SpinLock::ScopedTryLockType l (audioLock);
        if (l.isLocked() && ready) {
            const double step = fileRate / hostRate; double p = playPos;
            const float v = voces, c = coros; const int m = mode;
            const int len = original.getNumSamples();
            for (int i = 0; i < buffer.getNumSamples(); ++i, p += step) {
                const int k = (int) p; const float fr = (float) (p - k);
                for (int ch = 0; ch < buffer.getNumChannels(); ++ch) {
                    auto at = [&] (int n) {
                        const size_t s = (size_t) juce::jmin (ch, 1), j = (size_t) n;
                        const float L = stems.lead[s][j], C = stems.choir[s][j];
                        return m == kOnlyLead ? v * L : m == kOnlyChoir ? c * C
                             : original.getSample ((int) s, n) - v * L - c * C;
                    };
                    buffer.setSample (ch, i, k + 1 < len ? at (k) + fr * (at (k + 1) - at (k)) : 0.0f);
                }
            }
            playPos = p >= len ? 0.0 : p;
        }
    }
    pushAnalysis (buffer);
}

void JLProcessor::pushAnalysis (const juce::AudioBuffer<float>& b) {
    if (b.getNumChannels() == 0) return;
    const auto w = fifo.write (juce::jmin (b.getNumSamples(), fifo.getFreeSpace()));
    for (int i = 0; i < w.blockSize1; ++i) fifoData[(size_t) (w.startIndex1 + i)] = b.getSample (0, i);
    for (int i = 0; i < w.blockSize2; ++i) fifoData[(size_t) (w.startIndex2 + i)] = b.getSample (0, w.blockSize1 + i);
}

void JLProcessor::getBands (std::array<float, kBands>& out) {
    for (auto& v : bands) v *= 0.85f;
    while (fifo.getNumReady() >= 1024) {
        fftData.fill (0);
        { const auto r = fifo.read (1024);
          for (int i = 0; i < r.blockSize1; ++i) fftData[(size_t) i] = fifoData[(size_t) (r.startIndex1 + i)];
          for (int i = 0; i < r.blockSize2; ++i) fftData[(size_t) (r.blockSize1 + i)] = fifoData[(size_t) (r.startIndex2 + i)]; }
        fft.performFrequencyOnlyForwardTransform (fftData.data());
        for (int k = 0; k < kBands; ++k) {
            const int a = (int) std::pow (500.0, k / (double) kBands), z = juce::jmax (a + 1, (int) std::pow (500.0, (k + 1) / (double) kBands));
            float m = 0; for (int i = a; i < z; ++i) m = juce::jmax (m, fftData[(size_t) i]);
            const float level = juce::jlimit (0.0f, 1.0f, (juce::Decibels::gainToDecibels (m / 256.0f) + 60.0f) / 60.0f);
            bands[(size_t) k] = juce::jmax (bands[(size_t) k], level);
        }
    }
    out = bands;
}

void JLProcessor::getStateInformation (juce::MemoryBlock& mb) {
    juce::ValueTree t ("JL");
    t.setProperty ("voces", voces.load(), nullptr).setProperty ("coros", coros.load(), nullptr)
     .setProperty ("intensity", intensity.load(), nullptr).setProperty ("quality", quality.load(), nullptr)
     .setProperty ("mode", mode.load(), nullptr).setProperty ("preset", preset.load(), nullptr)
     .setProperty ("all", allStems.load(), nullptr).setProperty ("bits", bitDepth, nullptr)
     .setProperty ("out", outputDir, nullptr).setProperty ("models", modelDir, nullptr);
    juce::MemoryOutputStream os (mb, false); t.writeToStream (os);
}
void JLProcessor::setStateInformation (const void* d, int n) {
    const auto t = juce::ValueTree::readFromData (d, (size_t) n);
    if (! t.hasType ("JL")) return;
    voces = (float) t["voces"]; coros = (float) t["coros"]; intensity = (float) t["intensity"];
    quality = (int) t["quality"]; mode = (int) t["mode"]; preset = (int) t["preset"];
    allStems = (bool) t["all"]; bitDepth = (int) t["bits"] == 24 ? 24 : 32;
    outputDir = t["out"].toString(); modelDir = t["models"].toString();
}

juce::AudioProcessorEditor* JLProcessor::createEditor() { return new JLEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new JLProcessor(); }
