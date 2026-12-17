#pragma unmanaged

#include "GlslShader.h"
#include <iostream>
#include <map>
#include <vector>

#pragma warning(disable : 4996)
//床井先生のページ参照 http://marina.sys.wakayama-u.ac.jp/~tokoi/?date=20051006


// シェーダーのソースプログラムをメモリに読み込む by Tokoi-sensei
static int ReadShaderSource(GLuint shader, const char *file)
{
  //ファイルを開く
  FILE *fp = fopen(file, "rb");
  if (fp == NULL) {
    perror(file);
    return -1;
  }

  //ファイルの末尾に移動し現在位置（つまりファイルサイズ）を得る
  fseek(fp, 0L, SEEK_END);
  GLsizei length = ftell(fp);

  //ファイルサイズのメモリを確保 
  const GLchar *source = (GLchar *)malloc(length);
  if (source == NULL) 
  {
    std::cout << "Could not allocate read buffer.\n";
    return -1;
  }

  // ファイルを先頭から読み込む 
  fseek(fp, 0L, SEEK_SET);
  int ret = fread((void *)source, 1, length, fp) != (size_t)length;
  fclose(fp);

  // シェーダのソースプログラムのシェーダオブジェクトへの読み込み
  if (ret) std::cout << "Could not read file:" <<  file << "\n";
  else glShaderSource(shader, 1, &source, &length);

  free((void *)source);

  return ret;
}

//by Tokoi Sensei
static void PrintShaderInfoLog(GLuint shader, const char* fname)
{
  GLsizei bufSize;

  /* シェーダのコンパイル時のログの長さを取得する */
  glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &bufSize);

  if (bufSize > 1) {
    GLchar *infoLog = (GLchar *)malloc(bufSize);

    if (infoLog != NULL) {
      GLsizei length;

      /* シェーダのコンパイル時のログの内容を取得する */
      glGetShaderInfoLog(shader, bufSize, &length, infoLog);
      std::cout << "InfoLog (" << fname << "):\n";
      std::cout <<  infoLog << "\n\n";
      free(infoLog);
    }
    else
    {
      std::cout << "Could not allocate InfoLog buffer.\n";
    }
  }
}


bool InitializeShader(
    const char* vtxFname,
    const char* frgFname,
    GLuint& gl_program)
{
  std::cout << "initializeShader\n";
  GLuint  vertShaderId;
  GLuint  fragShaderId;

  // gen shader object and read shader programs
  vertShaderId = glCreateShader(GL_VERTEX_SHADER);
  fragShaderId = glCreateShader(GL_FRAGMENT_SHADER);
  if (ReadShaderSource(vertShaderId, vtxFname)) return false;
  if (ReadShaderSource(fragShaderId, frgFname)) return false;


  // compile vertex shader and fragment shader 
  GLint isCompiled;
  glCompileShader(vertShaderId);
  glGetShaderiv(vertShaderId, GL_COMPILE_STATUS, &isCompiled);
  if (isCompiled == GL_FALSE) {
    std::cout << "Compile error in vertex shader.\n";
    PrintShaderInfoLog(vertShaderId, vtxFname);
    return false;
  }
  PrintShaderInfoLog(vertShaderId, vtxFname); // コンパイルが成功しても、警告があれば表示する
  glCompileShader(fragShaderId);
  glGetShaderiv(fragShaderId, GL_COMPILE_STATUS, &isCompiled);
  if (isCompiled == GL_FALSE) {
    std::cout << "Compile error in fragment shader.\n";
    PrintShaderInfoLog(fragShaderId, frgFname);
    return false;
  }
  PrintShaderInfoLog(fragShaderId, frgFname); // コンパイルが成功しても、警告があれば表示する


  // generate program object 
  gl_program = glCreateProgram();
  glAttachShader(gl_program, vertShaderId);
  glAttachShader(gl_program, fragShaderId);
  glDeleteShader(vertShaderId);
  glDeleteShader(fragShaderId);

  GLint isLined;
  glLinkProgram(gl_program);
  glGetProgramiv(gl_program, GL_LINK_STATUS, &isLined);
  if (isLined == GL_FALSE) 
  {
    std::cout << "Link error.\n";
    exit(1);
  }

  std::cout << "success initialize shader!!\n";

  return true;
}







