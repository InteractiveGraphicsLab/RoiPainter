#pragma unmanaged
#include "ModeRefStrokeTrim.h"

#pragma managed
#include "FormVisParam.h"
#include "FormRefStrokeTrim.h"
#include "FormSelectMskId.h"
#include "formutil.h"
#pragma unmanaged

#include "ImageCore.h"
#include "CrssecCore.h"
#include "ModeCore.h"
#include "OglForCLI.h"

using namespace RoiPainter4D;



ModeRefStrokeTrim::ModeRefStrokeTrim()
{
  std::cout << "ModeRefStrokeTrim\n";
}



void ModeRefStrokeTrim::StartMode()
{
  m_bL = m_bR = m_bM = false;
  m_b_draw_trimstroke = false;
  m_b_modified = false;
  m_history.Clear();

  //get target mask id
  int maskID = FormSelectMskId_showModalDialog();
  const auto& maskdata = ImageCore::GetMaskData();
  if (maskID == -1)
  {
    ModeCore::ModeSwitch(MODE_VIS_NORMAL);
    return;
  }
  if (maskID == 0)
  {
    ShowMsgDlg_OK(MESSAGE_BKG_CANT_MODIFY, "caution");
    ModeCore::ModeSwitch(MODE_VIS_NORMAL);
    return;
  }
  if (maskdata[maskID].m_b_locked)
  {
    ShowMsgDlg_OK(MESSAGE_LOCKED_REGION, "caution");
  }

  FormRefStrokeTrim_Show();
  CrssecCore::ClearCurvedCrssec();

  //update flg 4d
  const int num_frames = ImageCore::GetNumFrames();
  const int num_voxels = ImageCore::GetNumVoxels();

#pragma omp parallel for
  for (int f = 0; f < num_frames; ++f)
  {
    byte* flg3d = ImageCore::m_flg4d[f];
    byte* msk3d = ImageCore::m_mask4d[f];
    for (int i = 0; i < num_voxels; ++i)
    {
      flg3d[i] = (msk3d[i] == maskID) ? 255 : 0;
    }
  }

  //4D volume (cpu) --> vis volume (gpu)
  UpdateImageCoreVisVolumes();
}



bool ModeRefStrokeTrim::CanEndMode()
{
  if (!m_b_modified) return true;
  else return ShowMsgDlg_YesNo(MESSAGE_TRASH_LEAVE, "Leaving?");
}



////////////////////////////////////////////////////////////////////////////
//MouseListener/////////////////////////////////////////////////////////////
void ModeRefStrokeTrim::LBtnDown(const EVec2i &p, OglForCLI *ogl)
{
  m_bL = true;

  m_stroke2d.clear();
  m_stroke3d.clear();

  if ( IsShiftKeyOn() )
  {
    m_b_draw_trimstroke = true;
  }
  else
  {
    ogl->BtnDown_Trans(p);
  }
}



void ModeRefStrokeTrim::LBtnUp(const EVec2i &p, OglForCLI *ogl)
{
  if(m_b_draw_trimstroke)
  {
    const int frame_idx = FormVisParam_getframeI();
    const EVec3i reso   = ImageCore::GetResolution();
    const EVec3f pitch  = ImageCore::GetPitch();
    byte* flg3d         = ImageCore::m_flg4d[frame_idx];

    const std::vector<int> vids = GetVoxelsInsideStroke(*ogl, m_stroke2d, reso, pitch, flg3d);
    if (!vids.empty())
    {
      for (const int i : vids) flg3d[i] = 1;
      m_history.Add(frame_idx, vids);

      UpdateImageCoreVisVolumes();
      m_b_modified = true;
    }
  }

  m_bL = false;
  m_b_draw_trimstroke = false;
  m_stroke2d.clear();
  m_stroke3d.clear();
  ogl->BtnUp();
}



void ModeRefStrokeTrim::RBtnDown(const EVec2i &p, OglForCLI *ogl)
{
  if (m_bL && m_b_draw_trimstroke)
  {
    //cancel current trimming stroke
    m_bL = false;
    m_b_draw_trimstroke = false;
    m_stroke3d.clear();
    m_stroke2d.clear();
    return;
  }

  m_bR = true;
  ogl->BtnDown_Rot(p);
}



