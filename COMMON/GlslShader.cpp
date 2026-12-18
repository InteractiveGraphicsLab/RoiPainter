#pragma unmanaged

#include "GlslShader.h"
#include <iostream>
#include <map>
#include <vector>

#pragma warning(disable : 4996)
//床井先生のページ参照 http://marina.sys.wakayama-u.ac.jp/~tokoi/?date=20051006



//------------------------------------------------------------------
// シェーダのソース（もとは shader/*.glsl だったもの）
//------------------------------------------------------------------

// crssecVtx.glsl : 断面用の頂点シェーダ
static const char* SRC_CRSSEC_VTX = R"GLSL(#version 120

varying vec3 globalPos;

void main(void)
{
  gl_Position    = gl_ModelViewProjectionMatrix * gl_Vertex;
  globalPos      = gl_Vertex.xyz;
  gl_TexCoord[0] = gl_MultiTexCoord0;
}
)GLSL";



// crssecFlg.glsl : 断面（画像だけ）
static const char* SRC_CRSSEC_FLG = R"GLSL(#version 120
uniform sampler3D u_img3_vol ;
uniform sampler3D u_img3_gMag;

uniform bool      u_gMag       ;

void main(void)
{
  float imgI;
  if( u_gMag ) imgI = texture3D(u_img3_gMag, gl_TexCoord[0].xyz).x;
  else         imgI = texture3D(u_img3_vol , gl_TexCoord[0].xyz).x;
  gl_FragColor = vec4(imgI, imgI, imgI, 1 );
}
)GLSL";



// crssecFlg_Seg.glsl : 断面（前景 255 を緑、flg 0 はマスクの色）
static const char* SRC_CRSSEC_FLG_SEG = R"GLSL(#version 120
uniform sampler3D u_img3_vol ;
uniform sampler3D u_img3_gMag;
uniform sampler3D u_img3_flg ;
uniform sampler3D u_img3_mask;
uniform sampler1D u_img1_mskC;

uniform bool      u_doHL       ;
uniform bool      u_gMag       ;

const float COEF_1_255_2   = 0.00196;

//u_img3_flg  0  - non target
//            1  - background
//           255 - foreground

void main(void)
{
  float imgI;
  if( u_gMag ) imgI = texture3D(u_img3_gMag, gl_TexCoord[0].xyz).x;
  else         imgI = texture3D(u_img3_vol , gl_TexCoord[0].xyz).x;

  gl_FragColor = vec4(imgI, imgI, imgI, 1 );

  if( u_doHL )
  {
    float imgFlg = texture3D( u_img3_flg, gl_TexCoord[0].xyz ).x;

    if( imgFlg > 1 - COEF_1_255_2) //flg == 255
    {
      gl_FragColor.y = 1.0;
    }
    else if( imgFlg < COEF_1_255_2) //flg == 0
    {
      float maskID = texture3D(u_img3_mask, gl_TexCoord[0].xyz).x;
      if (maskID > 0)
      {
        vec4  color = texture1D(u_img1_mskC, maskID + COEF_1_255_2);
        gl_FragColor.xyz = 0.5 * (color.xyz + vec3(imgI, imgI, imgI));
      }
      else
      {
        gl_FragColor.xyz = vec3(imgI, imgI, imgI);
      }
    }
  }
}
)GLSL";



// crssecFlg_Msk.glsl : 断面（マスクの色）
static const char* SRC_CRSSEC_FLG_MSK = R"GLSL(#version 120
uniform sampler3D u_img3_vol ;
uniform sampler3D u_img3_gMag;
uniform sampler3D u_img3_mask;
uniform sampler1D u_img1_mskC;

uniform bool      u_doHL       ;
uniform bool      u_gMag       ;

const float COEF_1_255_2   = 0.00196;


