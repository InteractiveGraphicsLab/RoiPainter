#pragma unmanaged

#include "CrssecCore.h"

#include <map>
#include <vector>
#include <iostream>

#include "OglForCLI.h"

CrssecCore::CrssecCore()
{
  m_plane_xy = m_plane_yz = m_plane_zx = 0.6f;
}

CrssecCore::~CrssecCore()
{
}


//!!NOTE!! shader will be unbinded in this function
void CrssecCore::DrawCrssec_(bool bXY, bool bYZ, bool bZX, const EVec3f &C)
{
  glLineWidth(2);
  glColor3d(1, 1, 1);

  glDisable(GL_CULL_FACE);

  //draw curved cross section
  for (int i = 0; i < m_curve_crssec.GetNumVerts(); ++i)
  {
    m_curve_crssec.m_vert_texcd[i][0] = m_curve_crssec.m_verts[i][0] / C[0];
    m_curve_crssec.m_vert_texcd[i][1] = m_curve_crssec.m_verts[i][1] / C[1];
    m_curve_crssec.m_vert_texcd[i][2] = m_curve_crssec.m_verts[i][2] / C[2];
  }
  m_curve_crssec.Draw();

  const int idxQ[1][4] = { { 0,1,2,3 } };
  const int idxF[4][2] = { {0,1}, {1,2},{2,3},{3,0} };

  float cx = C[0], x = cx * m_plane_yz;
  float cy = C[1], y = cy * m_plane_zx;
  float cz = C[2], z = cz * m_plane_xy;
  
  float vtxXY[4][3] = { { 0, 0, z }, {cx, 0, z},{cx,cy, z}, { 0,cy, z} };
  float vtxYZ[4][3] = { { x, 0, 0 }, { x,cy, 0},{ x,cy,cz}, { x, 0,cz} };
  float vtxZX[4][3] = { { 0, y, 0 }, { 0, y,cz},{cx, y,cz}, {cx, y, 0} };

  float texXY[4][3] = { { 0, 0, m_plane_xy },
                        { 1, 0, m_plane_xy },
                        { 1, 1, m_plane_xy },
                        { 0, 1, m_plane_xy } };
  float texYZ[4][3] = { { m_plane_yz, 0, 0 },
                        { m_plane_yz, 1, 0 },
                        { m_plane_yz, 1, 1 },
                        { m_plane_yz, 0, 1 } };
  float texZX[4][3] = { { 0, m_plane_zx, 0 },
                        { 0, m_plane_zx, 1 },
                        { 1, m_plane_zx, 1 },
                        { 1, m_plane_zx, 0 } };

  glDisable(GL_CULL_FACE);
  glEnableClientState(GL_VERTEX_ARRAY);
  glEnableClientState(GL_TEXTURE_COORD_ARRAY);


  if (bXY) {
    glVertexPointer(3, GL_FLOAT, 0, vtxXY);
    glTexCoordPointer(3, GL_FLOAT, 0, texXY);
    glDrawElements(GL_QUADS, 4 * 1, GL_UNSIGNED_INT, idxQ);
  }
  if (bYZ) {
    glVertexPointer(3, GL_FLOAT, 0, vtxYZ);
    glTexCoordPointer(3, GL_FLOAT, 0, texYZ);
    glDrawElements(GL_QUADS, 4 * 1, GL_UNSIGNED_INT, idxQ);
  }

  if (bZX) {
    glVertexPointer(3, GL_FLOAT, 0, vtxZX);
    glTexCoordPointer(3, GL_FLOAT, 0, texZX);
    glDrawElements(GL_QUADS, 4 * 1, GL_UNSIGNED_INT, idxQ);
  }

  glUseProgram(0);

  glLineWidth(3);
  glColor3d(1, 1, 1);

  if (bXY) 
  {
    glVertexPointer(3, GL_FLOAT, 0, vtxXY);
    glDrawElements(GL_LINES, 4 * 2, GL_UNSIGNED_INT, idxF);
  }

  if (bYZ) 
  {
    glVertexPointer(3, GL_FLOAT, 0, vtxYZ);
    glDrawElements(GL_LINES, 4 * 2, GL_UNSIGNED_INT, idxF);
  }

  if (bZX) 
  {
    glVertexPointer(3, GL_FLOAT, 0, vtxZX);
    glDrawElements(GL_LINES, 4 * 2, GL_UNSIGNED_INT, idxF);
  }

  if (m_curve_crssec.IsInitialized()) 
  {
    glVertexPointer(3, GL_FLOAT, 0, m_curve_crssec.m_verts.data());
    glDrawElements(GL_LINES, (int)m_curve_crssec_edge.size() * 2, 
                   GL_UNSIGNED_INT, m_curve_crssec_edge.data());
  }

  glDisableClientState(GL_VERTEX_ARRAY);
  glDisableClientState(GL_TEXTURE_COORD_ARRAY);
}







