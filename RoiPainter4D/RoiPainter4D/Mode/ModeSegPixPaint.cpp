#pragma unmanaged 
#include "ModeSegPixPaint.h"
#include "ModeCommonTools.h"
#include "ImageCore.h"
#include "ModeCore.h"
#include "CrssecCore.h"
#include "tvolumeutil.h"

#pragma managed
#include "FormMain.h"
#include "FormVisParam.h"
#include "FormSegPixPaint.h"
#include "CliMessageBox.h"
#pragma unmanaged 

using namespace RoiPainter4D;


ModeSegPixPaint::ModeSegPixPaint()
{
  std::cout << "ModeSegPixPaint...\n";

  m_bL = m_bR = m_bM = false;
  m_b_paintpixels = false;
  m_b_drawlasso   = false;
  m_b_modified    = false;

  std::cout << "ModeSegPixPaint DONE\n";
}


ModeSegPixPaint::~ModeSegPixPaint()
{
}



bool ModeSegPixPaint::CanEndMode()
{
  if (!m_b_modified) return true;
  return ShowMsgDlgYesNo(MESSAGE_TRUSH_LEAVE, "Leaving?");
}



void ModeSegPixPaint::FinishSegmentation()
{
  if (!bForeVoxelExist_flg4())
  {
    ShowMsgDlg_OK(MESSAGE_NO_FOREGROUND, "no foreground");
    return;
  }

  ImageCore::GetInst()->mask_storeCurrentForeGround();

  //このタイミングでisModified = false (しないとcanEndModeでダイアログが表示される)
  m_b_modified = false;
  ModeCore::GetInst()->ModeSwitch(MODE_VIS_MASK);
  formMain_RedrawMainPanel();
}



void ModeSegPixPaint::CancelSegmentation()
{
  if (!m_b_modified || ShowMsgDlgYesNo("現在の分割結果を破棄してよいですか\nDo you want to cancel current segmentation?", "cancel?"))
  {
    m_b_modified = false;
    ModeCore::GetInst()->ModeSwitch(MODE_VIS_NORMAL);
    formMain_RedrawMainPanel();
  }
}



void ModeSegPixPaint::StartMode()
{
  //initialize field
  m_bL = m_bR = m_bM = false;
  m_b_paintpixels = m_b_drawlasso = m_b_modified = false;

  //show dialog
  formSegPixPaint_Show();

  //initialzie vFlg
  ImageCore::GetInst()->InitializeFlg4dByMask( formMain_SetProgressValue );

  //4D volume (cpu) --> vis volume (gpu)
  UpdateImageCoreVisVolumes();
}



static void c_DrawCubes
(
  const std::vector<EVec4i> &pixs,
  const EVec3f &pitch,
  const bool   &tf
)
{
  if (tf) glColor3d(0.2, 0.8, 1.0);
  else    glColor3d(0.9, 0.9, 0.9);

  const float x = pitch[0];
  const float y = pitch[1];
  const float z = pitch[2];

  for (const auto itr : pixs)
  {
    glPushMatrix();
    glTranslated(itr[0]*x, itr[1]*y, itr[2]*z);
    glDisable(GL_CULL_FACE);
    glBegin(GL_QUADS);
    glNormal3f(-1, 0, 0); glVertex3f(0, 0, 0); glVertex3f(0, 0, z); glVertex3f(0, y, z); glVertex3f(0, y, 0);
    glNormal3f(0, -1, 0); glVertex3f(0, 0, 0); glVertex3f(x, 0, 0); glVertex3f(x, 0, z); glVertex3f(0, 0, z);
    glNormal3f(0, 0, -1); glVertex3f(0, 0, 0); glVertex3f(0, y, 0); glVertex3f(x, y, 0); glVertex3f(y, 0, 0);
    glNormal3f(1, 0, 0 ); glVertex3f(x, 0, 0); glVertex3f(x, 0, z); glVertex3f(x, y, z); glVertex3f(x, y, 0);
    glNormal3f(0, 1, 0 ); glVertex3f(0, y, 0); glVertex3f(x, y, 0); glVertex3f(x, y, z); glVertex3f(0, y, z);
    glNormal3f(0, 0, 1 ); glVertex3f(0, 0, z); glVertex3f(0, y, z); glVertex3f(x, y, z); glVertex3f(y, 0, z);
    glEnd();
    glEnable(GL_CULL_FACE);
    glPopMatrix();
  }
}



