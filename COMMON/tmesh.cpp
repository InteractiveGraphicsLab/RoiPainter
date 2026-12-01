#pragma unmanaged
#include "tmesh.h"

//3rdparty/glew
#include "gl/glew.h"
#include <gl/gl.h>
#include <gl/glu.h>

//stl
#include <algorithm>
#include <iostream>
#include <list>
#include <vector>
#include <set>
#include <map>

//COMMON
#include "tmath.h"
#include "tqueue.h"

#pragma warning(disable : 4996)



TMesh::TMesh(const char* fname)
{
  Init(fname);
}



void TMesh::Clear()
{
  m_verts.clear();
  m_vert_norms.clear();
  m_vert_texcd.clear();
  m_ring_polys.clear();
  m_ring_verts.clear();
  m_polys.clear();
  m_poly_norms.clear();
}



static bool IsSame(const std::vector<TPoly>& Ps, const std::vector<TPoly>& Puv)
{
  if (Ps.size() != Puv.size()) return false;
  for (int i = 0; i < (int)Ps.size(); ++i)
  {
    if (Ps[i].idx[0] != Puv[i].idx[0] ||
        Ps[i].idx[1] != Puv[i].idx[1] ||
        Ps[i].idx[2] != Puv[i].idx[2]) return false;
  }
  return true;
}



bool TMesh::Init(const char* fName)
{
  FILE* fp = fopen(fName, "r");
  if (!fp) return false;

  std::list<EVec3f>  vList;
  std::list<EVec2f>  uvList;
  std::list<TPoly >  pList;
  std::list<TPoly >  pUvList;

  char buf[512];
  while (fgets(buf, 255, fp))
  {
    char* bkup = _strdup(buf);
    char* token = strtok(buf, " \t");

    if (stricmp(token, "vt") == 0)
    {
      double u, v;
      sscanf(bkup, "vt %lf %lf", &u, &v);
      uvList.push_back(EVec2f((float)u, (float)v));
    }
    else if (stricmp(token, "v") == 0)
    {
      double x, y, z;
      sscanf(bkup, "v %lf %lf %lf", &x, &y, &z);
      vList.push_back(EVec3f((float)x, (float)y, (float)z));
    }
    else if (stricmp(token, "f") == 0)
    {
      //sscanfの返り値は正常に読めた数: / が入ったら2文字しか読めない
      int v[3], t[3], s;
      int vtxnum = sscanf(bkup, "f %d %d %d %d", &v[0], &v[1], &v[2], &s);
      if (vtxnum < 3) vtxnum = sscanf(bkup, "f %d/%d %d/%d %d/%d %d/%d",
          &v[0], &t[0], &v[1], &t[1], &v[2], &t[2], &s, &s) / 2;
      if (vtxnum < 3) vtxnum = sscanf(bkup, "f %d/%d/%d %d/%d/%d %d/%d/%d %d/%d/%d",
          &v[0], &t[0], &s, &v[1], &t[1], &s, &v[2], &t[2], &s, &s, &s, &s) / 3;
      if (vtxnum < 3) vtxnum = sscanf(bkup, "f %d//%d %d//%d %d//%d %d//%d",
          &v[0], &s, &v[1], &s, &v[2], &s, &s, &s) / 2;
      pList  .push_back(TPoly(v[0] - 1, v[1] - 1, v[2] - 1));
      pUvList.push_back(TPoly(t[0] - 1, t[1] - 1, t[2] - 1));
    }
    free(bkup);
  }
  fclose(fp);

  std::vector<EVec3f> Vs { std::begin(vList  ), std::end(vList  ) };
  std::vector<EVec2f> Ts { std::begin(uvList ), std::end(uvList ) };
  std::vector<TPoly>  Ps { std::begin(pList  ), std::end(pList  ) };
  std::vector<TPoly>  Puv{ std::begin(pUvList), std::end(pUvList) };
  Init(Vs, Ps);

  //1頂点につき1 texCdのときのみ，入力されたTexCdを利用
  if (Ts.size() == Vs.size() && Ps.size() == Puv.size() && IsSame(Ps, Puv))
  {
    for (int i = 0; i < (int)m_verts.size(); ++i) m_vert_texcd[i] << Ts[i][0], Ts[i][1], 0;
  }

  std::cout << "Obj File Loaded:" << m_verts.size() << " " << m_polys.size() << "\n";
  return true;
}



void TMesh::Init(const std::vector<EVec3f>& Vs, const std::vector<TPoly>& Ps)
{
  const int num_verts = (int)Vs.size();
  const int num_polys = (int)Ps.size();

  m_verts = Vs;
  m_vert_norms.assign(num_verts, EVec3f::Zero());
  m_vert_texcd.assign(num_verts, EVec3f::Zero());
  m_ring_polys.assign(num_verts, std::vector<int>());
  m_ring_verts.assign(num_verts, std::vector<int>());

  m_polys = Ps;
  m_poly_norms.assign(num_polys, EVec3f::Zero());

  UpdateNormal();
  UpdateRingInfo();
}



