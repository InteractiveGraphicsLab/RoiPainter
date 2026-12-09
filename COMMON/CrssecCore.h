#ifndef COMMON_CRSSECCORE_H_
#define COMMON_CRSSECCORE_H_
#pragma unmanaged

//------------------------------------
//class CrssecCore
//
//date 2016/08/20, 2018/10/31
//written by Takashi Ijiri
//
//ボリュームを表示するための断面（xy/yz/zx の3平面と、ストロークで作る曲面断面）を管理する
//平面の位置は中では [0,1]（直方体の大きさで正規化した値）で持ち、外とは座標でやり取りする
//メンバも関数もすべて static（インスタンスは作らない）
//-------------------------------------

#include "tmath.h"
#include "tmesh.h"


class CrssecCore
{
private:
  //plane [0,1]
  static float m_plane_xy;
  static float m_plane_yz;
  static float m_plane_zx;

  //curved cross section
  static EVec3f m_curve_crssec_norm;
  static TMesh  m_curve_crssec;
  static std::vector<EVec2i> m_curve_crssec_edge;

public:
  CrssecCore() = delete;

  //!!NOTE!! shader will be unbinded in this function
  static void DrawCrssec(bool b_draw_xy, bool b_draw_yz, bool b_draw_zx, const EVec3f &cuboid);

  //picking cross sections
  static CRSSEC_ID PickCrssec(
    bool b_pick_xy, bool b_pick_yz, bool b_pick_zx, bool b_pick_curvecrssec,
    const EVec3f &cuboid, const EVec3f &ray_pos, const EVec3f &ray_dir,
    EVec3f &picked_position);

  static void MoveCrssec(EVec3i reso, EVec3f pitch, CRSSEC_ID id, short delta);

  //move three planes to fit to the picked 3D position (fix_id の平面は動かさない、[0,1] に丸める)
  static void FitCrssecToPosition(const EVec3f &cuboid, const EVec3f &pos, CRSSEC_ID fix_id)
  {
    if (fix_id != CRSSEC_XY) m_plane_xy = Crop(0.f, 1.f, pos[2] / cuboid[2]);
    if (fix_id != CRSSEC_YZ) m_plane_yz = Crop(0.f, 1.f, pos[0] / cuboid[0]);
    if (fix_id != CRSSEC_ZX) m_plane_zx = Crop(0.f, 1.f, pos[1] / cuboid[1]);
  }

  static void GenerateCurvedCrssec(const EVec3f &cuboid, const EVec3f &cam_pos, const std::vector<EVec3f> &stroke);
  static void ClearCurvedCrssec(){ m_curve_crssec.Clear(); m_curve_crssec_edge.clear(); }

  //平面の位置（座標）。中では [0,1] で持つ
  //Set は箱の外の座標を [0,1] に丸める
  //id が平面（XY/YZ/ZX）でないとき、Get は -1 を返し、Set は何もしない
  static float GetPlanePosition(CRSSEC_ID id, const EVec3f &cuboid);
  static void  SetPlanePosition(CRSSEC_ID id, float pos, const EVec3f &cuboid);
};



#endif
