#ifndef COMMON_OGLFORCLI_H_
#define COMMON_OGLFORCLI_H_
#pragma unmanaged

//windows
#include <windows.h>
// windows.h defines min/max macros
#undef min
#undef max

//3rdparty/glew
#include "gl/glew.h"
#include <gl/glu.h>

//stl
#include <iostream>
#include <vector>

//COMMON
#include "tmath.h"



// OglCameraParam : カメラの位置・注視点・上方向
// マウスの移動量に応じて、注視点まわりの回転・ズーム・平行移動を行う
class OglCameraParam
{
public:
  EVec3f m_pos;    // camera position
  EVec3f m_center; // camera focus point
  EVec3f m_up;     // camera Up (y-axis) direction

  OglCameraParam() : m_pos(0, 0, 10), m_center(0, 0, 0), m_up(0, 1, 0) {}

  // camera rotation/zoom/translate by mouse operation
  // (mouse_dx, mouse_dy) : mouse offsets in 2D
  void RotateCamera(int mouse_dx, int mouse_dy)
  {
    float theta = -mouse_dx / 200.0f;
    float phi   = -mouse_dy / 200.0f;

    EVec3f x_dir = ((m_center - m_pos).cross(m_up)).normalized();
    Eigen::AngleAxisf rot_theta(theta, m_up);
    Eigen::AngleAxisf rot_phi(phi, x_dir);
    m_up  = rot_phi * rot_theta * m_up;
    m_pos = rot_phi * rot_theta * (m_pos - m_center) + m_center;
  }

  void ZoomCamera(int mouse_dy)
  {
    EVec3f new_pos = m_pos + mouse_dy / 80.0f * (m_center - m_pos);
    if ((new_pos - m_center).norm() > 0.02f) m_pos = new_pos;
  }

  void TranslateCamera(int mouse_dx, int mouse_dy)
  {
    float scale = (m_pos - m_center).norm() / 900.0f;
    EVec3f x_dir = ((m_pos - m_center).cross(m_up)).normalized();
    EVec3f t = scale * mouse_dx * x_dir + scale * mouse_dy * m_up;
    m_pos += t;
    m_center += t;
  }

  void ZoomCameraByOffset(float offset)
  {
    EVec3f dir = (m_center - m_pos);
    float  len = dir.norm();
    if (offset > len) return;
    dir /= len;
    m_pos += offset * dir;
  }

  void Set(const EVec3f& pos, const EVec3f& center, const EVec3f& up)
  {
    m_pos = pos;
    m_center = center;
    m_up  = up;
  }
};



// OglForCLI : Windows Forms のパネル（HDC）に OpenGL で描画するためのクラス
// - コンストラクタで HDC に OpenGL のコンテキストを作り、glew を初期化する
// - OnDrawBegin / OnDrawEnd ：描画の開始（カメラ設定・画面クリア）と終了（バッファの入れ替え）
// - BtnDown_* / MouseMove / BtnUp ：マウスでのカメラ操作
// - GetCursorRay ：カーソル位置を通るレイ
// - OnDrawBeginByOtherForm / OnDrawEndByOtherForm ：同じコンテキストで別のパネルに描く
class OglForCLI
{
private:
  // windows handles
  HDC   m_hdc;
  HGLRC m_hglrc;

  // Camera position/center/Up direction
  OglCameraParam m_camera;

  // rendering state / mouse / background color
  bool   m_is_rendering;
  EVec2i m_mouse_pos;
  EVec4f m_bkgrnd_color;

  enum
  {
    BTN_NON, BTN_TRANS, BTN_ZOOM, BTN_ROT
  } m_mousebtn_state;

