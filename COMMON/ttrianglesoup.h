#ifndef COMMON_TRIANGLESOUP_H_
#define COMMON_TRIANGLESOUP_H_

#pragma unmanaged
#include <vector>
#include "tmath.h"

// 頂点を共有しない三角形の集まり（triangle soup）
// tmarchingcubes（MarchingCubesPolygonSoup）の出力用。つながりの情報が不要な等値面に使う
// m_normals[i] は三角形 i の単位法線
class TTriangleSoup
{
public:
  std::vector<TTriangle> m_triangles;
  std::vector<EVec3f>    m_normals;

  TTriangleSoup(){}
  void Clear();
  bool IsInitialized() const { return !m_triangles.empty(); }
  int  GetNumTriangles() const { return (int)m_triangles.size(); }

  void Allocate(int num_triangles, const EVec3f* triangle_vertex_array = nullptr);
  void UpdateNormal();

  void Draw() const;
  void Draw(const float* diff, const float* ambi, const float* spec, const float* shin) const;

  bool PickByRay(const EVec3f& ray_pos, const EVec3f& ray_dir, EVec3f& pos, int& pid) const;
  bool PickByRay(const EVec3f& ray_pos, const EVec3f& ray_dir, EVec3f& pos) const
  {
    int pid;
    return PickByRay(ray_pos, ray_dir, pos, pid);
  }
};

#endif
