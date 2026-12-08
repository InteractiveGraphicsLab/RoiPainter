#pragma unmanaged
#include "OglImage.h"
#include "timageloader.h"  // 中で #pragma managed に切り替わる
#pragma unmanaged



//------------------------------------------------------------------
// OglImage3D
//------------------------------------------------------------------
void OglImage3D::Set(const OglImage3D& src)
{
  if (this == &src) return;

  if (src.m_volume == nullptr)
  {
    delete[] m_volume;
    m_volume = nullptr;
    m_resolution = src.m_resolution;
  }
  else
  {
    Allocate(src.m_resolution);
    int N = m_resolution[0] * m_resolution[1] * m_resolution[2];
    memcpy(m_volume, src.m_volume, sizeof(GLubyte) * N);
  }
  m_is_updated = true;
}



//------------------------------------------------------------------
// OglImage2D
//------------------------------------------------------------------
bool OglImage2D::Allocate(const char* fname)
{
  UnbindOgl();  // GPU に古いテクスチャがあれば消す
  delete[] m_image;
  m_image = nullptr;
  m_is_updated = true;
  return LoadImage(fname, m_resolution[0], m_resolution[1], m_image);
}



bool OglImage2D::SaveAs(const char* fname)
{
  SaveImage(fname, m_resolution[0], m_resolution[1], m_image);
  return true;
}



void OglImage2D::SetIntensity(const int x, const int y, byte c)
{
  int i = 4 * (x + y * m_resolution[0]);
  m_image[i] = m_image[i + 1] = m_image[i + 2] = c;
}



void OglImage2D::FlipInY()
{
  const int W = m_resolution[0];
  const int H = m_resolution[1];
  byte* tmp = new byte[W * H * 4];
  for (int y = 0; y < H; ++y)
  {
    memcpy(&tmp[4 * (H - 1 - y) * W], &m_image[4 * y * W], sizeof(byte) * 4 * W);
  }
  memcpy(m_image, tmp, sizeof(byte) * W * H * 4);
  delete[] tmp;
  m_is_updated = true;
}



//------------------------------------------------------------------
// OglImage1D
//------------------------------------------------------------------
void OglImage1D::SetZero()
{
  m_is_updated = true;
  memset(m_image, 0, sizeof(byte) * m_resolution * 4);
}



void OglImage1D::Allocate(const char* fname)
{
  delete[] m_image;
  m_image = nullptr;
  m_resolution = 0;

  int W, H;
  GLubyte* rgba;
  if (LoadImage(fname, W, H, rgba))
  {
    Allocate(W);
    for (int i = 0; i < W; ++i)
      memcpy(&m_image[4 * i], &rgba[4 * i], sizeof(byte) * 4);
    delete[] rgba;
  }
}



void OglImage1D::AllocateHueImg(const int N)
{
  const float S = N / 6.0f;
  Allocate(N);
  for (int i = 0; i < N; ++i)
  {
    EVec3f C(1, 0, 0);
    if      (i < 1 * S) C << 1, (i - 0 * S) / S, 0;
    else if (i < 2 * S) C << 1 - (i - 1 * S) / S, 1, 0;
    else if (i < 3 * S) C << 0, 1, (i - S * 2) / S;
    else if (i < 4 * S) C << 0, 1 - (i - S * 3) / S, 1;
    else if (i < 5 * S) C << (i - 4 * S) / S, 0, 1;
    else if (i < 6 * S) C << 1, 0, 1 - (i - S * 5) / S;
    m_image[4 * i]     = (byte)(C[0] * 255);
    m_image[4 * i + 1] = (byte)(C[1] * 255);
    m_image[4 * i + 2] = (byte)(C[2] * 255);
    m_image[4 * i + 3] = 255;
  }
}



//------------------------------------------------------------------
// BindOgl（3D / 2D / 1D）
//------------------------------------------------------------------
// bind 中のテクスチャのパラメータ（範囲外の扱い・補間）を設定する
static void SetTextureParams(const GLenum target, const bool b_interpolate)
{
  glTexParameteri(target, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_BORDER);
  glTexParameteri(target, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_BORDER);
  glTexParameteri(target, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_BORDER);

  GLint param = b_interpolate ? GL_LINEAR : GL_NEAREST;
  glTexParameteri(target, GL_TEXTURE_MAG_FILTER, param);
  glTexParameteri(target, GL_TEXTURE_MIN_FILTER, param);
}



void OglImage3D::BindOgl(bool b_interpolate)
{
  if (m_is_updated)
  {
    UnbindOgl();
    m_is_updated = false;
  }

  if (m_name_gpu == 0 || !glIsTexture(m_name_gpu))
  {
    // generate texture
    glGenTextures(1, &m_name_gpu);
    glBindTexture(GL_TEXTURE_3D, m_name_gpu);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexImage3D(GL_TEXTURE_3D, 0, GL_LUMINANCE8,
        m_resolution[0], m_resolution[1], m_resolution[2], 0,
        GL_LUMINANCE, GL_UNSIGNED_BYTE, m_volume);
  }
  else
  {
    // use the previous texture on GPU
    glBindTexture(GL_TEXTURE_3D, m_name_gpu);
  }

  SetTextureParams(GL_TEXTURE_3D, b_interpolate);
}



void OglImage2D::BindOgl(bool b_interpolate)
{
  if (m_is_updated)
  {
    UnbindOgl();
    m_is_updated = false;
  }

  if (m_name_gpu == 0 || !glIsTexture(m_name_gpu))
  {
    // generate texture
    glGenTextures(1, &m_name_gpu);
    glBindTexture(GL_TEXTURE_2D, m_name_gpu);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, m_resolution[0], m_resolution[1], 0,
        GL_RGBA, GL_UNSIGNED_BYTE, m_image);
  }
  else
  {
    // use the previous texture on GPU
    glBindTexture(GL_TEXTURE_2D, m_name_gpu);
  }

  SetTextureParams(GL_TEXTURE_2D, b_interpolate);
}



void OglImage1D::BindOgl(bool b_interpolate)
{
  if (m_is_updated)
  {
    UnbindOgl();
    m_is_updated = false;
  }

  if (m_name_gpu == 0 || !glIsTexture(m_name_gpu))
  {
    // generate texture
    glGenTextures(1, &m_name_gpu);
    glBindTexture(GL_TEXTURE_1D, m_name_gpu);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
    glTexImage1D(GL_TEXTURE_1D, 0, GL_RGBA, m_resolution, 0,
        GL_RGBA, GL_UNSIGNED_BYTE, m_image);
  }
  else
  {
    // use the previous texture on GPU
    glBindTexture(GL_TEXTURE_1D, m_name_gpu);
  }

  SetTextureParams(GL_TEXTURE_1D, b_interpolate);
}