void TMesh::InitAsIcosaHedron(const double r)
{
  float a = (float)(r * 0.525731);
  float b = (float)(r * 0.850651);
  std::vector<EVec3f> Vs = {
    EVec3f( 0,-a, b), EVec3f( b, 0, a), EVec3f( b, 0,-a),
    EVec3f(-b, 0,-a), EVec3f(-b, 0, a), EVec3f(-a, b, 0),
    EVec3f( a, b, 0), EVec3f( a,-b, 0), EVec3f(-a,-b, 0),
    EVec3f( 0,-a,-b), EVec3f( 0, a,-b), EVec3f( 0, a, b) };
  std::vector<TPoly> Ps = {
    TPoly(1, 2, 6), TPoly(1, 7, 2), TPoly(3, 4, 5), TPoly( 4, 3, 8),
    TPoly(6, 5,11), TPoly(5, 6,10), TPoly(9,10, 2), TPoly(10, 9, 3),
    TPoly(7, 8, 9), TPoly(8, 7, 0), TPoly(11,0, 1), TPoly( 0,11, 4),
    TPoly(6, 2,10), TPoly(1, 6,11), TPoly(3, 5,10), TPoly( 5, 4,11),
    TPoly(2, 7, 9), TPoly(7, 1, 0), TPoly(3, 9, 8), TPoly( 4, 8, 0) };
  Init(Vs, Ps);
}



// y = height の高さにある、半径 r の円周上の点（reso 分割の i 番目）
static EVec3f CirclePointY(const float r, const float height, const int i, const int reso)
{
  const float a = (float)(2 * M_PI * i / reso);
  return EVec3f(r * sin(a), height, r * cos(a));
}



void TMesh::InitAsSphere(const float r, const int reso_hori, const int reso_verti)
{
  std::vector<EVec3f> vs;
  std::vector<TPoly>  ps;

  // 頂点：南極、緯線の輪、北極
  vs.push_back(EVec3f(0, -r, 0));
  for (int phi_i = 0; phi_i < reso_verti; ++phi_i)
  {
    const float phi = (float)(M_PI * (phi_i + 1) / (reso_verti + 1) - 0.5 * M_PI);
    for (int i = 0; i < reso_hori; ++i)
      vs.push_back(CirclePointY(r * cos(phi), r * sin(phi), i, reso_hori));
  }
  vs.push_back(EVec3f(0, r, 0));

  //蓋
  for (int theta_i = 0; theta_i < reso_hori; ++theta_i)
  {
    ps.push_back(TPoly(0, 1 + (theta_i + 1) % reso_hori, 1 + theta_i));
  }

  for (int phi_i = 0; phi_i < reso_verti - 1; ++phi_i)
  {
    for (int theta_i = 0; theta_i < reso_hori; ++theta_i)
    {
      int i0 = 1 + phi_i * reso_hori + theta_i;
      int i1 = 1 + phi_i * reso_hori + (theta_i + 1) % reso_hori;
      int i2 = 1 + (phi_i + 1) * reso_hori + (theta_i + 1) % reso_hori;
      int i3 = 1 + (phi_i + 1) * reso_hori + theta_i;
      ps.push_back(TPoly(i0, i1, i2));
      ps.push_back(TPoly(i0, i2, i3));
    }
  }
  const int n = (int)vs.size() - 1;
  for (int theta_i = 0; theta_i < reso_hori; ++theta_i)
  {
    ps.push_back(TPoly(n, n - reso_hori +  theta_i,
                          n - reso_hori + (theta_i + 1) % reso_hori));
  }
  Init(vs, ps);
}



// 原点を中心とする立方体（一辺は 2 * half_size）
void TMesh::InitAsCube(const float half_size)
{
  const float h = half_size;
  std::vector<EVec3f> vs = {
    EVec3f(-h, -h, -h), EVec3f( h, -h, -h), EVec3f( h,  h, -h), EVec3f(-h,  h, -h),
    EVec3f(-h, -h,  h), EVec3f( h, -h,  h), EVec3f( h,  h,  h), EVec3f(-h,  h,  h) };

  // 1行に1面（外から見て反時計回り）
  std::vector<TPoly> ps = {
    TPoly(0, 3, 2), TPoly(0, 2, 1),  // -z
    TPoly(4, 5, 6), TPoly(4, 6, 7),  // +z
    TPoly(0, 1, 5), TPoly(0, 5, 4),  // -y
    TPoly(3, 7, 6), TPoly(3, 6, 2),  // +y
    TPoly(0, 4, 7), TPoly(0, 7, 3),  // -x
    TPoly(1, 2, 6), TPoly(1, 6, 5)}; // +x
  Init(vs, ps);
}