CRSSEC_ID CrssecCore::PickCrssec_(
  bool bXY, 
  bool bYZ, 
  bool bZX, 
  const EVec3f &C, 
  const EVec3f &ray_pos, 
  const EVec3f &ray_dir, 

  EVec3f &pick_pos)
{
  double minDist = DBL_MAX;
  CRSSEC_ID id = CRSSEC_NON;
  const float plnYZ = C[0] * m_plane_yz;
  const float plnZX = C[1] * m_plane_zx;
  const float plnXY = C[2] * m_plane_xy;

  bool flg[3] = { bXY, bYZ, bZX };

  for (int i = 0; i < 3; ++i) if ( flg[i] )
  {
    EVec3f p[4];
    if (i == 0) { 
      p[0] << 0   , 0   , plnXY;  
      p[1] << C[0], 0   , plnXY; 
      p[2] << C[0], C[1], plnXY; 
      p[3] << 0   , C[1], plnXY; 
    }
    if (i == 1) { 
      p[0] << plnYZ, 0   , 0;  
      p[1] << plnYZ, C[1], 0; 
      p[2] << plnYZ, C[1], C[2];  
      p[3] << plnYZ, 0   , C[2]; 
    }
    if (i == 2) {
      p[0] << 0   , plnZX, 0; 
      p[1] << 0   , plnZX, C[2];  
      p[2] << C[0], plnZX, C[2];  
      p[3] << C[0], plnZX, 0; 
    }

    EVec3f pos;
    if (!IntersectRayToQuad(ray_pos, ray_dir, p[0], p[1], p[2], p[3], pos))
      continue;

    double d = (pos - ray_pos).norm();
    if (d < minDist) 
    {
      minDist = d;
      id = (i == 0) ? CRSSEC_XY : (i == 1) ? CRSSEC_YZ : CRSSEC_ZX;
      pick_pos = pos;
    }
  }

  //pick curved cross section

  EVec3f pos;

  if (m_curve_crssec.PickByRay(ray_pos, ray_dir, pos) && (pos - ray_pos).norm() < minDist) {
    id = CRSSEC_CURVE;
    pick_pos = pos;
  }
  return id;
}






void CrssecCore::MoveCrssec_( 
    EVec3i reso, 
    EVec3f pitch, 
    CRSSEC_ID id, 
    short delta)
{
  float c = (float) delta / 120.0f; 
 
  if (id == CRSSEC_XY){
    m_plane_xy = Crop(0.f, 1.f, m_plane_xy + c/(float)reso[0]);
  }
  else if (id == CRSSEC_YZ) {
    m_plane_yz = Crop(0.f, 1.f, m_plane_yz + c/(float)reso[1]);
  }
  else if (id == CRSSEC_ZX) {
    m_plane_zx = Crop(0.f, 1.f, m_plane_zx + c/(float)reso[2]);
  }
  else if (id == CRSSEC_CURVE) {
    m_curve_crssec.Translate(m_curve_crssec_norm * c * pitch[0]);
  }
}






void t_drawAxis()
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


void CrssecCore::CreateCurvedCrssec_(
    const EVec3f &cuboid,
    const EVec3f &cam_pos, 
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
  std::vector<EVec3f> Vs;
  std::vector<TPoly > Ps;

  if ( IsInCuboid(cam_pos, EVec3f(0, 0, 0), cuboid))
  {
    Vs.push_back(cam_pos);

    bool isTherePreVerts = false;

    for (const auto &p : stroke3D)
    {
      EVec3f p0, p1, dir = (p - cam_pos).normalized();

      if (IntersectRayToCuboid(cuboid, cam_pos, dir, p0, p1)) {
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

      EVec3f p0, p1, dir = (p - cam_pos).normalized();

      if (IntersectRayToCuboid(cuboid, cam_pos, dir, p0, p1)) {
        Vs.push_back(p0);
        Vs.push_back(p1);

        if (isTherePreVerts) 
        {
          int piv = (int)Vs.size() - 1;
          Ps.push_back(TPoly(piv, piv - 1, piv - 2));
          Ps.push_back(TPoly(piv - 1, piv - 3, piv - 2));
          m_curve_crssec_edge.push_back(EVec2i(piv, piv - 2));
          m_curve_crssec_edge.push_back(EVec2i(piv - 1, piv - 3));
        }
        isTherePreVerts = true;
      }
      else 
      {
        isTherePreVerts = false;
      }
    }
  }

  m_curve_crssec.Init(Vs, Ps);


  m_curve_crssec_norm << 0, 0, 0;
  for (int i = 0; i < m_curve_crssec.GetNumVerts(); ++i) 
    m_curve_crssec_norm += m_curve_crssec.m_vert_norms[i];
  m_curve_crssec_norm.normalize();

}
