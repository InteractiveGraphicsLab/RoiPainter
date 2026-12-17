#pragma unmanaged
#include "ModeInterface.h"

#include "GlslShader.h"
#include "ImageCore.h"
#include "CrssecCore.h"
#include "tmesh.h"

#pragma managed
#include "FormVisParam.h"
#pragma unmanaged

using namespace RoiPainter3D;



void ModeInterface::BindAllVolumes()
{
  //bind volumes ---------------------------------------
  const bool image_interpolation = FormVisParam_doInterpolation();
  glActiveTextureARB(GL_TEXTURE0);
  ImageCore::GetInst()->m_vol.BindOgl(image_interpolation);
  glActiveTextureARB(GL_TEXTURE1);
  ImageCore::GetInst()->m_vol_gm.BindOgl(image_interpolation);
  glActiveTextureARB(GL_TEXTURE2);
  ImageCore::GetInst()->m_vol_flag.BindOgl(false);
  glActiveTextureARB(GL_TEXTURE3);
  ImageCore::GetInst()->m_vol_mask.BindOgl(false);
  glActiveTextureARB(GL_TEXTURE4);
  FormVisParam_bindTfImg();
  glActiveTextureARB(GL_TEXTURE5);
  FormVisParam_bindPsuImg();
  glActiveTextureARB(GL_TEXTURE6);
  ImageCore::GetInst()->m_img_maskcolor.BindOgl(false);
}



///////////////////////////////////////////////////////////
//draw cross sections

static void DrawCrossSections(GlslShaderCrsSec &shader)
{
  const EVec3f cuboid = ImageCore::GetInst()->GetCuboid();
  const EVec3i reso = ImageCore::GetInst()->GetResolution();

  glColor3d(1, 1, 1);
  shader.Bind(0, 1, 2, 3, 6, reso, false, !IsSpaceKeyOn());
  const bool b_xy = FormVisParam_bPlaneXY();
  const bool b_yz = FormVisParam_bPlaneYZ();
  const bool b_zx = FormVisParam_bPlaneZX();
  CrssecCore::DrawCrssec(b_xy, b_yz, b_zx, cuboid);
  shader.Unbind();
}



void ModeInterface::DrawCrsSec_Standard()
{
  static GlslShaderCrsSec shader("shader/crssecVtx.glsl", "shader/crssecFlg.glsl");
  DrawCrossSections(shader);
}



void ModeInterface::DrawCrsSec_Segmentation()
{
  static GlslShaderCrsSec shader("shader/crssecVtx.glsl", "shader/crssecFlg_Seg.glsl");
  DrawCrossSections(shader);
}



void ModeInterface::DrawCrsSec_Mask()
{
  static GlslShaderCrsSec shader("shader/crssecVtx.glsl", "shader/crssecFlg_Msk.glsl");
  DrawCrossSections(shader);
}



void ModeInterface::DrawCrsSec_LocalRegionGrow()
{
  //255 --> Red, 2 --> Blue
  static GlslShaderCrsSec shader("shader/crssecVtx.glsl", "shader/crssecFlg_LRG.glsl");
  DrawCrossSections(shader);
}



void ModeInterface::DrawSuface_Segmenation(const TMesh& mesh)
{
  static GlslShaderCrsSec shader("shader/crssecVtx.glsl", "shader/crssecFlg_Seg.glsl");
  const EVec3f cuboid = ImageCore::GetInst()->GetCuboid();
  const EVec3i reso   = ImageCore::GetInst()->GetResolution();

  glColor3d(1, 1, 1);
  shader.Bind(0, 1, 2, 3, 6, reso, false, !IsSpaceKeyOn());
  mesh.Draw();
  shader.Unbind();
}



///////////////////////////////////////////////////////////
//draw volume by slicing

static void DrawVolume(
  GlslShaderVolume &shader,
  const EVec3f& cam_pos,
  const EVec3f& cam_cnt,
  bool b_coarse_render)
{
  const EVec3f cuboid = ImageCore::GetInst()->GetCuboid();
  const EVec3i reso = ImageCore::GetInst()->GetResolution();

  const bool  b_pse = FormVisParam_bDoPseudo();
  const float alpha = FormVisParam_getAlpha();
  const bool  b_roi = FormVisParam_GetOtherROI();
  const int   n_slice = (int)((b_coarse_render ? ONMOVE_SLICE_RATE : 1.0) * FormVisParam_getSliceNum());

  glDisable(GL_DEPTH_TEST);
  glEnable(GL_BLEND);
  shader.Bind(0, 1, 2, 3, 4, 5, 6, alpha, reso, cam_pos, b_pse, b_roi, !IsSpaceKeyOn(), true);
  DrawCuboidSlices(n_slice, cam_pos, cam_cnt, cuboid);
  shader.Unbind();
  glDisable(GL_BLEND);
  glEnable(GL_DEPTH_TEST);
}



