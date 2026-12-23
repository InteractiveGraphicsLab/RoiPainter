#ifndef MODE_MODESEGLOCALRGROW_H_
#define MODE_MODESEGLOCALRGROW_H_
#pragma unmanaged



//-----------------------------------------------------------------------------
// class ModeSegLocalRGrow
// 球 / チューブ状のシードの内側だけで Region growing を行なうモード
// シードはフレームによらず固定（4D CT で対象の大部分は動かないため）
//
// (*) User Interface
// shift + L click : アクティブなシードがなければ、新しいシードを作る
//                   アクティブなシードがあれば、アクティブな cp の後ろに cp を追加する
//                   cp の上なら、その cp とシードをアクティブにする
//                   何もない所なら、アクティブを解除する
// shift + L drag  : move control point
// shift + R click : remove control point (最後の cp を消すとシードも消える)
// wheel on seed   : modify radius of active seed (alt : 大きく変える)
// Esc / N         : deselect
// ctrl  + L drag  : draw stroke to cut crssec
// Space (hold)    : hide volume and seeds
//
// (*) usage of vol_flg
//  0 : non target voxels (never change )
//  1 : target & back ground voxels
// 255: target & fore ground voxels
//-----------------------------------------------------------------------------

#include "ModeInterface.h"
#include "tlocalrgrowseed.h"
#include <vector>
#include <string>



class ModeSegLocalRGrow : public ModeInterface
{
  std::vector<LocalRGrowSeed> m_seeds;
  EVec2i m_active_id; // (seed_idx, cp_idx), (-1,-1) : no active seed
  bool   m_b_drag_cp;

  bool   m_b_draw_stroke;
  std::vector<EVec3f> m_stroke;

  // プレビュー線（アクティブな cp からカーソルまで）用
  bool   m_b_cursor_on_crssec;
  EVec3f m_cursor_pos;

  ModeSegLocalRGrow();
public:
  static ModeSegLocalRGrow* GetInst()
  {
    static ModeSegLocalRGrow p;
    return &p;
  }

  // overload functions ---------------------------------------------
  void LBtnUp    (const EVec2i &p, OglForCLI *ogl);
  void RBtnUp    (const EVec2i &p, OglForCLI *ogl);
  void MBtnUp    (const EVec2i &p, OglForCLI *ogl);
  void LBtnDown  (const EVec2i &p, OglForCLI *ogl);
  void RBtnDown  (const EVec2i &p, OglForCLI *ogl);
  void MBtnDown  (const EVec2i &p, OglForCLI *ogl);
  void LBtnDclk  (const EVec2i &p, OglForCLI *ogl) {}
  void RBtnDclk  (const EVec2i &p, OglForCLI *ogl) {}
  void MBtnDclk  (const EVec2i &p, OglForCLI *ogl) {}
  void MouseMove (const EVec2i &p, OglForCLI *ogl);
  void MouseWheel(const EVec2i &p, short z_delta, OglForCLI *ogl);

  void KeyDown(int nChar);
  void KeyUp  (int nChar) {}

  bool CanEndMode();
  void StartMode ();
  void DrawScene(const EVec3f &cam_pos, const EVec3f &cam_center);

  void FinishSegmentation();
  void CancelSegmentation();
  void RunLocalRegionGrow_OneFrame(const int frame_idx);
  void RunLocalRegionGrow_AllFrame();
  void LoadSeeds(const std::string& fname);
  void SaveSeeds(const std::string& fname);

  // for dialog -----------------------------------------------------
  const std::vector<LocalRGrowSeed>& GetSeeds() const { return m_seeds; }
  int  GetActiveSeedIdx() const { return m_active_id[0]; }
  void SetActiveSeedIdx(int seed_idx);
  void SetActiveSeedMinV  (short min_v);
  void SetActiveSeedMaxV  (short max_v);
  void SetActiveSeedRadius(float radius);

private:
  bool   IsActiveSeedExist() const;
  void   AddNewSeed(const EVec3f& pos);
  EVec2i PickCp  (const EVec3f& ray_pos, const EVec3f& ray_dir) const;
  void   RemoveCp(const EVec2i& id);
  std::vector<int> RunLocalRegionGrow3D(const int frame_idx);
};



#endif
