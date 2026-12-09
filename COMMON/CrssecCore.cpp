#pragma unmanaged
#include "CrssecCore.h"
#include "OglForCLI.h"
#include <vector>



float  CrssecCore::m_plane_xy = 0.6f;
float  CrssecCore::m_plane_yz = 0.6f;
float  CrssecCore::m_plane_zx = 0.6f;
EVec3f CrssecCore::m_curve_crssec_norm(0, 0, 0);
TMesh  CrssecCore::m_curve_crssec;
std::vector<EVec2i> CrssecCore::m_curve_crssec_edge;



//平面 id の四角形（直方体の断面）の4頂点を求める
//plane_01 は平面の位置 [0,1]。cuboid に (1,1,1) を渡すとテクスチャ座標になる
static void CalcPlaneQuad(CRSSEC_ID id, const EVec3f& cuboid, float plane_01, EVec3f quad[4])
{
  const float x = cuboid[0], y = cuboid[1], z = cuboid[2];
  const float c = (id == CRSSEC_XY) ? z * plane_01 :
                  (id == CRSSEC_YZ) ? x * plane_01 :
                                      y * plane_01;
  if (id == CRSSEC_XY) { quad[0] << 0, 0, c; quad[1] << x, 0, c; quad[2] << x, y, c; quad[3] << 0, y, c; }
  if (id == CRSSEC_YZ) { quad[0] << c, 0, 0; quad[1] << c, y, 0; quad[2] << c, y, z; quad[3] << c, 0, z; }
  if (id == CRSSEC_ZX) { quad[0] << 0, c, 0; quad[1] << 0, c, z; quad[2] << x, c, z; quad[3] << x, c, 0; }
}



//!!NOTE!! shader will be unbinded in this function
void CrssecCore::DrawCrssec(
    bool b_draw_xy,
    bool b_draw_yz,
    bool b_draw_zx,
    const EVec3f& cuboid)
{
  glDisable(GL_CULL_FACE);
  glLineWidth(2);
  glColor3d(1, 1, 1);

  //draw curved cross section
  for (int i = 0; i < m_curve_crssec.GetNumVerts(); ++i)
  {
    m_curve_crssec.m_vert_texcd[i][0] = m_curve_crssec.m_verts[i][0] / cuboid[0];
    m_curve_crssec.m_vert_texcd[i][1] = m_curve_crssec.m_verts[i][1] / cuboid[1];
    m_curve_crssec.m_vert_texcd[i][2] = m_curve_crssec.m_verts[i][2] / cuboid[2];
  }
  m_curve_crssec.Draw();

  //draw three planes
  const bool b_draw[3] = { b_draw_xy, b_draw_yz, b_draw_zx };
  const int idxQ[1][4] = { { 0, 1, 2, 3 } };
  const int idxF[4][2] = { { 0, 1 }, { 1, 2 }, { 2, 3 }, { 3, 0 } };

  EVec3f quads [3][4];
  EVec3f texcds[3][4];
  CalcPlaneQuad(CRSSEC_XY, cuboid         , m_plane_xy, quads [0]);
  CalcPlaneQuad(CRSSEC_YZ, cuboid         , m_plane_yz, quads [1]);
  CalcPlaneQuad(CRSSEC_ZX, cuboid         , m_plane_zx, quads [2]);
  CalcPlaneQuad(CRSSEC_XY, EVec3f(1, 1, 1), m_plane_xy, texcds[0]);
  CalcPlaneQuad(CRSSEC_YZ, EVec3f(1, 1, 1), m_plane_yz, texcds[1]);
  CalcPlaneQuad(CRSSEC_ZX, EVec3f(1, 1, 1), m_plane_zx, texcds[2]);

  glEnableClientState(GL_VERTEX_ARRAY);
  glEnableClientState(GL_TEXTURE_COORD_ARRAY);

  for (int i = 0; i < 3; ++i)
  {
    if (!b_draw[i]) continue;
    glVertexPointer  (3, GL_FLOAT, 0, quads [i]);
    glTexCoordPointer(3, GL_FLOAT, 0, texcds[i]);
    glDrawElements(GL_QUADS, 4 * 1, GL_UNSIGNED_INT, idxQ);
  }

  //draw frames of planes and curved cross section (without shader)
  glUseProgram(0);
  glLineWidth(3);
  glColor3d(1, 1, 1);

  for (int i = 0; i < 3; ++i)
  {
    if (!b_draw[i]) continue;
    glVertexPointer(3, GL_FLOAT, 0, quads[i]);
    glDrawElements(GL_LINES, 4 * 2, GL_UNSIGNED_INT, idxF);
  }
  if (m_curve_crssec.IsInitialized())
  {
    glVertexPointer(3, GL_FLOAT, 0, m_curve_crssec.m_verts.data());
    glDrawElements(GL_LINES, (int)m_curve_crssec_edge.size() * 2, GL_UNSIGNED_INT, m_curve_crssec_edge.data());
  }

  glDisableClientState(GL_VERTEX_ARRAY);
  glDisableClientState(GL_TEXTURE_COORD_ARRAY);
}