////////////////////////////////////////////////////////////////////////////
//MouseListener/////////////////////////////////////////////////////////////

void ModeSegPixPaint::LBtnDown(const EVec2i &p, OglForCLI *ogl)
{
  m_bL = true;

  if (IsShiftKeyOn())
  {
    if (formSegPixPaint_bLassoMode() || formSegPixPaint_bLassoAllMode())
    {
      m_b_drawlasso = false;

      EVec3f ray_pos, ray_dir, pos;
      ogl->GetCursorRay(p, ray_pos, ray_dir);
      m_trgt_crssecid = PickCrssec(ray_pos, ray_dir, pos);

      if (m_trgt_crssecid != CRSSEC_NON) m_b_drawlasso = true;
    }
		else 
    {
      m_b_paintpixels = true;
    }
  }
  else
  {
    ogl->BtnDown_Trans(p);
  }
}



void ModeSegPixPaint::RBtnDown(const EVec2i &p, OglForCLI *ogl)
{
  m_bR = true;
  if (IsShiftKeyOn())
  {
    if ( formSegPixPaint_bLassoMode() || formSegPixPaint_bLassoAllMode())
    {
      m_b_drawlasso = false;

      EVec3f ray_pos, ray_dir, pos;
      ogl->GetCursorRay(p, ray_pos, ray_dir);
      m_trgt_crssecid = PickCrssec(ray_pos, ray_dir, pos);

      if(m_trgt_crssecid != CRSSEC_NON) m_b_drawlasso = true;
    }
		else 
    {
      m_b_paintpixels = true;
    }
  }
  else
  {
    ogl->BtnDown_Rot(p);
  }
}




void ModeSegPixPaint::LBtnUp(const EVec2i &p, OglForCLI *ogl)
{
  std::vector<byte*> &flg4d = ImageCore::GetInst()->m_flg4d;
  const EVec3i   reso  = ImageCore::GetInst()->GetReso();
  const EVec3f  pitch  = ImageCore::GetInst()->GetPitch();
  const int  frame_idx = formVisParam_getframeI();
  const int num_frames = ImageCore::GetInst()->GetNumFrames();

  if ( m_b_paintpixels )
  {
    for ( auto itr : m_paintvoxels) 
    {
      if ( flg4d[frame_idx][ itr[3] ] == 1) flg4d[frame_idx][ itr[3] ] = 255;
    }
    m_b_modified = true;
    UpdateImageCoreVisVolumes();
  }
  else if ( m_b_drawlasso && formSegPixPaint_bLassoMode())
  {
    AddVoxelsInsideLasso(m_trgt_crssecid, reso, pitch, m_lasso, m_bL, flg4d[frame_idx] );
    m_b_modified = true;
    UpdateImageCoreVisVolumes();
  }
  else if ( m_b_drawlasso && formSegPixPaint_bLassoAllMode())
  {
    for (int i = 0; i < num_frames; i++) {
      AddVoxelsInsideLasso(m_trgt_crssecid, reso, pitch, m_lasso, m_bL, flg4d[i]);
      m_b_modified = true;
      UpdateImageCoreVisVolumes();
    }
  }

  m_lasso.clear();
  m_paintvoxels.clear();
  m_bL = false;
  m_b_paintpixels = m_b_drawlasso = false;

  ogl->BtnUp();
  formMain_RedrawMainPanel();
}



