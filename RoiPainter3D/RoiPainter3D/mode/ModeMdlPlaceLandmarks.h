#pragma once

#include "ModeInterface.h"
#include <vector>
#include <set>
#include "tmesh.h"

#pragma unmanaged



class ModeMdlPlaceLandmarks : public ModeInterface
{
private:
  // 等値面
  int m_isovalue;
  TMesh m_isosurface;

  // landmark
  int m_drag_lmk_ID;
  std::vector <EVec3f> m_lmk;
  float m_lmk_radius;
  TMesh m_lmk_mesh;

  ModeMdlPlaceLandmarks();
public:
  static ModeMdlPlaceLandmarks* GetInst()
  {
    static ModeMdlPlaceLandmarks p;
    return &p;
  }

  // オーバーライド
  void LBtnUp(const EVec2i& p, OglForCLI* ogl) ;
  void RBtnUp(const EVec2i& p, OglForCLI* ogl) ;
  void MBtnUp(const EVec2i& p, OglForCLI* ogl) ;
  void LBtnDown(const EVec2i& p, OglForCLI* ogl) ;
  void RBtnDown(const EVec2i& p, OglForCLI* ogl) ;
  void MBtnDown(const EVec2i& p, OglForCLI* ogl) ;
  void LBtnDclk(const EVec2i& p, OglForCLI* ogl) {}
  void RBtnDclk(const EVec2i& p, OglForCLI* ogl) {}
  void MBtnDclk(const EVec2i& p, OglForCLI* ogl) {}
  void MouseMove(const EVec2i& p, OglForCLI* ogl) ;
  void MouseWheel(const EVec2i& p, short z_delta, OglForCLI* ogl);

  void KeyDown(int nChar) {}
  void KeyUp(int nChar) {}

  bool CanEndMode() ;
  void StartMode() ;

  void DrawScene(const EVec3f& cam_pos, const EVec3f& cam_center) ;
  //

  void FinishSegmentation();

  void GenIsoSurface(const int isovalue);
  bool PickIsoSurface(const EVec3f& rayPos, const EVec3f& rayDir, EVec3f& pos);
  void ImportLandmarks(std::string fname);
  void ExportLandmarks(std::string fname);
};



#pragma managed