  // OnDrawBeginByOtherForm で退避したビューポート（OnDrawEndByOtherForm で戻す）
  int m_tmp_viewport[4];

public:
  OglForCLI(HDC dc)
  {
    if (dc == 0) return;
    m_bkgrnd_color = EVec4f(0, 0, 0, 0.5);
    m_is_rendering = false;
    SetDefaultProperties();

    m_hdc = dc;
    static PIXELFORMATDESCRIPTOR pfd =
    {
      sizeof(PIXELFORMATDESCRIPTOR),  // size of this pfd
      1,                              // version number
      PFD_DRAW_TO_WINDOW |            // support window
      PFD_SUPPORT_OPENGL |            // support OpenGL
      PFD_DOUBLEBUFFER,               // double buffered
      PFD_TYPE_RGBA,                  // RGBA type
      32,                             // 32-bit color depth
      0, 0, 0, 0, 0, 0,               // color bits ignored
      0,                              // no alpha buffer
      0,                              // shift bit ignored
      0,                              // no accumulation buffer
      0, 0, 0, 0,                     // accum bits ignored
      32,                             // 32-bit z-buffer (or 16, 24 bit)
      0,                              // stencil buffer (no)
      0,                              // auxiliary buffer (no)
      PFD_MAIN_PLANE,                 // main layer
      0,                              // reserved
      0, 0, 0                         // layer masks ignored
    };

    int pfmt = ChoosePixelFormat(m_hdc, &pfd);
    if (pfmt == 0) return;
    if (!SetPixelFormat(m_hdc, pfmt, &pfd)) return;

    // This causes an error when called under pure managed code
    if ((m_hglrc = wglCreateContext(m_hdc)) == 0) return;
    if (wglMakeCurrent(m_hdc, m_hglrc) == 0) return;

    GLenum err = glewInit();
    if (err != GLEW_OK)
    {
      std::cout << "Error: " << glewGetErrorString(err) << "\n";
    }

    wglMakeCurrent(0, 0);
  }

  void OglMakeCurrent() const
  {
    wglMakeCurrent(m_hdc, m_hglrc);
  }

  void OnDrawBegin(
      int    screen_width,
      int    screen_height,
      double fov_y     = 45.0,
      double view_near = 0.02,
      double view_far  = 700.0)
  {
    if (m_is_rendering) return;

    m_is_rendering = true;
    OglMakeCurrent();
    SetViewAndClear(screen_width, screen_height, m_camera, fov_y, view_near, view_far);
  }

  void OnDrawEnd()
  {
    glFinish();
    SwapBuffers(m_hdc);
    wglMakeCurrent(NULL, NULL);
    m_is_rendering = false;
  }

  // for rendering for other Form (or panel)
  void OnDrawBeginByOtherForm(
      HDC    hdc,
      int    screen_width,
      int    screen_height,
      const OglCameraParam& cam,
      double fov_y     = 45.0,
      double view_near = 0.02,
      double view_far  = 700.0)
  {
    if (m_is_rendering) return;

    m_is_rendering = true;
    wglMakeCurrent(hdc, m_hglrc);

    // 元のビューポートと行列を退避する（OnDrawEndByOtherForm で戻す）
    glGetIntegerv(GL_VIEWPORT, m_tmp_viewport);
    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();

    SetViewAndClear(screen_width, screen_height, cam, fov_y, view_near, view_far);
  }

  void OnDrawEndByOtherForm(HDC hdc)
  {
    glFinish();
    SwapBuffers(hdc);
    glViewport(m_tmp_viewport[0], m_tmp_viewport[1], m_tmp_viewport[2], m_tmp_viewport[3]);
    glMatrixMode(GL_PROJECTION);
    glPopMatrix();
    glMatrixMode(GL_MODELVIEW);
    glPopMatrix();
    wglMakeCurrent(NULL, NULL);
    m_is_rendering = false;
  }

  bool   IsDrawing()    const { return m_is_rendering; }
  EVec3f GetCamPos()    const { return m_camera.m_pos;    }
  EVec3f GetCamCenter() const { return m_camera.m_center; }
  EVec3f GetCamUp()     const { return m_camera.m_up;     }

  void SetCam(const EVec3f& pos, const EVec3f& center, const EVec3f& up)
  {
    m_camera.Set(pos, center, up);
  }

  void SetBgColor(float r, float g, float b, float a)
  {
    m_bkgrnd_color << r, g, b, a;
  }

  // Mouse Listener for Camera manipulation
  void BtnDown_Trans(const EVec2i& p)
  {
    m_mouse_pos = p;
    m_mousebtn_state = BTN_TRANS;
  }

  void BtnDown_Zoom(const EVec2i& p)
  {
    m_mouse_pos = p;
    m_mousebtn_state = BTN_ZOOM;
  }

  void BtnDown_Rot(const EVec2i& p)
  {
    m_mouse_pos = p;
    m_mousebtn_state = BTN_ROT;
  }

  void BtnUp()
  {
    m_mousebtn_state = BTN_NON;
    ReleaseCapture();
  }