void main(void)
{
  float imgI;
  if( u_gMag ) imgI = texture3D(u_img3_gMag, gl_TexCoord[0].xyz).x;
  else         imgI = texture3D(u_img3_vol , gl_TexCoord[0].xyz).x;

  gl_FragColor = vec4(imgI, imgI, imgI, 1 );

  if( u_doHL )
  {
    float maskID  = texture3D( u_img3_mask, gl_TexCoord[0].xyz ).x  ;
    if (maskID > 0)
    {
      vec4  color = texture1D(u_img1_mskC, maskID + COEF_1_255_2);
      gl_FragColor.xyz = 0.5 * (color.xyz + vec3(imgI, imgI, imgI));
    }
  }
}
)GLSL";



// crssecFlg_LRG.glsl : 断面（3D LocalRGrow。前景 255 を赤、flg 2 を青）
static const char* SRC_CRSSEC_FLG_LRG = R"GLSL(#version 120
uniform sampler3D u_img3_vol ;
uniform sampler3D u_img3_gMag;
uniform sampler3D u_img3_flg ;
uniform sampler3D u_img3_mask;
uniform sampler1D u_img1_mskC;

uniform bool      u_doHL       ;
uniform bool      u_gMag       ;

const float COEF_1_255_2 = 0.00196; // 1/255/2

//u_img3_flg  0  - non target
//            1  - trgt back
//            2  - negative
//            3  - now
//           255 - foreground



void main(void)
{
  float imgI;
  if( u_gMag ) imgI = texture3D(u_img3_gMag, gl_TexCoord[0].xyz).x;
  else         imgI = texture3D(u_img3_vol , gl_TexCoord[0].xyz).x;

  gl_FragColor = vec4(imgI, imgI, imgI, 1 );

  if( u_doHL )
  {

    float imgFlg = texture3D( u_img3_flg, gl_TexCoord[0].xyz ).x;

    if( imgFlg > 1 - COEF_1_255_2) //flg == 255
    {
      gl_FragColor.x = 1.0;
    }
    else if( COEF_1_255_2*3 < imgFlg && imgFlg < COEF_1_255_2*5) //flg == 2
    {
      gl_FragColor.x -= 0.3;
      gl_FragColor.y -= 0.3;
      gl_FragColor.z += 0.8;
    }
    else if( imgFlg < COEF_1_255_2) //flg == 0
    {
      float maskID  = texture3D( u_img3_mask, gl_TexCoord[0].xyz).x;
      vec4  color   = texture1D(u_img1_mskC, maskID + COEF_1_255_2).xyzw;
      gl_FragColor.xyz = 0.5 * (color.xyz + vec3( imgI, imgI, imgI ));
    }
  }
}
)GLSL";



// volVtx.glsl : ボリューム用の頂点シェーダ
static const char* SRC_VOL_VTX = R"GLSL(#version 120
varying vec3 worldCoord;
varying vec3 globalPos ; //only for polar Cd rendering


void main(void)
{
  gl_Position    = gl_ModelViewProjectionMatrix * gl_Vertex;
  worldCoord.xyz = gl_Position.xyz; //ftransform();
  globalPos      = gl_Vertex.xyz;
  gl_TexCoord[0] = gl_MultiTexCoord0;
}



//gl_Vertex                      : input vertex position
//gl_ModelViewProjectionMatrix   : Top of the matrix stack
//worldCoord                     : position of the vertex (varying to send fragment shader)
)GLSL";



// volFlg.glsl : ボリューム（画像だけ）
static const char* SRC_VOL_FLG = R"GLSL(#version 120
uniform sampler3D u_img3_vol ;
uniform sampler3D u_img3_gMag ;
uniform sampler1D u_img1_tf  ;
uniform sampler1D u_img1_psu ;

uniform float     u_alpha      ;
uniform bool      u_doPseudo   ;
uniform bool      u_useGMag    ;
uniform vec4      u_texCdOfst  ; //(x,y,z,0)

varying vec3 worldCoord;


vec3 calcGradDir( const float pivC, vec3  texCd     )
{
  float px = pivC - texture3D( u_img3_vol, texCd + u_texCdOfst.xww).x+ 0.001;
  float py = pivC - texture3D( u_img3_vol, texCd + u_texCdOfst.wxw).x;
  float pz = pivC - texture3D( u_img3_vol, texCd + u_texCdOfst.wwx).x;
  return normalize( vec3( px, py,pz ) );
}


