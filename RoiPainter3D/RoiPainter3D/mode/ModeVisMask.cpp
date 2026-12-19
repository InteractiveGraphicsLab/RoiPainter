#pragma unmanaged
#include "ModeVisMask.h"
#include "ImageCore.h"
#include "CrssecCore.h"

#pragma managed
#include "FormVisMask.h"
#include "FormVisParam.h"
#include "FormMain.h"
#pragma unmanaged

using namespace RoiPainter3D;



ModeVisMask::ModeVisMask()
{
  m_b_draw_stroke = false;
}



void ModeVisMask::StartMode()
{
  m_bL = m_bR = m_bM = false;
  m_b_draw_stroke = false;
  FormVisMask_Show();
  FormVisMask_updateList();

  //Lock/Unlock pitch box
  FormVisParam_UnlockPitchBox();
}



///////////////////////////////////////////////////////////////////////////////
//Mouse Listeners//////////////////////////////////////////////////////////////

void ModeVisMask::LBtnDown(const EVec2i &p, OglForCLI *ogl)
{
  m_bL = true;
  m_stroke.clear();

  if (IsCtrlKeyOn())
  {
    m_b_draw_stroke = true;
  }
  else
  {
    ogl->BtnDown_Trans(p);
  }
}



void ModeVisMask::LBtnUp(const EVec2i &p, OglForCLI *ogl)
{
  if (m_b_draw_stroke)
  {
    EVec3f cuboid = ImageCore::GetCuboid();
    CrssecCore::GenerateCurvedCrssec(cuboid, ogl->GetCamPos(), m_stroke);
  }

  m_bL = false;
  m_b_draw_stroke = false;
  m_stroke.clear();

  ogl->BtnUp();
}



void ModeVisMask::RBtnDown(const EVec2i &p, OglForCLI *ogl)
{
  m_bR = true;
  ogl->BtnDown_Rot(p);
}



void ModeVisMask::RBtnUp(const EVec2i &p, OglForCLI *ogl)
{
  m_bR = false;
  ogl->BtnUp();
}



void ModeVisMask::MBtnDown(const EVec2i &p, OglForCLI *ogl)
{
  m_bM = true;
  ogl->BtnDown_Zoom(p);
}



void ModeVisMask::MBtnUp(const EVec2i &p, OglForCLI *ogl)
{
  m_bM = false;
  ogl->BtnUp();
}



void ModeVisMask::MouseMove(const EVec2i &p, OglForCLI *ogl)
{
  if (!m_bL && !m_bR && !m_bM) return;

  if (m_b_draw_stroke)
  {
    EVec3f ray_pos, ray_dir;
    ogl->GetCursorRay(p, ray_pos, ray_dir);
    m_stroke.push_back(ray_pos + 0.1f * ray_dir);
  }
  else
  {
    ogl->MouseMove(p);
  }
}



void ModeVisMask::MouseWheel(const EVec2i &p, short z_delta, OglForCLI *ogl)
{
  WheelingCrssecOrZoom(p, z_delta, ogl);
}



void ModeVisMask::DrawScene(const EVec3f &cam_pos, const EVec3f &cam_center)
{
  ImageCore::UpdateOGLMaskColorImg();

  BindAllVolumes();
  DrawCrssecMask(!IsSpaceKeyOn());

  if (m_b_draw_stroke)
  {
    DrawPolyLine(EVec3f(1, 1, 0), 3, m_stroke);
  }

  if (FormVisParam_bRendVol())
  {
    DrawVolumeMask(cam_pos, cam_center);
  }
}


