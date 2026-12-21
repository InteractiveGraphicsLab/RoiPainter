#ifndef MODE_INTERFACE_H_
#define MODE_INTERFACE_H_
#pragma unmanaged

#include "tmath.h"
#include "tcolor.h"
#include <windows.h>
#undef min
#undef max



class OglForCLI;
class TMesh;

enum MODE_ID
{
  MODE_VIS_NORMAL    , // ModeVisNormal
  MODE_VIS_MASK      , // ModeVisMask

  MODE_REF_STRKTRIM ,  // ModeRefStrokeTrim
  MODE_REF_CURVEDEFORM,// ModeRefCurveDeform, FormRefCurveDeform (by Yuki Kimura, 2024)

  MODE_SEG_PIXPAINT ,  // ModeSegPixPaint
  MODE_SEG_RGROW    ,  // ModeSegRGrow
  MODE_SEG_RIGIDICP ,  // ModeSegRigidIcp    (SJTrackerより)
  MODE_SEG_LCLRGROW ,  // ModeSegLocalRGrow  (Local Region Growing by Hikaru Shionozaki)
  MODE_SEG_BOLUS    ,  // ModeSegBolus       (by Shionozaki Thesis )
  MODE_SEG_JTRACKER ,  // ModeJontTracker    (For Hokkaidou Univ)
  MODE_SEG_SWALLOW  ,  // ModeSegSwallowOrgans
  MODE_SEG_BRONCHI  ,  // ModeSegBronchi   (by Takata) FormSegModeBronchi
  MODE_SEG_STROKEFFD,  // ModeSegStrokeFfd, FormSegStrokeFfd (by Yuki Kimura, 20220524)

  MODE_PLC_CPS,        // ModePlaceCps    , FormPlaceCPs     tool for landmark placement

  //MODE_SEG_PARACONT ,// ModeSegParaConts(Parallel Contours by Chika Tomiyama, Removed 20220517)
  //MODE_SEG_GCUT   ,  // ModeSegGGut
  //MODE_SEG_THRESHPNT,// ModeSegTreshPnt
};



class ModeInterface
{
  // 進み具合のバーを更新する関数（起動時に main() で必ず登録する）
  static void (*m_progress_func)(float value_0to1);

  // マウスカーソルの形を変える関数（起動時に main() で必ず登録する）
  static void (*m_cursor_nesw_func)();
  static void (*m_cursor_default_func)();

protected:
  bool m_bL, m_bM, m_bR;

  ModeInterface() { m_bL = m_bR = m_bM = false; }

public:
  // 進み具合のバーを更新する関数を登録する（main() で一度だけ呼ぶ）
  static void SetProgressFunc(void (*func)(float value_0to1)) { m_progress_func = func; }

  // マウスカーソルの形を変える関数を登録する（main() で一度だけ呼ぶ）
  static void SetCursorFuncs(void (*nesw_func)(), void (*default_func)())
  {
    m_cursor_nesw_func    = nesw_func;
    m_cursor_default_func = default_func;
  }

  virtual void LBtnUp    (const EVec2i &p, OglForCLI *ogl) = 0;
  virtual void RBtnUp    (const EVec2i &p, OglForCLI *ogl) = 0;
  virtual void MBtnUp    (const EVec2i &p, OglForCLI *ogl) = 0;
  virtual void LBtnDown  (const EVec2i &p, OglForCLI *ogl) = 0;
  virtual void RBtnDown  (const EVec2i &p, OglForCLI *ogl) = 0;
  virtual void MBtnDown  (const EVec2i &p, OglForCLI *ogl) = 0;
  virtual void LBtnDclk  (const EVec2i &p, OglForCLI *ogl) = 0;
  virtual void RBtnDclk  (const EVec2i &p, OglForCLI *ogl) = 0;
  virtual void MBtnDclk  (const EVec2i &p, OglForCLI *ogl) = 0;
  virtual void MouseMove (const EVec2i &p, OglForCLI *ogl) = 0;
  virtual void MouseWheel(const EVec2i &p, short z_delta, OglForCLI *ogl) = 0;

  virtual void KeyDown(int nChar) = 0;
  virtual void KeyUp  (int nChar) = 0;

  //this function is called before switch the mode (if return false, the mode will not be switched)
  virtual bool CanEndMode() = 0;

  //this function is called just after switch the mode
  virtual void StartMode() = 0;

  virtual void DrawScene(const EVec3f &cam_pos, const EVec3f &cam_center) = 0;

protected:

  //Render Cross sections (should be called acter BindAllVolumes)
  static void DrawCrssecNormal();
  static void DrawCrssecMask(bool do_hilight);
  static void DrawCrssecSeg (bool do_hilight);

  //Render Volumes
  void DrawVolumeNormal(
    const EVec3f& cam_pos,
    const EVec3f& cam_cnt,
    bool do_coarse_rend_onmanip = true);

  void DrawVolumeMask(
    const EVec3f& cam_pos,
    const EVec3f& cam_cnt,
    bool do_coarse_rend_onmanip = true);

  void DrawVolumeSeg(
    const EVec3f& cam_pos,
    const EVec3f& cam_cnt,
    bool do_coarse_rend_onmanip = true);