const vec3  lightPos = vec3( 5000, 5000, 1000);

vec3  phogShading( const vec3 objPos, const vec3 baseColor, const vec3 N)
{
  vec3 L = normalize( lightPos - objPos );
  float diffK = abs( dot(N,L) )        ;
  return (diffK + 0.2) * baseColor;
}



void main(void)
{
  float imgI  = texture3D( u_img3_vol , gl_TexCoord[0].xyz ).x;

  if( u_doPseudo ) gl_FragColor.xyz = texture1D( u_img1_psu, imgI ).xyz;
  else               gl_FragColor.xyz = vec3( imgI, imgI, imgI );

  vec3 N = calcGradDir( imgI, gl_TexCoord[0].xyz ) ;
  gl_FragColor.xyz = phogShading( worldCoord, gl_FragColor.xyz, N );
  gl_FragColor.w   = u_alpha * texture1D( u_img1_tf, imgI ).x;
  if( u_useGMag )
  {
    float imgGM = texture3D( u_img3_gMag, gl_TexCoord[0].xyz ).x;
    gl_FragColor.w *= texture1D( u_img1_tf, imgGM ).y;
  }
}
)GLSL";



// volFlg_Seg.glsl : ボリューム（前景 255 を緑、ほかの ROI の表示もできる）
static const char* SRC_VOL_FLG_SEG = R"GLSL(#version 120
uniform sampler3D u_img3_vol ;
uniform sampler3D u_img3_gMag ;
uniform sampler3D u_img3_flg ;
uniform sampler3D u_img3_mask;
uniform sampler1D u_img1_tf  ;
uniform sampler1D u_img1_psu ;
uniform sampler1D u_img1_mskC;

uniform float     u_alpha      ;
uniform bool      u_doPseudo   ;
uniform bool      u_useGMag    ;
uniform bool      u_doHL       ;
uniform vec4      u_texCdOfst  ; //(x,y,z,0)
uniform vec4      u_eyePos     ;
uniform bool      u_doOtherROIs; // show other ROIs

varying vec3 worldCoord;


vec3 calcGradDir( const float pivC, vec3  texCd     )
{
  float px = pivC - texture3D( u_img3_vol, texCd + u_texCdOfst.xww).x+ 0.001;
  float py = pivC - texture3D( u_img3_vol, texCd + u_texCdOfst.wxw).x;
  float pz = pivC - texture3D( u_img3_vol, texCd + u_texCdOfst.wwx).x;
  return normalize( vec3( px, py,pz ) );
}

const vec3  lightPos = vec3( 5000, 5000, 1000);
const vec3  Ks       = vec3( 0.6 , 0.6 , 0.6 );
const float Shin     = 128;

vec3  phogShading( const vec3 objPos, const vec3 baseColor, const vec3 N)
{
  vec3 L = normalize( lightPos - objPos );
  vec3 V = normalize( u_eyePos.xyz - objPos );
  vec3 R = normalize( 2 * dot( L, N ) * N - L );

  float diffK =      abs( dot(N,L) )        ;
  float specK = pow( abs( dot(R,V) ), Shin );

  return (diffK + 0.2) * baseColor + specK * Ks ;
}


const float COEF_1_255     = 0.00392;
const float COEF_1_255_2   = 0.00196;

//imgFlg
//   1: background
// 255: foreground

