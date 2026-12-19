#ifndef MODE_MODEVISMASK_H_
#define MODE_MODEVISMASK_H_
#pragma unmanaged



//------------------------------------------------------------------------------------------
//
// ModeVisMaskは，マスクの可視化を行なうモードに関するクラス
// + FormVisMaskはこのモード用のダイアログ
// + 各マスク領域を volumeレンダリングする and/or 断面レンダリングする
//
//------------------------------------------------------------------------------------------

#include "ModeInterface.h"
#include <vector>



class ModeVisMask : public ModeInterface
{
  bool                m_b_draw_stroke;
  std::vector<EVec3f> m_stroke;

  ModeVisMask();
public:
  static ModeVisMask* GetInst()
  {
    static ModeVisMask p;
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

  void KeyDown(int nChar) {}
  void KeyUp  (int nChar) {}

  bool CanEndMode() { return true; }
  void StartMode ();
  void DrawScene(const EVec3f &cam_pos, const EVec3f &cam_center);
};



#endif