// y 軸に沿った円柱（底面 y = 0、上面 y = len）
void TMesh::InitAsCylinder(const float r, const float len, const int reso)
{
  std::vector<EVec3f> vs;
  std::vector<TPoly>  ps;

  // 頂点：下の輪 [0, reso)、上の輪 [reso, 2 * reso)、下の中心、上の中心
  for (int i = 0; i < reso; ++i) vs.push_back(CirclePointY(r, 0  , i, reso));
  for (int i = 0; i < reso; ++i) vs.push_back(CirclePointY(r, len, i, reso));

  const int bottom = (int)vs.size();
  const int top    = bottom + 1;
  vs.push_back(EVec3f(0, 0  , 0));
  vs.push_back(EVec3f(0, len, 0));

  for (int i = 0; i < reso; ++i)
  {
    const int j = (i + 1) % reso;
    ps.push_back(TPoly(i     , j       , reso + j)); // 側面
    ps.push_back(TPoly(i     , reso + j, reso + i)); // 側面
    ps.push_back(TPoly(bottom, j       , i       )); // 底面
    ps.push_back(TPoly(top   , reso + i, reso + j)); // 上面
  }
  Init(vs, ps);
}



// y 軸に沿った円錐（底面 y = 0、頂点 y = len）
void TMesh::InitAsCone(const float r, const float len, const int reso)
{
  std::vector<EVec3f> vs;
  std::vector<TPoly>  ps;

  // 頂点：先端 0、底の輪 [1, reso + 1)、底の中心
  vs.push_back(EVec3f(0, len, 0));
  for (int i = 0; i < reso; ++i) vs.push_back(CirclePointY(r, 0, i, reso));
  const int bottom = (int)vs.size();
  vs.push_back(EVec3f(0, 0, 0));

  for (int i = 0; i < reso; ++i)
  {
    const int j = (i + 1) % reso;
    ps.push_back(TPoly(0, 1 + i, 1 + j));      // 側面
    ps.push_back(TPoly(bottom, 1 + j, 1 + i)); // 底面
  }
  Init(vs, ps);
}



void TMesh::Smoothing(int n)
{
  const int num_verts = (int)m_verts.size();
  std::vector<EVec3f> vs(num_verts);

  for (int k = 0; k < n; ++k)
  {
#pragma omp parallel for
    for (int i = 0; i < num_verts; ++i)
    {
      vs[i] << 0, 0, 0;
      for (const auto& it : m_ring_verts[i]) vs[i] += m_verts[it];
      vs[i] /= (float)m_ring_verts[i].size();
    }
    std::swap(vs, m_verts);
  }
  UpdateNormal();
}



void TMesh::UpdateNormal()
{
  const int num_verts = (int)m_verts.size();
  const int num_polys = (int)m_polys.size();

#pragma omp parallel for
  for (int i = 0; i < num_verts; ++i)
    m_vert_norms[i].setZero();

  for (int i = 0; i < num_polys; ++i)
  {
    const int* idx = m_polys[i].idx;

    m_poly_norms[i] = (m_verts[idx[1]] - m_verts[idx[0]])
                .cross(m_verts[idx[2]] - m_verts[idx[0]]);
    float l = m_poly_norms[i].norm();
    if( l != 0 ) m_poly_norms[i] /= l;

    m_vert_norms[idx[0]] += m_poly_norms[i];
    m_vert_norms[idx[1]] += m_poly_norms[i];
    m_vert_norms[idx[2]] += m_poly_norms[i];
  }

#pragma omp parallel for
  for (int i = 0; i < num_verts; ++i)
  {
    float n = m_vert_norms[i].norm();
    if ( n > 0)  m_vert_norms[i] /= n;
  }
}



void TMesh::UpdateRingInfo()
{
  for (int i = 0; i < (int)m_verts.size(); ++i) m_ring_polys[i].clear();
  for (int i = 0; i < (int)m_verts.size(); ++i) m_ring_verts[i].clear();

  for (int i = 0; i < (int)m_polys.size(); ++i)
  {
    const int* idx = m_polys[i].idx;
    m_ring_polys[idx[0]].push_back(i);
    m_ring_polys[idx[1]].push_back(i);
    m_ring_polys[idx[2]].push_back(i);
    m_ring_verts[idx[0]].push_back(idx[1]);
    m_ring_verts[idx[0]].push_back(idx[2]);
    m_ring_verts[idx[1]].push_back(idx[0]);
    m_ring_verts[idx[1]].push_back(idx[2]);
    m_ring_verts[idx[2]].push_back(idx[0]);
    m_ring_verts[idx[2]].push_back(idx[1]);
  }

  for (int i = 0; i < (int)m_verts.size(); ++i)
  {
    std::sort(m_ring_verts[i].begin(), m_ring_verts[i].end());
    auto it = std::unique(m_ring_verts[i].begin(), m_ring_verts[i].end());
    m_ring_verts[i].erase(it, m_ring_verts[i].end());
  }
}