  void MouseMove(const EVec2i& p)
  {
    if (m_mousebtn_state == BTN_NON) return;
    int dx = p[0] - m_mouse_pos[0];
    int dy = p[1] - m_mouse_pos[1];
    if      (m_mousebtn_state == BTN_ROT)   m_camera.RotateCamera(dx, dy);
    else if (m_mousebtn_state == BTN_ZOOM)  m_camera.ZoomCamera(dy);
    else if (m_mousebtn_state == BTN_TRANS) m_camera.TranslateCamera(dx, dy);
    m_mouse_pos = p;
  }

  void ZoomCamera(float offset)
  {
    m_camera.ZoomCameraByOffset(offset);
  }

  void GetCursorRay(int cx, int cy, EVec3f& ray_pos, EVec3f& ray_dir) const
  {
    const EVec3d p1 = UnProjectCorrectY(cx, cy, 0.01);
    const EVec3d p2 = UnProjectCorrectY(cx, cy, 0.2);
    ray_pos = p1.cast<float>();
    ray_dir = (p2 - p1).cast<float>();
    ray_dir.normalize();
  }

  void GetCursorRay(const EVec2i& pt, EVec3f& ray_pos, EVec3f& ray_dir) const
  {
    GetCursorRay(pt[0], pt[1], ray_pos, ray_dir);
  }

private:
  // ビューポート・透視投影・カメラを設定し、画面をクリアする
  void SetViewAndClear(
      int    screen_width,
      int    screen_height,
      const OglCameraParam& cam,
      double fov_y,
      double view_near,
      double view_far)
  {
    glViewport(0, 0, screen_width, screen_height);

    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluPerspective(fov_y, screen_width / (double)screen_height, view_near, view_far);

    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    gluLookAt(
        cam.m_pos[0],    cam.m_pos[1],    cam.m_pos[2],
        cam.m_center[0], cam.m_center[1], cam.m_center[2],
        cam.m_up[0],     cam.m_up[1],     cam.m_up[2]);

    glClearColor(m_bkgrnd_color[0], m_bkgrnd_color[1], m_bkgrnd_color[2], m_bkgrnd_color[3]);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
  }

  // スクリーン座標 (cx, cy)（y は下向き）と深度 depth を、ワールド座標に戻す
  EVec3d UnProjectCorrectY(const double cx, const double cy, const double depth) const
  {
    if (!m_is_rendering) OglMakeCurrent();
    double model_mat[16];
    double proj_mat[16];
    int vp[4];
    glGetDoublev(GL_MODELVIEW_MATRIX, model_mat);
    glGetDoublev(GL_PROJECTION_MATRIX, proj_mat);
    glGetIntegerv(GL_VIEWPORT, vp);

    EVec3d pos;
    gluUnProject(cx, vp[3] - cy, depth, model_mat, proj_mat, vp, &pos[0], &pos[1], &pos[2]);

    if (!m_is_rendering) wglMakeCurrent(NULL, NULL);
    return pos;
  }

  void SetDefaultProperties()
  {
    glClearDepth(1.0f);

    // Material
    float  shin[1] = { 64 };
    EVec4f spec(1, 1, 1, 0.5);
    EVec4f diff(0.5f, 0.5f, 0.5f, 0.5f);
    EVec4f ambi(0.5f, 0.5f, 0.5f, 0.5f);
    glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR,  spec.data());
    glMaterialfv(GL_FRONT_AND_BACK, GL_DIFFUSE,   diff.data());
    glMaterialfv(GL_FRONT_AND_BACK, GL_AMBIENT,   ambi.data());
    glMaterialfv(GL_FRONT_AND_BACK, GL_SHININESS, shin);

    // other general states
    glEnable(GL_DEPTH_TEST);

    glDisable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);

    glShadeModel(GL_SMOOTH);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 4);

    glPolygonMode(GL_FRONT, GL_FILL);

    glEnable(GL_CULL_FACE);
    glCullFace(GL_BACK);
  }
};