  //Render Mesh + xy yz zx断面付近の帯（断面の位置は [0,1]、帯を描かない断面は -1）
  static void DrawMeshWithCrossecHL(
    const TMesh& mesh,
    float crssec_x_01,
    float crssec_y_01,
    float crssec_z_01,
    float opacity,
    const EVec3f& cuboid);

  // 描画に使うボリュームと伝達関数の画像をすべて bind する
  static void BindAllVolumes();

  // MainFormの関数を呼ぶためのラッパー関数
  static void SetProgressValue(float value_0to1) { m_progress_func(value_0to1); }
  static void SetCursorNESW()    { m_cursor_nesw_func(); }
  static void SetCursorDefault() { m_cursor_default_func(); }

  // 断面のピック
  static CRSSEC_ID PickCrssec(const EVec3f& ray_pos, const EVec3f& ray_dir, EVec3f& pos);
  static CRSSEC_ID PickCrssec(const CRSSEC_ID trgt_id,
    const EVec3f& ray_pos, const EVec3f& ray_dir, EVec3f& pos);

  // ホイール：断面をピックできたら動かして true、できなければカメラをズームして false を返す
  static bool WheelingCrssecOrZoom(const EVec2i& p, short z_delta, OglForCLI* ogl);

  // マウスのドラッグ量 (dx, dy) から、カメラから見た物体の回転と平行移動を計算する
  static EMat3f CalcObjectRotationMatrixByMouseDrag(OglForCLI* ogl, int cursor_dx, int cursor_dy, float coef = 0.007f);
  static EVec3f CalcObjectTransVectorByMouseDrag   (OglForCLI* ogl, int cursor_dx, int cursor_dy, float coef = 0.1f);
};



class CtrlPt4D
{
public:
  EVec3f pos;
  int    frameI;

  CtrlPt4D() {
  }

  CtrlPt4D(const int _frameI, const EVec3f &_pos) {
    frameI = _frameI;
    pos    = _pos;
  }
};



class PixIdx4D {
public:
  int idx   ;
  int frameI;

  PixIdx4D() {
  }

  PixIdx4D(const int &_idx, const int &_frame) {
    idx = _idx;
    frameI = _frame;
  }
};



inline bool IsCtrlKeyOn () { return GetKeyState(VK_CONTROL) < 0; }
inline bool IsSpaceKeyOn() { return GetKeyState(VK_SPACE  ) < 0; }
inline bool IsShiftKeyOn() { return GetKeyState(VK_SHIFT  ) < 0; }
inline bool IsAltKeyOn  () { return GetKeyState(VK_MENU   ) < 0; }
//inline bool IsAKeyOn  ()   { return GetKeyState(0x41) < 0; }
//inline bool IsBKeyOn  ()   { return GetKeyState(0x42) < 0; }
inline bool IsCKeyOn  ()   { return GetKeyState(0x43) < 0; }
//inline bool IsDKeyOn  ()   { return GetKeyState(0x44) < 0; }
//inline bool IsEKeyOn  ()   { return GetKeyState(0x45) < 0; }
//inline bool IsFKeyOn  ()   { return GetKeyState(0x46) < 0; }
//inline bool IsGKeyOn  ()   { return GetKeyState(0x47) < 0; }
//inline bool IsHKeyOn  ()   { return GetKeyState(0x48) < 0; }
//inline bool IsIKeyOn  ()   { return GetKeyState(0x49) < 0; }
//inline bool IsJKeyOn  ()   { return GetKeyState(0x4A) < 0; }
//inline bool IsKKeyOn  ()   { return GetKeyState(0x4B) < 0; }
//inline bool IsLKeyOn  ()   { return GetKeyState(0x4C) < 0; }
inline bool IsMKeyOn  ()   { return GetKeyState(0x4D) < 0; }
//inline bool IsNKeyOn  ()   { return GetKeyState(0x4E) < 0; }
//inline bool IsOKeyOn  ()   { return GetKeyState(0x4F) < 0; }
//inline bool IsPKeyOn  ()   { return GetKeyState(0x50) < 0; }
//inline bool IsQKeyOn  ()   { return GetKeyState(0x51) < 0; }
//inline bool IsRKeyOn  ()   { return GetKeyState(0x52) < 0; }
inline bool IsSKeyOn  ()   { return GetKeyState(0x53) < 0; }
//inline bool IsTKeyOn  ()   { return GetKeyState(0x54) < 0; }
//inline bool IsUKeyOn  ()   { return GetKeyState(0x55) < 0; }
//inline bool IsVKeyOn  ()   { return GetKeyState(0x56) < 0; }
//inline bool IsWKeyOn  ()   { return GetKeyState(0x57) < 0; }
//inline bool IsXKeyOn  ()   { return GetKeyState(0x58) < 0; }
//inline bool IsYKeyOn  ()   { return GetKeyState(0x59) < 0; }
//inline bool IsZKeyOn  ()   { return GetKeyState(0x5A) < 0; }
//inline bool IsTabKeyOn  (){ return GetKeyState( VK_TAB     ) < 0 ; }


#endif

