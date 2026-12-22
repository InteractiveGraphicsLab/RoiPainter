#pragma unmanaged
#include "ModeInterface.h"

#pragma managed
#include "../FormVisParam.h"
#pragma unmanaged

#include "OglForCLI.h"
#include "CrssecCore.h"
#include "ImageCore.h"
#include "GlslShader.h"
#include "tmesh.h"

// マウス操作中に粗く描くときのスライス枚数の割合
static constexpr double ONMOVE_SLICE_RATE = 0.2;

using namespace RoiPainter4D;



void (*ModeInterface::m_progress_func)(float value_0to1) = nullptr;
void (*ModeInterface::m_cursor_nesw_func)()    = nullptr;
void (*ModeInterface::m_cursor_default_func)() = nullptr;



///////////////////////////////////////////////////////////////////////////////
//Draw Cross Sections//////////////////////////////////////////////////////////
static void DrawCrossSections(GlslShader &shader, bool do_hilight)
{
  glColor3d(1, 1, 1);
  shader.BindCrssec(0, 1, 2, 3, 6, ImageCore::GetResolution(), false, do_hilight);
  CrssecCore::DrawCrssec(FormVisParam_bPlaneXY(),
                         FormVisParam_bPlaneYZ(),
                         FormVisParam_bPlaneZX(),
                         ImageCore::GetCuboid());
  shader.Unbind();
}



void ModeInterface::DrawCrssecNormal()
{
  DrawCrossSections(GlslShader::GetCrssecNormal(), false);
}



//Visualize mask color
void ModeInterface::DrawCrssecMask(bool do_hilight)
{
  DrawCrossSections(GlslShader::GetCrssecMask(), do_hilight);
}



//highlight foreground voxel (flg[i] = 255)
void ModeInterface::DrawCrssecSeg(bool do_hilight)
{
  DrawCrossSections(GlslShader::GetCrssecSeg(), do_hilight);
}



///////////////////////////////////////////////////////////////////////////////
//Draw Volumes ////////////////////////////////////////////////////////////////

static void DrawVolumeSlices(
  const bool    is_manipulation,
  const EVec3f& cam_pos,
  const EVec3f& cam_cnt,
  GlslShader& shader
)
{
  bool  b_pseudo  = FormVisParam_bDoPseudo();
  float alpha     = FormVisParam_getAlpha();
  int   num_slice = FormVisParam_getSliceNum();
  if (is_manipulation) num_slice = (int) (num_slice * ONMOVE_SLICE_RATE);

  glDisable(GL_DEPTH_TEST);
  glEnable(GL_BLEND);

  shader.BindVolume(0, 1, 2, 3, 4, 5, 6, alpha,
              ImageCore::GetResolution(),
              cam_pos, b_pseudo, false, !IsSpaceKeyOn(), false);

  DrawCuboidSlices(num_slice, cam_pos, cam_cnt, ImageCore::GetCuboid());

  shader.Unbind();

  glDisable(GL_BLEND);
  glEnable(GL_DEPTH_TEST);
}



void ModeInterface::DrawVolumeNormal(
  const EVec3f& cam_pos,
  const EVec3f& cam_cnt,
  bool do_coarse_rend_onmanip)
{
  bool is_manip = (FormVisParam_bOnManip() || m_bL || m_bR || m_bM)
                && do_coarse_rend_onmanip;
  DrawVolumeSlices(is_manip, cam_pos, cam_cnt, GlslShader::GetVolumeNormal());
}



void ModeInterface::DrawVolumeMask(
  const EVec3f& cam_pos,
  const EVec3f& cam_cnt,
  bool do_coarse_rend_onmanip)
{
  bool is_manip = (FormVisParam_bOnManip() || m_bL || m_bR || m_bM)
                && do_coarse_rend_onmanip;
  DrawVolumeSlices(is_manip, cam_pos, cam_cnt, GlslShader::GetVolumeMask());
}



void ModeInterface::DrawVolumeSeg(
  const EVec3f& cam_pos,
  const EVec3f& cam_cnt,
  bool do_coarse_rend_onmanip)
{
  bool is_manip = (FormVisParam_bOnManip() || m_bL || m_bR || m_bM)
                && do_coarse_rend_onmanip;
  DrawVolumeSlices(is_manip, cam_pos, cam_cnt, GlslShader::GetVolumeSeg());
}



///////////////////////////////////////////////////////////////////////////////
//Draw Mesh ///////////////////////////////////////////////////////////////////

//Meshをレンダリング + xy yz zx断面付近の帯を描画
void ModeInterface::DrawMeshWithCrossecHL(
  const TMesh& mesh,
  float crssec_x_01,
  float crssec_y_01,
  float crssec_z_01,
  float opacity,
  const EVec3f& cuboid)
{
  GlslShader& shader = GlslShader::GetCageMesh();
  shader.BindCageMesh(crssec_x_01, crssec_y_01, crssec_z_01, opacity, cuboid);
  mesh.Draw();
  shader.Unbind();
}



