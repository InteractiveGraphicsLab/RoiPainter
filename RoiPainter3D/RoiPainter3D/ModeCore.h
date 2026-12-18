#ifndef MODECORE_H_
#define MODECORE_H_
#pragma unmanaged

//-------------------------------------
//class ModeCore
//
//今のモード（ModeInterface を継承した各モード）を持ち、モードの切り替えと、
//マウス・キー・描画のイベントを今のモードに渡す
//メンバも関数もすべて static（インスタンスは作らない）
//最初に main() から Initialize() を呼ぶこと
//-------------------------------------

#include "tmath.h"
#include "Mode/ModeInterface.h"

class OglForCLI;



class ModeCore
{
  static MODE_ID        m_mode_id;
  static ModeInterface* m_mode;

public:
  // main() で一度だけ呼ぶ（このタイミングでは Form を作って Show してはいけない）
  static void Initialize();

  static void    ModeSwitch(MODE_ID m);
  static MODE_ID GetCurrentModeId() { return m_mode_id; }

  static void LBtnUp    (const EVec2i &p, OglForCLI *ogl) { m_mode->LBtnUp  (p, ogl); }
  static void RBtnUp    (const EVec2i &p, OglForCLI *ogl) { m_mode->RBtnUp  (p, ogl); }
  static void MBtnUp    (const EVec2i &p, OglForCLI *ogl) { m_mode->MBtnUp  (p, ogl); }
  static void LBtnDown  (const EVec2i &p, OglForCLI *ogl) { m_mode->LBtnDown(p, ogl); }
  static void RBtnDown  (const EVec2i &p, OglForCLI *ogl) { m_mode->RBtnDown(p, ogl); }
  static void MBtnDown  (const EVec2i &p, OglForCLI *ogl) { m_mode->MBtnDown(p, ogl); }
  static void LBtnDblClk(const EVec2i &p, OglForCLI *ogl) { m_mode->LBtnDclk(p, ogl); }
  static void RBtnDblClk(const EVec2i &p, OglForCLI *ogl) { m_mode->RBtnDclk(p, ogl); }
  static void MBtnDblClk(const EVec2i &p, OglForCLI *ogl) { m_mode->MBtnDclk(p, ogl); }
  static void MouseMove (const EVec2i &p, OglForCLI *ogl) { m_mode->MouseMove(p, ogl); }
  static void MouseWheel(const EVec2i &p, short z_delta, OglForCLI *ogl) { m_mode->MouseWheel(p, z_delta, ogl); }
  static void KeyUp  (int nChar) { m_mode->KeyUp  (nChar); }
  static void KeyDown(int nChar) { m_mode->KeyDown(nChar); }

  static void DrawScene(const EVec3f &cam_pos, const EVec3f &cam_center)
  {
    m_mode->DrawScene(cam_pos, cam_center);
  }
};

#endif
