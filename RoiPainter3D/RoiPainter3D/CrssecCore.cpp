#pragma unmanaged
#include "CrssecCore.h"
#include "OglForCLI.h"
#include <map>
#include <vector>


CrssecCore::CrssecCore()
{
  m_plane_xy = m_plane_yz = m_plane_zx = 0.6f;
}


CrssecCore::~CrssecCore()
{
}


//!!NOTE!! shader will be unbinded in this function
void CrssecCore::DrawCrssec
(
  bool b_draw_xy, 
  bool b_draw_yz, 
  bool b_draw_zx, 
  const EVec3f &cuboid
)
{
  glDisable(GL_CULL_FACE);

  //draw curved cross section
  for (int i = 0; i < m_curve_crssec.GetNumVerts(); ++i)
  {
    m_curve_crssec.m_vert_texcd[i][0] = m_curve_crssec.m_verts[i][0] / cuboid[0];
    m_curve_crssec.m_vert_texcd[i][1] = m_curve_crssec.m_verts[i][1] / cuboid[1];
    m_curve_crssec.m_vert_texcd[i][2] = m_curve_crssec.m_verts[i][2] / cuboid[2];
  }
  m_curve_crssec.Draw();

  const int idxQ[1][4] = { { 0,1,2,3 } };
  const int idxF[4][2] = { {0,1}, {1,2},{2,3},{3,0} };

  float cx = cuboid[0], x = cx * m_plane_yz;
  float cy = cuboid[1], y = cy * m_plane_zx;
  float cz = cuboid[2], z = cz * m_plane_xy;
  float vertex_xy[4][3] = { { 0, 0, z }, {cx, 0, z},{cx,cy, z}, { 0,cy, z} };
  float vertex_yz[4][3] = { { x, 0, 0 }, { x,cy, 0},{ x,cy,cz}, { x, 0,cz} };
  float vertex_zx[4][3] = { { 0, y, 0 }, { 0, y,cz},{cx, y,cz}, {cx, y, 0} };
  float texturecd_xy[4][3] = { { 0, 0, m_plane_xy },{ 1, 0, m_plane_xy },{ 1, 1, m_plane_xy },{ 0, 1, m_plane_xy } };
  float texturecd_yz[4][3] = { { m_plane_yz, 0, 0 },{ m_plane_yz, 1, 0 },{ m_plane_yz, 1, 1 },{ m_plane_yz, 0, 1 } };
  float texturecd_zx[4][3] = { { 0, m_plane_zx, 0 },{ 0, m_plane_zx, 1 },{ 1, m_plane_zx, 1 },{ 1, m_plane_zx, 0 } };

  glEnableClientState(GL_VERTEX_ARRAY);
  glEnableClientState(GL_TEXTURE_COORD_ARRAY);

  glLineWidth(2);
  glColor3d(1, 1, 1);

  if (b_draw_xy) {
    glVertexPointer  (3, GL_FLOAT, 0, vertex_xy);
    glTexCoordPointer(3, GL_FLOAT, 0, texturecd_xy);
    glDrawElements(GL_QUADS, 4 * 1, GL_UNSIGNED_INT, idxQ);
  }
  if (b_draw_yz) {
    glVertexPointer  (3, GL_FLOAT, 0, vertex_yz);
    glTexCoordPointer(3, GL_FLOAT, 0, texturecd_yz);
    glDrawElements(GL_QUADS, 4 * 1, GL_UNSIGNED_INT, idxQ);
  }

  if (b_draw_zx) {
    glVertexPointer  (3, GL_FLOAT, 0, vertex_zx);
    glTexCoordPointer(3, GL_FLOAT, 0, texturecd_zx);
    glDrawElements(GL_QUADS, 4 * 1, GL_UNSIGNED_INT, idxQ);
  }

  glUseProgram(0);

  glLineWidth(3);
  glColor3d(1, 1, 1);

  if (b_draw_xy) {
    glVertexPointer(3, GL_FLOAT, 0, vertex_xy);
    glDrawElements(GL_LINES, 4 * 2, GL_UNSIGNED_INT, idxF);
  }

  if (b_draw_yz) {
    glVertexPointer(3, GL_FLOAT, 0, vertex_yz);
    glDrawElements(GL_LINES, 4 * 2, GL_UNSIGNED_INT, idxF);
  }
  if (b_draw_zx) {
    glVertexPointer(3, GL_FLOAT, 0, vertex_zx);
    glDrawElements(GL_LINES, 4 * 2, GL_UNSIGNED_INT, idxF);
  }
  if (m_curve_crssec.IsInitialized()) {
    glVertexPointer(3, GL_FLOAT, 0, m_curve_crssec.m_verts.data());
    glDrawElements(GL_LINES, (int)m_curve_crssec_edge.size() * 2, GL_UNSIGNED_INT, m_curve_crssec_edge.data());
  }

  glDisableClientState(GL_VERTEX_ARRAY);
  glDisableClientState(GL_TEXTURE_COORD_ARRAY);
}