void GlslShaderVolume::Bind
(
  int UnitID_vol ,//3D 
  int UnitID_gMag,//3D 
  int UnitID_flg ,//3D 
  int UnitID_mask,//3D
  int UnitID_tf  ,//1D
  int UnitID_psu ,//1D
  int UnitID_mskC,//1D
  float   alpha  ,
  EVec3i   reso  ,
  EVec3f camPos  ,
  bool doPsuedo  ,
  bool b_vis_other_rois,
  bool b_highlight,
  bool b_use_gmag
)
{
  if (!m_b_initialized)
  {
    InitializeShader(m_vtxshader_fname.c_str(), m_frgshader_fname.c_str(), m_gl_program);
    m_b_initialized = true;
  }
  glUseProgram(m_gl_program);
  glUniform1i(glGetUniformLocation(m_gl_program, "u_img3_vol" ), UnitID_vol);
  glUniform1i(glGetUniformLocation(m_gl_program, "u_img3_gMag"), UnitID_gMag);
  glUniform1i(glGetUniformLocation(m_gl_program, "u_img3_flg" ), UnitID_flg);
  glUniform1i(glGetUniformLocation(m_gl_program, "u_img3_mask"), UnitID_mask);
  glUniform1i(glGetUniformLocation(m_gl_program, "u_img1_tf"  ), UnitID_tf);
  glUniform1i(glGetUniformLocation(m_gl_program, "u_img1_psu" ), UnitID_psu);
  glUniform1i(glGetUniformLocation(m_gl_program, "u_img1_mskC"), UnitID_mskC);
  glUniform1f(glGetUniformLocation(m_gl_program, "u_alpha"    ), alpha);
  glUniform1i(glGetUniformLocation(m_gl_program, "u_doPsuedo" ), doPsuedo ? 1 : 0);
  glUniform1i(glGetUniformLocation(m_gl_program, "u_doOtherROIs"), b_vis_other_rois ? 1 : 0);
  glUniform1i(glGetUniformLocation(m_gl_program, "u_doHL"       ), b_highlight      ? 1 : 0);
  glUniform1i(glGetUniformLocation(m_gl_program, "u_useGMag"    ), b_use_gmag       ? 1 : 0);
  glUniform4f(glGetUniformLocation(m_gl_program, "u_texCdOfst"), (GLfloat)1.0 / reso[0], (GLfloat)1.0 / reso[1], (GLfloat)1.0 / reso[2], 0);
  glUniform4f(glGetUniformLocation(m_gl_program, "u_eyePos"   ), (GLfloat)camPos[0], (GLfloat)camPos[1], (GLfloat)camPos[2], 0);
}



void GlslShaderCrsSec::Bind
(
  int UnitID_vol,//3D 
  int UnitID_gMag,//3D 
  int UnitID_flg,//3D 
  int UnitID_mask,//3D
  int UnitID_mskC,//1D
  EVec3i reso,
  bool   gMag,
  bool   doHL     //do high light 
)
{
  if (!m_b_initialized)
  {
    InitializeShader(m_vtxshader_fname.c_str(), m_frgshader_fname.c_str(), m_gl_program);
    m_b_initialized = true;
  }
  glUseProgram(m_gl_program);
  glUniform1i(glGetUniformLocation(m_gl_program, "u_img3_vol"), UnitID_vol);
  glUniform1i(glGetUniformLocation(m_gl_program, "u_img3_gMag"), UnitID_gMag);
  glUniform1i(glGetUniformLocation(m_gl_program, "u_img3_flg"), UnitID_flg);
  glUniform1i(glGetUniformLocation(m_gl_program, "u_img3_mask"), UnitID_mask);
  glUniform1i(glGetUniformLocation(m_gl_program, "u_img1_mskC"), UnitID_mskC);
  glUniform1i(glGetUniformLocation(m_gl_program, "u_gMag"), gMag ? 1 : 0);
  glUniform1i(glGetUniformLocation(m_gl_program, "u_doHL"), doHL ? 1 : 0);
  glUniform4f(glGetUniformLocation(m_gl_program, "u_texCdOfst"), (GLfloat)1.0 / reso[0], (GLfloat)1.0 / reso[1], (GLfloat)1.0 / reso[2], 0);
}




