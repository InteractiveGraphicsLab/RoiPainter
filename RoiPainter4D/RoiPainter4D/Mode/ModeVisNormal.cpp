#pragma unmanaged

#include "ModeVisNormal.h"
#include "ModeCommonTools.h"
#include "ImageCore.h"
#include "CrssecCore.h"

#pragma managed
#include "FormMain.h"
#include "FormVisParam.h"
#include "FormVisNorm.h"
#pragma unmanaged

using namespace RoiPainter4D;

ModeVisNormal::~ModeVisNormal()
{
}


ModeVisNormal::ModeVisNormal()
{
  std::cout << "ModeVisNormal...\n";
  m_bL = m_bR = m_bM = false;
  m_b_draw_cutstroke = false;
  std::cout << "ModeVisNormal done\n";
}


bool ModeVisNormal::CanEndMode()
{
  return true;
}


void ModeVisNormal::StartMode()
{
  std::cout << "ModeVisNormal...startMode----------\n";
  m_bL = m_bR = m_bM = false;
  formVisNorm_Show();
  std::cout << "ModeVisNormal...startMode DONE-----\n";
}


void ModeVisNormal::LBtnDown(const EVec2i &p, OglForCLI *ogl)
{
  m_bL = true;

  if (IsCtrKeyOn() )
  {
    m_stroke.clear();
    m_b_draw_cutstroke = true;
  }
  else
  {
    ogl->BtnDown_Trans(p);
  }
}


void ModeVisNormal::LBtnUp(const EVec2i &p, OglForCLI *ogl)
{
  if (m_b_draw_cutstroke)
  {
    EVec3f cuboid = ImageCore::GetInst()->GetCuboidF();
    CrssecCore::GenerateCurvedCrssec(cuboid, ogl->GetCamPos(), m_stroke);
  }

  m_b_draw_cutstroke = false;
  m_bL = false;
  ogl->BtnUp();
  formMain_RedrawMainPanel();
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
  formMain_RedrawMainPanel();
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
  formMain_RedrawMainPanel();
}


void ModeVisNormal::LBtnDclk(const EVec2i &p, OglForCLI *ogl) {}
void ModeVisNormal::RBtnDclk(const EVec2i &p, OglForCLI *ogl) {}
void ModeVisNormal::MBtnDclk(const EVec2i &p, OglForCLI *ogl) {}


void ModeVisNormal::MouseMove(const EVec2i &p, OglForCLI *ogl)
{
  EVec3f ray_pos, ray_dir, pos;
  ogl->GetCursorRay(p, ray_pos, ray_dir);
  CRSSEC_ID id = PickCrssec( ray_pos, ray_dir, pos);
  
  if(id != CRSSEC_NON)
  {
    int frame_idx = formVisParam_getframeI();
    short v = ImageCore::GetInst()->GetVoxelValue(frame_idx, pos);
    formVisNorm_setVoxelVis(v);
  }

  if ( m_b_draw_cutstroke )
  {
    m_stroke.push_back(ray_pos + 0.1f * ray_dir);
    formMain_RedrawMainPanel();
  }
  else if (m_bL || m_bR || m_bM)
  {
    ogl->MouseMove(p);
    formMain_RedrawMainPanel();
  }
}


void ModeVisNormal::MouseWheel(const EVec2i &p, short z_delta, OglForCLI *ogl)
{
  if(!WheelingCrssec(p, z_delta, ogl) ) 
  {
    ogl->ZoomCamera(z_delta * 0.1f);
  }
  formMain_RedrawMainPanel();
}


void ModeVisNormal::KeyDown(int nChar) {}
void ModeVisNormal::KeyUp(int nChar) {}



void ModeVisNormal::DrawScene(const EVec3f &cam_pos, const EVec3f &cam_cnt)
{
  ImageCore::GetInst()->BindAllVolumes();
  DrawCrossSectionsNormal();

  if ( m_b_draw_cutstroke )
  {
    DrawPolyLine( EVec3f(1,1,0), 3, m_stroke, false);
  }

  if ( formVisParam_bRendVol() )
  {
    DrawVolumeNormal(cam_pos, cam_cnt);
  }
}

