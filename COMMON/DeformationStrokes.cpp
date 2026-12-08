#include "DeformationStrokes.h"
#include "OglForCLI.h"
#include "tmesh.h"
#include "kcurves.h"
#include <fstream>



// 曲線の法線が dir と同じ側を向くように m_b_normal_side を決める
void PlanarCurve::SetNormalSide(const EVec3f& dir)
{
  if (m_cps.size() < 2 || dir.norm() <= 0.001f) return;
  EVec3f tangent = m_cps[1] - m_cps[0];
  if (tangent.norm() <= 0.0001f) return;
  tangent.normalize();
  EVec3f plane_normal = GetCrssecNorm();
  EVec3f curve_normal = plane_normal.cross(tangent).normalized();

  if (curve_normal.dot(dir) < 0.0f) m_b_normal_side = false;
  else m_b_normal_side = true;
}



bool PlanarCurve::AddCP(const EVec3f& pos, int& inserted_idx)
{
  inserted_idx = -1;
  if (m_cps.empty()) return false;
  if (DistToCrssec(pos) > 0.001f)
  {
    std::cout << "strange input at AddCP\n";
    return false;
  }

  // 線分中点が pos に最も近い位置に挿入する
  const int num_cps = static_cast<int>(m_cps.size());
  float min_dist = std::numeric_limits<float>::max();
  for (int i = 0; i <= num_cps; ++i)
  {
    const EVec3f& p1 = (i == 0      ) ? m_cps.front() : m_cps[i - 1];
    const EVec3f& p2 = (i == num_cps) ? m_cps.back()  : m_cps[i];
    const float dist = (pos - 0.5f * (p1 + p2)).norm();
    if (dist <= min_dist)
    {
      min_dist = dist;
      inserted_idx = i;
    }
  }

  m_cps.insert(m_cps.begin() + inserted_idx, pos);
  UpdateCurve();
  return true;
}



void PlanarCurve::MoveCP(int cpidx, const EVec3f& pos)
{
  if (cpidx < 0 || (int)m_cps.size() <= cpidx) return;
  if (DistToCrssec(pos) > 0.001f) return;
  m_cps[cpidx] = pos;
  UpdateCurve();
}



void PlanarCurve::DeleteCP(int cpidx)
{
  if (cpidx < 0 || (int)m_cps.size() <= cpidx) return;
  m_cps.erase(m_cps.begin() + cpidx);
  UpdateCurve();
}



bool PlanarCurve::PickCPs(
    const EVec3f& ray_pos,
    const EVec3f& ray_dir,
    const float cp_radius,
    int& cpidx,
    EVec3f& cp_pos) const
{
  if (!PickControlPoints(ray_pos, ray_dir, m_cps, cp_radius, cpidx)) return false;
  cp_pos = m_cps[cpidx];
  return true;
}



bool PlanarCurve::CalcNormalAtCurvePoint(int point_idx, EVec3f& normal) const
{
  if (point_idx <= 0 || point_idx >= (int)m_curve.size() - 1) return false;
  const EVec3f tangent = m_curve[point_idx + 1] - m_curve[point_idx - 1];
  normal = GetCrssecNorm().cross(tangent);
  const float length = normal.norm();
  if (!normal.allFinite() || length <= 0.0001f) return false;
  normal *= (m_b_normal_side ? 1.0f : -1.0f) / length;
  return true;
}



void PlanarCurve::Draw(
    const float color[4],
    const float thickness,
    const bool b_draw_normals) const
{
  if (m_curve.size() == 0) return;
  glDisable(GL_LIGHTING);

  EVec3f c = EVec3f(color[0], color[1], color[2]);
  DrawPolyLine(c, thickness, m_curve, false);

  if (!b_draw_normals)
    return;
  const float NORMAL_LENGTH = 1.0f; // 法線の描画長さ
  const int   NORMAL_STEP   = 5;    // 何点おきに法線を描くか

  glColor3fv(C_CYAN);
  glLineWidth(thickness);

  glBegin(GL_LINES);
  for (int i = 1; i + 1 < (int)m_curve.size(); i += NORMAL_STEP)
  {
    EVec3f norm;
    if (!CalcNormalAtCurvePoint(i, norm)) continue;
    EVec3f p = m_curve[i] + NORMAL_LENGTH * norm;
    glVertex3fv(m_curve[i].data());
    glVertex3fv(p.data());
  }
  glEnd();
}