void TMesh::Translate(const EVec3f& t)
{
  for (auto& v : m_verts) v += t;
}



void TMesh::Scale(const float s)
{
  for (auto& v : m_verts) v *= s;
}



void TMesh::Rotate(const EMat3f& R)
{
  for (auto& v : m_verts) v = R * v;
}



void TMesh::MultMat(const EMat4f& M)
{
  const EMat3f R = M.topLeftCorner(3, 3);  // 回転（左上 3x3）
  const EVec3f t = M.col(3).head(3);       // 平行移動（4列目の上3つ）
  for (auto& v : m_verts) v = R * v + t;
}



EVec3f TMesh::GetGravityCenter() const
{
  EVec3f p(0,0,0);
  for (int i = 0; i < (int)m_verts.size(); ++i) p += m_verts[i];
  return p / (float)m_verts.size();
}



void TMesh::GetBoundingBox(EVec3f& BBmin, EVec3f& BBmax) const
{
  CalcBoundingBox((int)m_verts.size(), m_verts.data(), BBmin, BBmax);
}



//------------------------------------------------------------------
// rendering
//------------------------------------------------------------------
static void SetMaterial(
    const float* diff,
    const float* ambi,
    const float* spec,
    const float* shin)
{
  glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR , spec);
  glMaterialfv(GL_FRONT_AND_BACK, GL_DIFFUSE  , diff);
  glMaterialfv(GL_FRONT_AND_BACK, GL_AMBIENT  , ambi);
  glMaterialfv(GL_FRONT_AND_BACK, GL_SHININESS, shin);
}



// 頂点ごとの法線（m_vert_norms）で描く
void TMesh::Draw() const
{
  if (m_verts.empty() || m_polys.empty()) return;

  glEnableClientState(GL_VERTEX_ARRAY);
  glEnableClientState(GL_NORMAL_ARRAY);
  glEnableClientState(GL_TEXTURE_COORD_ARRAY);

  glNormalPointer(GL_FLOAT, 0, m_vert_norms.data());
  glTexCoordPointer(3, GL_FLOAT, 0, m_vert_texcd.data());
  glVertexPointer(3, GL_FLOAT, 0, m_verts.data());
  glDrawElements(GL_TRIANGLES, (int)m_polys.size() * 3, GL_UNSIGNED_INT, m_polys.data());
  glDisableClientState(GL_VERTEX_ARRAY);
  glDisableClientState(GL_NORMAL_ARRAY);
  glDisableClientState(GL_TEXTURE_COORD_ARRAY);
}



void TMesh::Draw(
    const float* diff,
    const float* ambi,
    const float* spec,
    const float* shin) const
{
  SetMaterial(diff, ambi, spec, shin);
  Draw();
}



// 各三角形の法線（m_poly_norms）で描く。
// 毎回頂点を複製した配列を作るので、大きなメッシュには向かない
void TMesh::DrawFlat() const
{
  if (m_verts.empty() || m_polys.empty()) return;

  std::vector<EVec3f> verts;
  std::vector<EVec3f> norms;
  verts.reserve(3 * m_polys.size());
  norms.reserve(3 * m_polys.size());
  for (int i = 0; i < (int)m_polys.size(); ++i)
  {
    for (int k = 0; k < 3; ++k)
    {
      verts.push_back(m_verts[m_polys[i].idx[k]]);
      norms.push_back(m_poly_norms[i]);
    }
  }

  glEnableClientState(GL_VERTEX_ARRAY);
  glEnableClientState(GL_NORMAL_ARRAY);

  glNormalPointer(GL_FLOAT, 0, norms.data());
  glVertexPointer(3, GL_FLOAT, 0, verts.data());
  glDrawArrays(GL_TRIANGLES, 0, (int)verts.size());
  glDisableClientState(GL_VERTEX_ARRAY);
  glDisableClientState(GL_NORMAL_ARRAY);
}



void TMesh::DrawFlat(
    const float* diff,
    const float* ambi,
    const float* spec,
    const float* shin) const
{
  SetMaterial(diff, ambi, spec, shin);
  DrawFlat();
}