///////////////////////////////////////////////////////////////////////////////
//Bind / Pick ////////////////////////////////////////////////////////////////

void ModeInterface::BindAllVolumes()
{
  //bind volumes ---------------------------------------
  glActiveTextureARB(GL_TEXTURE0);
  ImageCore::m_vol.BindOgl();
  glActiveTextureARB(GL_TEXTURE2);
  ImageCore::m_vol_flg.BindOgl(false);
  glActiveTextureARB(GL_TEXTURE3);
  ImageCore::m_vol_mask.BindOgl(false);
  glActiveTextureARB(GL_TEXTURE4);
  FormVisParam_bindTfImg();
  glActiveTextureARB(GL_TEXTURE5);
  FormVisParam_bindPsuImg();
  glActiveTextureARB(GL_TEXTURE6);
  ImageCore::m_img_maskcolor.BindOgl(false);
}



CRSSEC_ID ModeInterface::PickCrssec(const EVec3f& ray_pos, const EVec3f& ray_dir, EVec3f& pos)
{
  return CrssecCore::PickCrssec(
    FormVisParam_bPlaneXY(),
    FormVisParam_bPlaneYZ(),
    FormVisParam_bPlaneZX(),
    true,
    ImageCore::GetCuboid(), ray_pos, ray_dir, pos);
}



CRSSEC_ID ModeInterface::PickCrssec(
  const CRSSEC_ID trgt_id,
  const EVec3f& ray_pos,
  const EVec3f& ray_dir,
  EVec3f& pos)
{
  const EVec3f cuboid = ImageCore::GetCuboid();

  bool b_xy = false, b_yz = false, b_zx = false;
  if      (trgt_id == CRSSEC_XY) b_xy = true;
  else if (trgt_id == CRSSEC_YZ) b_yz = true;
  else if (trgt_id == CRSSEC_ZX) b_zx = true;
  else return CRSSEC_NON;

  return CrssecCore::PickCrssec(b_xy, b_yz, b_zx, false, cuboid, ray_pos, ray_dir, pos);
}



// 断面をピックできたら断面を動かして true を返す
// できなかったらカメラをズームして false を返す
bool ModeInterface::WheelingCrssecOrZoom(const EVec2i& p, short z_delta, OglForCLI* ogl)
{
  EVec3f ray_pos, ray_dir, pos;
  ogl->GetCursorRay(p, ray_pos, ray_dir);
  CRSSEC_ID id = PickCrssec(ray_pos, ray_dir, pos);

  if (id != CRSSEC_NON)
  {
    CrssecCore::MoveCrssec(
      ImageCore::GetResolution(),
      ImageCore::GetPitch(), id, z_delta);
  }
  else
  {
    ogl->ZoomCamera(z_delta * 0.1f);
  }
  return id != CRSSEC_NON;
}



// 制御点の半径（今はピッチの2倍。ゆくゆくは FormVisParam で倍率を変えられるようにする）
float ModeInterface::GetCpRadius()
{
  return ImageCore::GetPitch()[0] * 2.0f;
}



///////////////////////////////////////////////////////////////////////////////
//Object manipulation by mouse drag ///////////////////////////////////////////

// マウスのドラッグ量から、カメラから見た物体の回転を計算する
EMat3f ModeInterface::CalcObjectRotationMatrixByMouseDrag(
  OglForCLI* ogl,
  int cursor_dx, //mouse move distance
  int cursor_dy, //mouse move distance
  float coef
)
{
  EVec3f cam_pos = ogl->GetCamPos();
  EVec3f cam_cnt = ogl->GetCamCenter();
  EVec3f cam_up = ogl->GetCamUp();
  EVec3f xdir = (cam_cnt - cam_pos).cross(cam_up);
  xdir.normalize();

  float dx = coef * cursor_dx;
  float dy = coef * cursor_dy;
  EMat3f R1(Eigen::AngleAxisf(dy, xdir));
  EMat3f R2(Eigen::AngleAxisf(dx, cam_up));
  return R1 * R2;
}



// マウスのドラッグ量から、画面の右・上方向への平行移動を計算する
EVec3f ModeInterface::CalcObjectTransVectorByMouseDrag(
  OglForCLI* ogl,
  int cursor_dx, //mouse move distance
  int cursor_dy, //mouse move distance
  float coef
)
{
  EVec3f cam_pos = ogl->GetCamPos();
  EVec3f cam_cnt = ogl->GetCamCenter();
  EVec3f cam_up = ogl->GetCamUp();
  EVec3f xdir = (cam_cnt - cam_pos).cross(cam_up);
  xdir.normalize();

  float dx = coef * cursor_dx;
  float dy = -coef * cursor_dy;
  return dx * xdir + dy * cam_up;
}
