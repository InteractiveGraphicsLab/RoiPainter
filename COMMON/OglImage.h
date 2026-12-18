#ifndef COMMON_OGLIMAGE_H_
#define COMMON_OGLIMAGE_H_
#pragma unmanaged

//3rdparty/glew
#include "gl/glew.h"
#include <gl/glu.h>

//stl
#include <algorithm>
#include <cstring>

//COMMON
#include "tmath.h"
#include "tvolumeutil.h"



// single channel volume image
// Note oglBindについて
//   - bindのタイミングで bUpdated == trueなら unbindする
//   - unbindを忘れるとGRAMでleakするので注意
class OglImage3D
{
private:
  GLuint   m_name_gpu;
  EVec3i   m_resolution;
  bool     m_is_updated;
  GLubyte* m_volume;

public:
  ~OglImage3D()
  {
    delete[] m_volume;
  }

  OglImage3D()
    : m_name_gpu(0), m_resolution(0, 0, 0), m_is_updated(true), m_volume(nullptr)
  {
  }

  // GPU のテクスチャは共有しない（コピー先は BindOgl のときに自分で作る）
  OglImage3D(const OglImage3D& src)
    : m_name_gpu(0), m_resolution(0, 0, 0), m_is_updated(true), m_volume(nullptr)
  {
    Set(src);
  }

  OglImage3D& operator=(const OglImage3D& src)
  {
    Set(src);
    return *this;
  }

private:
  void Set(const OglImage3D& src);

public:
  void Allocate(const int W, const int H, const int D)
  {
    delete[] m_volume;
    m_resolution = EVec3i(W, H, D);
    m_volume     = new GLubyte[m_resolution[0] * m_resolution[1] * m_resolution[2]];
    m_is_updated = true;
  }

  void Allocate(const EVec3i reso)
  {
    Allocate(reso[0], reso[1], reso[2]);
  }

  // wglMakeCurrent 済みであること
  void BindOgl(bool b_interpolate = true);

  // should be allocated & the size of v is same as m_resolution
  template<class T>
  void SetValue(const T* v, const T min_v, const T max_v)
  {
    if (m_volume == nullptr) return;

    float range = (float)(max_v - min_v);
    if (range == 0) range = 1;  // max == min のときの 0 割りを防ぐ
    float rate = 255.0f / range;
    int N = m_resolution[0] * m_resolution[1] * m_resolution[2];

#pragma omp parallel for
    for (int i = 0; i < N; ++i)
      m_volume[i] = (byte)std::max(0.f, std::min(255.f, (v[i] - min_v) * rate));

    m_is_updated = true;
  }

  void SetValue(byte* v)
  {
    if (m_volume == nullptr) return;
    const int N = m_resolution[0] * m_resolution[1] * m_resolution[2];
    memcpy(m_volume, v, sizeof(byte) * N);
    m_is_updated = true;
  }

  void SetAllZero()
  {
    const int N = m_resolution[0] * m_resolution[1] * m_resolution[2];
    memset(m_volume, 0, sizeof(GLubyte) * N);
    m_is_updated = true;
  }

  GLubyte& operator[](int i)       { return m_volume[i]; }
  GLubyte  operator[](int i) const { return m_volume[i]; }

  void SetUpdated() { m_is_updated = true; }

  int GetW() const { return m_resolution[0]; }
  int GetH() const { return m_resolution[1]; }
  int GetD() const { return m_resolution[2]; }
  GLubyte*       GetVolumePtr()       { return m_volume; }
  const GLubyte* GetVolumePtr() const { return m_volume; }

  void FlipInZ()
  {
    FlipVolumeInZ<GLubyte>(m_resolution, m_volume);
  }

  // フラグのボリューム専用（0:never change, 1:background, 255:foreground）
  // 前景（255）を6近傍で1層削る
  void Erode()
  {
    Erode3D(m_resolution, m_volume);
    m_is_updated = true;
  }

  // フラグのボリューム専用（0:never change, 1:background, 255:foreground）
  // 前景（255）を6近傍で1層広げる
  void Dilate()
  {
    Dilate3D(m_resolution, m_volume);
    m_is_updated = true;
  }

  // フラグのボリューム専用（0:background, 255:foreground）
  // 外側とつながっていない背景（穴）を前景で埋める
  void FillHole()
  {
    FillHole3D(m_resolution, m_volume);
    m_is_updated = true;
  }

private:
  // wglMakeCurrent 済みであること
  void UnbindOgl()
  {
    if (m_name_gpu != 0 && glIsTexture(m_name_gpu))
      glDeleteTextures(1, &m_name_gpu);
    m_name_gpu = 0;
  }
};



