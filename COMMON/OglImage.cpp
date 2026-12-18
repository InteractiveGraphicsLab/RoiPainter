#pragma unmanaged
#include "OglImage.h"
#include "OglForCLI.h"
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



// turbo カラーマップ（Google, 2019）を 17 色で表し、その間を直線で補間する
// 値は matplotlib の turbo を 0, 1/16, ..., 16/16 で取り出したもの
void OglImage1D::AllocatePseudoColorImg(const int N)
{
  static const float TURBO[17][3] = {
    { 0.1900f, 0.0718f, 0.2322f },
    { 0.2511f, 0.2524f, 0.6337f },
    { 0.2763f, 0.4212f, 0.8912f },
    { 0.2586f, 0.5796f, 0.9988f },
    { 0.1584f, 0.7355f, 0.9231f },
    { 0.0927f, 0.8655f, 0.7623f },
    { 0.1966f, 0.9490f, 0.5947f },
    { 0.4278f, 0.9942f, 0.3857f },
    { 0.6436f, 0.9900f, 0.2336f },
    { 0.8047f, 0.9245f, 0.2046f },
    { 0.9330f, 0.8124f, 0.2267f },
    { 0.9931f, 0.6741f, 0.2035f },
    { 0.9836f, 0.4929f, 0.1285f },
    { 0.9211f, 0.3149f, 0.0548f },
    { 0.8161f, 0.1846f, 0.0181f },
    { 0.6645f, 0.0844f, 0.0042f },
    { 0.4796f, 0.0158f, 0.0106f },
  };

  Allocate(N);
  for (int i = 0; i < N; ++i)
  {
    // 表の中での位置 [0,16] を、区間の番号 k と区間の中の位置 s に分ける
    const float pos = 16.0f * i / (N - 1);
    int k = (int)pos;
    if (k > 15) k = 15;
    const float s = pos - k;

    for (int c = 0; c < 3; ++c)
    {
      const float v = (1 - s) * TURBO[k][c] + s * TURBO[k + 1][c];
      m_image[4 * i + c] = (GLubyte)(255 * v + 0.5f);
    }
    m_image[4 * i + 3] = 255;
  }
}



//------------------------------------------------------------------
// LoadImageSlices
//------------------------------------------------------------------
bool LoadImageSlices(
  const std::vector<std::string>& fnames,
  EVec3i& reso,
  EVec3f& pitch,
  short*& vol)
{
  OglImage2D img;
  img.Allocate(fnames.front().c_str());

  const int W = reso[0] = img.GetW();
  const int H = reso[1] = img.GetH();
  const int D = reso[2] = (int)fnames.size();
  const int WH = W * H;

  if (W == 0 || H == 0 || D == 0) return false;

  vol = new short[W * H * D];

  for (int z = 0; z < (int)fnames.size(); ++z)
  {
    OglImage2D slice;
    slice.Allocate(fnames[z].c_str());

    if (slice.GetW() != W || slice.GetH() != H)
    {
      delete[] vol;
      vol = 0;
      return false;
    }

    //copy
    for (int y = 0; y < H; ++y)
    {
      for (int x = 0; x < W; ++x)
      {
        const int I = 4 * (x + y * W);
        vol[x + y * W + z * WH] = (short)((slice[I] + slice[I + 1] + slice[I + 2]) / 3);
      }
    }
    if (z % 50 == 0) std::cout << z << " / " << fnames.size() << "done\n";
  }

  pitch << 1, 1, 1;
  return true;
}



