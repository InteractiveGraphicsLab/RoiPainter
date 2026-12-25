#pragma unmanaged
#include "tlocalrgrowseed.h"

//3rdparty/glew
#include "gl/glew.h"
#include <gl/gl.h>
#include <gl/glu.h>

//stl
#include <algorithm>
#include <fstream>
#include <iomanip>

//COMMON
#include "tmesh.h"
#include "tcolor.h"



static const float MIN_RADIUS = 0.1f;



LocalRGrowSeed::LocalRGrowSeed(
    const EVec3f& pos,
    float radius,
    short min_v,
    short max_v)
{
  m_cps.push_back(pos);
  m_radius = std::max(radius, MIN_RADIUS);
  m_min_v  = min_v;
  m_max_v  = max_v;
}



void LocalRGrowSeed::SetRadius(float radius)
{
  m_radius = std::max(radius, MIN_RADIUS);
}



void LocalRGrowSeed::SetCpPosition(int cp_idx, const EVec3f& pos)
{
  if (cp_idx < 0 || (int)m_cps.size() <= cp_idx) return;
  m_cps[cp_idx] = pos;
}



int LocalRGrowSeed::GetInsertIdx(int active_cp_idx) const
{
  const int num_cps = (int)m_cps.size();
  if (active_cp_idx == 0 && num_cps >= 2) return 0;
  if (active_cp_idx < 0 || num_cps <= active_cp_idx) return num_cps;
  return active_cp_idx + 1;
}



int LocalRGrowSeed::InsertCp(int active_cp_idx, const EVec3f& pos)
{
  const int idx = GetInsertIdx(active_cp_idx);
  m_cps.insert(m_cps.begin() + idx, pos);
  return idx;
}



bool LocalRGrowSeed::RemoveCp(int cp_idx)
{
  if (0 <= cp_idx && cp_idx < (int)m_cps.size())
  {
    m_cps.erase(m_cps.begin() + cp_idx);
  }
  return m_cps.empty();
}



bool LocalRGrowSeed::IsInside(const EVec3f& p) const
{
  const float radius_sq = m_radius * m_radius;

  if (m_cps.size() == 1) return DistSq(p, m_cps[0]) <= radius_sq;

  for (int i = 1; i < (int)m_cps.size(); ++i)
  {
    EVec3f nearest_pos;
    if (DistPointAndLineSegmSq(p, m_cps[i-1], m_cps[i], nearest_pos) <= radius_sq) return true;
  }
  return false;
}



void LocalRGrowSeed::GetBoundBox(EVec3f& bb_min, EVec3f& bb_max) const
{
  bb_min = bb_max = m_cps[0];
  for (const auto& cp : m_cps)
  {
    bb_min = bb_min.cwiseMin(cp);
    bb_max = bb_max.cwiseMax(cp);
  }
  const EVec3f r(m_radius, m_radius, m_radius);
  bb_min -= r;
  bb_max += r;
}



void LocalRGrowSeed::GenInOutVol(const EVec3i& reso, const EVec3f& pitch, byte* vol) const
{
  const int W = reso[0], H = reso[1], D = reso[2], WH = W * H;
  std::fill(vol, vol + W * H * D, 0);

  //外接箱の中だけを見る
  EVec3f bb_min, bb_max;
  GetBoundBox(bb_min, bb_max);
  const int xs = std::max(0, (int)(bb_min[0] / pitch[0])), xe = std::min(W - 1, (int)(bb_max[0] / pitch[0]));
  const int ys = std::max(0, (int)(bb_min[1] / pitch[1])), ye = std::min(H - 1, (int)(bb_max[1] / pitch[1]));
  const int zs = std::max(0, (int)(bb_min[2] / pitch[2])), ze = std::min(D - 1, (int)(bb_max[2] / pitch[2]));

#pragma omp parallel for
  for (int z = zs; z <= ze; ++z)
  {
    for (int y = ys; y <= ye; ++y)
    {
      for (int x = xs; x <= xe; ++x)
      {
        const EVec3f p((x + 0.5f) * pitch[0], (y + 0.5f) * pitch[1], (z + 0.5f) * pitch[2]);
        if (IsInside(p)) vol[x + y * W + z * WH] = 1;
      }
    }
  }
}



static EVec4i GetVoxelIdx4i(const EVec3i& reso, const EVec3f& pitch, const EVec3f& p)
{
  const int x = Crop(0, reso[0] - 1, (int)(p[0] / pitch[0]));
  const int y = Crop(0, reso[1] - 1, (int)(p[1] / pitch[1]));
  const int z = Crop(0, reso[2] - 1, (int)(p[2] / pitch[2]));
  return EVec4i(x, y, z, x + y * reso[0] + z * reso[0] * reso[1]);
}



std::vector<EVec4i> LocalRGrowSeed::GetSeedVoxels(const EVec3i& reso, const EVec3f& pitch) const
{
  std::vector<EVec4i> voxels;
  voxels.push_back(GetVoxelIdx4i(reso, pitch, m_cps[0]));

  const float step = pitch.minCoeff() * 0.5f;
  for (int i = 1; i < (int)m_cps.size(); ++i)
  {
    const EVec3f p0 = m_cps[i-1];
    const EVec3f p1 = m_cps[i];
    const int num_steps = (int)((p1 - p0).norm() / step) + 1;
    for (int k = 1; k <= num_steps; ++k)
    {
      voxels.push_back(GetVoxelIdx4i(reso, pitch, p0 + (p1 - p0) * (k / (float)num_steps)));
    }
  }
  return voxels;
}