void PlanarCurve::DrawCPs(const float color[4], float radius, int select_cp_idx) const
{
  if (m_cps.size() == 0) return;

  glEnable(GL_LIGHTING);
  for (int i = 0; i < (int)m_cps.size(); ++i)
  {
    const float* c = (i == select_cp_idx) ? C_RED : color;
    TMesh::DrawSphere(m_cps[i], radius, c, c, C_WHITE, C_SHIN64);
  }
  glDisable(GL_LIGHTING);
}



void PlanarCurve::UpdateCurve()
{
  m_curve.clear();

  // convert cps: EVec3f to EVec2f
  std::vector<EVec2f> cps_2f;
  for (const auto& cp : m_cps)
  {
    if      (m_crssec_id == CRSSEC_YZ) cps_2f.push_back(EVec2f(cp[1], cp[2]));
    else if (m_crssec_id == CRSSEC_ZX) cps_2f.push_back(EVec2f(cp[0], cp[2]));
    else if (m_crssec_id == CRSSEC_XY) cps_2f.push_back(EVec2f(cp[0], cp[1]));
  }

  std::vector<EVec2f> out_cps, out_points;
  KCurves::ComputeKCurvesOpen(cps_2f, 50, out_cps, out_points);

  // failed
  if (out_points.size() == 0) return;

  for (const auto& p : out_points)
  {
    EVec3f vec;
    if      (m_crssec_id == CRSSEC_YZ) vec << m_crssec_pos, p[0], p[1];
    else if (m_crssec_id == CRSSEC_ZX) vec << p[0], m_crssec_pos, p[1];
    else if (m_crssec_id == CRSSEC_XY) vec << p[0], p[1], m_crssec_pos;
    m_curve.push_back(vec);
  }
}



// 断面平面とposの距離
float PlanarCurve::DistToCrssec(const EVec3f& pos) const
{
  const float coord = (m_crssec_id == CRSSEC_XY) ? pos[2] :
                      (m_crssec_id == CRSSEC_YZ) ? pos[0] :
                      (m_crssec_id == CRSSEC_ZX) ? pos[1] :
                      0.0f;
  return fabsf(m_crssec_pos - coord);
}



void PlanarCurve::WriteToFile(std::ofstream& file) const
{
  file << "CRSSEC_ID "   << static_cast<int>(m_crssec_id) << "\n";
  file << "CRSSEC_POS "  << m_crssec_pos << "\n";
  file << "NORMAL_SIDE " << (m_b_normal_side ? 1 : 0) << "\n";
  file << "NUM_CPS " << m_cps.size() << "\n";
  for (const auto& cp : m_cps)
  {
    WriteToFstream(file, cp);
  }
}



PlanarCurve::PlanarCurve(std::ifstream& file)
{
  std::string line, key;
  std::stringstream ss;

  // CRSSEC_ID
  if (ReadNextLine(file, line, ss))
  {
    int id_int;
    ss >> key >> id_int;
    m_crssec_id = static_cast<CRSSEC_ID>(id_int);
  }

  // CRSSEC_POS
  if (ReadNextLine(file, line, ss))
  {
    ss >> key >> m_crssec_pos;
  }

  // NORMAL_SIDE
  if (ReadNextLine(file, line, ss))
  {
    int side;
    ss >> key >> side;
    m_b_normal_side = (side != 0);
  }

  // NUM_CPS とその後の座標データ
  if (ReadNextLine(file, line, ss))
  {
    int num_cps = 0;
    ss >> key >> num_cps;
    if (num_cps < 0) num_cps = 0;

    m_cps.resize(num_cps);
    for (int i = 0; i < num_cps; ++i)
    {
      if (ReadNextLine(file, line, ss))
      {
        float x, y, z;
        ss >> x >> y >> z;
        m_cps[i] = EVec3f(x, y, z);
      }
    }
  }

  UpdateCurve();
}