void GlslShaderVolumePolar::Bind(
  int UnitID_vol,//3D 
  int UnitID_gMag,//3D 
  int UnitID_flg,//3D 
  int UnitID_mask,//3D
  int UnitID_tf,//1D
  int UnitID_psu,//1D
  int UnitID_mskC,//1D
  float alpha, EVec3i reso, EVec3f camPos,
  EVec3f center, float radi, float minPhi, float maxPhi,
  bool tf)
{
  if (!m_b_initialized)
  {
    InitializeShader(m_vtxshader_fname.c_str(), m_frgshader_fname.c_str(), m_gl_program);
    m_b_initialized = true;
  }

  glUseProgram(m_gl_program);
  EVec3f pixOfst(1.0f / reso[0], 1.0f / reso[1], 1.0f / reso[2]);
  glUniform1i(glGetUniformLocation(m_gl_program, "u_img3_vol"), UnitID_vol);
  glUniform1i(glGetUniformLocation(m_gl_program, "u_img3_flg"), UnitID_flg);
  glUniform1i(glGetUniformLocation(m_gl_program, "u_img3_mask"), UnitID_mask);
  glUniform1i(glGetUniformLocation(m_gl_program, "u_img1_tf"), UnitID_tf);
  glUniform1i(glGetUniformLocation(m_gl_program, "u_img1_psu"), UnitID_psu);
  glUniform1i(glGetUniformLocation(m_gl_program, "u_img1_mskC"), UnitID_mskC);
  glUniform1f(glGetUniformLocation(m_gl_program, "u_alpha"), alpha);
  glUniform1i(glGetUniformLocation(m_gl_program, "u_doPsuedo"), tf ? 1 : 0);

  glUniform3f(glGetUniformLocation(m_gl_program, "u_center"), center[0], center[1], center[2]);
  glUniform1f(glGetUniformLocation(m_gl_program, "u_radi"), radi);
  glUniform1f(glGetUniformLocation(m_gl_program, "u_minPhi"), minPhi);
  glUniform1f(glGetUniformLocation(m_gl_program, "u_maxPhi"), maxPhi);

  glUniform4f(glGetUniformLocation(m_gl_program, "u_texCdOfst"), pixOfst[0], pixOfst[1], pixOfst[2], 0);
  glUniform4f(glGetUniformLocation(m_gl_program, "u_eyePos"), camPos[0], camPos[1], camPos[2], 0);
}



