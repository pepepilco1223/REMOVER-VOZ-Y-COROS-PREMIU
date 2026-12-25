// Motor de separacion (C++17 + ONNX Runtime). No depende de JUCE.
#pragma once
#include <array>
#include <atomic>
#include <functional>
#include <memory>
#include <string>
#include <vector>

namespace jl {

using Stereo = std::array<std::vector<float>, 2>;

struct Settings {
    int   quality   = 1;     // 0 Rapida, 1 Alta, 2 Estudio
    float intensity = 0.5f;  // 0..1  (0.5 = salida directa del modelo)
};

struct Stems {               // misma frecuencia y duracion que la entrada
    Stereo lead;             // voz principal
    Stereo choir;            // coros
};                           // musica = original - lead - choir

std::vector<float> resample (const std::vector<float>& in, double from, double to, size_t outLen);

class Engine {
public:
    static constexpr const char* kVocalModel   = "Kim_Vocal_2.onnx";
    static constexpr const char* kKaraokeModel = "UVR_MDXNET_KARA_2.onnx";

    explicit Engine (const std::string& modelDirUtf8);   // lanza std::exception
    ~Engine();

    // progress: 0..1. Devuelve false si se cancela. Lanza std::exception si falla.
    bool separate (const Stereo& input, double sampleRate, const Settings&, Stems& out,
                   const std::function<void (float)>& progress, const std::atomic<bool>& cancel);
private:
    struct Impl;
    std::unique_ptr<Impl> impl;
};
}