CRSSEC_ID CrssecCore::PickCrssec
(
  bool  b_pick_xy, 
  bool  b_pick_yz, 
  bool  b_pick_zx,
  bool  b_pick_curvecrssec, //curved surfaceもピックするか？
  const EVec3f &cuboid, 
  const EVec3f &ray_pos, 
  const EVec3f &ray_dir, 
  EVec3f &picked_position
) const
{
  double minDist = DBL_MAX;
  CRSSEC_ID id = CRSSEC_NON;
  const float plnYZ = cuboid[0] * m_plane_yz;
  const float plnZX = cuboid[1] * m_plane_zx;
  const float plnXY = cuboid[2] * m_plane_xy;

  bool flg[3] = { b_pick_xy, b_pick_yz, b_pick_zx };

  for (int i = 0; i < 3; ++i) if (flg[i])
  {
    EVec3f p[4];
    if (i == 0) { p[0] << 0, 0, plnXY;  p[1] << cuboid[0], 0, plnXY;  p[2] << cuboid[0], cuboid[1], plnXY;  p[3] << 0, cuboid[1], plnXY; }
    if (i == 1) { p[0] << plnYZ, 0, 0;  p[1] << plnYZ, cuboid[1], 0;  p[2] << plnYZ, cuboid[1], cuboid[2];  p[3] << plnYZ, 0, cuboid[2]; }
    if (i == 2) { p[0] << 0, plnZX, 0;  p[1] << 0, plnZX, cuboid[2];  p[2] << cuboid[0], plnZX, cuboid[2];  p[3] << cuboid[0], plnZX, 0; }

    EVec3f pos;
    if (!IntersectRayToQuad(ray_pos, ray_dir, p[0], p[1], p[2], p[3], pos))
      continue;

    double d = (pos - ray_pos).norm();
    if (d < minDist) {
      minDist = d;
      id = (i == 0) ? CRSSEC_XY : (i == 1) ? CRSSEC_YZ : CRSSEC_ZX;
      picked_position = pos;
    }
  }

  //pick curved cross section

  EVec3f pos;

  if (b_pick_curvecrssec && m_curve_crssec.PickByRay(ray_pos, ray_dir, pos) && (pos - ray_pos).norm() < minDist) {
    id = CRSSEC_CURVE;
    picked_position = pos;
  }

  return id;
}




CRSSEC_ID CrssecCore::PickCrssec(
    bool  b_pick_xy, 
    bool  b_pick_yz, 
    bool  b_pick_zx,
    bool  b_pick_curvecrssec, //curved surfaceもピックするか？
    const EVec3f &cuboid, 
    const EVec3f &ray_pos, 
    const EVec3f &ray_dir
)const
{
  EVec3f p;
  return PickCrssec(b_pick_xy, b_pick_yz, b_pick_zx, b_pick_curvecrssec, cuboid, ray_pos, ray_dir, p);
}




void CrssecCore::MoveCrssec(EVec3i reso, EVec3f pitch, CRSSEC_ID id, short delta)
{
  if      (id == CRSSEC_XY) m_plane_xy = (float)std::min(1.0f, std::max(0.f, m_plane_xy + delta / 120.0f / (float)reso[0]));
  else if (id == CRSSEC_YZ) m_plane_yz = (float)std::min(1.0f, std::max(0.f, m_plane_yz + delta / 120.0f / (float)reso[1]));
  else if (id == CRSSEC_ZX) m_plane_zx = (float)std::min(1.0f, std::max(0.f, m_plane_zx + delta / 120.0f / (float)reso[2]));
  else if (id == CRSSEC_CURVE) m_curve_crssec.Translate(m_curve_crssec_norm * delta / 120.0f * pitch[0]);
}






