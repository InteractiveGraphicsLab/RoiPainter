#ifndef MODE_MODEINTERFACE_H_
#define MODE_MODEINTERFACE_H_
#pragma unmanaged

#include "tmath.h"
#include <windows.h>
#undef min
#undef max



class OglForCLI;
class TMesh;

#define ONMOVE_SLICE_RATE 0.2



//------------------------------------------------------------------------------------------
//
// ModeInterfaceは各モードの親クラス
// 各モードのクラスは・・・
//   + Mode + {Seg,Vis} + MODENAME という名前を持つ
//   + シングルトンで実現される
//   + マウスイベントハンドラ・キーイベントハンドラ・レンダリングイベントハンドラを実装する
//
//------------------------------------------------------------------------------------------

enum MODE_ID
{
  MODE_VIS_NORMAL    , // ModeVisNormal
  MODE_VIS_MASK      , // ModeVisMask
  MODE_SEG_RGROW     , // ModeSegRGrow
  MODE_SEG_GCUT      , // ModeSegGGut
  MODE_SEG_VOXPAINT  , // ModeSegVoxelPaint
  MODE_SEG_LCLRGROW  , // ModeSegLocalRGrow  (Local Region Growing by Takashi Ijiri & Shogo Tsuruoka (Ritumei))
  MODE_SEG_PARAWIRE  , // ModeSegParallelWires
  MODE_SEG_THRESHPNT , // ModeSegThreshfieldPaint (UIST paper by Takeo Igarashi, NOT YET IMPLEMENTED)
  MODE_REF_STRKTRIM  , // ModeRefStrokeTrim
  MODE_REF_VOXPAINT  , // ModeSegVoxelPaint
  MODE_REF_SPLITPLANE, // ModeRefSplitByPlane
  MODE_MDL_PLACELMK    // ModeMdlPlaceLandmarks
};



class ModeInterface
{
protected:
  bool m_bL, m_bM, m_bR;

  ModeInterface() { m_bL = m_bR = m_bM = false; }

public:
  virtual void LBtnUp     (const EVec2i &p, OglForCLI *ogl) = 0;
  virtual void RBtnUp     (const EVec2i &p, OglForCLI *ogl) = 0;
  virtual void MBtnUp     (const EVec2i &p, OglForCLI *ogl) = 0;
  virtual void LBtnDown   (const EVec2i &p, OglForCLI *ogl) = 0;
  virtual void RBtnDown   (const EVec2i &p, OglForCLI *ogl) = 0;
  virtual void MBtnDown   (const EVec2i &p, OglForCLI *ogl) = 0;
  virtual void LBtnDclk   (const EVec2i &p, OglForCLI *ogl) = 0;
  virtual void RBtnDclk   (const EVec2i &p, OglForCLI *ogl) = 0;
  virtual void MBtnDclk   (const EVec2i &p, OglForCLI *ogl) = 0;
  virtual void MouseMove  (const EVec2i &p, OglForCLI *ogl) = 0;
  virtual void MouseWheel (const EVec2i &p, short z_delta, OglForCLI *ogl) = 0;

  virtual void KeyDown(int nChar) = 0;
  virtual void KeyUp  (int nChar) = 0;

  //this function is called before switch the mode (if return false, the mode will not be switched)
  virtual bool CanLeaveMode() = 0;

  //this function is called just after switch the mode
  virtual void StartMode() = 0;
  virtual void DrawScene(const EVec3f &cam_pos, const EVec3f &cam_center) = 0;

protected:
  // 描画に使うボリュームと伝達関数の画像をすべて bind する（描画の前に呼ぶ）
  static void BindAllVolumes();

  // 断面の描画（do_hilight : 前景やマスクを強調するか）
  static void DrawCrsSecNormal();
  static void DrawCrsSecSeg (bool do_hilight);
  static void DrawCrsSecMask(bool do_hilight);
  static void DrawCrsSecLRG (bool do_hilight);
  static void DrawMeshCrsSecSeg(const TMesh& mesh, bool do_hilight); // メッシュを断面の Seg シェーダで描く

  // ボリュームの描画（do_coarse_rend_onmanip : マウス操作中は粗く描いてよいか）
  void DrawVolumeNormal(const EVec3f& cam_pos, const EVec3f& cam_cnt, bool do_coarse_rend_onmanip = true);
  void DrawVolumeSeg   (const EVec3f& cam_pos, const EVec3f& cam_cnt, bool do_coarse_rend_onmanip = true);
  void DrawVolumeMask  (const EVec3f& cam_pos, const EVec3f& cam_cnt, bool do_coarse_rend_onmanip = true);
  void DrawVolumeLRG   (const EVec3f& cam_pos, const EVec3f& cam_cnt, bool do_coarse_rend_onmanip = true);

  // 断面のピック
  static CRSSEC_ID PickCrssec(const EVec3f& ray_pos, const EVec3f& ray_dir, EVec3f* pos);
  static CRSSEC_ID PickCrsSec(const EVec3f& ray_pos, const EVec3f& ray_dir, EVec3f* pos, const bool b_xy, const bool b_yz, const bool b_zx);
  static CRSSEC_ID PickCrsSec(const CRSSEC_ID trgt_id, const EVec3f& ray_pos, const EVec3f& ray_dir, EVec3f* pos);

  // ホイールで断面を動かす（ピックに成功したら動かして true を返す）
  static bool WheelingCrssec(const EVec2i& p, short z_delta, OglForCLI* ogl);
};



inline bool IsCtrKeyOn  () { return GetKeyState(VK_CONTROL) < 0; }
inline bool IsSpaceKeyOn() { return GetKeyState(VK_SPACE  ) < 0; }
inline bool IsShiftKeyOn() { return GetKeyState(VK_SHIFT  ) < 0; }
inline bool IsAltKeyOn  () { return GetKeyState(VK_MENU   ) < 0; }
//inline bool isTabKeyOn  (){ return GetKeyState( VK_TAB     ) < 0 ; }

#endif