//------------------------------------------------------------------
// GenSerialFileNames
//------------------------------------------------------------------
std::vector<std::string> GenSerialFileNames(
  const int num,
  const std::string& base,
  const std::string& suffix)
{
  std::vector<std::string> fnames;
  for (int i = 0; i < num; ++i)
  {
    std::string idx = std::to_string(i);
    if (idx.size() < 4) idx = std::string(4 - idx.size(), '0') + idx;
    fnames.push_back(base + idx + suffix);
  }
  return fnames;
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



//------------------------------------------------------------------
// ViewIndicator
//------------------------------------------------------------------
static const float  INDICATOR_CAMERA_DIST = 5.0f;  // 立方体（[-1,1]^3）からカメラまでの距離
static const double INDICATOR_VIEW_RATE   = 0.3 ;  // 画面に対するインディケータの大きさ

// 立方体の各面の頂点
static const EVec3f INDICATOR_VERTS[6][4] =
{
  { EVec3f(-1,-1,-1), EVec3f( 1,-1,-1), EVec3f( 1,-1, 1), EVec3f(-1,-1, 1) }, //A
  { EVec3f( 1,-1,-1), EVec3f( 1, 1,-1), EVec3f( 1, 1, 1), EVec3f( 1,-1, 1) }, //R
  { EVec3f( 1, 1,-1), EVec3f(-1, 1,-1), EVec3f(-1, 1, 1), EVec3f( 1, 1, 1) }, //P
  { EVec3f(-1, 1,-1), EVec3f(-1,-1,-1), EVec3f(-1,-1, 1), EVec3f(-1, 1, 1) }, //L
  { EVec3f( 1, 1, 1), EVec3f(-1, 1, 1), EVec3f(-1,-1, 1), EVec3f( 1,-1, 1) }, //T
  { EVec3f(-1, 1,-1), EVec3f( 1, 1,-1), EVec3f( 1,-1,-1), EVec3f(-1,-1,-1) }  //B
};

// 各面のテクスチャ座標（テクスチャは 4x3 に面を並べた画像）
static const EVec2f INDICATOR_TEXCDS[6][4] =
{
  { EVec2f(0 / 4., 1 / 3.), EVec2f(1 / 4., 1 / 3.), EVec2f(1 / 4., 2 / 3.), EVec2f(0 / 4., 2 / 3.) }, //A
  { EVec2f(1 / 4., 1 / 3.), EVec2f(2 / 4., 1 / 3.), EVec2f(2 / 4., 2 / 3.), EVec2f(1 / 4., 2 / 3.) }, //R
  { EVec2f(2 / 4., 1 / 3.), EVec2f(3 / 4., 1 / 3.), EVec2f(3 / 4., 2 / 3.), EVec2f(2 / 4., 2 / 3.) }, //P
  { EVec2f(3 / 4., 1 / 3.), EVec2f(4 / 4., 1 / 3.), EVec2f(4 / 4., 2 / 3.), EVec2f(3 / 4., 2 / 3.) }, //L
  { EVec2f(0 / 4., 2 / 3.), EVec2f(1 / 4., 2 / 3.), EVec2f(1 / 4., 3 / 3.), EVec2f(0 / 4., 3 / 3.) }, //T
  { EVec2f(0 / 4., 0 / 3.), EVec2f(1 / 4., 0 / 3.), EVec2f(1 / 4., 1 / 3.), EVec2f(0 / 4., 1 / 3.) }  //B
};



// インディケータ用のビューポートとカメラを設定する（PopIndicatorCamera で戻す）
static void PushIndicatorCamera(
    int screen_width,
    int screen_height,
    const EVec3f& camera_pos,
    const EVec3f& camera_center,
    const EVec3f& camera_ydir)
{
  const int view_w = (int)(screen_width  * INDICATOR_VIEW_RATE);
  const int view_h = (int)(screen_height * INDICATOR_VIEW_RATE);
  glViewport(0, 0, view_w, view_h);

  glMatrixMode(GL_PROJECTION);
  glPushMatrix();
  glLoadIdentity();
  gluPerspective(45.0, view_w / (double)view_h, 0.1, 10.0);

  // 原点（立方体の中心）を、現在の視線方向から見る
  const EVec3f cam_p = (camera_pos - camera_center).normalized() * INDICATOR_CAMERA_DIST;
  glMatrixMode(GL_MODELVIEW);
  glPushMatrix();
  glLoadIdentity();
  gluLookAt(cam_p[0], cam_p[1], cam_p[2], 0, 0, 0, camera_ydir[0], camera_ydir[1], camera_ydir[2]);
}


static void PopIndicatorCamera(int screen_width, int screen_height)
{
  glMatrixMode(GL_PROJECTION);
  glPopMatrix();
  glMatrixMode(GL_MODELVIEW);
  glPopMatrix();
  glViewport(0, 0, screen_width, screen_height);
}


static void UnProject(const double cx, const double cy, const double depth, double& x, double& y, double& z)
{
  double model_mat[16], proj_mat[16];
  int viewport[4];
  glGetDoublev(GL_MODELVIEW_MATRIX, model_mat);
  glGetDoublev(GL_PROJECTION_MATRIX, proj_mat);
  glGetIntegerv(GL_VIEWPORT, viewport);
  gluUnProject(cx, cy, depth, model_mat, proj_mat, viewport, &x, &y, &z);
}


static bool IsInIndicatorCube(const EVec3f& p)
{
  return -1.0001 <= p[0] && p[0] <= 1.0001 &&
         -1.0001 <= p[1] && p[1] <= 1.0001 &&
         -1.0001 <= p[2] && p[2] <= 1.0001;
}



ViewIndicator::ViewIndicator(const char* texture_fname)
{
  m_texture.Allocate(texture_fname);
  m_texture.FlipInY();
}


void ViewIndicator::Draw(
    int screen_width,
    int screen_height,
    const EVec3f& camera_pos,
    const EVec3f& camera_center,
    const EVec3f& camera_ydir)
{
  PushIndicatorCamera(screen_width, screen_height, camera_pos, camera_center, camera_ydir);

  glActiveTextureARB(GL_TEXTURE0);
  m_texture.BindOgl(true);

  glEnable  (GL_CULL_FACE);
  glCullFace(GL_BACK);
  glDisable (GL_DEPTH_TEST);
  glEnable  (GL_TEXTURE_2D);
  glDisable (GL_LIGHTING);
  glColor3d(1.0, 1.0, 1.0);

  glBegin(GL_QUADS);
  for (int i = 0; i < 6; ++i)
  {
    for (int j = 0; j < 4; ++j)
    {
      glTexCoord2fv(INDICATOR_TEXCDS[i][j].data());
      glVertex3fv  (INDICATOR_VERTS [i][j].data());
    }
  }
  glEnd();

  glEnable (GL_DEPTH_TEST);
  glDisable(GL_TEXTURE_2D);

  PopIndicatorCamera(screen_width, screen_height);
}


int ViewIndicator::Pick(
    const OglForCLI& ogl,
    int screen_width,
    int screen_height,
    const EVec3f& camera_pos,
    const EVec3f& camera_center,
    const EVec3f& camera_ydir,
    const EVec2i& cursor_pos)
{
  if (!ogl.IsDrawing()) ogl.OglMakeCurrent();

  // カーソル位置を通るレイを求める（OpenGL は下が原点なので y を反転する）
  PushIndicatorCamera(screen_width, screen_height, camera_pos, camera_center, camera_ydir);
  const double cx = cursor_pos[0];
  const double cy = screen_height - cursor_pos[1];
  double x1, y1, z1, x2, y2, z2;
  UnProject(cx, cy, 0.01, x1, y1, z1);
  UnProject(cx, cy, 0.2 , x2, y2, z2);
  PopIndicatorCamera(screen_width, screen_height);

  if (!ogl.IsDrawing()) wglMakeCurrent(NULL, NULL);

  const EVec3f ray_pos((float)x1, (float)y1, (float)z1);
  const EVec3f ray_dir = EVec3f((float)(x2 - x1), (float)(y2 - y1), (float)(z2 - z1)).normalized();

  // レイの手前側にある面と交差するかを調べる
  if (ray_dir[1] > 0 && IsInIndicatorCube(ray_pos + ((-1 - ray_pos[1]) / ray_dir[1]) * ray_dir)) return 1; // A  y = -1
  if (ray_dir[1] < 0 && IsInIndicatorCube(ray_pos + (( 1 - ray_pos[1]) / ray_dir[1]) * ray_dir)) return 3; // P  y =  1
  if (ray_dir[0] > 0 && IsInIndicatorCube(ray_pos + ((-1 - ray_pos[0]) / ray_dir[0]) * ray_dir)) return 4; // L  x = -1
  if (ray_dir[0] < 0 && IsInIndicatorCube(ray_pos + (( 1 - ray_pos[0]) / ray_dir[0]) * ray_dir)) return 2; // R  x =  1
  if (ray_dir[2] > 0 && IsInIndicatorCube(ray_pos + ((-1 - ray_pos[2]) / ray_dir[2]) * ray_dir)) return 6; // B  z = -1
  if (ray_dir[2] < 0 && IsInIndicatorCube(ray_pos + (( 1 - ray_pos[2]) / ray_dir[2]) * ray_dir)) return 5; // T  z =  1
  return 0;
}