// 点列 v1, v2 を対応する点ごとに線形補間する（rate = 0 で v1、1 で v2）
static std::vector<EVec3f> LerpPoints(
    const std::vector<EVec3f>& v1,
    const std::vector<EVec3f>& v2,
    const float rate)
{
  if (v1.size() != v2.size())
  {
    std::cout << "Warning: LerpPoints input size mismatch\n";
    return v1;
  }
  std::vector<EVec3f> result;
  for (int i = 0; i < (int)v1.size(); ++i)
  {
    EVec3f p = (1.0f - rate) * v1[i] + rate * v2[i];
    result.push_back(p);
  }
  return result;
}



void SharedCurves::UpdateNonManipCurves()
{
  const int num_frames = (int)m_curves.size();

  // collect key frames
  std::vector<int> key_frames;
  for (int i = 0; i < num_frames; ++i)
  {
    if (m_manip[i]) key_frames.push_back(i);
  }
  if (key_frames.size() == 0) return;

  for (int i = 0; i < key_frames.front(); ++i)
  {
    const std::vector<EVec3f>& cps = m_curves[key_frames.front()].GetCPs();
    m_curves[i].SetCPs(cps);
  }

  for (int i = key_frames.back() + 1; i < num_frames; ++i)
  {
    const std::vector<EVec3f>& cps = m_curves[key_frames.back()].GetCPs();
    m_curves[i].SetCPs(cps);
  }

  for (size_t key_i = 1; key_i < key_frames.size(); ++key_i)
  {
    int frame1 = key_frames[key_i - 1];
    int frame2 = key_frames[key_i    ];
    const std::vector<EVec3f>& cps1 = m_curves[frame1].GetCPs();
    const std::vector<EVec3f>& cps2 = m_curves[frame2].GetCPs();

    for (int i = frame1 + 1; i < frame2; ++i)
    {
      float t = (float)(i - frame1) / (float)(frame2 - frame1);
      m_curves[i].SetCPs(LerpPoints(cps1, cps2, t));
    }
  }
}



void SharedCurves::WriteToFile(std::ofstream& file) const
{
  file << "num_frames: " << m_curves.size() << "\n";

  file << "manip_flags: " << m_manip.size() << "\n";

  for (size_t i = 0; i < m_manip.size(); ++i)
  {
    file << i << " " << (m_manip[i] ? 1 : 0) << "\n";
  }

  for (size_t i = 0; i < m_curves.size(); ++i)
  {
    m_curves[i].WriteToFile(file);
  }
}



SharedCurves::SharedCurves(std::ifstream& file)
{
  std::string line, key;
  std::stringstream ss;

  int num_frames = 0;
  if (ReadNextLine(file, line, ss))
  {
    ss >> key >> num_frames;
  }
  if (num_frames < 0) num_frames = 0;

  m_manip.clear();
  m_curves.clear();
  m_manip.resize(num_frames, false);
  m_curves.reserve(num_frames);

  if (ReadNextLine(file, line, ss))
  {
    for (int i = 0; i < num_frames; ++i)
    {
      if (ReadNextLine(file, line, ss))
      {
        int fidx, val;
        ss >> fidx >> val;
        m_manip[i] = (val != 0);
      }
    }
  }

  for (int i = 0; i < num_frames; ++i)
  {
    m_curves.emplace_back(PlanarCurve(file));
  }

  UpdateNonManipCurves();
}