// RGBA の 2D 画像（画素 (x, y) の RGBA は [4 * (x + y * W) + 0..3]）
class OglImage2D
{
private:
  GLubyte* m_image;
  GLuint   m_name_gpu;
  EVec2i   m_resolution;
  bool     m_is_updated;

public:
  ~OglImage2D()
  {
    delete[] m_image;
  }

  OglImage2D()
    : m_image(nullptr), m_name_gpu(0), m_resolution(0, 0), m_is_updated(true)
  {
  }

  // コピーは使っていないので禁止する
  OglImage2D(const OglImage2D& src) = delete;
  OglImage2D& operator=(const OglImage2D& src) = delete;

  void Allocate(const int W, const int H)
  {
    delete[] m_image;
    m_resolution << W, H;
    m_image = new GLubyte[m_resolution[0] * m_resolution[1] * 4];
    m_is_updated = true;
  }

  // bmp/png/tif/jpeg (only 24 bit color image) are supported
  // 画像左上が原点となるので、OpenGL利用の際はflipする
  bool Allocate(const char* fname);
  bool SaveAs(const char* fname);

  // wglMakeCurrent 済みであること
  void BindOgl(bool b_interpolate = true);

  void FlipInY();

  void SetIntensity(const int x, const int y, byte c);

  GLubyte& operator[](int i) { return m_image[i]; }

  int GetW() const { return m_resolution[0]; }
  int GetH() const { return m_resolution[1]; }

private:
  // wglMakeCurrent 済みであること
  void UnbindOgl()
  {
    if (m_name_gpu != 0 && glIsTexture(m_name_gpu)) glDeleteTextures(1, &m_name_gpu);
    m_name_gpu = 0;
  }
};



// RGBA の 1D 画像（伝達関数・疑似カラー・マスクの色の表として使う）
class OglImage1D
{
private:
  GLubyte* m_image;
  GLuint   m_name_gpu;
  int      m_resolution;
  bool     m_is_updated;

public:
  ~OglImage1D()
  {
    delete[] m_image;
  }

  OglImage1D()
    : m_image(nullptr), m_name_gpu(0), m_resolution(0), m_is_updated(true)
  {
  }

  // コピーは使っていないので禁止する
  OglImage1D(const OglImage1D& src) = delete;
  OglImage1D& operator=(const OglImage1D& src) = delete;

  void Allocate(const int N)
  {
    delete[] m_image;
    m_resolution = N;
    m_image = new GLubyte[m_resolution * 4];
    m_is_updated = true;
  }

  void Allocate(const char* fname);

  // 疑似カラーの表（turbo：暗い青→青→シアン→緑→黄→赤→暗い赤）を N 段階で作る
  void AllocatePseudoColorImg(const int N);

  // wglMakeCurrent 済みであること
  void BindOgl(bool b_interpolate = true);

  void SetZero();
  void SetUpdated() { m_is_updated = true; }

  GLubyte& operator[](int i) { return m_image[i]; }

  int GetResolution() const { return m_resolution; }

private:
  // wglMakeCurrent 済みであること
  void UnbindOgl()
  {
    if (m_name_gpu != 0 && glIsTexture(m_name_gpu)) glDeleteTextures(1, &m_name_gpu);
    m_name_gpu = 0;
  }
};



// 2D 画像の束（1スライス1ファイル、bmp/tif など）を読み、short のボリュームとして返す
// 各画素の値は RGB の平均。ピッチは (1,1,1)
bool LoadImageSlices(
  const std::vector<std::string>& fnames,
  EVec3i& reso,
  EVec3f& pitch,
  short*& vol);

// 連番のファイル名を num 個作る（base + 4桁の0埋めの番号 + suffix）
// 例：GenSerialFileNames(3, "slice", ".bmp") → slice0000.bmp, slice0001.bmp, slice0002.bmp
std::vector<std::string> GenSerialFileNames(
  const int num,
  const std::string& base,
  const std::string& suffix);



// 視線方向のインディケータ
// 画面左下に、A/R/P/L/T/B の面を持つ立方体を描く
// テクスチャは各面を 4x3 に並べた画像（面の並びは OglImage.cpp の表を参照）
class OglForCLI;

class ViewIndicator
{
private:
  OglImage2D m_texture;

public:
  ViewIndicator(const char* texture_fname);

  // wglMakeCurrent 済みであること
  void Draw(
      int screen_width,
      int screen_height,
      const EVec3f& camera_pos,
      const EVec3f& camera_center,
      const EVec3f& camera_ydir);

  // カーソル位置にある面を返す 0:なし, 1:A, 2:R, 3:P, 4:L, 5:T, 6:B
  int Pick(
      const OglForCLI& ogl,
      int screen_width,
      int screen_height,
      const EVec3f& camera_pos,
      const EVec3f& camera_center,
      const EVec3f& camera_ydir,
      const EVec2i& cursor_pos);
};



#endif