void TMesh::DrawEdges() const
{
  glBegin(GL_LINES);
  for (int i = 0; i < (int)m_polys.size(); ++i)
  {
    const int* idx = m_polys[i].idx;
    glVertex3fv(m_verts[idx[0]].data());
    glVertex3fv(m_verts[idx[1]].data());
    glVertex3fv(m_verts[idx[1]].data());
    glVertex3fv(m_verts[idx[2]].data());
    glVertex3fv(m_verts[idx[2]].data());
    glVertex3fv(m_verts[idx[0]].data());
  }
  glEnd();
}



void TMesh::DrawEdges(int width, const float* color) const
{
  glLineWidth((float)width);
  glColor3fv(color);
  DrawEdges();
}



//draw edge [i,j] if vert_flg[i] || vert_flg[j]
void TMesh::DrawEdges(
    int width,
    const float* color,
    const std::vector<int>& vert_flg) const
{
  glLineWidth((float)width);
  glColor3fv(color);

  glBegin(GL_LINES);
  for (int i = 0; i < (int)m_verts.size(); ++i)
  {
    if (!vert_flg[i]) continue;
    for ( const auto& vi : m_ring_verts[i] )
    {
      glVertex3fv(m_verts[ i].data());
      glVertex3fv(m_verts[vi].data());
    }
  }
  glEnd();
}



void TMesh::ExportObjNoTexCd(const char* fname) const
{
  FILE* fp = fopen(fname, "w");
  if (!fp) return;

  fprintf(fp, "#Obj exported from tmesh\n");
  for (const auto& v : m_verts)
    fprintf(fp, "v %f %f %f\n", v[0], v[1], v[2]);
  for (const auto& p : m_polys)
    fprintf(fp, "f %d %d %d\n", p.idx[0] + 1, p.idx[1] + 1, p.idx[2] + 1);
  fclose(fp);
}



bool TMesh::ExportStl(const char* fname)
{
  FILE* fp = fopen(fname, "w");
  if (!fp) return false;

  fprintf(fp, "solid tmesh\n");
  for (int i = 0; i < (int)m_polys.size(); ++i)
  {
    const int* idx = m_polys[i].idx;
    const EVec3f& n = m_poly_norms[i];
    const EVec3f& v0 = m_verts[idx[0]];
    const EVec3f& v1 = m_verts[idx[1]];
    const EVec3f& v2 = m_verts[idx[2]];
    fprintf(fp, "facet normal %f %f %f\n", n[0], n[1], n[2]);
    fprintf(fp, "  outer loop\n");
    fprintf(fp, "    vertex %f %f %f\n", v0[0], v0[1], v0[2]);
    fprintf(fp, "    vertex %f %f %f\n", v1[0], v1[1], v1[2]);
    fprintf(fp, "    vertex %f %f %f\n", v2[0], v2[1], v2[2]);
    fprintf(fp, "  endloop\n");
    fprintf(fp, "endfacet\n");
  }
  fprintf(fp, "endsolid tmesh\n");
  fclose(fp);
  return true;
}



bool TMesh::PickByRay(
    const EVec3f& ray_pos,
    const EVec3f& ray_dir,
    EVec3f& pos,
    int& pid) const
{
  float depth = FLT_MAX;
  EVec3f tmpPos;
  pid = -1;

  for (int pi = 0; pi < (int)m_polys.size(); ++pi)
  {
    const EVec3f& x0 = m_verts[m_polys[pi].idx[0]];
    const EVec3f& x1 = m_verts[m_polys[pi].idx[1]];
    const EVec3f& x2 = m_verts[m_polys[pi].idx[2]];
    if (IntersectRayToTriangle(ray_pos, ray_dir, x0, x1, x2, tmpPos))
    {
      float d = (tmpPos - ray_pos).norm();
      if (d < depth)
      {
        depth = d;
        pos = tmpPos;
        pid = pi;
      }
    }
  }
  return depth != FLT_MAX;
}



bool TMesh::PickByRay(const EVec3f& ray_pos, const EVec3f& ray_dir, EVec3f& pos) const
{
  int pid;
  return PickByRay(ray_pos, ray_dir, pos, pid);
}



// 頂点 vid とつながっている頂点とポリゴン（vid を含む連結成分）を取り出す
void TMesh::ExtractLinkedVertsPolys(
    const int vid,
    std::vector<int>& vert_ids,
    std::vector<int>& poly_ids) const
{
  vert_ids.clear();
  poly_ids.clear();
  if (vid < 0 || (int)m_verts.size() <= vid) return;

  // vid から隣の頂点を順にたどり、到達した頂点に印を付ける（幅優先探索）
  std::vector<byte> visited(m_verts.size(), 0);
  TQueue<int> Q((int)m_verts.size());
  Q.push_back(vid);
  visited[vid] = 1;

  while (!Q.empty())
  {
    const int v = Q.front();
    Q.pop_front();
    for (const int neighbor : m_ring_verts[v])
    {
      if (visited[neighbor]) continue;
      visited[neighbor] = 1;
      Q.push_back(neighbor);
    }
  }

  for (int i = 0; i < (int)m_verts.size(); ++i)
    if (visited[i]) vert_ids.push_back(i);

  for (int i = 0; i < (int)m_polys.size(); ++i)
    if (visited[m_polys[i].idx[0]]) poly_ids.push_back(i);
}



