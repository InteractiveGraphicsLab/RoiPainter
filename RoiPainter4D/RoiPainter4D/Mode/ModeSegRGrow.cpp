#pragma unmanaged
#include "ModeSegRGrow.h"
#include "OglForCLI.h"
#include "ImageCore.h"
#include "ModeCore.h"
#include "CrssecCore.h"
#include "tvolumeutil.h"
#include "tmath.h"

#pragma managed
#include "FormVisParam.h"
#include "FormSegRGrow.h"
#include "formutil.h"
#pragma unmanaged

using namespace RoiPainter4D;



ModeSegRGrow::ModeSegRGrow()
{
  std::cout << "ModeSegRGrow\n";
}



void ModeSegRGrow::StartMode()
{
  //initialize field
  m_bL = m_bR = m_bM = false;
  m_b_draw_stroke = m_b_modified = false;
  m_drag_cpid = EVec2i(-1, -1);

  m_cps.clear();
  m_cps.resize(ImageCore::GetNumFrames());

  //initialize vFlg
  ImageCore::InitializeFlg4dByMask();

  //show dialog
  FormSegRGrow_Show();
  EVec2i minmax = ImageCore::GetVolMinMax();
  FormSegRGrow_InitAllItems(minmax[0], minmax[1]);

  //4D volume (cpu) --> vis volume (gpu)
  UpdateImageCoreVisVolumes();
}



bool ModeSegRGrow::CanEndMode()
{
  if (!m_b_modified) return true;
  return ShowMsgDlg_YesNo(MESSAGE_TRUSH_LEAVE, "Leaving?");
}



void ModeSegRGrow::FinishSegmentation()
{
  if (!ImageCore::IsForeVoxelExist_Flg4d())
  {
    ShowMsgDlg_OK(MESSAGE_NO_FOREGROUND, "no foreground");
    return;
  }

  //このタイミングでfalseにしないとcanEndModeでダイアログが表示される
  m_b_modified = false;
  ImageCore::SetForegroundAsNewMask();
  ModeCore::ModeSwitch(MODE_VIS_MASK);
}



void ModeSegRGrow::CancelSegmentation()
{
  if (ShowMsgDlg_YesNo("現在の分割結果を破棄してよいですか\nDo you want to cancel current segmentation?", "cancel?"))
  {
    m_b_modified = false;
    ModeCore::ModeSwitch(MODE_VIS_NORMAL);
  }
}



///////////////////////////////////////////////////////////////////////////////
//Mouse Listeners//////////////////////////////////////////////////////////////

void ModeSegRGrow::LBtnDown(const EVec2i &p, OglForCLI *ogl)
{
  m_bL = true;

  if (IsCtrlKeyOn())
  {
    m_stroke.clear();
    m_b_draw_stroke = true;
  }
  else if (IsShiftKeyOn())
  {
    EVec3f ray_pos, ray_dir, pos;
    ogl->GetCursorRay(p, ray_pos, ray_dir);

    //pick control point to drag, or place new one on crssec and drag it
    const int frame_idx = FormVisParam_getframeI();
    std::vector<EVec3f>& cps = m_cps[frame_idx];

    int cpid;
    if (PickControlPoints(ray_pos, ray_dir, cps, GetCpRadius(), cpid))
    {
      m_drag_cpid = EVec2i(frame_idx, cpid);
    }
    else if (PickCrssec(ray_pos, ray_dir, pos) != CRSSEC_NON)
    {
      cps.push_back(pos);
      m_drag_cpid = EVec2i(frame_idx, (int)cps.size() - 1);
    }
  }
  else
  {
    ogl->BtnDown_Trans(p);
  }
}



void ModeSegRGrow::LBtnUp(const EVec2i &p, OglForCLI *ogl)
{
  if (m_b_draw_stroke)
  {
    EVec3f cuboid = ImageCore::GetCuboid();
    CrssecCore::GenerateCurvedCrssec(cuboid, ogl->GetCamPos(), m_stroke);
  }

  m_drag_cpid = EVec2i(-1, -1);
  m_b_draw_stroke = false;
  m_bL = false;
  ogl->BtnUp();
}



void ModeSegRGrow::RBtnDown(const EVec2i &p, OglForCLI *ogl)
{
  m_bR = true;

  if (IsShiftKeyOn())
  {
    if (m_bL) return; //左ドラッグ中は削除しない（制御点の番号がずれるため）

    EVec3f ray_pos, ray_dir;
    ogl->GetCursorRay(p, ray_pos, ray_dir);

    //remove control point
    std::vector<EVec3f>& cps = m_cps[FormVisParam_getframeI()];

    int cpid;
    if (PickControlPoints(ray_pos, ray_dir, cps, GetCpRadius(), cpid))
    {
      cps.erase(cps.begin() + cpid);
    }
  }
  else
  {
    ogl->BtnDown_Rot(p);
  }
}



void ModeSegRGrow::RBtnUp(const EVec2i &p, OglForCLI *ogl)
{
  m_bR = false;
  ogl->BtnUp();
}



void ModeSegRGrow::MBtnDown(const EVec2i &p, OglForCLI *ogl)
{
  m_bM = true;
  ogl->BtnDown_Zoom(p);
}