CRSSEC_ID CrssecCore::PickCrssec(
    bool b_pick_xy,
    bool b_pick_yz,
    bool b_pick_zx,
    bool b_pick_curvecrssec, //curved surfaceもピックするか？
    const EVec3f& cuboid,
    const EVec3f& ray_pos,
    const EVec3f& ray_dir,
    EVec3f& picked_position)
{
  double min_dist = DBL_MAX;
  CRSSEC_ID id = CRSSEC_NON;

  //pick three planes
  const bool b_pick[3] = { b_pick_xy, b_pick_yz, b_pick_zx };

  for (int i = 0; i < 3; ++i)
  {
    if (!b_pick[i]) continue;

    EVec3f p[4], pos;
    if (i == 0) CalcPlaneQuad(CRSSEC_XY, cuboid, m_plane_xy, p);
    if (i == 1) CalcPlaneQuad(CRSSEC_YZ, cuboid, m_plane_yz, p);
    if (i == 2) CalcPlaneQuad(CRSSEC_ZX, cuboid, m_plane_zx, p);
    if (!IntersectRayToQuad(ray_pos, ray_dir, p[0], p[1], p[2], p[3], pos)) continue;

    double d = (pos - ray_pos).norm();
    if (d < min_dist)
    {
      min_dist = d;
      id = (i == 0) ? CRSSEC_XY : (i == 1) ? CRSSEC_YZ : CRSSEC_ZX;
      picked_position = pos;
    }
  }

  //pick curved cross section
  EVec3f pos;
  if (b_pick_curvecrssec && m_curve_crssec.PickByRay(ray_pos, ray_dir, pos) && (pos - ray_pos).norm() < min_dist)
  {
    id = CRSSEC_CURVE;
    picked_position = pos;
  }

  return id;
}



//平面の位置 plane [0,1] を step スライス動かし、そのスライスの中心に置く
static float MovePlaneToSliceCenter(const float plane, const int num_slice, const int step)
{
  const int idx = Crop(0, num_slice - 1, (int)(plane * num_slice) + step);
  return (idx + 0.5f) / num_slice;
}



//ホイール1目盛り（delta = 120）で平面を1スライス動かし、スライスの中心に置く
//delta が 120 未満でも 0 でなければ1スライス動かす
void CrssecCore::MoveCrssec(EVec3i reso, EVec3f pitch, CRSSEC_ID id, short delta)
{
  if (delta == 0) return;
  int step = delta / 120;
  if (step == 0) step = (delta > 0) ? 1 : -1;

  if      (id == CRSSEC_XY   ) m_plane_xy = MovePlaneToSliceCenter(m_plane_xy, reso[2], step);
  else if (id == CRSSEC_YZ   ) m_plane_yz = MovePlaneToSliceCenter(m_plane_yz, reso[0], step);
  else if (id == CRSSEC_ZX   ) m_plane_zx = MovePlaneToSliceCenter(m_plane_zx, reso[1], step);
  else if (id == CRSSEC_CURVE) m_curve_crssec.Translate(m_curve_crssec_norm * delta / 120.0f * pitch[0]);
}