// 頂点 vid から辺を ringsize 本以内でたどれる頂点（k-ring 近傍）を、番号順に取り出す
void TMesh::ExtractRingNeighborVerts(
    const int vid,
    const int ringsize,
    std::vector<int>& vert_ids) const
{
  vert_ids.clear();
  if (vid < 0 || (int)m_verts.size() <= vid || ringsize < 0) return;

  // vid から隣の頂点を順にたどり辺の数を記録する（幅優先探索、-1 は未到達）
  std::vector<int> dist(m_verts.size(), -1);
  TQueue<int> Q((int)m_verts.size());
  Q.push_back(vid);
  dist[vid] = 0;

  while (!Q.empty())
  {
    const int v = Q.front();
    Q.pop_front();
    if (dist[v] == ringsize) continue;
    for (const int neighbor : m_ring_verts[v])
    {
      if (dist[neighbor] >= 0) continue;
      dist[neighbor] = dist[v] + 1;
      Q.push_back(neighbor);
    }
  }

  for (int i = 0; i < (int)m_verts.size(); ++i)
    if (dist[i] >= 0) vert_ids.push_back(i);
}



int TMesh::GetNearestVertexIdx(const EVec3f& p) const
{
  int idx;
  float distsq;
  VertsGetNearestPoint((int)m_verts.size(), m_verts.data(), p, idx, distsq);
  return idx;
}



//最近傍点検索
void TMesh::GetDistToPoint(
    const EVec3f& p,
    const int nearest_vid,
    EVec3f& pos_onsurf,
    double& dist) const
{
  dist = DBL_MAX;
  std::set<int> trgt_ps;
  for ( const auto& vid : m_ring_verts[nearest_vid] )
    for ( const auto& pid : m_ring_polys[vid] )
      trgt_ps.insert(pid);

  //edge
  if ( trgt_ps.size() == 0)
  {
    std::cout << "strange input !!!!!!! " << nearest_vid << "\n";
    std::cout << m_verts[nearest_vid].transpose() << "\n";
  }

  //check on edges
  for (const auto& it : m_ring_verts[nearest_vid])
  {
    const EVec3f& x0 = m_verts[ nearest_vid ];
    const EVec3f& x1 = m_verts[ it  ];
    EVec3f tmppos;
    float  tmpdist = DistPointAndLineSegmSq( p, x0, x1, tmppos);
    if ( tmpdist < dist ) {
      dist = tmpdist;
      pos_onsurf = tmppos;
    }
  }

  //check on polyton
  for (auto it : trgt_ps)
  {
    // d1 = x1-x0, d2 = x2-x0, h = x0 + s d1 + t d2
    // d1*(h-p) = 0
    // d2*(h-p) = 0 よりstを計算
    const EVec3f& x0 = m_verts[ m_polys[it].idx[0] ];
    const EVec3f d1 = m_verts[ m_polys[it].idx[1] ] - x0;
    const EVec3f d2 = m_verts[ m_polys[it].idx[2] ] - x0;
    double s,t;
    SolveLinear2x2( d1.dot(d1), d1.dot(d2),
                     d2.dot(d1), d2.dot(d2), d1.dot(p-x0),
                                             d2.dot(p-x0), s,t);
    if (0 <= s && 0 <= t && s + t <= 1)
    {
      EVec3f h = x0 + (float)s * d1 + (float)t * d2;
      double d = DistSq( p, h);
      if( d < dist ) {
        dist = d;
        pos_onsurf = h;
      }
    }
  }

  if( dist == DBL_MAX )
  {
    std::cout << "never comes here error !!\n" ;
    for( auto i : trgt_ps )
      std::cout << i << "--" << i ;
  }
}



void TMesh::DrawSphere(const EVec3f& position, const float radius)
{
  static TMesh sphere;
  if (!sphere.IsInitialized()) sphere.InitAsSphere(1.0f, 18, 18);

  glEnable(GL_NORMALIZE);
  glPushMatrix();
  glTranslatef(position[0], position[1], position[2]);
  glScalef(radius, radius, radius);
  sphere.Draw();
  glPopMatrix();
  glDisable(GL_NORMALIZE);
}



