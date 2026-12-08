#ifndef COMMON_TMARCHINGCUBES_H_
#define COMMON_TMARCHINGCUBES_H_
#pragma unmanaged

#include <vector>
#include "tmesh.h"



namespace marchingcubes
{
//
// Marching cubes法
// threshold と 画素値が同じ場合に複数頂点が一点に縮退する場合がある．
// この時は一部の面の法線が計算できなくなるので注意
//

TMesh MarchingCubes(
    const EVec3i& reso,
    const EVec3f& pitch,
    const short* volume,
    const short thresh);
};

#endif