int LocalRGrowSeed::PickCp(
    const EVec3f& ray_pos,
    const EVec3f& ray_dir,
    float cp_radius,
    float& depth) const
{
  int cp_idx;
  if (!PickControlPoints(ray_pos, ray_dir, m_cps, cp_radius, cp_idx)) return -1;

  depth = (m_cps[cp_idx] - ray_pos).norm();
  return cp_idx;
}



bool LocalRGrowSeed::PickTube(
    const EVec3f& ray_pos,
    const EVec3f& ray_dir,
    float& depth) const
{
  depth = FLT_MAX;

  for (const auto& cp : m_cps)
  {
    if (DistRayAndPoint(ray_pos, ray_dir, cp) > m_radius) continue;
    depth = std::min(depth, (cp - ray_pos).norm() - m_radius);
  }

  for (int i = 1; i < (int)m_cps.size(); ++i)
  {
    EVec3f pos;
    if (DistRayAndLineSegm(ray_pos, ray_dir, m_cps[i-1], m_cps[i], pos) > m_radius) continue;
    depth = std::min(depth, (pos - ray_pos).norm() - m_radius);
  }
  return depth != FLT_MAX;
}



void LocalRGrowSeed::WriteToStream(std::ostream& os) const
{
  os << "seed " << m_radius << " " << m_min_v << " " << m_max_v << " " << m_cps.size() << "\n";
  for (const auto& cp : m_cps)
  {
    os << cp[0] << " " << cp[1] << " " << cp[2] << "\n";
  }
}



bool LocalRGrowSeed::ReadFromStream(std::istream& is)
{
  std::string keyword;
  float radius;
  int   min_v, max_v, num_cps;
  is >> keyword >> radius >> min_v >> max_v >> num_cps;
  if (!is || keyword != "seed" || num_cps < 1) return false;

  std::vector<EVec3f> cps(num_cps);
  for (auto& cp : cps)
  {
    is >> cp[0] >> cp[1] >> cp[2];
  }
  if (!is) return false;

  m_cps    = cps;
  m_radius = std::max(radius, MIN_RADIUS);
  m_min_v  = (short)min_v;
  m_max_v  = (short)max_v;
  return true;
}



bool SaveLocalRGrowSeeds(const std::string& fname, const std::vector<LocalRGrowSeed>& seeds)
{
  std::ofstream ofs(fname);
  if (!ofs) return false;

  ofs << std::setprecision(8);
  ofs << "LocalRGrowSeeds 1\n";
  ofs << "num_seeds " << seeds.size() << "\n";
  for (const auto& s : seeds) s.WriteToStream(ofs);
  return (bool)ofs;
}



bool LoadLocalRGrowSeeds(const std::string& fname, std::vector<LocalRGrowSeed>& seeds)
{
  std::ifstream ifs(fname);
  if (!ifs) return false;

  std::string title, keyword;
  int version, num_seeds;
  ifs >> title >> version >> keyword >> num_seeds;
  if (!ifs || title != "LocalRGrowSeeds" || keyword != "num_seeds" || num_seeds < 0) return false;

  std::vector<LocalRGrowSeed> loaded;
  for (int i = 0; i < num_seeds; ++i)
  {
    LocalRGrowSeed s(EVec3f(0, 0, 0), MIN_RADIUS, 0, 0);
    if (!s.ReadFromStream(ifs)) return false;
    loaded.push_back(s);
  }

  seeds = loaded;
  return true;
}



void LocalRGrowSeed::DrawCps(float cp_radius) const
{
  glEnable(GL_LIGHTING);
  TMesh::DrawSpheres(m_cps, cp_radius, C_RED, C_RED, C_WHITE, C_SHIN64);
  glDisable(GL_LIGHTING);
}



void LocalRGrowSeed::DrawActiveCp(int cp_idx, float cp_radius) const
{
  if (cp_idx < 0 || (int)m_cps.size() <= cp_idx) return;

  glEnable(GL_LIGHTING);
  TMesh::DrawSphere(m_cps[cp_idx], 1.5f * cp_radius, C_YELLOW, C_YELLOW, C_WHITE, C_SHIN64);
  glDisable(GL_LIGHTING);
}



void LocalRGrowSeed::DrawTube() const
{
  const float diff[4] = { 1.0f, 0, 0, 0.3f };
  const float ambi[4] = { 2.0f, 0, 0, 1.0f };

  glEnable(GL_CULL_FACE);
  glCullFace(GL_BACK);
  glEnable(GL_LIGHTING);
  glEnable(GL_BLEND);

  // 制御点を管でつなぎ、関節に球を置く
  for (int i = 1; i < (int)m_cps.size(); ++i)
  {
    TMesh::DrawCylinderFlat(m_cps[i-1], m_cps[i], m_radius, diff, ambi, C_WHITE, C_SHIN64);
  }
  TMesh::DrawSpheres(m_cps, m_radius, diff, ambi, C_WHITE, C_SHIN64);

  glDisable(GL_BLEND);
  glDisable(GL_LIGHTING);
  glDisable(GL_CULL_FACE);
}



// 次にクリックしたときに cp が入る位置を、前後の cp とカーソルを結ぶ線で示す
void LocalRGrowSeed::DrawPreviewLine(int active_cp_idx, const EVec3f& cursor_pos) const
{
  const int idx = GetInsertIdx(active_cp_idx);

  glDisable(GL_LIGHTING);
  glLineWidth(2);
  glColor3d(1, 1, 0);
  glBegin(GL_LINE_STRIP);
  if (0 < idx) glVertex3fv(m_cps[idx-1].data());
  glVertex3fv(cursor_pos.data());
  if (idx < (int)m_cps.size()) glVertex3fv(m_cps[idx].data());
  glEnd();
}
