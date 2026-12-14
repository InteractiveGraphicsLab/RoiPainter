#ifndef COMMON_TMARCHINGCUBES_H_
#define COMMON_TMARCHINGCUBES_H_
#pragma unmanaged

#include <vector>
#include <set>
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

// マスクのボリュームのうち、値が mask_id の領域の表面メッシュを作る
TMesh GenSurfaceFromMask(
    const EVec3i& reso,
    const EVec3f& pitch,
    const byte* mask,
    const byte mask_id);

// マスクのボリュームのうち、値が mask_ids のどれかである領域をまとめて、1つの表面メッシュを作る
TMesh GenSurfaceFromMask(
    const EVec3i& reso,
    const EVec3f& pitch,
    const byte* mask,
    const std::set<int>& mask_ids);
};

#endif
