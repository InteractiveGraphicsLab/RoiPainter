#ifndef MODE_MODESEGRGROW_H_
#define MODE_MODESEGRGROW_H_
#pragma unmanaged

#include "ModeInterface.h"
#include <vector>



//-----------------------------------------------
// (*) User Interface
// shift + L click : place control point
// shift + L drag  : move  control point
// shift + R click : remove control point
// ctrl  + L drag  : draw stroke to cut crssec
//
// (*) vol_flg[i]
// 0   : not the target
// 1   : backgroupd
// 255 : foreground (highlighted in Green)
//-----------------------------------------------

class ModeSegRGrow : public ModeInterface
{
  //control points
  EVec2i m_drag_cpid; // (frame_idx, cp_idx), (-1, -1) when not dragging
  std::vector<std::vector<EVec3f>> m_cps; // [frame_idx][cp_idx]

  //cut stroke
  bool m_b_draw_stroke;
  std::vector<EVec3f> m_stroke;

  //others
  bool m_b_modified;

  ModeSegRGrow();
public:
  static ModeSegRGrow* GetInst()
  {
    static ModeSegRGrow p;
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

  bool CanEndMode();
  void StartMode ();
  void DrawScene(const EVec3f &cam_pos, const EVec3f &cam_center);

  void RunThresholding_AllFrame(const short min_v, const short max_v);
  void RunThresholding_OneFrame(const short min_v, const short max_v, const int frame_idx);
  void RunRegionGrow4D         (const short min_v, const short max_v);
  void RunRegionGrow3D_OneFrame(const short min_v, const short max_v, const int frame_idx);

  void RunDilation3D_AllFrame();
  void RunErosion3D_AllFrame();
  void RunFillHole3D_AllFrame();

  void FinishSegmentation();
  void CancelSegmentation();
};



#endif
