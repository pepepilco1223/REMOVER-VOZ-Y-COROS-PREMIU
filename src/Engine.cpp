#include "Engine.h"
#define ORT_API_MANUAL_INIT   // no tocar la DLL hasta que el plugin cargue la correcta
#include <onnxruntime_cxx_api.h>
#include "../third_party/pocketfft/pocketfft_hdronly.h"
#include <algorithm>
#include <cmath>
#include <complex>
#include <stdexcept>
#include <thread>
#ifdef _WIN32
 #ifndef NOMINMAX
  #define NOMINMAX
 #endif
 #include <windows.h>
#endif

namespace jl {
namespace {
constexpr double kPi = 3.14159265358979323846;
constexpr double kModelRate = 44100.0;
constexpr int kHop = 1024, kFrames = 256;
constexpr int kChunk = kHop * (kFrames - 1);

std::basic_string<ORTCHAR_T> ortPath (const std::string& s) {
#ifdef _WIN32
    int n = MultiByteToWideChar (CP_UTF8, 0, s.c_str(), -1, nullptr, 0);
    std::wstring w ((size_t) n, 0);
    MultiByteToWideChar (CP_UTF8, 0, s.c_str(), -1, &w[0], n);
    w.resize ((size_t) n - 1);
    return w;
#else
    return s;
#endif
}

// Parametros oficiales de UVR (mdx_model_data) para cada modelo.
struct Model {
    int nfft, dimF;
    float compensate;
    std::unique_ptr<Ort::Session> session;
};

size_t reflect (long i, long n) {
    if (n < 2) return 0;
    const long p = 2 * (n - 1);
    i %= p; if (i < 0) i += p;
    return (size_t) (i < n ? i : p - i);
}

// Un fragmento de kChunk muestras estereo -> estimacion del stem primario del modelo.
void runChunk (Model& m, const Stereo& in, Stereo& out, bool denoise, float intensity, bool primaryIsVocal) {
    const int n = m.nfft, bins = n / 2 + 1, F = m.dimF;
    std::vector<float> window ((size_t) n);
    for (int i = 0; i < n; ++i) window[(size_t) i] = (float) (0.5 - 0.5 * std::cos (2.0 * kPi * i / n));

    const pocketfft::shape_t shape { (size_t) n };
    const pocketfft::stride_t sr { sizeof (float) }, sc { sizeof (std::complex<float>) };
    std::vector<float> frame ((size_t) n);
    std::vector<std::complex<float>> spec ((size_t) bins);

    std::vector<float> x ((size_t) 4 * F * kFrames, 0.0f);
    auto at = [F] (int c, int f, int t) { return ((size_t) c * F + f) * kFrames + t; };

    for (int ch = 0; ch < 2; ++ch)
        for (int t = 0; t < kFrames; ++t) {
            const long start = (long) t * kHop - n / 2;
            for (int i = 0; i < n; ++i) frame[(size_t) i] = in[ch][reflect (start + i, kChunk)] * window[(size_t) i];
            pocketfft::r2c (shape, sr, sc, 0, true, frame.data(), spec.data(), 1.0f);
            for (int f = 3; f < F; ++f) {          // UVR anula los 3 primeros bins
                x[at (2 * ch, f, t)]     = spec[(size_t) f].real();
                x[at (2 * ch + 1, f, t)] = spec[(size_t) f].imag();
            }
        }

    const std::array<int64_t, 4> dims { 1, 4, F, kFrames };
    auto mem = Ort::MemoryInfo::CreateCpu (OrtArenaAllocator, OrtMemTypeDefault);
    const char* inNames[]  = { "input" };
    const char* outNames[] = { "output" };

    auto infer = [&] (std::vector<float>& data) {
        auto tensor = Ort::Value::CreateTensor<float> (mem, data.data(), data.size(), dims.data(), dims.size());
        auto res = m.session->Run (Ort::RunOptions { nullptr }, inNames, &tensor, 1, outNames, 1);
        const float* p = res[0].GetTensorData<float>();
        return std::vector<float> (p, p + data.size());
    };

    auto y = infer (x);
    if (denoise) {                                 // promedia polaridad normal e invertida
        auto neg = x; for (auto& v : neg) v = -v;
        auto y2 = infer (neg);
        for (size_t i = 0; i < y.size(); ++i) y[i] = 0.5f * (y[i] - y2[i]);
    }

    // Intensidad: >0.5 quita mas residuo vocal, <0.5 devuelve material dudoso a la musica.
    const float k = (intensity - 0.5f) * 2.0f;
    if (std::abs (k) > 1.0e-3f)
        for (int ch = 0; ch < 2; ++ch)
            for (int t = 0; t < kFrames; ++t)
                for (int f = 3; f < F; ++f) {
                    const auto re = at (2 * ch, f, t), im = at (2 * ch + 1, f, t);
                    const std::complex<float> mix (x[re], x[im]);
                    const std::complex<float> est (y[re] * m.compensate, y[im] * m.compensate);
                    auto vocal = primaryIsVocal ? est : mix - est;
                    auto music = mix - vocal;
                    const float pv = std::norm (vocal), pm = std::norm (music);
                    const float share = pv / (pv + pm + 1.0e-12f);
                    if (k > 0) { music *= 1.0f - k * share; vocal = mix - music; }
                    else       { vocal *= 1.0f + k * (1.0f - share); music = mix - vocal; }
                    const auto res = (primaryIsVocal ? vocal : music) / m.compensate;
                    y[re] = res.real(); y[im] = res.imag();
                }

    for (int ch = 0; ch < 2; ++ch) {
        std::vector<float> acc ((size_t) kChunk + n, 0.0f), norm ((size_t) kChunk + n, 0.0f);
        for (int t = 0; t < kFrames; ++t) {
            std::fill (spec.begin(), spec.end(), std::complex<float>());
            for (int f = 3; f < F; ++f) spec[(size_t) f] = { y[at (2 * ch, f, t)], y[at (2 * ch + 1, f, t)] };
            pocketfft::c2r (shape, sc, sr, 0, false, spec.data(), frame.data(), 1.0f / (float) n);
            for (int i = 0; i < n; ++i) {
                const size_t p = (size_t) t * kHop + (size_t) i;
                acc[p]  += frame[(size_t) i] * window[(size_t) i];
                norm[p] += window[(size_t) i] * window[(size_t) i];
            }
        }
        out[ch].assign ((size_t) kChunk, 0.0f);
        for (int i = 0; i < kChunk; ++i) {
            const size_t p = (size_t) i + n / 2;
            out[ch][(size_t) i] = norm[p] > 1.0e-8f ? m.compensate * acc[p] / norm[p] : 0.0f;
        }
    }
}

// Procesa una senal completa por bloques solapados.
bool runModel (Model& m, const Stereo& mix, Stereo& out, const Settings& s, bool primaryIsVocal,
               const std::function<void (float)>& progress, const std::atomic<bool>& cancel) {
    const long len = (long) mix[0].size();
    const long trim = m.nfft / 2;
    const long gen = kChunk - 2 * trim;
    const float overlap = s.quality == 0 ? 0.1f : s.quality == 1 ? 0.25f : 0.5f;
    const long step = std::max (1L, (long) (gen * (1.0f - overlap)));
    const long fade = gen - step;

    std::vector<float> weight ((size_t) len, 0.0f);
    for (int ch = 0; ch < 2; ++ch) out[ch].assign ((size_t) len, 0.0f);

    Stereo chunk, est;
    for (long pos = -fade; pos < len; pos += step) {
        if (cancel.load()) return false;
        for (int ch = 0; ch < 2; ++ch) {
            chunk[ch].assign ((size_t) kChunk, 0.0f);
            for (long i = 0; i < kChunk; ++i) {
                const long j = pos - trim + i;
                if (j >= 0 && j < len) chunk[ch][(size_t) i] = mix[ch][(size_t) j];
            }
        }
        runChunk (m, chunk, est, s.quality >= 2, s.intensity, primaryIsVocal);
        for (long i = 0; i < gen; ++i) {
            const long j = pos + i;
            if (j < 0 || j >= len) continue;
            float w = 1.0f;                        // fundido entre bloques vecinos
            if (i < fade)            w = (i + 0.5f) / fade;
            if (gen - 1 - i < fade)  w = std::min (w, (gen - 1 - i + 0.5f) / fade);
            for (int ch = 0; ch < 2; ++ch) out[ch][(size_t) j] += w * est[ch][(size_t) (trim + i)];
            weight[(size_t) j] += w;
        }
        if (progress) progress (std::min (1.0f, (float) (pos + step) / (float) len));
    }
    for (long j = 0; j < len; ++j)
        if (weight[(size_t) j] > 0)
            for (int ch = 0; ch < 2; ++ch) out[ch][(size_t) j] /= weight[(size_t) j];
    return true;
}
} // namespace

// Remuestreo sinc con ventana Kaiser.
std::vector<float> resample (const std::vector<float>& in, double from, double to, size_t outLen) {
    std::vector<float> out (outLen, 0.0f);
    if (std::abs (from - to) < 0.5) {
        std::copy_n (in.begin(), std::min (in.size(), outLen), out.begin());
        return out;
    }
    const double ratio = from / to, cut = std::min (1.0, to / from) * 0.97;
    const int half = (int) std::ceil (32 / cut);
    const int res = 512;
    auto bessel = [] (double x) { double s = 1, t = 1; for (int k = 1; k < 32; ++k) { t *= (x / (2 * k)) * (x / (2 * k)); s += t; } return s; };
    std::vector<float> table ((size_t) half * res + 2, 0.0f);
    const double beta = 9.0, i0 = bessel (beta);
    for (int i = 0; i <= half * res; ++i) {
        const double x = (double) i / res, r = x / half;
        const double sinc = x == 0 ? 1.0 : std::sin (kPi * cut * x) / (kPi * cut * x);
        table[(size_t) i] = (float) (cut * sinc * bessel (beta * std::sqrt (std::max (0.0, 1 - r * r))) / i0);
    }
    const long n = (long) in.size();
    for (size_t o = 0; o < outLen; ++o) {
        const double c = (double) o * ratio;
        const long first = std::max (0L, (long) std::ceil (c - half)), last = std::min (n - 1, (long) std::floor (c + half));
        double sum = 0;
        for (long i = first; i <= last; ++i) {
            const double d = std::abs (c - i) * res;
            const size_t k = (size_t) d;
            sum += in[(size_t) i] * (table[k] + (table[k + 1] - table[k]) * (d - k));
        }
        out[o] = (float) sum;
    }
    return out;
}

struct Engine::Impl {
    Ort::Env env { ORT_LOGGING_LEVEL_WARNING, "jl" };
    Model vocal   { 7680, 3072, 1.009f, nullptr };
    Model karaoke { 5120, 2048, 1.065f, nullptr };
};

Engine::Engine (const std::string& dir) {
    Ort::InitApi();
    impl.reset (new Impl());
    Ort::SessionOptions opt;
    opt.SetIntraOpNumThreads ((int) std::max (2u, std::thread::hardware_concurrency() / 2));
    opt.SetGraphOptimizationLevel (GraphOptimizationLevel::ORT_ENABLE_ALL);
    impl->vocal.session.reset   (new Ort::Session (impl->env, ortPath (dir + "/" + kVocalModel).c_str(), opt));
    impl->karaoke.session.reset (new Ort::Session (impl->env, ortPath (dir + "/" + kKaraokeModel).c_str(), opt));
}
Engine::~Engine() = default;

bool Engine::separate (const Stereo& input, double rate, const Settings& s, Stems& out,
                       const std::function<void (float)>& progress, const std::atomic<bool>& cancel) {
    const size_t len = input[0].size();
    if (len == 0 || input[1].size() != len || rate < 8000) throw std::runtime_error ("Audio no valido");
    const size_t len44 = (size_t) std::llround (len * kModelRate / rate);

    Stereo mix, vocals, backing;
    for (int ch = 0; ch < 2; ++ch) mix[ch] = resample (input[ch], rate, kModelRate, len44);

    // 1) todas las voces.  2) sobre esas voces, el modelo karaoke conserva los coros.
    if (! runModel (impl->vocal, mix, vocals, s, true,
                    [&] (float p) { if (progress) progress (0.55f * p); }, cancel)) return false;
    Settings second = s; second.intensity = 0.5f;
    if (! runModel (impl->karaoke, vocals, backing, second, false,
                    [&] (float p) { if (progress) progress (0.55f + 0.45f * p); }, cancel)) return false;

    for (int ch = 0; ch < 2; ++ch) {
        std::vector<float> lead44 (len44);
        for (size_t i = 0; i < len44; ++i) lead44[i] = vocals[ch][i] - backing[ch][i];
        out.lead[ch]  = resample (lead44,      kModelRate, rate, len);
        out.choir[ch] = resample (backing[ch], kModelRate, rate, len);
    }
    if (progress) progress (1.0f);
    return true;
}
}
