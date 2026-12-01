#ifndef COMMON_THANDLE_H_
#define COMMON_THANDLE_H_
#pragma unmanaged

//3rd party (glew)
#include "gl/glew.h"
#include <gl/gl.h>
#include <gl/glu.h>

//COMMON
#include "tmath.h"
#include "tmesh.h"
#include "tcolor.h"

enum ORTHO_HANDLE_ID
{
  OHDL_NON,
  OHDL_X,
  OHDL_Y,
  OHDL_Z,
  OHDL_XY,
  OHDL_YZ,
  OHDL_ZX
};



// 移動ハンドルの矢印1本（gc を中心に dir 方向へ、軸の円柱と先端の円錐）
inline void DrawHandleArrow(
    const EVec3f& gc,
    const EVec3f& dir,
    const float   length,
    const float   radius,
    const float*  color)
{
  const float  cyl_len = length * 0.8f;
  const EVec3f p0 = gc - cyl_len * dir;
  const EVec3f p1 = gc + cyl_len * dir;
  const EVec3f p2 = gc + length  * dir;
  TMesh::DrawCylinderFlat(p0, p1, radius       , color, color, C_WHITE, C_SHIN64);
  TMesh::DrawConeFlat    (p1, p2, radius * 1.5f, color, color, C_WHITE, C_SHIN64);
}



//handle for translation
inline void DrawHandleOrthoArrows(
    const EVec3f& gc,
    const double length,
    const double radius,
    const float* color_x = C_RED,
    const float* color_y = C_GREEN,
    const float* color_z = C_BLUE)
{
  glEnable(GL_LIGHTING);
  DrawHandleArrow(gc, EVec3f(1, 0, 0), (float)length, (float)radius, color_x);
  DrawHandleArrow(gc, EVec3f(0, 1, 0), (float)length, (float)radius, color_y);
  DrawHandleArrow(gc, EVec3f(0, 0, 1), (float)length, (float)radius, color_z);
}



//handle for rotation
inline void DrawHandleOrthoCircles(
    const EVec3f& gc,
    const double radius)
{
  glDisable(GL_LIGHTING);
  glLineWidth(5);

  glPushMatrix();
  glTranslated((double)gc[0], (double)gc[1], (double)gc[2]);

  const int RES = 50;
  const double step = 2 * M_PI / (RES-1);
  const double r = radius;

  glBegin(GL_LINE_STRIP);
  glColor3d(1, 0, 0);
  for (int i = 0; i < RES; ++i)
    glVertex3d( r*cos(step * i), r* sin(step * i), 0);
  glEnd();

  glBegin(GL_LINE_STRIP);
  glColor3d(0, 1, 0);
  for (int i = 0; i < RES; ++i)
    glVertex3d( 0, r*cos(step * i), r* sin(step * i));
  glEnd();

  glBegin(GL_LINE_STRIP);
  glColor3d(0, 0, 1);
  for (int i = 0; i < RES; ++i)
    glVertex3d( r* sin(step * i), 0, r*cos(step * i));
  glEnd();

  glPopMatrix();
}



// 拡大縮小ハンドルの腕1本（gc を中心に dir 方向へ、軸の円柱と先端の立方体）
inline void DrawHandleCubeArm(
    const EVec3f& gc,
    const EVec3f& dir,
    const float   length,
    const float   radius,
    const float*  color)
{
  const EVec3f p0 = gc - length * dir;
  const EVec3f p1 = gc + length * dir;
  TMesh::DrawCylinderFlat(p0, p1, radius, color, color, C_WHITE, C_SHIN64);
  TMesh::DrawCubeFlat(p1, radius * 1.5f, color, color, C_WHITE, C_SHIN64);
}



//for scaling handle
inline void DrawHandleOrthoCubes(
    const EVec3f& gc,
    const double length,
    const double radius,
    const float* color_x = C_RED,
    const float* color_y = C_GREEN,
    const float* color_z = C_BLUE)
{
  glEnable(GL_LIGHTING);
  DrawHandleCubeArm(gc, EVec3f(1, 0, 0), (float)length, (float)radius, color_x);
  DrawHandleCubeArm(gc, EVec3f(0, 1, 0), (float)length, (float)radius, color_y);
  DrawHandleCubeArm(gc, EVec3f(0, 0, 1), (float)length, (float)radius, color_z);
}



