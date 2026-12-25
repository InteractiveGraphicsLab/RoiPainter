#pragma unmanaged
#include "ModeSegRGrow.h"
#include "ImageCore.h"
#include "ModeCore.h"
#include "CrssecCore.h"
#include "tvolumeutil.h"
#include "tmesh.h"
#include "tcolor.h"

#pragma managed
#include "FormVisParam.h"
#include "FormSegRGrow.h"
#include "formutil.h"
#pragma unmanaged

using namespace RoiPainter3D;



ModeSegRGrow::ModeSegRGrow()
{
  std::cout << "ModeSegRGrow\n";
}



void ModeSegRGrow::StartMode()
{
  //initialize field
  m_bL = m_bR = m_bM = false;
  m_b_draw_stroke = m_b_modified = false;
  m_drag_cpid = -1;

  ImageCore::InitializeVolFlgByLockedMask();

  m_cps.clear();

  EVec2i vol_minmax = ImageCore::GetVolMinMax();
  FormSegRGrow_InitAllItems(vol_minmax[0], vol_minmax[1]);
  FormSegRGrow_Show();

  FormVisParam_UnlockPitchBox();
}



bool ModeSegRGrow::CanEndMode()
{
  if (!m_b_modified) return true;
  return ShowMsgDlg_YesNo(MESSAGE_TRASH_LEAVE, "Leaving?");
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
    return;
  }

  if (IsShiftKeyOn())
  {
    EVec3f ray_pos, ray_dir, pos;
    ogl->GetCursorRay(p, ray_pos, ray_dir);

    const bool tf = PickControlPoints(ray_pos, ray_dir, m_cps, GetCpRadius(), m_drag_cpid);
    if (!tf && PickCrssec(ray_pos, ray_dir, pos) != CRSSEC_NON)
    {
      m_cps.push_back(pos);
      m_drag_cpid = (int)m_cps.size() - 1;
    }
    return;
  }

  ogl->BtnDown_Trans(p);
}



void ModeSegRGrow::LBtnUp(const EVec2i &p, OglForCLI *ogl)
{
  if (m_b_draw_stroke)
  {
    EVec3f c = ImageCore::GetCuboid();
    CrssecCore::GenerateCurvedCrssec(c, ogl->GetCamPos(), m_stroke);
  }

  m_bL = m_b_draw_stroke = false;
  m_drag_cpid = -1;
  ogl->BtnUp();
}



void ModeSegRGrow::RBtnDown(const EVec2i &p, OglForCLI *ogl)
{
  if (m_bL) return; //左ドラッグ中は何もしない

  m_bR = true;

  if (IsShiftKeyOn())
  {
    EVec3f ray_pos, ray_dir;
    ogl->GetCursorRay(p, ray_pos, ray_dir);

    int cpid;
    if (PickControlPoints(ray_pos, ray_dir, m_cps, GetCpRadius(), cpid))
    {
      m_cps.erase(m_cps.begin() + cpid);
    }
    return;
  }
  ogl->BtnDown_Rot(p);
}



void ModeSegRGrow::RBtnUp(const EVec2i &p, OglForCLI *ogl)
{
  m_bR = false;
  ogl->BtnUp();
}