void CrssecCore::GenerateCurvedCrssec(
    const EVec3f& cuboid,
    const EVec3f& cam_pos,
    const std::vector<EVec3f>& stroke)
{
  m_curve_crssec.Clear();
  m_curve_crssec_edge.clear();

  if (stroke.size() <= 5) return;

  //smoothing and resampling stroke
  std::vector<EVec3f> tmp = stroke;
  VertsSmoothing(2, tmp);

  const int num_verts = std::min(100, std::max(30, (int)tmp.size()));
  const std::vector<EVec3f> stroke_resampled = VertsResample(num_verts, tmp);

  //gen surface
  std::vector<EVec3f> verts;
  std::vector<TPoly > polys;

  if (IsInCuboid(cam_pos, EVec3f(0, 0, 0), cuboid))
  {
    //camera is inside the cuboid : fan from the camera position
    verts.push_back(cam_pos);

    bool b_prev_hit = false;
    for (const auto& p : stroke_resampled)
    {
      EVec3f p0, p1, dir = (p - cam_pos).normalized();
      if (!IntersectRayToCuboid(cuboid, cam_pos, dir, p0, p1))
      {
        b_prev_hit = false;
        continue;
      }

      verts.push_back(p1);
      if (b_prev_hit)
      {
        const int piv = (int)verts.size() - 1;
        polys.push_back(TPoly(piv, 0, piv - 1));
        m_curve_crssec_edge.push_back(EVec2i(piv, piv - 1));
      }
      b_prev_hit = true;
    }

    if (!polys.empty())
    {
      m_curve_crssec_edge.push_back(EVec2i(0, 1));
      m_curve_crssec_edge.push_back(EVec2i(0, (int)verts.size() - 1));
    }
  }
  else
  {
    //camera is outside the cuboid : strip between near and far intersections
    bool b_prev_hit = false;
    for (const auto& p : stroke_resampled)
    {
      EVec3f p0, p1, dir = (p - cam_pos).normalized();
      if (!IntersectRayToCuboid(cuboid, cam_pos, dir, p0, p1))
      {
        b_prev_hit = false;
        continue;
      }

      verts.push_back(p0);
      verts.push_back(p1);
      if (b_prev_hit)
      {
        int piv = (int)verts.size() - 1;
        polys.push_back(TPoly(piv, piv - 1, piv - 2));
        polys.push_back(TPoly(piv - 1, piv - 3, piv - 2));
        m_curve_crssec_edge.push_back(EVec2i(piv, piv - 2));
        m_curve_crssec_edge.push_back(EVec2i(piv - 1, piv - 3));
      }
      b_prev_hit = true;
    }
  }

  //ストロークが箱に当たらず面ができなかったときは、曲面断面なしのままにする
  if (polys.empty()) return;

  m_curve_crssec.Init(verts, polys);

  m_curve_crssec_norm << 0, 0, 0;
  for (int i = 0; i < m_curve_crssec.GetNumVerts(); ++i) m_curve_crssec_norm += m_curve_crssec.m_vert_norms[i];
  m_curve_crssec_norm.normalize();
}



float CrssecCore::GetPlanePosition(CRSSEC_ID id, const EVec3f& cuboid)
{
  if (id == CRSSEC_XY) return m_plane_xy * cuboid[2];
  if (id == CRSSEC_YZ) return m_plane_yz * cuboid[0];
  if (id == CRSSEC_ZX) return m_plane_zx * cuboid[1];
  return -1;
}



void CrssecCore::SetPlanePosition(CRSSEC_ID id, float pos, const EVec3f& cuboid)
{
  if      (id == CRSSEC_XY) m_plane_xy = Crop(0.f, 1.f, pos / cuboid[2]);
  else if (id == CRSSEC_YZ) m_plane_yz = Crop(0.f, 1.f, pos / cuboid[0]);
  else if (id == CRSSEC_ZX) m_plane_zx = Crop(0.f, 1.f, pos / cuboid[1]);
}