void ModeInterface::DrawVolume_Standard(
  const EVec3f& cam_pos,
  const EVec3f& cam_cnt,
  bool b_coarse_render)
{
  static GlslShaderVolume shader("shader/volVtx.glsl", "shader/volFlg.glsl");
  DrawVolume(shader, cam_pos, cam_cnt, b_coarse_render);
}



void ModeInterface::DrawVolume_Segmentation(
  const EVec3f& cam_pos,
  const EVec3f& cam_cnt,
  bool b_coarse_render)
{
  static GlslShaderVolume shader("shader/volVtx.glsl", "shader/volFlg_Seg.glsl");
  DrawVolume(shader, cam_pos, cam_cnt, b_coarse_render);
}



void ModeInterface::DrawVolume_Mask(
    const EVec3f& cam_pos,
    const EVec3f& cam_cnt,
    bool b_coarse_render)
{
  static GlslShaderVolume shader("shader/volVtx.glsl", "shader/volFlg_Msk.glsl");
  DrawVolume(shader, cam_pos, cam_cnt, b_coarse_render);
}



void ModeInterface::DrawVolume_LocalRegionGrow(
  const EVec3f& cam_pos,
  const EVec3f& cam_cnt,
  bool b_coarse_render)
{
  //255 --> Red, 2 --> Blue
  static GlslShaderVolume shader("shader/volVtx.glsl", "shader/volFlg_LRG.glsl");
  DrawVolume(shader, cam_pos, cam_cnt, b_coarse_render);
}



CRSSEC_ID ModeInterface::PickCrsSec(const CRSSEC_ID trgt_id, const EVec3f& ray_pos, const EVec3f& ray_dir, EVec3f* pos)
{
  const EVec3f cuboid = ImageCore::GetInst()->GetCuboid();
  const EVec3i reso = ImageCore::GetInst()->GetResolution();
  const EVec3f pitch = ImageCore::GetInst()->GetPitch();

  if (trgt_id == CRSSEC_XY) return CrssecCore::PickCrssec(true, false, false, false, cuboid, ray_pos, ray_dir, *pos);
  if (trgt_id == CRSSEC_YZ) return CrssecCore::PickCrssec(false, true, false, false, cuboid, ray_pos, ray_dir, *pos);
  if (trgt_id == CRSSEC_ZX) return CrssecCore::PickCrssec(false, false, true, false, cuboid, ray_pos, ray_dir, *pos);
  if (trgt_id == CRSSEC_CURVE) return CrssecCore::PickCrssec(false, false, false, true, cuboid, ray_pos, ray_dir, *pos);
  return CRSSEC_NON;
}



CRSSEC_ID ModeInterface::PickCrssec(const EVec3f& ray_pos, const EVec3f& ray_dir, EVec3f* pos)
{
  const EVec3f cuboid = ImageCore::GetInst()->GetCuboid();
  const EVec3i reso = ImageCore::GetInst()->GetResolution();
  const EVec3f pitch = ImageCore::GetInst()->GetPitch();
  const bool   b_xy = FormVisParam_bPlaneXY();
  const bool   b_yz = FormVisParam_bPlaneYZ();
  const bool   b_zx = FormVisParam_bPlaneZX();
  return CrssecCore::PickCrssec(b_xy, b_yz, b_zx, true, cuboid, ray_pos, ray_dir, *pos);
}



CRSSEC_ID ModeInterface::PickCrsSec(const EVec3f& ray_pos, const EVec3f& ray_dir, EVec3f* pos, const bool b_xy, const bool b_yz, const bool b_zx)
{
  const EVec3f cuboid = ImageCore::GetInst()->GetCuboid();
  const EVec3i reso = ImageCore::GetInst()->GetResolution();
  const EVec3f pitch = ImageCore::GetInst()->GetPitch();
  return CrssecCore::PickCrssec(b_xy, b_yz, b_zx, true, cuboid, ray_pos, ray_dir, *pos);
}



//pickingに成功したら そのcross sectionを動かして trueを返す
//失敗したらfalseを返す
bool ModeInterface::WheelingCrssec(const EVec2i& p, short z_delta, OglForCLI* ogl)
{
  EVec3f ray_pos, ray_dir, pos;
  ogl->GetCursorRay(p, ray_pos, ray_dir);
  CRSSEC_ID id = PickCrssec(ray_pos, ray_dir, &pos);

  EVec3i reso = ImageCore::GetInst()->GetResolution();
  EVec3f pitch = ImageCore::GetInst()->GetPitch();

  if (id != CRSSEC_NON) CrssecCore::MoveCrssec(reso, pitch, id, (IsAltKeyOn()) ? 3 * z_delta : z_delta);
  return id != CRSSEC_NON;
}