// 直方体 [0, cuboid] の外枠（黄色）と、原点の座標軸（x:赤, y:緑, z:青）を描く
inline void DrawCuboidFrame(const EVec3f& cuboid)
{
  const float x = cuboid[0];
  const float y = cuboid[1];
  const float z = cuboid[2];
  const EVec3f verts[8] = {
    EVec3f(0, 0, 0), EVec3f(x, 0, 0), EVec3f(x, y, 0), EVec3f(0, y, 0),
    EVec3f(0, 0, z), EVec3f(x, 0, z), EVec3f(x, y, z), EVec3f(0, y, z)
  };
  static const int edges[12][2] = {
    { 0, 1 }, { 1, 2 }, { 2, 3 }, { 3, 0 },  // 底面
    { 4, 5 }, { 5, 6 }, { 6, 7 }, { 7, 4 },  // 上面
    { 0, 4 }, { 1, 5 }, { 2, 6 }, { 3, 7 }   // 縦の辺
  };

  glDisable(GL_LIGHTING);
  glLineWidth(2);
  glColor3d(1, 1, 0);
  glBegin(GL_LINES);
  for (int i = 0; i < 12; ++i)
  {
    glVertex3fv(verts[edges[i][0]].data());
    glVertex3fv(verts[edges[i][1]].data());
  }
  glEnd();

  // 座標軸は外枠の辺と重ならないよう、少しずらして描く
  glPushMatrix();
  glTranslated(-0.1, -0.1, -0.1);
  glBegin(GL_LINES);
  glColor3d(1, 0, 0); glVertex3d(0, 0, 0); glVertex3d(10,  0,  0);
  glColor3d(0, 1, 0); glVertex3d(0, 0, 0); glVertex3d( 0, 10,  0);
  glColor3d(0, 0, 1); glVertex3d(0, 0, 0); glVertex3d( 0,  0, 10);
  glEnd();
  glPopMatrix();
}



// points を順に結ぶ折れ線を描く（b_closed なら最後の点と最初の点も結ぶ）
// color は RGBA の配列（tcolor.h の C_YELLOW など）。アルファは使わない
inline void DrawPolyLine(
    const float* color,
    const float width,
    const std::vector<EVec3f>& points,
    const bool b_closed = false)
{
  glColor3fv(color);
  glLineWidth(width);

  glEnableClientState(GL_VERTEX_ARRAY);
  glVertexPointer(3, GL_FLOAT, 0, points.data());
  glDrawArrays(b_closed ? GL_LINE_LOOP : GL_LINE_STRIP, 0, (int)points.size());
  glDisableClientState(GL_VERTEX_ARRAY);
}



// vol_flg が 255 のボクセルのうち、画面上でストロークの内側に投影されるものの番号を返す
// stroke2d はマウスの座標（y が下向き）。3 点未満なら空を返す
inline std::vector<int> GetVoxelsInsideStroke(
    const OglForCLI& ogl,
    const std::vector<EVec2i>& stroke2d,
    const EVec3i& reso,
    const EVec3f& pitch,
    const byte* vol_flg)
{
  std::vector<int> voxel_ids;
  if (stroke2d.size() < 3) return voxel_ids;

  // 投影の行列と viewport を取る
  if (!ogl.IsDrawing()) ogl.OglMakeCurrent();

  double model_mat[16], proj_mat[16];
  int vp[4];
  glGetDoublev (GL_MODELVIEW_MATRIX , model_mat);
  glGetDoublev (GL_PROJECTION_MATRIX, proj_mat );
  glGetIntegerv(GL_VIEWPORT         , vp       );

  // ストロークの内側を 255 にした画像（OpenGL の画面座標に合わせて y を反転してから作る）
  std::vector<EVec2i> stroke = stroke2d;
  for (auto& p : stroke) p[1] = vp[3] - p[1];
  const std::vector<byte> inside_img = GenStrokeInOutImage(vp[2], vp[3], stroke);

  // 前景のボクセルの中心を画面に投影して、内側に入るものを集める
  const int W = reso[0];
  const int H = reso[1];
  const int D = reso[2], WH = W * H;

  for (int z = 0; z < D; ++z)
  for (int y = 0; y < H; ++y)
  for (int x = 0; x < W; ++x)
  {
    const int I = x + y * W + z * WH;
    if (vol_flg[I] != 255) continue;

    double px, py, pz;
    gluProject((x + 0.5) * pitch[0], (y + 0.5) * pitch[1], (z + 0.5) * pitch[2],
               model_mat, proj_mat, vp, &px, &py, &pz);

    if (0 <= px && px <= vp[2] - 1 &&
        0 <= py && py <= vp[3] - 1 &&
        inside_img[(int)px + (int)py * vp[2]] == 255)
    {
      voxel_ids.push_back(I);
    }
  }

  if (!ogl.IsDrawing()) wglMakeCurrent(NULL, NULL);
  return voxel_ids;
}



#endif
