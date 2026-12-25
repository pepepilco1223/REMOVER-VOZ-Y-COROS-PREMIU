#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_dsp/juce_dsp.h>
#include "Engine.h"

struct Preset { const char* name; float voces, coros, intensity; int quality, mode; bool allStems; };
enum Mode { kRemove = 0, kOnlyLead = 1, kOnlyChoir = 2 };
extern const std::array<Preset, 10> kPresets;

class JLProcessor : public juce::AudioProcessor, private juce::Thread {
public:
    JLProcessor();
    ~JLProcessor() override;

    void prepareToPlay (double sr, int) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "REMOVER VOZ Y COROS PREMIUN - J.L"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    // Ajustes (hilo de interfaz)
    std::atomic<float> voces { 1.0f }, coros { 1.0f }, intensity { 0.5f };
    std::atomic<int> quality { 1 }, mode { kRemove }, preset { 0 };
    std::atomic<bool> allStems { false }, listen { false };
    juce::String outputDir, modelDir;          // vacio = automatico
    int bitDepth = 32;

    void applyPreset (int);
    bool loadFile (const juce::File&);         // abre un audio
    void startProcessing();
    void cancelProcessing() { cancelFlag = true; }
    bool exportResult();                       // vuelve a guardar con las perillas actuales
    void rewind() { playPos = 0; }

    juce::File inputFile() const;
    bool busy() const { return isThreadRunning(); }
    bool hasResult() const { return ready.load(); }
    float progress() const { return progressValue.load(); }
    juce::String status() const;
    juce::File findModelDir() const;

    static constexpr int kBands = 32;
    void getBands (std::array<float, kBands>&);

private:
    void run() override;
    void setStatus (const juce::String&);
    void setStatus (const char* utf8);
    bool writeWav (const juce::File&, const juce::AudioBuffer<float>&) const;
    void mixInto (juce::AudioBuffer<float>&) const;
    void pushAnalysis (const juce::AudioBuffer<float>&);

    juce::AudioFormatManager formats;
    mutable juce::CriticalSection textLock;
    juce::SpinLock audioLock;                  // protege original/stems
    juce::AudioBuffer<float> original;
    jl::Stems stems;
    double fileRate = 44100, hostRate = 44100;
    juce::File input;
    juce::String statusText { "Abra un audio (o arrastrelo aqui)" };
    std::atomic<bool> ready { false }, cancelFlag { false };
    std::atomic<float> progressValue { 0 };
    std::atomic<double> playPos { 0 };

    juce::AbstractFifo fifo { 8192 };
    std::array<float, 8192> fifoData {};
    std::array<float, 2048> fftData {};
    juce::dsp::FFT fft { 10 };
    std::array<float, kBands> bands {};

    std::unique_ptr<jl::Engine> engine;
    juce::String engineDir;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (JLProcessor)
};
