#pragma unmanaged 
#include "ModeVisMask.h"
#include "ImageCore.h"
#include "ModeCommonTools.h"

#pragma managed 
#include "FormMain.h"
#include "FormVisParam.h"
#include "FormVisMask.h"
#pragma unmanaged 


using namespace RoiPainter4D;


ModeVisMask::ModeVisMask()
{
  std::cout << "ModeVisMask const...----------------------\n";
  m_bL = m_bR = m_bM = false;
  std::cout << "ModeVisMask DONE -------------------------\n";
}


ModeVisMask::~ModeVisMask()
{
}


bool ModeVisMask::CanEndMode()
{
  return true;
}


void ModeVisMask::StartMode()
{
  m_bL = m_bR = m_bM = false;
  
  UpdateImageCoreVisVolumes();
  formVisMask_Show();
  formVisMask_updateList();
}


////////////////////////////////////////////////////////////////////////////
//MouseListener/////////////////////////////////////////////////////////////
void ModeVisMask::LBtnDown(const EVec2i &p, OglForCLI *ogl)
{
  m_bL = true;
  ogl->BtnDown_Trans(p);
}

void ModeVisMask::LBtnUp(const EVec2i &p, OglForCLI *ogl)
{
  m_bL = false;
  ogl->BtnUp();
  formMain_RedrawMainPanel();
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
  formMain_RedrawMainPanel();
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
  formMain_RedrawMainPanel();
}


void ModeVisMask::LBtnDclk(const EVec2i &p, OglForCLI *ogl) {}
void ModeVisMask::RBtnDclk(const EVec2i &p, OglForCLI *ogl) {}
void ModeVisMask::MBtnDclk(const EVec2i &p, OglForCLI *ogl) {}
void ModeVisMask::KeyDown(int nChar) {}
void ModeVisMask::KeyUp(int nChar) {}


void ModeVisMask::MouseMove(const EVec2i &p, OglForCLI *ogl)
{
  if (!m_bL && !m_bR && !m_bM) return;

  ogl->MouseMove(p);
  formMain_RedrawMainPanel();
}


void ModeVisMask::MouseWheel(const EVec2i &p, short z_delta, OglForCLI *ogl)
{
  if(!WheelingCrssec(p, z_delta, ogl) ) 
  {
    ogl->ZoomCamera(z_delta * 0.1f);
  }
  formMain_RedrawMainPanel();
}


void ModeVisMask::DrawScene(const EVec3f &cam_pos, const EVec3f &cam_cnt)
{
  ImageCore::GetInst()->UpdateImgMaskColor();

  ImageCore::GetInst()->BindAllVolumes();
  DrawCrossSectionsVisMask(!IsShiftKeyOn());

  if ( formVisParam_bRendVol() )
  {
    DrawVolumeVisMask(!IsShiftKeyOn(), cam_pos, cam_cnt);
  }
  
}