void ModeRefStrokeTrim::RBtnUp(const EVec2i &p, OglForCLI *ogl)
{
  m_bR = false;
  ogl->BtnUp();
}



void ModeRefStrokeTrim::MBtnDown(const EVec2i &p, OglForCLI *ogl)
{
  m_bM = true;
  ogl->BtnDown_Zoom(p);
}



void ModeRefStrokeTrim::MBtnUp(const EVec2i &p, OglForCLI *ogl)
{
  m_bM = false;
  ogl->BtnUp();
}



void ModeRefStrokeTrim::MouseMove(const EVec2i &p, OglForCLI *ogl)
{
  if (!m_bL && !m_bR && !m_bM) return;

  if (m_b_draw_trimstroke)
  {
    EVec3f ray_pos, ray_dir;
    ogl->GetCursorRay(p, ray_pos, ray_dir);
    m_stroke3d.push_back( ray_pos + 0.1f * ray_dir );
    m_stroke2d.push_back(p);
  }
  else
  {
    ogl->MouseMove(p);
  }
}



void ModeRefStrokeTrim::MouseWheel(const EVec2i &p, short z_delta,  OglForCLI *ogl)
{
  WheelingCrssecOrZoom(p, z_delta, ogl);
}



void ModeRefStrokeTrim::KeyDown(int nChar)
{
  if (IsCtrlKeyOn() && nChar == 'Z') // UNDO 1 --> 255
  {
    const VoxelChangeHistory::Record* rec = m_history.Undo();
    if (rec == nullptr) return;

    byte* flg3d = ImageCore::m_flg4d[rec->frame_idx];
    for (const int i : rec->voxel_ids) flg3d[i] = 255;
    UpdateImageCoreVisVolumes();
  }
  else if (IsCtrlKeyOn() && nChar == 'Y') // REDO 255 --> 1
  {
    const VoxelChangeHistory::Record* rec = m_history.Redo();
    if (rec == nullptr) return;

    byte* flg3d = ImageCore::m_flg4d[rec->frame_idx];
    for (const int i : rec->voxel_ids) flg3d[i] = 1;
    UpdateImageCoreVisVolumes();
  }
}



void ModeRefStrokeTrim::DrawScene(const EVec3f &cam_pos, const EVec3f &cam_center)
{
  if (m_b_draw_trimstroke)
  {
    DrawPolyLine(EVec3f(1, 0, 1), 4, m_stroke3d, true);
  }

  BindAllVolumes();
  DrawCrssecSeg(!IsSpaceKeyOn());
  if (FormVisParam_bRendVol() && !IsSpaceKeyOn())
  {
    DrawVolumeSeg(cam_pos, cam_center, FormRefStrokeTrim_bUseRoughRend());
  }
}



void ModeRefStrokeTrim::FinishSegmentation()
{
  const int num_frames = ImageCore::GetNumFrames();
  const int num_voxels = ImageCore::GetNumVoxels();

  //トリムされた領域（1）を 255 に、それ以外を 0 にする
  bool b_trimmed_exist = false;
  for (int fi = 0; fi < num_frames; ++fi)
  {
    byte* flg3d = ImageCore::m_flg4d[fi];
    for (int i = 0; i < num_voxels; ++i)
    {
      if (flg3d[i] == 1) b_trimmed_exist = true;
      flg3d[i] = (flg3d[i] == 1) ? 255 : 0;
    }
    SetProgressValue(fi / (float)num_frames);
  }
  SetProgressValue(0);

  //トリムされた領域を新しい領域として追加
  if (b_trimmed_exist) ImageCore::SetForegroundAsNewMask();

  //このタイミングでfalseにしないとcanEndModeでダイアログが表示される
  m_b_modified = false;
  ModeCore::ModeSwitch(MODE_VIS_MASK);
}



void ModeRefStrokeTrim::CancelSegmentation()
{
  if (ShowMsgDlg_YesNo("現在のトリム結果を破棄してよいですか\nDo you want to cancel current Trimming?", "cancel?"))
  {
    m_b_modified = false;
    ModeCore::ModeSwitch(MODE_VIS_MASK);
  }
}