void main(void)
{
  float imgI   = texture3D( u_img3_vol , gl_TexCoord[0].xyz ).x;
  float imgFlg = texture3D( u_img3_flg , gl_TexCoord[0].xyz ).x;

  //defould color and trans
  gl_FragColor.xyz = u_doPseudo ? texture1D( u_img1_psu, imgI ).xyz :
                                  vec3( imgI, imgI, imgI );
  gl_FragColor.w = u_alpha * texture1D( u_img1_tf, imgI ).x;
  if( u_useGMag )
  {
    float imgGM = texture3D( u_img3_gMag, gl_TexCoord[0].xyz ).x;
    gl_FragColor.w *= texture1D( u_img1_tf, imgGM ).y;
  }


  bool isForeVoxel = imgFlg > 1-COEF_1_255; // imgFlg = 255

  if( u_doHL && isForeVoxel )
  {
    //foreground
    gl_FragColor.xyz = vec3(0,1,0);
    gl_FragColor.w = 1.0;
  }
  else if ( u_doOtherROIs )
  {
    float maskID  = texture3D( u_img3_mask, gl_TexCoord[0].xyz ).x;
    if (maskID > COEF_1_255_2 )
    {
      //mask color
      vec4  color   = texture1D( u_img1_mskC, maskID + COEF_1_255_2).xyzw;
      gl_FragColor.xyz = 0.8 * color.xyz + 0.2 * vec3( imgI, imgI, imgI );
      gl_FragColor.w   = 0.5;//color.w ;
    }
  }

  vec3 N = calcGradDir( imgI, gl_TexCoord[0].xyz ) ;
  gl_FragColor.xyz = phogShading( worldCoord, gl_FragColor.xyz, N );
}
)GLSL";



// volFlg_Msk.glsl : ボリューム（マスクの色）
static const char* SRC_VOL_FLG_MSK = R"GLSL(#version 120
uniform sampler3D u_img3_vol ;
uniform sampler3D u_img3_mask;
uniform sampler1D u_img1_mskC;
uniform vec4      u_texCdOfst  ; //(x,y,z,0)
uniform vec4      u_eyePos     ;

varying vec3 worldCoord;


vec3 calcGradDir( const float pivC, vec3  texCd     )
{
  float px = pivC - texture3D( u_img3_vol, texCd + u_texCdOfst.xww).x+ 0.001;
  float py = pivC - texture3D( u_img3_vol, texCd + u_texCdOfst.wxw).x;
  float pz = pivC - texture3D( u_img3_vol, texCd + u_texCdOfst.wwx).x;
  return normalize( vec3( px, py,pz ) );
}


const vec3  lightPos = vec3( 5000, 5000, 1000);
const vec3  Ks       = vec3( 0.6 , 0.6 , 0.6 );
const float Shin     = 128;

vec3  phogShading( const vec3 objPos, const vec3 baseColor, const vec3 N)
{
  vec3 L = normalize( lightPos - objPos );
  vec3 V = normalize( u_eyePos.xyz - objPos );
  vec3 R = normalize( 2 * dot( L, N ) * N - L );

  float diffK =      abs( dot(N,L) )        ;
  float specK = pow( abs( dot(R,V) ), Shin );

  return (diffK + 0.2) * baseColor + specK * Ks ;
}


const float COEF_1_255_2   = 0.00196;


void main(void)
{
  float imgI    = texture3D( u_img3_vol , gl_TexCoord[0].xyz ).x;
  float maskID  = texture3D( u_img3_mask, gl_TexCoord[0].xyz ).x;
  vec4  color   = texture1D( u_img1_mskC, maskID + COEF_1_255_2).xyzw;

  gl_FragColor.xyz = 0.8 * color.xyz + 0.2 * vec3( imgI, imgI, imgI );
  gl_FragColor.w   = color.w ;

  vec3 N = calcGradDir( imgI, gl_TexCoord[0].xyz ) ;
  gl_FragColor.xyz = phogShading( worldCoord, gl_FragColor.xyz, N );
}
)GLSL";



// volFlg_LRG.glsl : ボリューム（3D LocalRGrow。前景 255 を緑、flg 2 を青）
static const char* SRC_VOL_FLG_LRG = R"GLSL(#version 120
uniform sampler3D u_img3_vol ;
uniform sampler3D u_img3_gMag ;
uniform sampler3D u_img3_flg ;
uniform sampler3D u_img3_mask;
uniform sampler1D u_img1_tf  ;
uniform sampler1D u_img1_psu ;
uniform sampler1D u_img1_mskC;

