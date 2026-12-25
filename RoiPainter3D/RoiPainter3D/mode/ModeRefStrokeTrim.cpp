#pragma unmanaged
#include "ModeRefStrokeTrim.h"
#include "tcolor.h"
#include "ImageCore.h"
#include "ModeCore.h"
#include "CrssecCore.h"

#pragma managed
#include "FormVisParam.h"
#include "FormRefStrokeTrim.h"
#include "FormMaskIDselection.h"
#include "formutil.h"

#pragma unmanaged

using namespace RoiPainter3D;



ModeRefStrokeTrim::ModeRefStrokeTrim()
{
  m_bL = m_bR = m_bM = m_b_draw_trimstroke = false;
  m_b_modified = false;
}



void ModeRefStrokeTrim::StartMode()
{
  m_bL = m_bR = m_bM = false;
  m_b_draw_trimstroke = m_b_modified = false;

  const int maskid = FormMaskIdSelection_DoSingleSelection( ImageCore::GetMaskData(), ImageCore::GetActiveMaskID());

  if (maskid < 0) {
    ModeCore::ModeSwitch(MODE_VIS_NORMAL);
    return;
  }

  if (maskid == 0) {
    ShowMsgDlg_OK(MESSAGE_BKG_CANT_MODIFY, "message");
    ModeCore::ModeSwitch(MODE_VIS_NORMAL);
    return;
  }

  if (ImageCore::GetMaskData()[maskid].m_b_locked)
  {
    ShowMsgDlg_OK(MESSAGE_LOCKED_REGION, "caution");
  }

  FormRefStrokeTrim_Show();
  CrssecCore::ClearCurvedCrssec();

  const int  num_voxels = ImageCore::GetNumVoxels();
  const byte* msk3d     = ImageCore::m_vol_mask.GetVolumePtr();
  byte* flg3d           = ImageCore::m_vol_flag.GetVolumePtr();

  for (int i = 0; i < num_voxels; ++i)
    flg3d[i] = (msk3d[i] == maskid) ? 255 : 0;

  ImageCore::m_vol_flag.SetUpdated();
  m_history.Clear();

  //Lock/Unlock pitch box
  FormVisParam_UnlockPitchBox();
}



bool ModeRefStrokeTrim::CanEndMode()
{
  if( !m_b_modified ) return true;
  return ShowMsgDlg_YesNo(MESSAGE_TRASH_LEAVE, "Leaving?");
}



void ModeRefStrokeTrim::CancelSegmentation()
{
  if (ShowMsgDlg_YesNo("現在のトリム結果を破棄してよいですか\nDo you want to cancel current Trimming?", "cancel?"))
  {
    m_b_modified = false;
    ModeCore::ModeSwitch(MODE_VIS_MASK);
  }
}



void ModeRefStrokeTrim::FinishSegmentation()
{
  const int num_voxels = ImageCore::GetNumVoxels();
  byte  *flg3d = ImageCore::m_vol_flag.GetVolumePtr();

  //トリムされた領域を新しい領域として追加
  bool b_trim_voxel_exist = false;
  for( int i= 0; i < num_voxels; ++i)
  {
    if( flg3d[i] == 1 ) b_trim_voxel_exist  = true;
    flg3d[i] = ( flg3d[i] == 1 ) ? 255 : 0;
  }
  if(b_trim_voxel_exist)
    ImageCore::SetForegroundAsNewMask();

  ImageCore::m_vol_mask.SetUpdated();
  ImageCore::m_vol_flag.SetUpdated();

  m_b_modified = false;

  ModeCore::ModeSwitch( MODE_VIS_MASK );
}



////////////////////////////////////////////////////////////////////////
//Mouse Listener ///////////////////////////////////////////////////////


