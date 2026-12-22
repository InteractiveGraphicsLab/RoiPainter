#ifndef MODE_MODEREFSTROKETRIM_H_
#define MODE_MODEREFSTROKETRIM_H_
#pragma unmanaged

#include "ModeInterface.h"
#include "tvoxelhistory.h"
#include <vector>



//-----------------------------------------------
// (*) User Interface
// shift + L drag  : draw trim stroke
// R click (while drawing trim stroke) : cancel the stroke
// ctrl  + Z       : undo trim
// ctrl  + Y       : redo trim
// Space (hold)    : hide volume and highlight on crssec
//
// (*) vol_flg
// 0   : not the target
// 1   : trimmed
// 255 : not trimmed (highlighted in Green)
//-----------------------------------------------

class ModeRefStrokeTrim : public ModeInterface
{
  bool m_b_modified;
  bool m_b_draw_trimstroke;
  std::vector<EVec2i> m_stroke2d;
  std::vector<EVec3f> m_stroke3d;
  VoxelChangeHistory  m_history; // Undo / Redo 用

  ModeRefStrokeTrim();
public:
  static ModeRefStrokeTrim* GetInst()
  {
    static ModeRefStrokeTrim p;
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
};



#endif
