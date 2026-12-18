#pragma unmanaged
#include "ModeVisNormal.h"
#include "OglForCLI.h"
#include "ImageCore.h"
#include "CrssecCore.h"
#include <iostream>

#pragma managed
#include "FormMain.h"
#include "FormVisParam.h"
#include "FormVisNorm.h"
#pragma unmanaged

using namespace RoiPainter4D;



ModeVisNormal::ModeVisNormal()
{
  std::cout << "ModeVisNormal...\n";
  m_b_draw_stroke = false;
  std::cout << "ModeVisNormal done\n";
}



bool ModeVisNormal::CanEndMode()
{
  return true;
}



void ModeVisNormal::StartMode()
{
  m_bL = m_bR = m_bM = false;
  FormVisNorm_Show();
}



void ModeVisNormal::LBtnDown(const EVec2i &p, OglForCLI *ogl)
{
  m_bL = true;

  if (IsCtrlKeyOn())
  {
    m_stroke.clear();
    m_b_draw_stroke = true;
  }
  else
  {
    ogl->BtnDown_Trans(p);
  }
}



void ModeVisNormal::LBtnUp(const EVec2i &p, OglForCLI *ogl)
{
  if (m_b_draw_stroke)
  {
    EVec3f cuboid = ImageCore::GetCuboid();
    CrssecCore::GenerateCurvedCrssec(cuboid, ogl->GetCamPos(), m_stroke);
  }

  m_b_draw_stroke = false;
  m_bL = false;
  ogl->BtnUp();
  FormMain_RedrawMainPanel();
}



void ModeVisNormal::RBtnDown(const EVec2i &p, OglForCLI *ogl)
{
  m_bR = true;
  ogl->BtnDown_Rot(p);
}



void ModeVisNormal::RBtnUp(const EVec2i &p, OglForCLI *ogl)
{
  m_bR = false;
  ogl->BtnUp();
  FormMain_RedrawMainPanel();
}



void ModeVisNormal::MBtnDown(const EVec2i &p, OglForCLI *ogl)
{
  m_bM = true;
  ogl->BtnDown_Zoom(p);
}



void ModeVisNormal::MBtnUp(const EVec2i &p, OglForCLI *ogl)
{
  m_bM = false;
  ogl->BtnUp();
  FormMain_RedrawMainPanel();
}



void ModeVisNormal::MouseMove(const EVec2i &p, OglForCLI *ogl)
{
  EVec3f ray_pos, ray_dir, pos;
  ogl->GetCursorRay(p, ray_pos, ray_dir);
  CRSSEC_ID id = PickCrssec(ray_pos, ray_dir, pos);

  if (id != CRSSEC_NON)
  {
    int frame_idx = FormVisParam_getframeI();
    short v = ImageCore::GetVoxelValue(frame_idx, pos);
    FormVisNorm_setVoxelVis(v);
  }

  if (m_b_draw_stroke)
  {
    m_stroke.push_back(ray_pos + 0.1f * ray_dir);
    FormMain_RedrawMainPanel();
  }
  else if (m_bL || m_bR || m_bM)
  {
    ogl->MouseMove(p);
    FormMain_RedrawMainPanel();
  }
}



void ModeVisNormal::MouseWheel(const EVec2i &p, short z_delta, OglForCLI *ogl)
{
  WheelingCrssecOrZoom(p, z_delta, ogl);
  FormMain_RedrawMainPanel();
}



void ModeVisNormal::DrawScene(const EVec3f &cam_pos, const EVec3f &cam_center)
{
  BindAllVolumes();
  DrawCrssecNormal();

  if (m_b_draw_stroke)
  {
    DrawPolyLine(EVec3f(1, 1, 0), 3, m_stroke);
  }

  if (FormVisParam_bRendVol())
  {
    DrawVolumeNormal(cam_pos, cam_center);
  }
}

