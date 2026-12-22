#ifndef MODE_MODESEGRGROW_H_
#define MODE_MODESEGRGROW_H_
#pragma unmanaged



//-----------------------------------------------------------------------------
// class ModeSegRGrow
// Region growing / thresholding によるsegmentationを行なうモード
//
// (*) User Interface
// shift + L click : place control point
// shift + L drag  : move  control point
// shift + R click : remove control point
// ctrl  + L drag  : draw stroke to cut crssec
//
// (*) usage of vol_flg
//  0 : non target voxels (never change )
//  1 : target & back ground voxels
// 255: target & fore ground voxels
//-----------------------------------------------------------------------------

#include "ModeInterface.h"
#include <vector>



class ModeSegRGrow : public ModeInterface
{
  bool  m_b_draw_stroke;
  bool  m_b_modified;
  int   m_drag_cpid; // -1 : not dragging

  std::vector<EVec3f> m_stroke;
  std::vector<EVec3f> m_cps;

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

  void RunThresholding(short min_v, short max_v);
  void RunRegionGrow(short min_v, short max_v, bool b_neighbor6);
  void RunErosion();
  void RunDilation();
  void RunFillHole();
  void FinishSegmentation();
  void CancelSegmentation();
};



#endif
