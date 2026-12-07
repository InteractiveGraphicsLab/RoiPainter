#pragma once

#include <iostream>
#include <vector>
#include <set>
#include "tmath.h"
#include "tcolor.h"



// PlanarCurve
// 断面平面上の制御点列とそれを補間する曲線（KCurves, open）
// 法線は断面の法線 x 接線の向き（m_b_normal_side == false なら反転）
class PlanarCurve
{
private:
  // plane info
  CRSSEC_ID m_crssec_id  = CRSSEC_XY; // xy yz or zx
  float     m_crssec_pos = 0.0f;      // position

  // cp and curve info
  std::vector<EVec3f> m_curve = {};
  std::vector<EVec3f> m_cps   = {};
  bool m_b_normal_side = true;

public:
  // 空の曲線（範囲外を指定されたときの戻り値などに使う）
  PlanarCurve() {}

  PlanarCurve(CRSSEC_ID id, float crssec_pos, const EVec3f& first_cp) :
    m_crssec_id(id), m_crssec_pos(crssec_pos)
  {
    m_cps.push_back(first_cp);
  }

  // save load
  PlanarCurve(std::ifstream& file);
  void WriteToFile(std::ofstream& file) const;

  int GetNumCPs() const { return static_cast<int>(m_cps.size()); }
  CRSSEC_ID GetCrssecId () const { return m_crssec_id; }
  float     GetCrssecPos() const { return m_crssec_pos; }
  const std::vector<EVec3f>& GetCurve() const { return m_curve; }
  const std::vector<EVec3f>& GetCPs  () const { return m_cps; }
  EVec3f GetCP(int cpidx) const
  {
    if (cpidx < 0 || (int)m_cps.size() <= cpidx) return EVec3f(0, 0, 0);
    return m_cps[cpidx];
  }

  void SetCPs(const std::vector<EVec3f>& cps)
  {
    if (cps.size() == 0) return;
    m_cps = cps;
    UpdateCurve();
  }

  bool IsNormalSidePositive() const { return m_b_normal_side; }
  void FlipNormal() { m_b_normal_side = !m_b_normal_side; }
  bool CalcNormalAtCurvePoint(int point_idx, EVec3f& normal) const;
  void SetNormalSide(const EVec3f& dir);

  // CP manipulation
  bool AddCP(const EVec3f& pos, int& inserted_idx);
  void MoveCP(int cpidx, const EVec3f& pos);
  void DeleteCP(int cpidx);
  bool PickCPs(const EVec3f& ray_pos, const EVec3f& ray_dir, const float cp_radius,
      int& cpidx, EVec3f& cp_pos) const;

  void Draw   (const float color[4], const float thickness, const bool b_draw_normals) const;
  void DrawCPs(const float color[4], float radius, int select_cp_idx) const;

  EVec3f GetCrssecNorm() const
  {
    if      (m_crssec_id == CRSSEC_XY) return EVec3f(0.0f, 0.0f, 1.0f);
    else if (m_crssec_id == CRSSEC_YZ) return EVec3f(1.0f, 0.0f, 0.0f);
    else if (m_crssec_id == CRSSEC_ZX) return EVec3f(0.0f, 1.0f, 0.0f);
    std::cout << "Error: PlanarCurve::GetCrssecNorm invalid crssec_id\n";
    return EVec3f(0.0f, 0.0f, 0.0f);
  }

private:
  void UpdateCurve();
  float DistToCrssec(const EVec3f& pos) const;
};



class SharedCurves
{
private:
  std::vector<PlanarCurve> m_curves; // frame分のcurve
  std::vector<bool> m_manip;         // i-frameを編集したら m_manip[i] = true

public:
  SharedCurves(const int num_frame, const int init_frame, const PlanarCurve& src)
  {
    m_curves = std::vector<PlanarCurve>(num_frame, src);
    m_manip = std::vector<bool>(num_frame, false);
    if (0 <= init_frame && init_frame < num_frame)
      m_manip[init_frame] = true;
  }

  // save load
  SharedCurves(std::ifstream& file);
  void WriteToFile(std::ofstream& file) const;

  bool PickCPs(
      int frame_idx,
      const EVec3f& ray_pos,
      const EVec3f& ray_dir,
      const float cp_radius,
      int& cp_idx,
      EVec3f& cp_pos) const
  {
    if (frame_idx < 0 || (int)m_curves.size() <= frame_idx) return false;
    return m_curves[frame_idx].PickCPs(ray_pos, ray_dir, cp_radius, cp_idx, cp_pos);
  }

  EVec3f GetCP(const int frame_idx, const int cp_idx) const
  {
    if (frame_idx < 0 || (int)m_curves.size() <= frame_idx) return EVec3f(0, 0, 0);
    return m_curves[frame_idx].GetCP(cp_idx);
  }

  CRSSEC_ID GetCrssecId() const
  {
    if (m_curves.size() == 0) return CRSSEC_XY;
    return m_curves[0].GetCrssecId();
  }

  float GetCrssecPos() const
  {
    if (m_curves.size() == 0) return 0.0f;
    return m_curves[0].GetCrssecPos();
  }

