#pragma unmanaged
#include "ModeVisNormal.h"
#include "ModeCommonTools.h"
#include "ImageCore.h"
#include "ModeCore.h"
#include "CrssecCore.h"
#include <iostream>

#pragma managed
#include "FormMain.h"
#include "FormVisParam.h"
#include "FormVisNorm.h"

#pragma unmanaged

using namespace RoiPainter3D;



ModeVisNormal::~ModeVisNormal(){}

ModeVisNormal::ModeVisNormal() 
{
  std::cout << "ModeVisNormal...\n";

  m_bL = m_bR = m_bM = false;
  m_bDrawStr = false;

  std::cout << "ModeVisNormal done\n";
}



bool ModeVisNormal::CanLeaveMode()
{
  return true;
}



void ModeVisNormal::StartMode()
{
  std::cout << "ModeVisNormal...startMode----------\n";

  m_bL = m_bR = m_bM = false;
  formVisNorm_Show();

  //Lock/Unlock pitch box 
  formVisParam_UnlockPitchBox();

  std::cout << "ModeVisNormal...startMode DONE-----\n";
}



void ModeVisNormal::LBtnDown(const EVec2i &p, OglForCLI *ogl)
{
  m_bL = true;

  if (IsCtrKeyOn())
  {
    m_stroke.clear();
    m_bDrawStr = true;
  }
  ogl->BtnDown_Trans(p);
}


void ModeVisNormal::LBtnUp(const EVec2i &p, OglForCLI *ogl)
{
  if (m_bDrawStr)
  {
    EVec3f cube = ImageCore::GetInst()->GetCuboid();
    CrssecCore::GetInst()->GenerateCurvedCrssec(cube, ogl->GetCamPos(), m_stroke);
  }

  m_bDrawStr = false;
  m_bL = false;
  ogl->BtnUp();

  RedrawScene();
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
  RedrawScene(false);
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
  RedrawScene(false);
}


void ModeVisNormal::LBtnDclk(const EVec2i &p, OglForCLI *ogl) {}
void ModeVisNormal::RBtnDclk(const EVec2i &p, OglForCLI *ogl) {}
void ModeVisNormal::MBtnDclk(const EVec2i &p, OglForCLI *ogl) {}


void ModeVisNormal::MouseMove(const EVec2i &p, OglForCLI *ogl)
{
  EVec3f rayP, rayD, pos;
  ogl->GetCursorRay(p, rayP, rayD);

  CRSSEC_ID id = PickCrssec( rayP, rayD, &pos);
  if(id != CRSSEC_NON){
    short v = ImageCore::GetInst()->GetVoxelValue(pos);
    formVisNorm_setVoxelVis(v);
  }

  if (m_bDrawStr)
  {
    m_stroke.push_back(rayP + 0.1f * rayD);
    RedrawScene(false);
  }
  else if (m_bL || m_bR || m_bM)
  {
    ogl->MouseMove(p);
    RedrawScene(false);
  }
}


void ModeVisNormal::MouseWheel(const EVec2i &p, short zDelta, OglForCLI *ogl)
{
  if( !PickToMoveCrossSecByWheeling(p, ogl, zDelta ) )
  {
    ogl->ZoomCamera(zDelta * 0.1f);
  }
  RedrawScene();
}


void ModeVisNormal::KeyDown(int nChar) {}
void ModeVisNormal::KeyUp(int nChar) {}

void ModeVisNormal::DrawScene(const EVec3f &camP, const EVec3f &camF)
{
  BindAllVolumes();

  if (m_bDrawStr) DrawPolyLine(EVec3f(1,1,0), 3, m_stroke);

  DrawCrsSec_Standard();

  if (formVisParam_bRendVol())
  {
    bool on_manip = formVisParam_bOnManip() || m_bL || m_bR || m_bM;
    DrawVolume_Standard(camP, camF, on_manip);
  }

}
    