uniform float     u_alpha      ;
uniform bool      u_doPseudo   ;
uniform bool      u_useGMag    ;
uniform bool      u_doHL       ;
uniform bool      u_doOtherROIs;
uniform vec4      u_texCdOfst  ; //(x,y,z,0)
uniform vec4      u_eyePos     ;



varying vec3 worldCoord;


vec3 calcGradDir( const float pivC, vec3  texCd     )
{
  float px = pivC - texture3D( u_img3_vol, texCd + u_texCdOfst.xww).x+ 0.001;
  float py = pivC - texture3D( u_img3_vol, texCd + u_texCdOfst.wxw).x;
  float pz = pivC - texture3D( u_img3_vol, texCd + u_texCdOfst.wwx).x;
  return normalize( vec3( px, py,pz ) );
}


const vec3  lightPos = vec3( 5000, 5000, 1000);
const vec3  Ks       = vec3( 0.6 , 0.6 , 0.6 );
const float Shin     = 128;

vec3  phogShading( const vec3 objPos, const vec3 baseColor, const vec3 N)
{
  vec3 L = normalize( lightPos - objPos );
  vec3 V = normalize( u_eyePos.xyz - objPos );
  vec3 R = normalize( 2 * dot( L, N ) * N - L );

  float diffK =      abs( dot(N,L) )        ;
  float specK = pow( abs( dot(R,V) ), Shin );

  return (diffK + 0.2) * baseColor + specK * Ks ;
}


const float COEF_1_255     = 0.00392;
const float COEF_1_255_2   = 0.00196;


void main(void)
{
  float imgI   = texture3D( u_img3_vol, gl_TexCoord[0].xyz ).x;
  float imgFlg = texture3D( u_img3_flg, gl_TexCoord[0].xyz ).x;

  gl_FragColor.xyz = u_doPseudo ? texture1D( u_img1_psu, imgI ).xyz :
                                  vec3( imgI, imgI, imgI );
  gl_FragColor.w = u_alpha * texture1D( u_img1_tf, imgI ).x;
  if( u_useGMag )
  {
    float imgGM = texture3D( u_img3_gMag, gl_TexCoord[0].xyz ).x;
    gl_FragColor.w *= texture1D( u_img1_tf, imgGM ).y;
  }

  bool isForeVoxel = imgFlg > 1-COEF_1_255;
  bool isBackVoxel = COEF_1_255_2*3 < imgFlg && imgFlg < COEF_1_255_2*5;

  if( u_doHL && isForeVoxel )
  {
    gl_FragColor.xyz = vec3(0,1,0);
    gl_FragColor.w = 1.0;
  }
  else if( u_doHL && isBackVoxel )
  {
    gl_FragColor.xyz = vec3(0,0,1);
    gl_FragColor.w = 0.3;
  }
  else if ( u_doOtherROIs )
  {
    float maskID  = texture3D( u_img3_mask, gl_TexCoord[0].xyz ).x;
    if (maskID > COEF_1_255_2 )
    {
      //mask color
      vec4  color   = texture1D( u_img1_mskC, maskID + COEF_1_255_2).xyzw;
      gl_FragColor.xyz = 0.8 * color.xyz + 0.2 * vec3( imgI, imgI, imgI );
      gl_FragColor.w   = 0.5;//color.w ;
    }
  }

  vec3 N = calcGradDir( imgI, gl_TexCoord[0].xyz ) ;
  gl_FragColor.xyz = phogShading( worldCoord, gl_FragColor.xyz, N );

}
)GLSL";



// cagemeshVtx.glsl : ケージメッシュ用の頂点シェーダ（4D）
static const char* SRC_CAGEMESH_VTX = R"GLSL(#version 120
varying vec3 worldCoord ;
varying vec3 worldNormal;


void main(void)
{
  gl_Position    = gl_ModelViewProjectionMatrix * gl_Vertex;
  worldCoord.xyz = gl_Vertex.xyz;
  worldNormal    = normalize(gl_NormalMatrix * gl_Normal);

  gl_TexCoord[0] = gl_MultiTexCoord0;
}