  int GetNumFrames() const { return static_cast<int>(m_curves.size()); }

  // 範囲外なら空の曲線を返す
  const PlanarCurve& GetCurve(const int frame_idx) const
  {
    static const PlanarCurve empty_curve;
    if (frame_idx < 0 || (int)m_curves.size() <= frame_idx) return empty_curve;
    return m_curves[frame_idx];
  }

  bool IsManipulated(const int frame_idx) const
  {
    if (frame_idx < 0 || (int)m_curves.size() <= frame_idx) return false;
    return m_manip[frame_idx];
  }

  void FlipNormal()
  {
    for (auto& c : m_curves) c.FlipNormal();
  }

  void MoveCP(const int frame_idx, const int cp_idx, const EVec3f& pos)
  {
    if (frame_idx < 0 || (int)m_curves.size() <= frame_idx) return;
    m_curves[frame_idx].MoveCP(cp_idx, pos);
    m_manip[frame_idx] = true;
  }

  void Draw(
      const int frame_idx,
      const float color[4],
      const float thickness,
      const bool b_draw_normals) const
  {
    if (frame_idx < 0 || (int)m_curves.size() <= frame_idx) return;
    m_curves[frame_idx].Draw(color, thickness, b_draw_normals);
  }

  void DrawCPs(
      const int frame_idx,
      const float color[4],
      const float cp_radius,
      const int select_cp_idx) const
  {
    if (frame_idx < 0 || (int)m_curves.size() <= frame_idx) return;
    m_curves[frame_idx].DrawCPs(color, cp_radius, select_cp_idx);
  }

  void UpdateNonManipCurves();
};



// Selected CurveCP Info
class PlanarCurveSelectionInfo
{
public:
  bool selected = false;
  bool is_shared = false;
  int curve_idx = -1;
  int cp_idx = -1;
  CRSSEC_ID crssec_id = CRSSEC_XY;
  float     crssec_pos = 0.0f;
  EVec3f pos;

  PlanarCurveSelectionInfo() { Clear(); }
  void Set(bool _selected, bool _shared, int  _curve_id, int _cpid, EVec3f p,
      CRSSEC_ID _crssec_id, float _crssec_pos)
  {
    selected = _selected;
    is_shared = _shared;
    curve_idx = _curve_id;
    cp_idx = _cpid;
    pos = p;
    crssec_id = _crssec_id;
    crssec_pos = _crssec_pos;
  }
  void Clear() {
    Set(false, false, -1, -1, EVec3f(0, 0, 0), CRSSEC_XY, 0.0f);
  }
  bool IsStdCurveSelect(int _curve_idx) const {
    return selected && !is_shared && curve_idx == _curve_idx;
  }
  bool IsSharedCurveSelect(int _curve_idx) const {
    return selected && is_shared && curve_idx == _curve_idx;
  }
};



// draw stroke //
// standard curve
// selected     --> curve 赤, 作業中cp 赤、作業中以外CP 黄色
// non selected --> curve 黄, CP 黄
// Share Curve
// selected        --> curve 赤緑, 作業中cp 赤、作業中以外CP 黄色
// shared(manip)   --> curve 緑    CP 黄
// shared(no manip)--> curve 水色  CP 黄

inline void DrawPlanerCurvesAndSharedCurves(
    const int frame_idx,
    const PlanarCurveSelectionInfo& select_info,
    const bool VIS_ONLY_SEL,
    const bool VIS_CP,
    const bool VIS_NORMAL,
    const float CP_RAD,
    const std::vector<PlanarCurve>& curves,
    const std::vector<SharedCurves>& shared_curves)
{
  const float STD_THICK = 5.0f;
  const float SEL_THICK = 5.0f;

  for (int i = 0; i < (int)curves.size(); ++i)
  {
    bool is_selected = select_info.IsStdCurveSelect(i);
    if (VIS_ONLY_SEL && !is_selected) continue;

    const PlanarCurve& c = curves[i];
    const float* color = is_selected ? C_RED : C_YELLOW;
    float  thick = is_selected ? SEL_THICK : STD_THICK;
    int   cp_idx = is_selected ? select_info.cp_idx : -1;
    c.Draw(color, thick, VIS_NORMAL);
    if (VIS_CP) c.DrawCPs(C_YELLOW, CP_RAD, cp_idx);
  }

  for (int i = 0; i < (int)shared_curves.size(); ++i)
  {
    const bool is_selected = select_info.IsSharedCurveSelect(i);
    if (VIS_ONLY_SEL && !is_selected) continue;

    const SharedCurves& sc = shared_curves[i];
    const float* color  = sc.IsManipulated(frame_idx) ? C_GREEN : C_CYAN;
    float  thick  = is_selected ? SEL_THICK : STD_THICK;
    int    cp_idx = is_selected ? select_info.cp_idx : -1;

    sc.Draw(frame_idx, color, thick, VIS_NORMAL);
    if (VIS_CP) sc.DrawCPs(frame_idx, color, CP_RAD, cp_idx);
  }
}
