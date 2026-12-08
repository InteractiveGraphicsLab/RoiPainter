#ifndef COMMON_HARMONICCOORD_H_
#define COMMON_HARMONICCOORD_H_
#pragma unmanaged

#include "tmesh.h"
#include <vector>

// cage内部の頂点 verts の harmonic coordinate を計算する
// cageを覆う等方ボクセル空間（最長辺を LATTICE_RESOLUTION 分割）上で
// cage vertexごとの調和関数をマルチレベル Laplacian smoothing で求め，tri linear補間する
//
// return [i][ci] : 頂点 verts[i] の cage vertex ci に対する重み
std::vector<std::vector<float>> CalcHarmonicCoordinates(
    const TMesh& cage,
    const std::vector<EVec3f>& verts,
    const int LATTICE_RESOLUTION = 160,
    const int SMOOTHING_LEVEL    = 5,
    const int Smoothing_ITER_N   = 400);

#endif