void ModeRefStrokeTrim::LBtnDown(const EVec2i &p, OglForCLI *ogl)
{
  m_bL = true;
  m_stroke2d.clear();
  m_stroke3d.clear();

  if (IsShiftKeyOn())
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
  if( m_b_draw_trimstroke )
  {
    const EVec3i reso = ImageCore::GetResolution();
    const EVec3f pitch = ImageCore::GetPitch();
    byte* flg3d = ImageCore::m_vol_flag.GetVolumePtr();

    const std::vector<int> vids = GetVoxelsInsideStroke(*ogl, m_stroke2d, reso, pitch, flg3d);
    if (!vids.empty())
    {
      for (const int i : vids) flg3d[i] = 1;
      m_history.Add(0, vids);
      ImageCore::m_vol_flag.SetUpdated();
      m_b_modified = true;
    }
  }

  ogl->BtnUp();
  m_bL = false;
  m_b_draw_trimstroke = false;
  m_stroke2d.clear();
  m_stroke3d.clear();
}



void ModeRefStrokeTrim::RBtnDown(const EVec2i &p, OglForCLI *ogl)
{
  if (m_bL && m_b_draw_trimstroke)
  {
    //cancel current trimming stroke
    m_b_draw_trimstroke = false;
    m_bL = false;
    m_stroke2d.clear();
    m_stroke3d.clear();
    return;
  }
  else
  {
    ogl->BtnDown_Rot (p);
    m_bR = true ;
  }
}



void ModeRefStrokeTrim::RBtnUp(const EVec2i &p, OglForCLI *ogl)
{
  ogl->BtnUp();
  m_bR = false;
}



void ModeRefStrokeTrim::MBtnDown(const EVec2i &p, OglForCLI *ogl)
{
  ogl->BtnDown_Zoom(p);
  m_bM = true ;
}



void ModeRefStrokeTrim::MBtnUp(const EVec2i &p, OglForCLI *ogl)
{
  ogl->BtnUp();
  m_bM = false;
}



void ModeRefStrokeTrim::MouseMove(const EVec2i &p, OglForCLI *ogl)
{
  if( !m_bL && !m_bR && !m_bM ) return;

  if (m_b_draw_trimstroke)
  {
    EVec3f ray_pos, ray_dir;
    ogl->GetCursorRay(p,ray_pos,ray_dir);
    m_stroke2d.push_back( p);
    m_stroke3d.push_back( ray_pos + 0.1f * ray_dir );
  }
  else
  {
    ogl->MouseMove( p );
  }
}



void ModeRefStrokeTrim::MouseWheel(const EVec2i &p, short z_delta, OglForCLI *ogl)
{
  WheelingCrssecOrZoom(p, z_delta, ogl);
}



void ModeRefStrokeTrim::KeyDown(int nChar)
{
  if (IsCtrlKeyOn() && nChar == 'Z') // UNDO 1 --> 255
  {
    const VoxelChangeHistory::Record* rec = m_history.Undo();
    if (rec == nullptr) return;

    byte* flg3d = ImageCore::m_vol_flag.GetVolumePtr();
    for (const int i : rec->voxel_ids) flg3d[i] = 255;
    ImageCore::m_vol_flag.SetUpdated();
  }
  else if (IsCtrlKeyOn() && nChar == 'Y') // REDO 255 --> 1
  {
    const VoxelChangeHistory::Record* rec = m_history.Redo();
    if (rec == nullptr) return;

    byte* flg3d = ImageCore::m_vol_flag.GetVolumePtr();
    for (const int i : rec->voxel_ids) flg3d[i] = 1;
    ImageCore::m_vol_flag.SetUpdated();
  }
}



void ModeRefStrokeTrim::DrawScene(const EVec3f &cam_pos, const EVec3f &cam_center)
{
  if (m_b_draw_trimstroke)
  {
    DrawPolyLine(C_MAGENTA, 4, m_stroke3d, true);
  }

  BindAllVolumes();
  DrawCrssecSeg(!IsSpaceKeyOn());
  if (FormVisParam_bRendVol() && !IsSpaceKeyOn())
  {
    DrawVolumeSeg(cam_pos, cam_center);
  }
}
