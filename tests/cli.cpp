// Prueba del motor: cli <carpeta_modelos> <entrada.f32> <sr> <calidad> <intensidad> <lead.f32> <coros.f32>
#include "../src/Engine.h"
#include <chrono>
#include <cstdio>
#include <string>
static jl::Stereo load (const char* p) {
    FILE* f = std::fopen (p, "rb"); jl::Stereo s; float v[2];
    while (f && std::fread (v, 4, 2, f) == 2) { s[0].push_back (v[0]); s[1].push_back (v[1]); }
    if (f) std::fclose (f); return s;
}
static void save (const char* p, const jl::Stereo& s) {
    FILE* f = std::fopen (p, "wb");
    for (size_t i = 0; i < s[0].size(); ++i) { float v[2] { s[0][i], s[1][i] }; std::fwrite (v, 4, 2, f); }
    std::fclose (f);
}
int main (int, char** a) {
    jl::Engine e (a[1]); auto in = load (a[2]); jl::Stems st; std::atomic<bool> c { false };
    jl::Settings s; s.quality = std::stoi (a[4]); s.intensity = std::stof (a[5]);
    auto t0 = std::chrono::steady_clock::now();
    e.separate (in, std::stod (a[3]), s, st, {}, c);
    std::printf ("audio %.1fs, tiempo %.1fs\n", in[0].size() / std::stod (a[3]),
                 std::chrono::duration<double> (std::chrono::steady_clock::now() - t0).count());
    save (a[6], st.lead); save (a[7], st.choir);
}
