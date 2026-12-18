#ifndef COMMON_GLSLSHADER_H_
#define COMMON_GLSLSHADER_H_
#pragma unmanaged

//------------------------------------
//GLSL シェーダを管理するクラス
//  シェーダのソースは GlslShader.cpp に埋め込んである
//  インスタンスは Get…() で取り出して使う（シェーダは最初の Bind のときにコンパイルする）
//    断面          : GetCrsSec…()  -> BindCrsSec()
//    ボリューム    : GetVolume…()  -> BindVolume()（その後に DrawCuboidSlices で描く）
//    ケージメッシュ: GetCageMesh() -> BindCageMesh()（4D。断面の近くを帯で強調する）
//  Get…() と Bind…() の組み合わせを間違えても、エラーにはならず表示がおかしくなるだけなので注意
//
//date : 2017/07/07
//written by Takashi Ijiri, Tomofumi Naritra
//modified 2019/02/27, 2019/12/18, 2022/05/17, 2026/12/17
//-------------------------------------

#include "gl/glew.h"
#include <gl/gl.h>
#include <gl/glu.h>
#include "tmath.h"
#include <string>



class GlslShader
{
  const char* m_vtx_src;   //頂点シェーダのソース
  const char* m_frg_src;   //フラグメントシェーダのソース
  const char* m_name;      //ログに出す名前
  GLuint m_gl_program;
  bool   m_b_initialized;

  // インスタンスは Get…() からしか作らない
  GlslShader(const char* vtx_src, const char* frg_src, const char* name);
  GlslShader(const GlslShader&) = delete;

  // 初めてならコンパイルしてから、プログラムを有効にする（uniform は送らない）
  void BindProgram();

public:
  ~GlslShader() {}

  // 断面用（crssecFlg*）
  void BindCrsSec
  (
    int UnitID_vol ,//3D volume
    int UnitID_gMag,//3D gradient magnitude
    int UnitID_flg ,//3D flag
    int UnitID_mask,//3D mask id
    int UnitID_mskC,//1D mask color
    EVec3i reso,
    bool   gMag,    //draw gradient magnitude (u_gMag)
    bool   doHL     //highlight (u_doHL)
  );

  // ボリューム用（volFlg*）
  // b_vis_other_rois・b_highlight・b_use_gmag は、使うシェーダが持っているものだけが効く
  void BindVolume
  (
    int UnitID_vol ,//3D volume
    int UnitID_gMag,//3D gradient magnitude
    int UnitID_flg ,//3D flag (0:other, 1~254:depends on mode, 255:fore)
    int UnitID_mask,//3D mask id
    int UnitID_tf  ,//1D transfer function
    int UnitID_psu ,//1D pseudo color
    int UnitID_mskC,//1D mask color tf
    float  alpha,
    EVec3i reso,
    EVec3f camPos,
    bool   doPseudo,         //do use pseudo color
    bool   b_vis_other_rois, //visualize other rois (u_doOtherROIs)
    bool   b_highlight,      //highlight foreground (u_doHL)
    bool   b_use_gmag        //use gradient magnitude for opacity (u_useGMag)
  );

  // ケージメッシュ用（cagemesh*）
  // 断面の位置は [0,1] で渡す（その断面の帯を描かないときは -1）
  void BindCageMesh
  (
    float crssec_x_01,
    float crssec_y_01,
    float crssec_z_01,
    float opacity,
    const EVec3f& cuboid
  );

  void Unbind()
  {
    glUseProgram(0);
  }

  // 断面用
  static GlslShader& GetCrsSecNormal();
  static GlslShader& GetCrsSecSeg();
  static GlslShader& GetCrsSecMask();
  static GlslShader& GetCrsSecLRG();

  // ボリューム用
  static GlslShader& GetVolumeNormal();
  static GlslShader& GetVolumeSeg();
  static GlslShader& GetVolumeMask();
  static GlslShader& GetVolumeLRG();

  // ケージメッシュ用
  static GlslShader& GetCageMesh();
};



// ボリュームレンダリング用に、直方体 [0, cuboid] を視線に垂直な num_slice 枚の多角形で切って、
// 奥から順に描く。テクスチャ座標は pos / cuboid（[0,1]^3）
// 呼ぶ前に GlslShader::BindVolume しておくこと
void DrawCuboidSlices(
    const int num_slice,
    const EVec3f& cam_pos,
    const EVec3f& cam_center,
    const EVec3f& cuboid);

#endif
