#ifndef COMMON_TMESH_H_
#define COMMON_TMESH_H_
#pragma unmanaged

//stl
#include <vector>
#include <set>

//COMMON
#include "tmath.h"


class TPoly
{
public:
  int idx[3];

  TPoly(int v0 = 0, int v1 = 0, int v2 = 0)
  {
    idx[0] = v0; idx[1] = v1; idx[2] = v2;
  }
};


// simple mesh model
class TMesh
{
public:
  //Vertex Info (position, normal, TexCoord, 1-ring polygons, 1-ring vertices)
  std::vector<EVec3f> m_verts;
  std::vector<EVec3f> m_vert_norms;
  std::vector<EVec3f> m_vert_texcd; //(u,v,w)
  std::vector<std::vector<int>> m_ring_polys;
  std::vector<std::vector<int>> m_ring_verts;

  //Polygon Info (vertex indices, normal)
  std::vector<TPoly>  m_polys;
  std::vector<EVec3f> m_poly_norms;

public:
  TMesh() {}
  TMesh(const char* fname);
  void Clear();
  void Set(const TMesh& v) { *this = v; }

  bool IsInitialized() const { return !m_verts.empty(); }
  int  GetNumVerts() const { return (int)m_verts.size(); }
  int  GetNumPolys() const { return (int)m_polys.size(); }
  EVec3f GetGravityCenter() const;

  //Initialize
  bool Init(const char* fName);
  void Init(const std::vector<EVec3f>& Vs, const std::vector<TPoly>& Ps);
  void InitAsIcosaHedron(const double r);
  void InitAsSphere(const float r, const int reso_hori, const int reso_verti);
  void InitAsCube(const float half_size);
  void InitAsCylinder(const float r, const float len, const int reso);
  void InitAsCone(const float r, const float len, const int reso);

  void UpdateNormal();
  void UpdateRingInfo();

  //modification
  void Smoothing(int n);
  void Translate(const EVec3f& t);
  void Scale    (const float   s);
  void Rotate   (const EMat3f& R);
  void MultMat  (const EMat4f& M);

  // 頂点 const_vids[i] を trgt_pos[i] へ動かし、他の頂点は Laplacian（形の細部）を保つように動かす
  void DeformByLaplacian(const std::vector<int>& const_vids,
      const std::vector<EVec3f>& trgt_pos);

  void GetBoundingBox(EVec3f& bb_min, EVec3f& bb_max) const;

  //rendering
  void Draw() const;
  void Draw(const float* diff, const float* ambi, const float* spec, const float* shin) const;
  void DrawFlat() const;
  void DrawFlat(const float* diff, const float* ambi, const float* spec, const float* shin) const;
  void DrawEdges() const;
  void DrawEdges(int width, const float* color) const;
  void DrawEdges(int width, const float* color, const std::vector<int>& vert_flg) const;

  //export
  void ExportObjNoTexCd(const char* fname) const;
  bool ExportStl(const char* fname);

  //picking
  bool PickByRay(const EVec3f& ray_pos, const EVec3f& ray_dir, EVec3f& pos, int& pid) const;
  bool PickByRay(const EVec3f& ray_pos, const EVec3f& ray_dir, EVec3f& pos) const;

  //other tools
  void ExtractLinkedVertsPolys(const int vid,
      std::vector<int>& vert_ids, std::vector<int>& poly_ids) const;
  void ExtractRingNeighborVerts(const int vid, const int ringsize,
      std::vector<int>& vert_ids) const;
  int GetNearestVertexIdx(const EVec3f& p) const;

  //最近傍点検索
  void GetDistToPoint(const EVec3f& p, const int nearest_vid,
      EVec3f& pos_onsurf, double& dist) const;

  // Convert Mesh to voxel by filling its inside
  // reso & pitch : resolution and pitch of volume
  // binVol       : allocated[WxHxD], 0:out, 1:in
  void GenBinaryVolume(const EVec3i& reso, const EVec3f& pitch, byte* bin_vol) const;

  static void DrawIcosaHedron(const float r,
      const float* diff, const float* ambi, const float* spec, const float* shin);
  static void DrawIcosaHedron(const EVec3f& position, const float r,
      const float* diff, const float* ambi, const float* spec, const float* shin);

  static void DrawSphere(const EVec3f& position, const float radius);
  static void DrawSphere(const EVec3f& position, const float radius,
      const float* diff, const float* ambi, const float* spec, const float* shin);
  static void DrawSpheres(const std::vector<EVec3f>& positions, const float radius,
      const float* diff, const float* ambi, const float* spec, const float* shin);

  static void DrawCubeFlat(const EVec3f& position, const float half_size,
      const float* diff, const float* ambi, const float* spec, const float* shin);
  static void DrawCylinderFlat(const EVec3f& p0, const EVec3f& p1, const float r,
      const float* diff, const float* ambi, const float* spec, const float* shin);
  static void DrawConeFlat(const EVec3f& p0, const EVec3f& p1, const float r,
      const float* diff, const float* ambi, const float* spec, const float* shin);
};


class TMeshSequence
{
public:
  std::vector<TMesh> m_meshes;

  TMeshSequence() {}
  TMeshSequence(std::vector<std::string> fnames) {
    LoadFromFiles(fnames);
  }
  TMeshSequence(const TMeshSequence& src) {
    Set(src);
  }
  TMeshSequence& operator=(const TMeshSequence& src) {
    Set(src);
    return *this;
  }
  void Set(const TMeshSequence& src) {
    m_meshes = src.m_meshes;
  }
  void LoadFromFiles(std::vector<std::string> fnames) {
    m_meshes.clear();
    for (auto i : fnames)
      m_meshes.push_back(TMesh(i.c_str()));
  }
};


#endif