//------------------------------------------------------------------
// ボリュームレンダリング用のスライス
//------------------------------------------------------------------
void DrawCuboidSlices(
    const int num_slice,
    const EVec3f& cam_pos,
    const EVec3f& cam_center,
    const EVec3f& cuboid)
{
  EVec3f camRay = (cam_center - cam_pos).normalized();
  const float  cx = (float)cuboid[0];
  const float  cy = (float)cuboid[1];
  const float  cz = (float)cuboid[2];


  static int one_ring[8][3] = {
    { 3,4,1 },{ 0,5,2 },{ 1,6,3 },{ 2,7,0 },
    { 5,0,7 },{ 6,1,4 },{ 7,2,5 },{ 4,3,6 }
  };

  const EVec3f p[8] = {
    EVec3f(0,0,0), EVec3f(cx,0,0), EVec3f(cx,cy, 0), EVec3f(0,cy,0),
    EVec3f(0,0,cz), EVec3f(cx,0,cz), EVec3f(cx,cy,cz), EVec3f(0,cy,cz)
  };

  const float p_depth[8] = {
    camRay.dot(p[0] - cam_pos), camRay.dot(p[1] - cam_pos), camRay.dot(p[2] - cam_pos), camRay.dot(p[3] - cam_pos),
    camRay.dot(p[4] - cam_pos), camRay.dot(p[5] - cam_pos), camRay.dot(p[6] - cam_pos), camRay.dot(p[7] - cam_pos)
  };

  //sort 8 points by distance from camP --> verts
  std::multimap<float, int> tmp_verts;
  for (auto i = 0; i < 8; ++i) 
  {
    tmp_verts.insert(std::make_pair(p_depth[i], i) );
  }

  std::vector<std::pair<float, int>> verts;
  for (auto it = tmp_verts.rbegin(); it != tmp_verts.rend(); ++it)
  {
    verts.push_back(*it);
  }

  //gen edges for rendering
  std::vector < std::vector< EVec2i > > TargetEdges(7);
  std::vector < byte > vtxUsed(8, false);

  for (int i = 0; i < 7; ++i) 
  {
    int  pivIdx = verts[i].second;
    int  *ringI = one_ring[pivIdx];

    vtxUsed[pivIdx] = true;

    std::vector<EVec2i> &edgesI = TargetEdges[i];

    if (i == 0) {
      edgesI.push_back(EVec2i(pivIdx, ringI[0]));
      edgesI.push_back(EVec2i(pivIdx, ringI[1]));
      edgesI.push_back(EVec2i(pivIdx, ringI[2]));
      continue;
    }

    bool vertexAlreadyComputed = false;
    for (const auto it : TargetEdges[i - 1]) {

      if (it[0] != pivIdx && it[1] != pivIdx) {
        edgesI.push_back(it);
      }
      else if (!vertexAlreadyComputed) {
        vertexAlreadyComputed = true;
        if (ringI[0] == it[0] || ringI[0] == it[1]) {
          if (!vtxUsed[ringI[1]]) edgesI.push_back(EVec2i(pivIdx, ringI[1]));
          if (!vtxUsed[ringI[2]]) edgesI.push_back(EVec2i(pivIdx, ringI[2]));
        }
        else if (ringI[1] == it[0] || ringI[1] == it[1]) {
          if (!vtxUsed[ringI[2]]) edgesI.push_back(EVec2i(pivIdx, ringI[2]));
          if (!vtxUsed[ringI[0]]) edgesI.push_back(EVec2i(pivIdx, ringI[0]));
        }
        else {
          if (!vtxUsed[ringI[0]]) edgesI.push_back(EVec2i(pivIdx, ringI[0]));
          if (!vtxUsed[ringI[1]]) edgesI.push_back(EVec2i(pivIdx, ringI[1]));
        }
      }
    }
  }


  struct Poly {
    unsigned int p[3];
    Poly(unsigned int i0, unsigned int i1, unsigned int i2)
    {
      p[0] = i0;
      p[1] = i1;
      p[2] = i2;
    }
  };

  std::vector<EVec3f> vtx;
  std::vector<EVec3f> tex;
  std::vector<Poly>   ids;
  vtx.reserve(num_slice * 6);
  tex.reserve(num_slice * 6);
  ids.reserve(num_slice * 4);

  const float  depthStart = verts.front().first;
  const float  depthEnd = std::max(.0f, verts.back().first);
  const float  SliceInterval = (depthStart - depthEnd) / num_slice;

  for (float depth = depthStart; depth > depthEnd; depth -= SliceInterval) {
    int pivIdx = 0;
    for (int kk = 0; kk < verts.size() - 1; ++kk) if (verts[kk].first >= depth && depth > verts[kk + 1].first)
    {
      pivIdx = kk;
      break;
    }

    if (pivIdx < 0 || pivIdx >= 7)
    {
      std::cout << "strange error";
      break;
    }

    const int I = (int)vtx.size();

    for (int kk = 0; kk < (int)TargetEdges[pivIdx].size(); ++kk)
    {
      const int idx_0 = TargetEdges[pivIdx][kk][0];
      const int idx_1 = TargetEdges[pivIdx][kk][1];
      const float  d0 = p_depth[idx_0];
      const float  d1 = p_depth[idx_1];

      if (fabs(d0 - d1) < 0.00001) break;

      const EVec3f &pos = p[idx_0] + (p[idx_1] - p[idx_0]) * (depth - d0) / (d1 - d0);
      vtx.push_back( pos );
      tex.push_back( EVec3f(pos[0] / cx, pos[1] / cy, pos[2] / cz));
      if (kk > 1) ids.push_back( Poly(I, I + kk - 1, I + kk) );
    }
  }


  glDisable(GL_CULL_FACE);

  glDisable(GL_LIGHTING);
  glEnable(GL_BLEND);
  glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
  glEnable(GL_DEPTH_TEST);
  glDepthMask(false);

  glEnableClientState(GL_VERTEX_ARRAY);
  glEnableClientState(GL_TEXTURE_COORD_ARRAY);
  glVertexPointer(3, GL_FLOAT, 0, vtx.data());
  glTexCoordPointer(3, GL_FLOAT, 0, tex.data());
  glDrawElements(GL_TRIANGLES, 3 * (int)ids.size(), GL_UNSIGNED_INT, ids.data());
  glDisableClientState(GL_VERTEX_ARRAY);
  glDisableClientState(GL_TEXTURE_COORD_ARRAY);

  glDisable(GL_DEPTH_TEST);
  glDepthMask(true);
}