//gl_Vertex                      : input vertex position
//gl_ModelViewProjectionMatrix   : Top of the matrix stack
//worldCoord                     : position of the vertex (varying to send fragment shader)
)GLSL";



// cagemeshFrg.glsl : ケージメッシュ（4D。断面の近くを帯で強調する）
static const char* SRC_CAGEMESH_FRG = R"GLSL(#version 120
uniform float u_cuboid_w;
uniform float u_cuboid_h;
uniform float u_cuboid_d;
uniform float u_opacity;

uniform float u_crssec_x_01;
uniform float u_crssec_y_01;
uniform float u_crssec_z_01;


varying vec3 worldCoord;
varying vec3 worldNormal;


//phone shading parameters
const vec3  basecolor = vec3( 0.8, 0.8, 0);
const vec3  lightPos  = vec3( 5000, 5000, 1000);

const float offset = 0.003;


vec3  phogShading( const vec3 objPos, const vec3 normal)
{
  vec3 L = normalize( lightPos - objPos );
  float diffK = abs( dot( normal, L) )   ;
  return (diffK + 0.2) * basecolor;
}


void main(void)
{
  //position = worldCorrd.x / cuboid.w
  float posx_ofst = abs( worldCoord.x / u_cuboid_w - u_crssec_x_01);
  float posy_ofst = abs( worldCoord.y / u_cuboid_h - u_crssec_y_01);
  float posz_ofst = abs( worldCoord.z / u_cuboid_d - u_crssec_z_01);

  if ( posx_ofst < offset || posy_ofst < offset || posz_ofst < offset )
  {
    float minv = min(posx_ofst, min(posy_ofst, posz_ofst) );
    gl_FragColor.xyz = vec3(0.3, 1.0- 10 * minv, 0.3);
    gl_FragColor.w = 1.0;
  }
  else
  {
    gl_FragColor.xyz = phogShading( worldCoord.xyz, worldNormal );
    gl_FragColor.w = u_opacity;
  }
}
)GLSL";



//------------------------------------------------------------------
// シェーダのコンパイルとリンク
//------------------------------------------------------------------

//by Tokoi Sensei
static void PrintShaderInfoLog(GLuint shader, const char* name)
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
      std::cout << "InfoLog (" << name << "):\n";
      std::cout <<  infoLog << "\n\n";
      free(infoLog);
    }
    else
    {
      std::cout << "Could not allocate InfoLog buffer.\n";
    }
  }
}



// プログラムのリンクのログを表示する（PrintShaderInfoLog と同じ形）
static void PrintProgramInfoLog(GLuint program, const char* name)
{
  GLsizei bufSize;
  glGetProgramiv(program, GL_INFO_LOG_LENGTH, &bufSize);

  if (bufSize > 1) {
    GLchar *infoLog = (GLchar *)malloc(bufSize);

    if (infoLog != NULL) {
      GLsizei length;
      glGetProgramInfoLog(program, bufSize, &length, infoLog);
      std::cout << "Program InfoLog (" << name << "):\n";
      std::cout <<  infoLog << "\n\n";
      free(infoLog);
    }
    else
    {
      std::cout << "Could not allocate InfoLog buffer.\n";
    }
  }
}



