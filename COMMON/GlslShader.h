#ifndef COMMON_GLSLSHADER_H_
#define COMMON_GLSLSHADER_H_
#pragma unmanaged

//------------------------------------
//GLSL シェーダを管理するクラス群
//  GlslShaderVolume      : ボリュームレンダリング（Bind の後に DrawCuboidSlices で描く）
//  GlslShaderVolumePolar : 極座標で範囲を限定したボリュームレンダリング
//  GlslShaderCrsSec      : 断面の描画
//シェーダは最初の Bind のときに読み込んでコンパイルする
//
//date : 2017/07/07
//written by Takashi Ijiri, Tomofumi Naritra
//modified 2019/02/27, 2019/12/18, 2022/05/17
//-------------------------------------

#include "gl/glew.h"
#include <gl/gl.h>
#include <gl/glu.h>
#include "tmath.h"
#include <string>


class GlslShaderVolume
{
  const std::string m_vtxshader_fname;
  const std::string m_frgshader_fname;
  GLuint m_gl_program;
  bool   m_b_initialized;

public:
  GlslShaderVolume(std::string vtxFname, std::string frgFname) :
    m_vtxshader_fname(vtxFname), m_frgshader_fname(frgFname)
  {
    m_b_initialized = false;
  }
  ~GlslShaderVolume() {}

  // b_vis_other_rois・b_highlight・b_use_gmag は、使うシェーダ（GLSL）が持っているものだけが効く
  void Bind
  (
    int UnitID_vol ,//3D volume
    int UnitID_gMag,//3D gradient magnitude
    int UnitID_flg ,//3D flag (0:other, 1~254:depends on mode, 255:fore)
    int UnitID_mask,//3D mask id
    int UnitID_tf  ,//1D transfer function
    int UnitID_psu ,//1D psuedo color
    int UnitID_mskC,//1D mask color tf
    float  alpha,
    EVec3i reso,
    EVec3f camPos,
    bool   doPsuedo,         //do use psuedo color
    bool   b_vis_other_rois, //visualize other rois (u_doOtherROIs)
    bool   b_highlight,      //highlight foreground (u_doHL)
    bool   b_use_gmag        //use gradient magnitude for opacity (u_useGMag)
  );

  void Unbind()
  {
    glUseProgram(0);
  }
};



class GlslShaderVolumePolar
{
  const std::string m_vtxshader_fname;
  const std::string m_frgshader_fname;
  GLuint m_gl_program;
  bool   m_b_initialized;

public:
  GlslShaderVolumePolar(std::string vtxFname, std::string frgFname) :
    m_vtxshader_fname(vtxFname), m_frgshader_fname(frgFname)
  {
    m_b_initialized = false;
  }
  ~GlslShaderVolumePolar() {}

  void Bind
  (
    int UnitID_vol ,//3D
    int UnitID_gMag,//3D
    int UnitID_flg ,//3D
    int UnitID_mask,//3D
    int UnitID_tf  ,//1D
    int UnitID_psu ,//1D
    int UnitID_mskC,//1D

    float  alpha, EVec3i reso, EVec3f camPos,
    EVec3f center, float  radi, float  minPhi, float maxPhi,
    bool   doPsuedo
  );

  void Unbind()
  {
    glUseProgram(0);
  }
};



class GlslShaderCrsSec
{
  const std::string m_vtxshader_fname;
  const std::string m_frgshader_fname;
  GLuint m_gl_program;
  bool   m_b_initialized;

public:
  GlslShaderCrsSec(std::string vtxFname, std::string frgFname) :
    m_vtxshader_fname(vtxFname), m_frgshader_fname(frgFname)
  {
    m_b_initialized = false;
  }
  ~GlslShaderCrsSec() {}

  void Bind
  (
    int UnitID_vol ,//3D
    int UnitID_gMag,//3D
    int UnitID_flg ,//3D
    int UnitID_mask,//3D
    int UnitID_mskC,//1D
    EVec3i reso,
    bool   gMag,
    bool   doHL
  );

  void Unbind()
  {
    glUseProgram(0);
  }
};



// 頂点シェーダとフラグメントシェーダのファイルを読み込み、コンパイル・リンクしてプログラムを作る
bool InitializeShader(
    const char* vtxFname,
    const char* frgFname,
    GLuint& gl_program);

// ボリュームレンダリング用に、直方体 [0, cuboid] を視線に垂直な num_slice 枚の多角形で切って、
// 奥から順に描く。テクスチャ座標は pos / cuboid（[0,1]^3）
// 呼ぶ前に GlslShaderVolume::Bind しておくこと
void DrawCuboidSlices(
    const int num_slice,
    const EVec3f& cam_pos,
    const EVec3f& cam_center,
    const EVec3f& cuboid);

#endif
