#pragma once
#include "Model.h"

namespace nv {
struct Preset {
    const char* name;
    const char* kind;
    float tuning;
    int note, wave;
    float bright, detune, attack, release, rate, depth, space;
};
inline constexpr float la528 = 443.99330725396f; // 528 / 2^(3/12)
inline constexpr Preset presets[] {
    { "Niebla · 432", "Afinación", 432, 69, 1, 4200, 0, .24f, 1.35f, 0, 0, 21 },
    { "Niebla · 440", "Afinación", 440, 69, 1, 4200, 0, .24f, 1.35f, 0, 0, 21 },
    { "Umbral · 444", "Afinación", 444, 72, 2, 6800, 0, .09f, 1.8f, 0, 0, 23 },
    { "Prisma · 528", "Tono", la528, 72, 0, 16000, 0, .045f, .36f, 0, 0, 0 },
    { "Nueve luces", "Solfeggio", 440, 69, 0, 16000, 0, .045f, .36f, 0, 0, 0 },
    { "Ionosfera", "AM lenta", 440, 57, 1, 3500, 0, .3f, 1.35f, 7.83f, 33, 16 },
    { "Subsuelo", "Subgrave", 320, 33, 0, 16000, 0, .045f, .36f, 0, 0, 0 },
    { "Gamma · 40", "AM rápida", 440, 69, 0, 16000, 0, .08f, .54f, 40, 44, 0 },
    { "Gamma · 37", "AM rápida", 440, 69, 0, 16000, 0, .08f, .54f, 37, 44, 0 },
    { "Gamma · 0", "Sin AM", 440, 69, 0, 16000, 0, .08f, .54f, 40, 0, 0 },
    { "Bruma de sal", "Pad", 432, 57, 3, 1750, 6.5f, .82f, 3.8f, .29f, 19, 44 },
    { "Cobre", "Bajo", 440, 45, 1, 920, 0, .014f, .29f, 40, 21, 3 },
    { "Órbita", "Órgano", la528, 60, 4, 5300, 2.4f, .15f, 2.25f, 7.83f, 17, 31 },
    { "Fósforo", "Cristal", 440, 69, 2, 7400, 4, .02f, 3.1f, 40, 14, 39 }
};
inline Params fromPreset(int index) {
    const auto& p = presets[index];
    Params v;
    v.bright=p.bright; v.detune=p.detune; v.attack=p.attack; v.release=p.release;
    v.rate=p.rate; v.depth=p.depth; v.space=p.space; v.tuning=p.tuning; v.wave=p.wave;
    return v;
}
}
