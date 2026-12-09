#pragma unmanaged
#include "ModeInterface.h"

#pragma managed
#include "../FormVisParam.h"
#pragma unmanaged

#include "OglForCLI.h"
#include "CrssecCore.h"
#include "ImageCore.h"
#include "GlslShader.h"

#define ONMOVE_SLICE_RATE 0.2

using namespace RoiPainter4D;




///////////////////////////////////////////////////////////////////////////////
//Draw Cross Sections//////////////////////////////////////////////////////////
static void DrawCrossSections(GlslShaderCrsSec &shader, bool do_hilight)
{
  glColor3d(1, 1, 1);
  shader.Bind(0, 1, 2, 3, 6, ImageCore::GetReso(), false, do_hilight);
  CrssecCore::DrawCrssec(formVisParam_bPlaneXY(),
                         formVisParam_bPlaneYZ(),
                         formVisParam_bPlaneZX(),
                         ImageCore::GetCuboid());
  shader.Unbind();
}


void ModeInterface::DrawCrossSectionsNormal()
{
  static GlslShaderCrsSec shader("shader/crssecVtx.glsl", 
                                 "shader/crssecFlg.glsl");
  DrawCrossSections(shader, false);
}

//Visualize mask color 
void ModeInterface::DrawCrossSectionsVisMask(bool do_hilight)
{
  static GlslShaderCrsSec shader("shader/crssecVtx.glsl", 
                                 "shader/crssecFlg_Msk.glsl");
  DrawCrossSections(shader, do_hilight);
}


//highlight foreground voxel (flg[i] = 255)
void ModeInterface::DrawCrossSectionsVisFore(bool do_hilight)
{
  static GlslShaderCrsSec shader("shader/crssecVtx.glsl", 
                                 "shader/crssecFlg_Seg.glsl");
  DrawCrossSections(shader, do_hilight);
}



///////////////////////////////////////////////////////////////////////////////
//Draw Volumes ////////////////////////////////////////////////////////////////


static void DrawVolumeSlices(
  const bool    is_manipulation,
  const bool    do_hilight,
  const EVec3f& cam_pos,
  const EVec3f& cam_cnt,
  GlslShaderVolume& shader
)
{
  bool  b_pseudo  = formVisParam_bDoPsued();
  float alpha     = formVisParam_getAlpha();
  int   num_slice = formVisParam_getSliceNum();
  if (is_manipulation) num_slice = (int) (num_slice * ONMOVE_SLICE_RATE);

  glDisable(GL_DEPTH_TEST);
  glEnable(GL_BLEND);

  shader.Bind(0, 1, 2, 3, 4, 5, 6, alpha, 
              ImageCore::GetReso(), 
              cam_pos, b_pseudo, false, !IsSpaceKeyOn());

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
  static GlslShaderVolume shader("shader/volVtx.glsl", "shader/volFlg.glsl");
  bool is_manip = (formVisParam_bOnManip() || m_bL || m_bR || m_bM) 
                && do_coarse_rend_onmanip;
  DrawVolumeSlices(is_manip, false, cam_pos, cam_cnt, shader);
}

void ModeInterface::DrawVolumeVisMask(
  bool do_hilight,
  const EVec3f& cam_pos,
  const EVec3f& cam_cnt,
  bool do_coarse_rend_onmanip)
{
  static GlslShaderVolume shader("shader/volVtx.glsl", "shader/volFlg_Msk.glsl");
  bool is_manip = (formVisParam_bOnManip() || m_bL || m_bR || m_bM)
                && do_coarse_rend_onmanip;
  DrawVolumeSlices(is_manip, do_hilight, cam_pos, cam_cnt, shader);
}

void ModeInterface::DrawVolumeVisFore(
  bool do_hilight,
  const EVec3f& cam_pos,
  const EVec3f& cam_cnt, 
  bool do_coarse_rend_onmanip)
{
  static GlslShaderVolume shader("shader/volVtx.glsl", "shader/volFlg_Seg.glsl");
  bool is_manip = (formVisParam_bOnManip() || m_bL || m_bR || m_bM)
                && do_coarse_rend_onmanip;
  DrawVolumeSlices(is_manip, do_hilight, cam_pos, cam_cnt, shader);
}




