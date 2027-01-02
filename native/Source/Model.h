#pragma once
namespace nv {
struct Params {
    float bright=4200, detune=0, attack=.24f, release=1.35f, rate=0, depth=0, space=21, volume=30, tuning=432, cutoff=16000, level=68, pace=1.f;
    int wave=1, pan=1;
    bool bloom=false, hold=false, replace=false;
};
}