void TMesh::DrawSphere(
    const EVec3f& position,
    const float radius,
    const float* diff,
    const float* ambi,
    const float* spec,
    const float* shin)
{
  SetMaterial(diff, ambi, spec, shin);
  DrawSphere(position, radius);
}



void TMesh::DrawSpheres(
    const std::vector<EVec3f>& positions,
    const float radius,
    const float* diff,
    const float* ambi,
    const float* spec,
    const float* shin)
{
  SetMaterial(diff, ambi, spec, shin);
  for (const auto& p : positions) DrawSphere(p, radius);
}



// 中心 position、一辺 2 * half_size の立方体
void TMesh::DrawCubeFlat(
    const EVec3f& position,
    const float half_size,
    const float* diff,
    const float* ambi,
    const float* spec,
    const float* shin)
{
  static TMesh cube;
  if (!cube.IsInitialized()) cube.InitAsCube(1.0f);

  glEnable(GL_NORMALIZE);
  glPushMatrix();
  glTranslatef(position[0], position[1], position[2]);
  glScalef(half_size, half_size, half_size);
  cube.DrawFlat(diff, ambi, spec, shin);
  glPopMatrix();
  glDisable(GL_NORMALIZE);
}



// 原点から y 軸方向に伸びる形状を、p0 から p1 へ伸びる形状に置く座標変換を掛ける
// （太さ方向は r 倍、長さ方向は |p1 - p0| 倍）
static void MultMatAlongSegment(const EVec3f& p0, const EVec3f& p1, const float r)
{
  const EVec3f dir = p1 - p0;
  const float  len = dir.norm();
  const Eigen::AngleAxisf rot(Eigen::Quaternionf::FromTwoVectors(EVec3f(0, 1, 0), dir));

  glTranslatef(p0[0], p0[1], p0[2]);
  glRotatef((float)(rot.angle() * 180 / M_PI), rot.axis()[0], rot.axis()[1], rot.axis()[2]);
  glScalef(r, len, r);
}



// p0 を底面の中心、p1 を上面の中心とする、半径 r の円柱（18角柱）
void TMesh::DrawCylinderFlat(
    const EVec3f& p0,
    const EVec3f& p1,
    const float r,
    const float* diff,
    const float* ambi,
    const float* spec,
    const float* shin)
{
  static TMesh cylinder;
  if (!cylinder.IsInitialized()) cylinder.InitAsCylinder(1.0f, 1.0f, 18);
  if ((p1 - p0).norm() == 0) return;

  glEnable(GL_NORMALIZE);
  glPushMatrix();
  MultMatAlongSegment(p0, p1, r);
  cylinder.DrawFlat(diff, ambi, spec, shin);
  glPopMatrix();
  glDisable(GL_NORMALIZE);
}



// p0 を底面の中心、p1 を先端とする、底面の半径 r の円錐（18角錐）
void TMesh::DrawConeFlat(
    const EVec3f& p0,
    const EVec3f& p1,
    const float r,
    const float* diff,
    const float* ambi,
    const float* spec,
    const float* shin)
{
  static TMesh cone;
  if (!cone.IsInitialized()) cone.InitAsCone(1.0f, 1.0f, 18);
  if ((p1 - p0).norm() == 0) return;

  glEnable(GL_NORMALIZE);
  glPushMatrix();
  MultMatAlongSegment(p0, p1, r);
  cone.DrawFlat(diff, ambi, spec, shin);
  glPopMatrix();
  glDisable(GL_NORMALIZE);
}



void TMesh::DrawIcosaHedron(
    const EVec3f& position,
    const float r,
    const float* diff,
    const float* ambi,
    const float* spec,
    const float* shin)
{
  static TMesh icosa;
  if (!icosa.IsInitialized()) icosa.InitAsIcosaHedron(1.0);

  glEnable(GL_NORMALIZE);
  glPushMatrix();
  glTranslatef(position[0], position[1], position[2]);
  glScalef(r, r, r);
  icosa.Draw(diff, ambi, spec, shin);
  glPopMatrix();
  glDisable(GL_NORMALIZE);
}



void TMesh::DrawIcosaHedron(
    const float r,
    const float* diff,
    const float* ambi,
    const float* spec,
    const float* shin)
{
  DrawIcosaHedron(EVec3f(0, 0, 0), r, diff, ambi, spec, shin);
}