void ModeSegPixPaint::RBtnUp(const EVec2i &p, OglForCLI *ogl)
{
  std::vector<byte*> &flg4d = ImageCore::GetInst()->m_flg4d;
  const EVec3i   reso  = ImageCore::GetInst()->GetReso();
  const EVec3f  pitch  = ImageCore::GetInst()->GetPitch();

  const int frame_idx = formVisParam_getframeI();

  const int num_frames = ImageCore::GetInst()->GetNumFrames();


  if (m_b_paintpixels)
  {
    for (auto itr : m_paintvoxels)
    {
      if (flg4d[frame_idx][itr[3]] == 255) flg4d[frame_idx][itr[3]] = 1;
    }
    UpdateImageCoreVisVolumes();
    m_b_modified = true;
  }
  else if (m_b_drawlasso && formSegPixPaint_bLassoMode())
  {
    AddVoxelsInsideLasso(m_trgt_crssecid, reso, pitch, m_lasso, m_bL, flg4d[frame_idx] );
    UpdateImageCoreVisVolumes();
    m_b_modified = true;
  }
  else if (m_b_drawlasso && formSegPixPaint_bLassoAllMode())
  {
    for (int i = 0; i < num_frames; i++) {
      AddVoxelsInsideLasso(m_trgt_crssecid, reso, pitch, m_lasso, m_bL, flg4d[i]);
      UpdateImageCoreVisVolumes();
      m_b_modified = true;
    }
  }

  m_lasso.clear();
  m_paintvoxels.clear();

  m_bR = m_b_paintpixels = m_b_drawlasso = false;
  ogl->BtnUp();

  formMain_RedrawMainPanel();
}



void ModeSegPixPaint::MBtnDown(const EVec2i &p, OglForCLI *ogl)
{
  m_bM = true;
  ogl->BtnDown_Zoom(p);
}


void ModeSegPixPaint::MBtnUp(const EVec2i &p, OglForCLI *ogl)
{
  m_bM = false;
  ogl->BtnUp();
  formMain_RedrawMainPanel();
}



void ModeSegPixPaint::MouseMove(const EVec2i &p, OglForCLI *ogl)
{
  if (!m_bL && !m_bR && !m_bM) return;
  EVec3f ray_pos, ray_dir, pos;
  ogl->GetCursorRay(p, ray_pos, ray_dir);

  if ( m_b_paintpixels )
  {
    if (PickCrssec(ray_pos, ray_dir, pos) == CRSSEC_NON) return;
    std::vector<byte*>  &flg4d = ImageCore::GetInst()->m_flg4d;
    const EVec4i      vox = ImageCore::GetInst()->GetVoxelIndexXYZI(pos);
    const int   frame_idx = formVisParam_getframeI();

    if ( m_bL && flg4d[frame_idx][ vox[3] ] == 1  ) m_paintvoxels.push_back( vox );
    if (!m_bL && flg4d[frame_idx][ vox[3] ] == 255) m_paintvoxels.push_back( vox );
  }
  else if (m_b_drawlasso)
  {
    if ( PickCrssec(m_trgt_crssecid, ray_pos, ray_dir, pos ) != CRSSEC_NON)
    {
      m_lasso.push_back( pos );
    }
  }
  else
  {
    ogl->MouseMove(p);
  }

  formMain_RedrawMainPanel();
}


void ModeSegPixPaint::MouseWheel(const EVec2i &p, short z_delta, OglForCLI *ogl)
{
  if(!WheelingCrssec(p, z_delta, ogl) ) {
    ogl->ZoomCamera(z_delta * 0.1f);
  }
  formMain_RedrawMainPanel();
}


void ModeSegPixPaint::LBtnDclk(const EVec2i &p, OglForCLI *ogl) {}
void ModeSegPixPaint::RBtnDclk(const EVec2i &p, OglForCLI *ogl) {}
void ModeSegPixPaint::MBtnDclk(const EVec2i &p, OglForCLI *ogl) {}
void ModeSegPixPaint::KeyDown(int nChar) {}
void ModeSegPixPaint::KeyUp(int nChar) {}


void ModeSegPixPaint::DrawScene(const EVec3f &cam_pos, const EVec3f &cam_cnt)
{
  ImageCore::GetInst()->BindAllVolumes();
  DrawCrossSectionsVisFore(!IsSpaceKeyOn());

  if (formVisParam_bRendVol())
  {
    DrawVolumeVisFore(!IsSpaceKeyOn(), cam_pos, cam_cnt);
  }

  const EVec3f pitch = ImageCore::GetInst()->GetPitch();
  if (m_b_paintpixels) c_DrawCubes(m_paintvoxels, pitch, m_bL);

  if (m_b_drawlasso) 
  {
    EVec3f ofset = (cam_pos - cam_cnt).normalized() * 0.5;
    glPushMatrix();
    glTranslated(ofset[0], ofset[1], ofset[2]);
    DrawPolyLine( EVec3f(0.2f, 0.4f, 1.0f), 3, m_lasso, true);
    glPopMatrix();
  }

}


#pragma managed 