void ModeSegRGrow::MBtnDown(const EVec2i &p, OglForCLI *ogl)
{
  ogl->BtnDown_Zoom(p);
  m_bM = true;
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

  if (m_b_draw_stroke)
  {
    m_stroke.push_back(ray_pos + 0.1f * ray_dir);
  }
  else if (m_drag_cpid != -1)
  {
    CRSSEC_ID id = PickCrssec(ray_pos, ray_dir, pos);
    if (id != CRSSEC_NON) m_cps[m_drag_cpid] = pos;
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
  if (m_b_draw_stroke) DrawPolyLine(C_YELLOW, 3, m_stroke);

  BindAllVolumes();
  DrawCrssecSeg(!IsSpaceKeyOn());

  if (FormVisParam_bRendVol() && !IsSpaceKeyOn())
  {
    DrawVolumeSeg(cam_pos, cam_center);
  }

  //draw control points
  glEnable(GL_LIGHTING);
  TMesh::DrawSpheres(m_cps, GetCpRadius(), C_RED, C_RED, C_WHITE, C_SHIN64);
  glDisable(GL_LIGHTING);
}



///////////////////////////////////////////////////////////////////////////////
//Segmentation/////////////////////////////////////////////////////////////////

void ModeSegRGrow::RunThresholding(short min_v, short max_v)
{
  const EVec3i reso     = ImageCore::GetResolution();
  const short* vol_orig = ImageCore::m_vol_orig;
  byte*        vol_flg  = ImageCore::m_vol_flag.GetVolumePtr();
  Thresholding3D(reso, vol_orig, min_v, max_v, vol_flg);
  ImageCore::m_vol_flag.SetUpdated();
  m_b_modified = true;
}



void ModeSegRGrow::RunRegionGrow(short min_v, short max_v)
{
  std::vector<EVec4i> seeds;
  for (const auto& cp : m_cps) seeds.push_back(ImageCore::GetVoxelIdx4i(cp));

  const int max_iteration =
    FormSegRGrow_DoLimitIteration() ? FormSegRGrow_GetMaxIteration() : INT_MAX;

  const EVec3i reso  = ImageCore::GetResolution();
  const int    WHD   = reso[0] * reso[1] * reso[2];
  const int    guard = FormSegRGrow_GetGuardVoxels();
  byte* vol_flg = ImageCore::m_vol_flag.GetVolumePtr();

  std::vector<byte> work_flg(WHD);

  // 初期化とguard 領域作成
  for (int i = 0; i < WHD; ++i)
    work_flg[i] = (vol_flg[i] == 0) ? 255 : 1;

  for (int k = 0; k < guard; ++k)
    Dilate3D(reso, work_flg.data());

  for (int i = 0; i < WHD; ++i)
    work_flg[i] = (work_flg[i] == 255) ? 0 : 1;

  // region growing
  const short* vol_orig = ImageCore::m_vol_orig;
  RegionGrow3D(reso, vol_orig, min_v, max_v, seeds, max_iteration, work_flg.data());

  // set results（ロック以外は、今回の結果で上書きする）
  for (int i = 0; i < WHD; ++i)
    if (vol_flg[i] != 0) vol_flg[i] = (work_flg[i] == 255) ? 255 : 1;

  ImageCore::m_vol_flag.SetUpdated();
  m_b_modified = true;
}



void ModeSegRGrow::RunDilation()
{
  ImageCore::m_vol_flag.Dilate();
  m_b_modified = true;
}



void ModeSegRGrow::RunErosion()
{
  ImageCore::m_vol_flag.Erode();
  m_b_modified = true;
}



void ModeSegRGrow::RunFillHole()
{
  const EVec3i reso    = ImageCore::GetResolution();
  const int num_voxels = reso[0] * reso[1] * reso[2];
  byte* vol_flg        = ImageCore::m_vol_flag.GetVolumePtr();

  // 前景を 255、それ以外を 0 にしたコピーで穴を埋める
  std::vector<byte> fore(num_voxels);

#pragma omp parallel for
  for (int i = 0; i < num_voxels; ++i)
  {
    fore[i] = (vol_flg[i] == 255) ? 255 : 0;
  }

  FillHole3D(reso, fore.data());

  // 背景（1）のところだけ書き戻す（ロック（0）は変えない）
  for (int i = 0; i < num_voxels; ++i) if (vol_flg[i] == 1)
  {
    vol_flg[i] = (fore[i] == 255) ? 255 : 1;
  }

  ImageCore::m_vol_flag.SetUpdated();
  m_b_modified = true;
}



void ModeSegRGrow::FinishSegmentation()
{
  if (!ImageCore::IsForeVoxelExistInVolFlg())
  {
    ShowMsgDlg_OK("No foreground voxel exist\n", "caution");
    return;
  }

  ImageCore::SetForegroundAsNewMask();
  m_b_modified = false;
  ModeCore::ModeSwitch(MODE_VIS_MASK);
}



void ModeSegRGrow::CancelSegmentation()
{
  const char* msg = "現在の分割結果を破棄してよいですか\nDo you want to cancel current segmentation?";
  if (!ShowMsgDlg_YesNo(msg, "cancel?")) return;

  m_b_modified = false; // タイミング大切
  ModeCore::ModeSwitch(MODE_VIS_NORMAL);
}