//------------------------------------------------------------------
// Mesh filling
//------------------------------------------------------------------
// レイとメッシュの交点（y の位置、法線の y 成分）から、重なった交点を取り除く
// レイが辺や頂点の上を通ると、隣接三角形と交わって同じ面を複数回数えるのでそれを除く処理
// + 1つ前に残した交点と向きが同じ交点は捨てる。
// + 最後に1つしか残らなければ、内側と外側を区切れないので全部捨てる
static void RemoveDuplicatedHits(std::multimap<float, float>& hits)
{
  if (hits.empty()) return;

  auto prev = hits.begin();
  auto it   = std::next(prev);
  while (it != hits.end())
  {
    if (prev->second * it->second > 0)
    {
      it = hits.erase(it);
    }
    else
    {
      prev = it;
      ++it;
    }
  }
  if (hits.size() == 1) hits.clear();
}



void TMesh::GenBinaryVolume(
    const EVec3i& reso,
    const EVec3f& pitch,
    byte* bin_vol) const
{
  const int    W = reso[0];
  const int    H = reso[1];
  const int    D = reso[2];
  const int   WH = W * H;
  const int  WHD = W * H * D;
  const float px = pitch[0];
  const float py = pitch[1];
  const float pz = pitch[2];
  const EVec3f cuboid(W * px, H * py, D * pz);

  memset(bin_vol, 0, sizeof(byte) * WHD);

  // insert triangles in BINs -- divide xz space into (BIN_SIZE x BIN_SIZE)
  const int BIN_SIZE = 20;
  std::vector< std::vector<int> > polyID_Bins(BIN_SIZE * BIN_SIZE, std::vector<int>());

  for (int p = 0; p < (int)m_polys.size(); ++p)
  {
    const int* idx = m_polys[p].idx;
    const EVec3f& v0 = m_verts[idx[0]];
    const EVec3f& v1 = m_verts[idx[1]];
    const EVec3f& v2 = m_verts[idx[2]];
    const EVec3f poly_min = v0.cwiseMin(v1).cwiseMin(v2);
    const EVec3f poly_max = v0.cwiseMax(v1).cwiseMax(v2);
    const int bin_x_start = Crop(0, BIN_SIZE - 1, (int)(poly_min[0] / cuboid[0] * BIN_SIZE));
    const int bin_z_start = Crop(0, BIN_SIZE - 1, (int)(poly_min[2] / cuboid[2] * BIN_SIZE));
    const int bin_x_end   = Crop(0, BIN_SIZE - 1, (int)(poly_max[0] / cuboid[0] * BIN_SIZE));
    const int bin_z_end   = Crop(0, BIN_SIZE - 1, (int)(poly_max[2] / cuboid[2] * BIN_SIZE));
    for (int z = bin_z_start; z <= bin_z_end; ++z)
      for (int x = bin_x_start; x <= bin_x_end; ++x)
        polyID_Bins[z * BIN_SIZE + x].push_back(p);
  }

  EVec3f bb_min, bb_max;
  GetBoundingBox(bb_min, bb_max);

  // ray casting along y axis to fill inside the mesh
#pragma omp parallel for
  for (int zI = 0; zI < D; ++zI)
  {
    const float z = (0.5f + zI) * pz;
    if (z < bb_min[2] || bb_max[2] < z) continue;

    for (int xI = 0; xI < W; ++xI)
    {
      const float x = (0.5f + xI) * px;
      if (x < bb_min[0] || bb_max[0] < x) continue;

      int bin_xi = (int)(x / cuboid[0] * BIN_SIZE);
      int bin_zi = (int)(z / cuboid[2] * BIN_SIZE);
      const std::vector<int>& bin = polyID_Bins[bin_zi * BIN_SIZE + bin_xi];

      std::multimap<float, float> blist;// (yPos, norm in ydir);

      for (const int pi : bin)
      {
        const int* idx = m_polys[pi].idx;
        const EVec3f& v0 = m_verts[idx[0]];
        const EVec3f& v1 = m_verts[idx[1]];
        const EVec3f& v2 = m_verts[idx[2]];
        float y;
        if (!IntersectRayYToTriangle(v0, v1, v2, x, z, y)) continue;

        // 法線の y 成分（向きの判定にだけ使うので正規化しない）
        const float norm_y = (v1 - v0).cross(v2 - v0)[1];
        blist.insert(std::make_pair(y, norm_y));
      }

      RemoveDuplicatedHits(blist);
      if (blist.empty()) continue;

      bool flag = false;
      int yI = 0;

      for (auto it = blist.begin(); it != blist.end(); ++it)
      {
        float piv_yi = flag ? (it->first / py - 0.500000f) : // fore to piv_y (y=1.5ならyi=1)
                              (it->first / py - 0.500001f);  // back to piv_y (y=1.5ならyi=0)
        //it->first / py = 0.5のときに、int castすると0になるのでfloatのまま利用

        for (; yI <= piv_yi && yI < H; ++yI) bin_vol[xI + yI * W + zI * WH] = flag;
        flag = !flag;
      }
      if (flag == true) std::cout << "error double check here!";
    }
  }
}