// 頂点シェーダとフラグメントシェーダのソースをコンパイル・リンクしてプログラムを作る
// 失敗したときは false を返し、gl_program は 0（シェーダなし）にする
static bool InitializeShader(
    const char* vtx_src,
    const char* frg_src,
    const char* name,
    GLuint& gl_program)
{
  std::cout << "initializeShader (" << name << ")\n";
  GLuint  vertShaderId;
  GLuint  fragShaderId;

  // gen shader object and set shader programs
  vertShaderId = glCreateShader(GL_VERTEX_SHADER);
  fragShaderId = glCreateShader(GL_FRAGMENT_SHADER);
  glShaderSource(vertShaderId, 1, &vtx_src, NULL);
  glShaderSource(fragShaderId, 1, &frg_src, NULL);

  // compile vertex shader and fragment shader
  GLint isCompiled;
  glCompileShader(vertShaderId);
  glGetShaderiv(vertShaderId, GL_COMPILE_STATUS, &isCompiled);
  if (isCompiled == GL_FALSE) {
    std::cout << "Compile error in vertex shader.\n";
    PrintShaderInfoLog(vertShaderId, name);
    return false;
  }
  PrintShaderInfoLog(vertShaderId, name); // コンパイルが成功しても、警告があれば表示する

  glCompileShader(fragShaderId);
  glGetShaderiv(fragShaderId, GL_COMPILE_STATUS, &isCompiled);
  if (isCompiled == GL_FALSE) {
    std::cout << "Compile error in fragment shader.\n";
    PrintShaderInfoLog(fragShaderId, name);
    return false;
  }
  PrintShaderInfoLog(fragShaderId, name); // コンパイルが成功しても、警告があれば表示する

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
    std::cout << "Link error (" << name << ").\n";
    PrintProgramInfoLog(gl_program, name);
    glDeleteProgram(gl_program);
    gl_program = 0;
    return false;
  }
  PrintProgramInfoLog(gl_program, name); // リンクが成功しても、警告があれば表示する

  std::cout << "success initialize shader!!\n";

  return true;
}



//------------------------------------------------------------------
// GlslShader
//------------------------------------------------------------------

GlslShader::GlslShader(const char* vtx_src, const char* frg_src, const char* name) :
  m_vtx_src(vtx_src), m_frg_src(frg_src), m_name(name)
{
  m_gl_program = 0;
  m_b_initialized = false;
}



void GlslShader::BindProgram()
{
  if (!m_b_initialized)
  {
    InitializeShader(m_vtx_src, m_frg_src, m_name, m_gl_program);
    m_b_initialized = true;
  }
  glUseProgram(m_gl_program);
}



void GlslShader::BindCrssec
(
  int UnitID_vol ,//3D volume
  int UnitID_gMag,//3D gradient magnitude
  int UnitID_flg ,//3D flag
  int UnitID_mask,//3D mask id
  int UnitID_mskC,//1D mask color
  EVec3i reso,
  bool   gMag,    //draw gradient magnitude (u_gMag)
  bool   doHL     //highlight (u_doHL)
)
{
  BindProgram();
  glUniform1i(glGetUniformLocation(m_gl_program, "u_img3_vol"), UnitID_vol);
  glUniform1i(glGetUniformLocation(m_gl_program, "u_img3_gMag"), UnitID_gMag);
  glUniform1i(glGetUniformLocation(m_gl_program, "u_img3_flg"), UnitID_flg);
  glUniform1i(glGetUniformLocation(m_gl_program, "u_img3_mask"), UnitID_mask);
  glUniform1i(glGetUniformLocation(m_gl_program, "u_img1_mskC"), UnitID_mskC);
  glUniform1i(glGetUniformLocation(m_gl_program, "u_gMag"), gMag ? 1 : 0);
  glUniform1i(glGetUniformLocation(m_gl_program, "u_doHL"), doHL ? 1 : 0);
  glUniform4f(glGetUniformLocation(m_gl_program, "u_texCdOfst"), (GLfloat)1.0 / reso[0], (GLfloat)1.0 / reso[1], (GLfloat)1.0 / reso[2], 0);
}