inline ORTHO_HANDLE_ID PickHandleOrthoArrows(
    const EVec3f& ray_pos,
    const EVec3f& ray_dir,
    const EVec3f& center,
    const float   length,
    const float   radius)
{
  EVec3f line_x0(center[0] - length, center[1], center[2]);
  EVec3f line_x1(center[0] + length, center[1], center[2]);
  EVec3f line_y0(center[0], center[1] - length, center[2]);
  EVec3f line_y1(center[0], center[1] + length, center[2]);
  EVec3f line_z0(center[0], center[1], center[2] - length);
  EVec3f line_z1(center[0], center[1], center[2] + length);

  float dx,dy,dz;
  EVec3f px,py,pz;
  std::tie(dx,px) = DistRayAndLineSegm(ray_pos, ray_dir, line_x0, line_x1 );
  std::tie(dy,py) = DistRayAndLineSegm(ray_pos, ray_dir, line_y0, line_y1 );
  std::tie(dz,pz) = DistRayAndLineSegm(ray_pos, ray_dir, line_z0, line_z1 );

  int min_idx = -1;
  float min_dist = FLT_MAX;

  if ( dx < radius ) {
    min_idx = 0;
    min_dist = Dist(ray_pos, px);
  }

  if ( dy < radius && Dist(ray_pos, py) < min_dist ) {
    min_idx = 1;
    min_dist = Dist(ray_pos, py);
  }

  if ( dz < radius && Dist(ray_pos, pz) < min_dist) {
    min_idx = 2;
    min_dist = Dist(ray_pos, pz);
  }

  return min_idx == 0 ? OHDL_X :
         min_idx == 1 ? OHDL_Y :
         min_idx == 2 ? OHDL_Z : OHDL_NON;
}



inline ORTHO_HANDLE_ID PickHandleOrthoCircles(
    const EVec3f& ray_pos,
    const EVec3f& ray_dir,
    const EVec3f& center,
    const float   length,
    const float   radius)
{
  //x (yz平面)

  const int   RES  = 50;
  const float step = (float)(2 * M_PI / RES);

  float min_dist = FLT_MAX;
  int   min_idx  = -1;

  float d;
  EVec3f p;
  EVec3f p0, p1;

  //xy平面
  for (int i = 0; i < RES; ++i)
  {
    p0 = EVec3f( length*cos(step * (i-1)), length* sin(step * (i-1)), 0) + center;
    p1 = EVec3f( length*cos(step * i    ), length* sin(step * i    ), 0) + center;

    std::tie(d,p) = DistRayAndLineSegm(ray_pos, ray_dir, p0, p1);
    if ( d < radius && Dist(p, ray_pos) < min_dist ) {
      min_dist = Dist(p, ray_pos);
      min_idx = 0;
    }
  }

  //yz平面
  for (int i = 0; i < RES; ++i)
  {
    p0 = EVec3f( 0, length*cos(step * (i-1)), length* sin(step * (i-1)) ) + center;
    p1 = EVec3f( 0, length*cos(step * i    ), length* sin(step * i    ) ) + center;

    std::tie(d,p) = DistRayAndLineSegm(ray_pos, ray_dir, p0, p1);
    if ( d < radius && Dist(p, ray_pos) < min_dist ) {
      min_dist = Dist(p, ray_pos);
      min_idx = 1;
    }
  }

  //zx平面
  for (int i = 0; i < RES; ++i)
  {
    p0 = EVec3f( length* sin(step * (i-1)), 0, length*cos(step * (i-1)) ) + center;
    p1 = EVec3f( length* sin(step * i    ), 0, length*cos(step * i    ) ) + center;

    std::tie(d,p) = DistRayAndLineSegm(ray_pos, ray_dir, p0, p1);
    if ( d < radius && Dist(p, ray_pos) < min_dist ) {
      min_dist = Dist(p, ray_pos);
      min_idx = 2;
    }
  }

  return min_idx == 0 ? OHDL_XY :
         min_idx == 1 ? OHDL_YZ :
         min_idx == 2 ? OHDL_ZX : OHDL_NON;
}



inline void DrawHandle(
    const EVec3f& center,
    const float  length,
    const float  width,
    int trans_rot_scale) //0:trans 1:rot 2:scale
{
  if (trans_rot_scale == 0)
    DrawHandleOrthoArrows (center, length, width);
  if (trans_rot_scale == 1)
    DrawHandleOrthoCircles(center, length);
  if (trans_rot_scale == 2)
    DrawHandleOrthoCubes  (center, length, width);
}



inline ORTHO_HANDLE_ID PickHandle(
    const EVec3f& center,
    const float   length,
    const float   width,
  const EVec3f& ray_pos,
  const EVec3f& ray_dir,
    const int trans_rot_scale) //0:trans 1:rot 2:scale
{
  if (trans_rot_scale == 0)
    return PickHandleOrthoArrows (ray_pos, ray_dir, center, length, width);
  else if (trans_rot_scale == 1)
    return PickHandleOrthoCircles(ray_pos, ray_dir, center, length, width);
  else if (trans_rot_scale == 2)
    return PickHandleOrthoArrows (ray_pos, ray_dir, center, length, width);
  return OHDL_NON;
}


#endif
