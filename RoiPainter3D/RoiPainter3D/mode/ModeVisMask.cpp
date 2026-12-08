#pragma unmanaged
#include "ModeVisMask.h"
#include "ModeCommonTools.h"
#include "ImageCore.h"
#include "CrssecCore.h"
#include "tmesh.h"
#include "tmarchingcubes.h"

#pragma managed
#include "FormVisMask.h"
#include "FormVisParam.h"
#include "FormMain.h"

#pragma unmanaged



using namespace RoiPainter3D;


ModeVisMask::ModeVisMask() 
{
  std::cout << "ModeVisMask const...----------------------\n";
  m_bL = m_bR = m_bM = false;
  std::cout << "ModeVisMask DONE -------------------------\n";
}

ModeVisMask::~ModeVisMask()
{
}

bool ModeVisMask::CanLeaveMode()
{
  return true;
}



void ModeVisMask::StartMode()
{
  m_bL = m_bR = m_bM = false;
  formVisMask_Show();
  formVisMask_updateList();

  //Lock/Unlock pitch box 
  formVisParam_UnlockPitchBox();
}



///////////////////////////////////////////////////////////////////////////////
//Mouse Listeners//////////////////////////////////////////////////////////////
void ModeVisMask::LBtnDown(const EVec2i &p, OglForCLI *ogl)
{
  m_bL = true;
  
  if (IsCtrKeyOn())
  {
    m_stroke.clear();
    m_bDrawStr = true;
  }

  ogl->BtnDown_Trans(p);
}

void ModeVisMask::LBtnUp(const EVec2i &p, OglForCLI *ogl)
{

  if (m_bDrawStr)
  {
    EVec3f cube = ImageCore::GetInst()->GetCuboid();
    CrssecCore::GetInst()->GenerateCurvedCrssec(cube, ogl->GetCamPos(), m_stroke);
  }
  m_bL = false;
  m_bDrawStr = false;
  
  ogl->BtnUp();
  RedrawScene();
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
  RedrawScene(false);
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
  RedrawScene(false);
}


void ModeVisMask::LBtnDclk(const EVec2i &p, OglForCLI *ogl) {}
void ModeVisMask::RBtnDclk(const EVec2i &p, OglForCLI *ogl) {}
void ModeVisMask::MBtnDclk(const EVec2i &p, OglForCLI *ogl) {}

void ModeVisMask::MouseMove(const EVec2i &p, OglForCLI *ogl)
{
  if (!m_bL && !m_bR && !m_bM) return;

  if (m_bDrawStr)
  {
    EVec3f rayP, rayD, pos;
    ogl->GetCursorRay(p, rayP, rayD);
    m_stroke.push_back(rayP + 0.1f * rayD);
  }
  else{
    ogl->MouseMove(p);
  }
  RedrawScene(false);
}


void ModeVisMask::MouseWheel(const EVec2i &p, short z_delta, OglForCLI *ogl)
{
  if( !PickToMoveCrossSecByWheeling(p, ogl, z_delta ) )
  {
    ogl->ZoomCamera(z_delta * 0.1f);
  }

  RedrawScene();
}


void ModeVisMask::KeyDown(int nChar) {}
void ModeVisMask::KeyUp(int nChar) {}






void ModeVisMask::DrawScene(
    const EVec3f &cam_pos, 
    const EVec3f &cam_cnt)
{
  ImageCore::GetInst()->UpdateOGLMaskColorImg();

  BindAllVolumes();
  if (m_bDrawStr) DrawPolyLine(EVec3f(1,1,0), 3, m_stroke);

  DrawCrsSec_Mask();
  ImageCore::GetInst()->DrawMaskSurfaces();

  if ( formVisParam_bRendVol() )
  {
    const bool b_manip = formVisParam_bOnManip() || m_bL || m_bR || m_bM;
    DrawVolume_Mask(cam_pos, cam_cnt, b_manip);
  }
}