void GlslShader::BindVolume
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
)
{
  BindProgram();
  glUniform1i(glGetUniformLocation(m_gl_program, "u_img3_vol" ), UnitID_vol);
  glUniform1i(glGetUniformLocation(m_gl_program, "u_img3_gMag"), UnitID_gMag);
  glUniform1i(glGetUniformLocation(m_gl_program, "u_img3_flg" ), UnitID_flg);
  glUniform1i(glGetUniformLocation(m_gl_program, "u_img3_mask"), UnitID_mask);
  glUniform1i(glGetUniformLocation(m_gl_program, "u_img1_tf"  ), UnitID_tf);
  glUniform1i(glGetUniformLocation(m_gl_program, "u_img1_psu" ), UnitID_psu);
  glUniform1i(glGetUniformLocation(m_gl_program, "u_img1_mskC"), UnitID_mskC);
  glUniform1f(glGetUniformLocation(m_gl_program, "u_alpha"    ), alpha);
  glUniform1i(glGetUniformLocation(m_gl_program, "u_doPseudo" ), doPseudo ? 1 : 0);
  glUniform1i(glGetUniformLocation(m_gl_program, "u_doOtherROIs"), b_vis_other_rois ? 1 : 0);
  glUniform1i(glGetUniformLocation(m_gl_program, "u_doHL"       ), b_highlight      ? 1 : 0);
  glUniform1i(glGetUniformLocation(m_gl_program, "u_useGMag"    ), b_use_gmag       ? 1 : 0);
  glUniform4f(glGetUniformLocation(m_gl_program, "u_texCdOfst"), (GLfloat)1.0 / reso[0], (GLfloat)1.0 / reso[1], (GLfloat)1.0 / reso[2], 0);
  glUniform4f(glGetUniformLocation(m_gl_program, "u_eyePos"   ), (GLfloat)camPos[0], (GLfloat)camPos[1], (GLfloat)camPos[2], 0);
}



void GlslShader::BindCageMesh
(
  float crssec_x_01,
  float crssec_y_01,
  float crssec_z_01,
  float opacity,
  const EVec3f& cuboid
)
{
  BindProgram();
  glUniform1f(glGetUniformLocation(m_gl_program, "u_crssec_x_01"), crssec_x_01);
  glUniform1f(glGetUniformLocation(m_gl_program, "u_crssec_y_01"), crssec_y_01);
  glUniform1f(glGetUniformLocation(m_gl_program, "u_crssec_z_01"), crssec_z_01);
  glUniform1f(glGetUniformLocation(m_gl_program, "u_cuboid_w"), cuboid[0]);
  glUniform1f(glGetUniformLocation(m_gl_program, "u_cuboid_h"), cuboid[1]);
  glUniform1f(glGetUniformLocation(m_gl_program, "u_cuboid_d"), cuboid[2]);
  glUniform1f(glGetUniformLocation(m_gl_program, "u_opacity"), opacity);
}



//------------------------------------------------------------------
// インスタンスの取り出し
//------------------------------------------------------------------

GlslShader& GlslShader::GetCrssecNormal()
{
  static GlslShader shader(SRC_CRSSEC_VTX, SRC_CRSSEC_FLG, "crssecFlg");
  return shader;
}



GlslShader& GlslShader::GetCrssecSeg()
{
  static GlslShader shader(SRC_CRSSEC_VTX, SRC_CRSSEC_FLG_SEG, "crssecFlg_Seg");
  return shader;
}



GlslShader& GlslShader::GetCrssecMask()
{
  static GlslShader shader(SRC_CRSSEC_VTX, SRC_CRSSEC_FLG_MSK, "crssecFlg_Msk");
  return shader;
}



GlslShader& GlslShader::GetCrssecLRG()
{
  static GlslShader shader(SRC_CRSSEC_VTX, SRC_CRSSEC_FLG_LRG, "crssecFlg_LRG");
  return shader;
}



GlslShader& GlslShader::GetVolumeNormal()
{
  static GlslShader shader(SRC_VOL_VTX, SRC_VOL_FLG, "volFlg");
  return shader;
}



GlslShader& GlslShader::GetVolumeSeg()
{
  static GlslShader shader(SRC_VOL_VTX, SRC_VOL_FLG_SEG, "volFlg_Seg");
  return shader;
}



GlslShader& GlslShader::GetVolumeMask()
{
  static GlslShader shader(SRC_VOL_VTX, SRC_VOL_FLG_MSK, "volFlg_Msk");
  return shader;
}



GlslShader& GlslShader::GetVolumeLRG()
{
  static GlslShader shader(SRC_VOL_VTX, SRC_VOL_FLG_LRG, "volFlg_LRG");
  return shader;
}



GlslShader& GlslShader::GetCageMesh()
{
  static GlslShader shader(SRC_CAGEMESH_VTX, SRC_CAGEMESH_FRG, "cagemesh");
  return shader;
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