void t_DrawCoordinateAxis()
{
  static const float col[4][3] = { {0,0,0},{ 1,0,0},{ 0, 1,0},{0,0, 1} };
  static const float vtx[4][3] = { {0,0,0},{10,0,0},{ 0,10,0},{0,0,10} };
  static const int   idx[3][2] = { {0,1  },{ 0,2  },{ 0,3   } };

  glEnableClientState(GL_VERTEX_ARRAY);
  glEnableClientState(GL_COLOR_ARRAY);

  glColorPointer(3, GL_FLOAT, 0, col);
  glVertexPointer(3, GL_FLOAT, 0, vtx);
  glDrawElements(GL_LINES, 3 * 2, GL_UNSIGNED_INT, idx);

  glDisableClientState(GL_VERTEX_ARRAY);
  glDisableClientState(GL_COLOR_ARRAY);
}



class SortLessEq
{
public:
  bool operator()( 
      const std::pair<float, int>& rsLeft, 
      const std::pair<float, int>& rsRight) const
  {
    return rsLeft.first >= rsRight.first;
  }
};


void CrssecCore::GenerateCurvedCrssec(
    const EVec3f &cube, 
    const EVec3f &camP, 
    const std::vector<EVec3f> &_stroke)
{
  m_curve_crssec.Clear();
  m_curve_crssec_edge.clear();

  if (_stroke.size() <= 5) return;

  // smoothing and resampling stroke
  std::vector<EVec3f> tmp = _stroke;
  VertsSmoothing(2, tmp);

  int strN = std::min(100, std::max(30, (int)tmp.size()));
  const std::vector<EVec3f> stroke3D = VertsResample(strN, tmp);

  //gen surface
  std::vector< EVec3f > Vs;
  std::vector< TPoly  > Ps;

  if (IsInCuboid(camP, EVec3f(0, 0, 0), cube))
  {
    Vs.push_back(camP);

    bool isTherePreVerts = false;

    for (const auto &p : stroke3D)
    {
      EVec3f p0, p1, dir = (p - camP).normalized();

      if (IntersectRayToCuboid(cube, camP, dir, p0, p1)) {
        Vs.push_back(p1);
        if (isTherePreVerts) {
          const int piv = (int)Vs.size() - 1;
          Ps.push_back(TPoly(piv, 0, piv - 1));
          m_curve_crssec_edge.push_back(EVec2i(piv, piv - 1));
        }
        isTherePreVerts = true;
      }
      else {
        isTherePreVerts = false;
      }
    }

    if (!Ps.empty()) {
      m_curve_crssec_edge.push_back(EVec2i(0, 1));
      m_curve_crssec_edge.push_back(EVec2i(0, (int)Vs.size() - 1));
    }
  }
  else
  {
    bool isTherePreVerts = false;
    for (const auto &p : stroke3D) {

      EVec3f p0, p1, dir = (p - camP).normalized();

      if (IntersectRayToCuboid(cube, camP, dir, p0, p1)) {
        Vs.push_back(p0);
        Vs.push_back(p1);

        if (isTherePreVerts) {
          int piv = (int)Vs.size() - 1;
          Ps.push_back(TPoly(piv, piv - 1, piv - 2));
          Ps.push_back(TPoly(piv - 1, piv - 3, piv - 2));
          m_curve_crssec_edge.push_back(EVec2i(piv, piv - 2));
          m_curve_crssec_edge.push_back(EVec2i(piv - 1, piv - 3));
        }
        isTherePreVerts = true;
      }
      else {
        isTherePreVerts = false;
      }
    }
  }

  m_curve_crssec.Init(Vs, Ps);


  m_curve_crssec_norm << 0, 0, 0;
  for (int i = 0; i < m_curve_crssec.GetNumVerts(); ++i) m_curve_crssec_norm += m_curve_crssec.m_vert_norms[i];
  m_curve_crssec_norm.normalize();

}