void ModeSegRGrow::MBtnUp(const EVec2i &p, OglForCLI *ogl)
{
  m_bM = false;
  ogl->BtnUp();
}



void ModeSegRGrow::MouseMove(const EVec2i &p, OglForCLI *ogl)
{
  if (!m_bL && !m_bR && !m_bM) return;

  EVec3f ray_pos, ray_dir, pos;
  ogl->GetCursorRay(p, ray_pos, ray_dir);

  if (m_drag_cpid[1] != -1)
  {
    if (PickCrssec(ray_pos, ray_dir, pos) != CRSSEC_NON)
    {
      m_cps[m_drag_cpid[0]][m_drag_cpid[1]] = pos;
    }
  }
  else if (m_b_draw_stroke)
  {
    m_stroke.push_back(ray_pos + 0.1f * ray_dir);
  }
  else
  {
    ogl->MouseMove(p);
  }
}



void ModeSegRGrow::MouseWheel(const EVec2i &p, short z_delta, OglForCLI *ogl)
{
  WheelingCrssecOrZoom(p, z_delta, ogl);
}



void ModeSegRGrow::DrawScene(const EVec3f &cam_pos, const EVec3f &cam_center)
{
  BindAllVolumes();
  DrawCrssecSeg(!IsSpaceKeyOn());

  if (m_b_draw_stroke)
  {
    DrawPolyLine(EVec3f(1, 1, 0), 3, m_stroke);
  }

  if (FormVisParam_bRendVol() && !IsSpaceKeyOn())
  {
    DrawVolumeSeg(cam_pos, cam_center);
  }

  //control points (現在のフレームのもの)
  const int frame_idx = FormVisParam_getframeI();
  glEnable(GL_LIGHTING);
  TMesh::DrawSpheres(m_cps[frame_idx], GetCpRadius(), C_RED, C_RED, C_WHITE, C_SHIN64);
  glDisable(GL_LIGHTING);
}



///////////////////////////////////////////////////////////////////////////////
//Segmentation/////////////////////////////////////////////////////////////////

void ModeSegRGrow::RunThresholding_AllFrame(const short min_v, const short max_v)
{
  const int    num_frames = ImageCore::GetNumFrames();
  const EVec3i reso = ImageCore::GetResolution();
  const auto& img4d = ImageCore::m_img4d;
  auto& flg4d       = ImageCore::m_flg4d;

  for (int f = 0; f < num_frames; ++f)
    Thresholding3D(reso, img4d[f], min_v, max_v, flg4d[f]);

  UpdateImageCoreVisVolumes();
  m_b_modified = true;
}



void ModeSegRGrow::RunThresholding_OneFrame(const short min_v, const short max_v, const int frame_idx)
{
  if (frame_idx < 0 || ImageCore::GetNumFrames() <= frame_idx)
    return;

  const EVec3i reso = ImageCore::GetResolution();
  const auto& img4d = ImageCore::m_img4d;
  auto& flg4d       = ImageCore::m_flg4d;
  Thresholding3D(reso, img4d[frame_idx], min_v, max_v, flg4d[frame_idx]);
  UpdateImageCoreVisVolumes();
  m_b_modified = true;
}



void ModeSegRGrow::RunRegionGrow4D(const short min_v, const short max_v)
{
  std::vector<EVec4i> seeds;
  for (int f = 0; f < (int)m_cps.size(); ++f)
  {
    for (const auto& cp : m_cps[f])
    {
      const EVec4i p = ImageCore::GetVoxelIdx4i(cp);
      seeds.push_back(EVec4i(p[0], p[1], p[2], f));
    }
  }

  const EVec3i reso = ImageCore::GetResolution();
  const auto& img4d = ImageCore::m_img4d;
  auto& flg4d       = ImageCore::m_flg4d;
  RegionGrow4D(reso, img4d, min_v, max_v, seeds, flg4d);
  UpdateImageCoreVisVolumes();
  m_b_modified = true;
}



void ModeSegRGrow::RunRegionGrow3D_OneFrame(const short min_v, const short max_v, const int frame_idx)
{
  if (frame_idx < 0 || ImageCore::GetNumFrames() <= frame_idx)
    return;

  std::vector<EVec4i> seeds;
  for (const auto& cp : m_cps[frame_idx]) seeds.push_back(ImageCore::GetVoxelIdx4i(cp));

  const EVec3i reso = ImageCore::GetResolution();
  const auto& img4d = ImageCore::m_img4d;
  auto& flg4d       = ImageCore::m_flg4d;
  RegionGrow3D_6(reso, img4d[frame_idx], min_v, max_v, seeds, INT_MAX, flg4d[frame_idx]);
  UpdateImageCoreVisVolumes();
  m_b_modified = true;
}



void ModeSegRGrow::RunErosion3D_AllFrame()
{
  ImageCore::Flg4d_ErodeAll();
  UpdateImageCoreVisVolumes();
  m_b_modified = true;
}



void ModeSegRGrow::RunDilation3D_AllFrame()
{
  ImageCore::Flg4d_DilateAll();
  UpdateImageCoreVisVolumes();
  m_b_modified = true;
}



void ModeSegRGrow::RunFillHole3D_AllFrame()
{
  ImageCore::Flg4d_FillHoleAll();
  UpdateImageCoreVisVolumes();
  m_b_modified = true;
}

