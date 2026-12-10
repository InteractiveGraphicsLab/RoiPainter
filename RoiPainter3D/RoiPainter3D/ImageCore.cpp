#pragma unmanaged
#include "ImageCore.h"
#include "tmath.h"
#include "tmarchingcubes.h"
#include "tdcmtk.h"
#include "tvolumeutil.h"
#include "tcolor.h"
#include "./Mode/ModeSegGCut.h"
#include <iostream>

#pragma managed
#include "timageloader.h"
#include "FormStackOrder.h"
#include "FormIntegerSelection.h"
#include "CliMessageBox.h"

#pragma unmanaged

using namespace RoiPainter3D;



ImageCore::ImageCore()
{
  std::cout << "CONSTRUCTOR ImageCore ...\n";

  m_vol_orig = 0;
  LoadVolume("init","init");
  m_img_maskcolor.Allocate(256);
  m_active_maskid = -1;

  std::cout << "CONSTRUCTOR ImageCore ...DONE\n";
}



bool ImageCore::LoadVolume(std::string fname, std::string fext)
{
  std::vector<std::string> fnames;
  fnames.push_back( fname );
  return LoadVolume( fnames, fext );
}



bool ImageCore::LoadVolume(std::vector<std::string> fnames, std::string fext)
{
  if (fnames.size() == 0) return false;

  const int L = (int)fext.length();

  int trgtId =
    (fnames.size() == 1 && (fext == "traw3D_ss"                     )) ? 0 :
    (fnames.size() == 1 && (fext == "dcm" || fext == "DCM" || L == 0)) ? 1 :
    (fnames.size() == 1 && (fext == "fav" || fext == "FAV"          )) ? 2 :
    (fnames.size() >  1 && (fext == "dcm" || fext == "DCM" || L == 0)) ? 3 :
    (fnames.size() >  1 && (fext == "bmp" || fext == "BMP"          )) ? 4 :
    (fnames.size() >  1 && (fext == "tif" || fext == "TIF"          )) ? 4 : -1;

  if ( m_vol_orig  ) delete[] m_vol_orig  ;
  if ( m_vol_origgm) delete[] m_vol_origgm;
  m_vol_orig   = 0;
  m_vol_origgm = 0;

  bool success = false;
  //3D
  if ( trgtId == 0 && LoadTraw3d<short>(fnames[0], m_reso, m_pitch, m_vol_orig) ) success = true;
  if ( trgtId == 1 && LoadDcm3d        (fnames[0], m_reso, m_pitch, m_vol_orig) ) success = true;
  if ( trgtId == 3 && LoadDcm3dSlices  (fnames   , m_reso, m_pitch, m_vol_orig) ) success = true;
  if ( trgtId == 4 && LoadImageSlices  (fnames   , m_reso, m_pitch, m_vol_orig) ) success = true;
  if ( trgtId == 2) CLI_MessageBox_OK_Show("fav loader is under construction.", "message");

  bool strangePitch = m_pitch[0] <= 0 || m_pitch[1] <= 0 || m_pitch[2] <= 0;

  if( success && strangePitch )
  {
    m_pitch[0] = m_pitch[1] = m_pitch[2] = 1;
    CLI_MessageBox_OK_Show("Pitch情報を読み込めませんでした。\n正しい値をダイアログより指定してください.", "message");
  }

  if (success)
  {
    m_filepath = fnames[0];

    if( trgtId == 3 && !strangePitch)
    {
      CLI_MessageBox_OK_Show("Dicom Sliceを読み込みました。\n dcm属性値より画像のスタック方向を自動決定しました。\n（念のため左右反転の有無を確認してください。）", "message");
    }
    else
    {
      int flg = RoiPainter3D::formStackOrder_showModalDialog();
      //if (flg == 1) t_FlipVolumeInZ<short>(m_resolution[0], m_resolution[1], m_resolution[2], m_vol_orig);
      if (flg == 1) FlipVolumeInZ<short>( m_reso[0], m_reso[1], m_reso[2], m_vol_orig);
    }
  }
  else
  {
    m_filepath = "";
    GenDefaultVolume(0, 0, m_reso, m_pitch, m_vol_orig);
  }

  // post loading
  short minV, maxV;
  GetMaxMinOfArray<short>( m_reso[0]* m_reso[1] * m_reso[2], m_vol_orig, minV, maxV);

  m_vol_origgm = new float[m_reso[0]* m_reso[1] * m_reso[2]];
  m_vol      .Allocate( m_reso );
  m_vol_flag .Allocate( m_reso );
  m_vol_mask .Allocate( m_reso );
  m_vol_gm   .Allocate( m_reso );

  m_vol     .SetValue(m_vol_orig, minV, maxV);
  m_vol_flag.SetAllZero();
  m_vol_mask.SetAllZero();

  m_mask_data.clear();
  m_mask_data.push_back( MaskData("bckGrnd", EVec3i(0,0,0), 0, 0 ) );

  m_vol_minmax  << minV, maxV;

  UpdateGradMagnituteVolume();

  ModeSegGCut::getInst()->NewVolLoaded();

  return true;
}



void ImageCore::UpdateGradMagnituteVolume()
{
  const int N = m_reso[0] * m_reso[1] * m_reso[2];

  memset( m_vol_origgm, 0, sizeof(float) * N);
  Sobel3D(m_reso, m_vol_orig, m_vol_origgm);

  float minV, maxV;
  GetMaxMinOfArray<float>( N, m_vol_origgm, minV, maxV);

  const float c = 255.0f;
  for (int i = 0; i < N; ++i)
  {
    m_vol_origgm[i] = (m_vol_origgm[i] - minV) / (maxV - minV);
    m_vol_gm[i] = (byte)( 255 * m_vol_origgm[i] ) ;
  }

  m_vol_gm.SetUpdated();
}



void ImageCore::UpdateOGLVolume(short windowlv_min,  short windowlv_max)
{
  m_vol.SetValue( m_vol_orig, (short)windowlv_min, (short)windowlv_max);
}



void ImageCore::UpdateOGLMaskColorImg()
{
  //gen mask color id
  m_img_maskcolor.SetZero();
  for (int i = 0; i < (int)m_mask_data.size(); ++i)
  {
    m_img_maskcolor[4 * i + 0] = m_mask_data[i].m_color[0];
    m_img_maskcolor[4 * i + 1] = m_mask_data[i].m_color[1];
    m_img_maskcolor[4 * i + 2] = m_mask_data[i].m_color[2];
    m_img_maskcolor[4 * i + 3] = (int)(m_mask_data[i].m_alpha * 255);

    if (m_mask_data[i].m_b_drawsurface) m_img_maskcolor[4 * i + 3] = 0;
  }
  m_img_maskcolor.SetUpdated();
}



void  ImageCore::DrawMaskSurfaces()
{
  for (int i = 0; i < (int)m_mask_data.size(); ++i)
  {
    glEnable( GL_LIGHTING );
    glEnable( GL_LIGHT0 );
    glEnable( GL_LIGHT1 );
    glEnable( GL_LIGHT2 );
    glDisable(GL_CULL_FACE);
    glEnable( GL_BLEND );

    if( m_mask_data[i].m_b_drawsurface )
    {
      float  a  = (float)m_mask_data[i].m_alpha;
      EVec3i cd = m_mask_data[i].m_color;
      EVec4f c( cd[0]/500.0f, cd[1]/500.0f, cd[2]/500.0f, a);
      static float spec[4] = {0.5f,0.5f,0.5f, 1};
      m_mask_data[i].m_surface.Draw(c.data(), c.data(), spec, C_SHIN64);
    }
    glDisable( GL_BLEND );
  }
}



/////////////////////////////////////////////////////////////
//MASK IO////////////////////////////////////////////////////
void ImageCore::LoadMask(const char *fname)
{
  FILE* fp = fopen(fname, "rb");

  //save mask image
  int version, W,H,D;
  fread(&version, sizeof(int), 1, fp);
  fread(&W      , sizeof(int), 1, fp);
  fread(&H      , sizeof(int), 1, fp);
  fread(&D      , sizeof(int), 1, fp);

  if(W != m_reso[0] || H != m_reso[1] || D != m_reso[2] )
  {
    RoiPainter3D::CLI_MessageBox_OK_Show( "strange volume size\n", "caution");
    fclose( fp );
    return;
  }

  //read mask voxels
  fread( &m_vol_mask[0], sizeof(byte), W * H * D, fp);

  int flg = RoiPainter3D::formStackOrder_showModalDialog();
  if (flg == 1) m_vol_mask.FlipInZ();

  m_vol_mask.SetUpdated();

  //read mask status
  int maskN;
  fread(&maskN, sizeof(int), 1, fp);

  m_mask_data.clear();

  for (int i=0; i < maskN; ++i)
  {
    int lock, nLen;
    int col[3];
    double alpha;
    fread(&alpha, sizeof(double), 1, fp);
    fread(col   , sizeof(int   ), 3, fp);
    fread(&lock , sizeof(int   ), 1, fp);

    fread(&nLen , sizeof(int   ), 1, fp);
    char *name = new char[nLen + 1];
    fread(name, sizeof(char), nLen + 1, fp);

    std::cout << nLen << " " << name << "\n";

    m_mask_data.push_back( MaskData(std::string(name), EVec3i(col[0],col[1],col[2]), alpha, 0, lock?true:false) );

    delete[] name;
  }
  fclose(fp);
}



void ImageCore::SaveMask( const char* fname) const
{
  FILE* fp = fopen(fname, "wb");

  //save mask image
  int version = 0;
  fwrite(&version  , sizeof(int), 1, fp);
  fwrite(&m_reso[0], sizeof(int), 1, fp);
  fwrite(&m_reso[1], sizeof(int), 1, fp);
  fwrite(&m_reso[2], sizeof(int), 1, fp);
  fwrite(m_vol_mask.GetVolumePtr(), sizeof(byte), m_reso[0] * m_reso[1] * m_reso[2], fp);

  int maskN = (int)m_mask_data.size();
  fwrite(&maskN, sizeof(int), 1, fp);

  for( const auto &it : m_mask_data )
  {
    int iLock = it.m_b_locked;
    fwrite(&it.m_alpha      , sizeof(double), 1, fp);
    fwrite(it.m_color.data(), sizeof(int)   , 3, fp);
    fwrite(&iLock, sizeof(int), 1, fp);

    int nLen = (int)it.m_name.length();
    fwrite(&nLen          , sizeof(int ),  1    , fp);
    fwrite(it.m_name.c_str(), sizeof(char), nLen+1, fp);

    std::cout << nLen << " " << it.m_name.c_str() << "\n";
  }
  fclose(fp);
}



//////////////////////////////////////////////////////////
//Mask Manipulation///////////////////////////////////////

//todo unique pointerを利用する
//
// 0: locked mask id, 1: unlocked non-target, 255:target mask id
void ImageCore::GetFlgVolByMask_0_1_255(
    const int trgt_maskid,
    byte* flgvol //allocated
  )
{
  const int N = GetNumVoxels();

  byte *mask_locked = new byte[m_mask_data.size()];
  for( int i=0; i < m_mask_data.size(); ++i )
  {
    mask_locked[i] = m_mask_data[i].m_b_locked ? 1 : 0;
  }

#pragma omp parallel for
  for (int i = 0; i < N; ++i)
  {
    flgvol[i] = (m_vol_mask[i] == trgt_maskid) ? 255 :
                (mask_locked[m_vol_mask[i]]  ) ? 0 : 1;
  }

  delete[] mask_locked;
}



void ImageCore::ActiveMask_Delete  ()
{
  if (m_active_maskid < 0 || m_mask_data.size() <= m_active_maskid) return;

  if (m_active_maskid == 0)
  {
    CLI_MessageBox_OK_Show("0th region (background) cannot be removed", "caution");
    return;
  }

  if (CLI_MessageBox_YESNO_Show("Do you want to DELETE the selected mask?", "caution") == false) return;

  const int N = m_reso[0] * m_reso[1] * m_reso[2];

  byte* mask3d = m_vol_mask.GetVolumePtr();
#pragma omp parallel for
  for (int i = 0; i < N; ++i)
  {
    if (     mask3d[i] >  m_active_maskid) mask3d[i]--;
    else if (mask3d[i] == m_active_maskid) mask3d[i] = 0;
  }

  m_mask_data.erase( m_mask_data.begin() + m_active_maskid );
  m_active_maskid = 0;
  m_vol_mask.SetUpdated();
}



// map_old2new_id は 旧IDから新IDへの対応
// example 旧ID  0,1,2,3,4,5,6,7   (2,3,5がマージ対象)
//         新ID  0,1,x,x,2,x,3,4  x=5
//
//
void ImageCore::MargeMaskIDs (std::set<int> &ids)
{
  m_active_maskid = 0;

  //check zero
  bool b_zero_exist = false;
  for ( auto i : ids )
    if( i == 0 ) b_zero_exist = true;

  if (b_zero_exist)
  {
    const char *message = "0th region (background) cannot be marged";
    CLI_MessageBox_OK_Show( message, "CAUTION");
    return;
  }

  const int num_mask_id = (int)m_mask_data.size();

  //calc mapping and new_mask_data
  int *map_old2new_id = new int[ num_mask_id ];

  int tmp_id = 0;
  for ( int i = 0; i < num_mask_id; ++i)
  {
    if( ids.find(i) != ids.end() )
    {
      map_old2new_id[i] = num_mask_id - (int) ids.size();
    }
    else
    {
      map_old2new_id[i] = tmp_id;
      ++tmp_id;
    }
  }

  //modify vol mask
  const int N = GetNumVoxels();

#pragma omp parallel for
  for (int i = 0; i < N; ++i)
  {
    m_vol_mask[i] = map_old2new_id[m_vol_mask[i]];
  }
  m_vol_mask.SetUpdated();

  //modify mask data
  MaskData marge_maskdata = m_mask_data[ *ids.begin() ];
  for ( auto it = ids.rbegin(); it != ids.rend(); ++it)
  {
    m_mask_data.erase(m_mask_data.begin() + *it);
  }

  marge_maskdata.m_surface.Clear();
  marge_maskdata.m_b_drawsurface = false;
  m_mask_data.push_back( marge_maskdata );

  delete[] map_old2new_id;
}



void ImageCore::ActiveMask_Erode()
{
  std::cout << "mask erode...\n";
  if ( m_active_maskid <= 0 || m_mask_data.size() <= m_active_maskid) return;

  const int N = m_reso[0] * m_reso[1] * m_reso[2];

  byte* flgs = new byte[N];
  GetFlgVolByMask_0_1_255( m_active_maskid, flgs);

  Erode3D( m_reso, flgs);

#pragma omp parallel for
  for (int i = 0; i < N; ++i)
  {
    if (m_vol_mask[i] == m_active_maskid && flgs[i] == 1)
    {
      m_vol_mask[i] = 0;
    }
  }

  m_vol_mask.SetUpdated();
  delete[] flgs;

  std::cout << "mask erode...DONE\n";
}



void ImageCore::ActiveMask_Dilate  ()
{
  if ( m_active_maskid <= 0 || m_mask_data.size() <= m_active_maskid) return;

  std::cout << "mask dilate...\n";
  const int N = m_reso[0] * m_reso[1] * m_reso[2];

  byte* flgs = new byte[N];
  GetFlgVolByMask_0_1_255( m_active_maskid, flgs);

  Dilate3D( m_reso, flgs);

#pragma omp parallel for
  for (int i = 0; i < N; ++i)
  {
    if (flgs[i] == 255)
    {
      m_vol_mask[i] = m_active_maskid;
    }
  }
  m_vol_mask.SetUpdated();

  delete[] flgs;
  std::cout << "mask dilate...DONE\n";
}



// --------------------------------------------
// Fill Hole
// idsで指定されたマスク領域の中空領域を埋める
//
// dilation_size != 0の場合
// (i)ids領域に dilation_size回の膨張を実施
// (ii)内部を埋める
// (iii)内部に膨張処理
// その領域を新たなマスク領域として保存
//---------------------------------------------
void ImageCore::FillHole(std::set<int>& ids, int dilation_size)
{
  bool b_zero_exist = false;
  for (auto i : ids)
    if (i == 0) b_zero_exist = true;

  if (b_zero_exist)
  {
    const char* message =
      "maskid = 0 (background) cannot be used \n"
      "0番領域はFill hole に 利用できません";
    CLI_MessageBox_OK_Show(message, "CAUTION");
    return;
  }

  // Gen volumes
  const int num_masks = (int)m_mask_data.size();
  const int num_voxels = GetNumVoxels();
  byte* is_trgt    = new byte[num_masks];
  byte* vol_orig   = new byte[num_voxels];
  byte* vol_dilate = new byte[num_voxels];
  byte* vol_fill   = new byte[num_voxels];

  memset(is_trgt, 0, sizeof(byte) * num_masks);
  for (auto it : ids) is_trgt[it] = 1;

#pragma omp parallel for
  for (int i = 0; i < num_voxels; ++i)
  {
    vol_orig[i] = is_trgt[m_vol_mask[i]] ? 255 : 1;
  }

  //外側Dilation -> FillHole --> 内側抽出 --> 内側Dilation
  memcpy(vol_dilate, vol_orig, sizeof(byte) * num_voxels);
  for (int i = 0; i < dilation_size; ++i)
  {
    Dilate3D(m_reso, vol_dilate);
  }

#pragma omp parallel for
  for (int i = 0; i < num_voxels; ++i)
  {
    vol_fill[i] = (vol_dilate[i] == 255) ? 255 : 0;
  }

  FillHole3D(m_reso, vol_fill);

#pragma omp parallel for
  for (int i = 0; i < num_voxels; ++i)
  {
    vol_fill[i] = (vol_fill[i] == 255 && vol_dilate[i] != 255) ? 255 : 1;
  }

  for (int i = 0; i < dilation_size; ++i)
    Dilate3D(m_reso, vol_fill);

  //store hole area
  bool b_foreexist = false;
  for (int i = 0; i < num_voxels && !b_foreexist; ++i)
  {
    if (vol_fill[i] == 255) b_foreexist = true;
  }

  if (b_foreexist)
  {
    m_vol_flag.SetAllZero();

#pragma omp parallel for
    for (int i = 0; i < num_voxels; ++i)
    {
      int maskid = m_vol_mask[i];
      bool tf = (vol_fill[i] == 255) && (maskid == 0 || !m_mask_data[maskid].m_b_locked);
      if (tf)
      {
        m_vol_flag[i] = 255;
      }
    }

    StoreForegroundAsNewMask();
  }

  delete[] is_trgt;
  delete[] vol_orig;
  delete[] vol_dilate;
  delete[] vol_fill;
}



void ImageCore::ActiveMask_ExportObj  (const std::string &fname)
{
  if ( m_active_maskid <= 0 || m_mask_data.size() <= m_active_maskid) return;

  const char* message = "Smoothing Time? (平滑化回数を指定)";
  int smoothing_n;
  FormIntegerSelection_doModal( 2, 0, 100, message, smoothing_n );

  const int N = GetNumVoxels();

  short *v = new short[N];
  for (int i = 0; i < N; ++i)
  {
    v[i] = (m_vol_mask[i] == m_active_maskid) ? 255 : 0;
  }

  TMesh mesh = marchingcubes::MarchingCubes(m_reso, m_pitch, v, 128);
  mesh.Smoothing(smoothing_n);
  mesh.ExportObjNoTexCd(fname.c_str());

  delete[] v;
}



void ImageCore::ExportMaskIDsAsOneMesh   ( std::set<int> mask_ids, const char *fname )
{
  const char* message = "Smoothing Time? (平滑化回数を指定)";
  int smoothing_n;
  FormIntegerSelection_doModal( 2, 0, 100, message, smoothing_n );

  //vector[]のアクセスが遅いので配列を作成
  byte mask_b_trgt[256] = {0};
  for( auto id : mask_ids ) mask_b_trgt[id] = 1;

  //generate binary volume
  const int N = GetNumVoxels();
  short *v = new short[N];

  for (int i = 0; i < N; ++i)
  {
    v[i] = ( mask_b_trgt[ m_vol_mask[i] ] ) ? 255 : 0;
  }

  TMesh mesh = marchingcubes::MarchingCubes(m_reso, m_pitch, v, 128);
  mesh.Smoothing(smoothing_n);
  mesh.ExportObjNoTexCd( fname );

  delete[] v;
}



static std::string GenBmpSliceName(std::string base, int idx )
{
  std::string fname = std::string(base);
  if      ( idx < 10  ) fname += std::string("000");
  else if ( idx < 100 ) fname += std::string("00") ;
  else if ( idx < 1000) fname += std::string("0")  ;
  fname += std::to_string( idx ) + std::string(".bmp");
  return fname;
}



void ImageCore::ExportAllMaskIdAsBmpSlice( const char *fname )
{
  int W, H, D, WH, WHD;
  std::tie(W,H,D,WH,WHD) = GetResolution5();

  OglImage2D img;
  img.Allocate(W,H);

  for ( int z = 0; z < D; ++z )
  {
    for ( int y = 0; y < H; ++y )
    {
      for ( int x = 0; x < W; ++x )
      {
        EVec3i &c = m_mask_data[ m_vol_mask[x + y*W + z*WH] ].m_color;
        img[4*(x + y*W) + 0] = c[0];
        img[4*(x + y*W) + 1] = c[1];
        img[4*(x + y*W) + 2] = c[2];
      }
    }
    img.SaveAs( GenBmpSliceName( fname, z).c_str() );
  }
}



void ImageCore::ExportVolumeAsBmpSlice(
    const char* fname,
    int xy_yz_zx )
{
  int W, H, D, WH, WHD;
  std::tie(W,H,D,WH,WHD) = GetResolution5();

  OglImage2D img;

  if ( xy_yz_zx == 0 )
  {
    img.Allocate(W,H);
    for ( int z = 0; z < D; ++z )
    {
      for ( int y = 0; y < H; ++y )
      {
        for ( int x = 0; x < W; ++x )
        {
          img.SetIntensity(x,y, m_vol[x + y*W + z*WH]);
        }
      }
      img.SaveAs( GenBmpSliceName( fname, z).c_str() );
    }
  }
  else if ( xy_yz_zx == 1 )
  {
    img.Allocate(D,H);
    for ( int x = 0; x < W; ++x )
    {
      for ( int z = 0; z < D; ++z )
      {
        for ( int y = 0; y < H; ++y )
        {
          img.SetIntensity(z,y, m_vol[x + y*W + z*WH]);
        }
      }
      img.SaveAs( GenBmpSliceName( fname, x).c_str() );
    }
  }
  else
  {
    img.Allocate(D,W);
    for ( int y = 0; y < H; ++y )
    {
      for ( int z = 0; z < D; ++z )
      {
        for ( int x = 0; x < W; ++x )
        {
          img.SetIntensity(z,x, m_vol[x + y*W + z*WH]);
        }
      }
      img.SaveAs( GenBmpSliceName( fname, y).c_str() );
    }
  }
}



void ImageCore::ExportOneMaskIdAsBmpSlice( int mask_id, const char *fname)
{
  int W, H, D, WH, WHD;
  std::tie(W,H,D,WH,WHD) = GetResolution5();

  std::vector<byte> img(W * H);

  for ( int z = 0; z < D; ++z )
  {
    for ( int y = 0; y < H; ++y )
    {
      for ( int x = 0; x < W; ++x )
      {
        if ( m_vol_mask[x + y*W + z*WH] == mask_id )
          img[x + y*W ] = 255;
        else
          img[x + y*W ] = 0;
      }
    }
    std::string bmp_name = std::string(fname);

    if      ( z < 10  ) bmp_name += std::string("000");
    else if ( z < 100 ) bmp_name += std::string("00") ;
    else if ( z < 1000) bmp_name += std::string("0")  ;
    bmp_name += std::to_string(z) + std::string(".bmp");

    SaveImageGray(bmp_name, W, H, img.data());
  }
}



void ImageCore::StoreForegroundAsNewMask()
{
  const int id = (int) m_mask_data.size();
  const int N = m_reso[0] * m_reso[1] * m_reso[2];

#pragma omp parallel for
  for (int i = 0; i < N; ++i)
  {
    if( m_vol_flag[i] == 255 )
      m_vol_mask[i] = id;
  }
  m_vol_mask.SetUpdated();

  //initial color
  static int c = 1;
  c++;
  //store new region
  m_mask_data.push_back(
    MaskData("region", MASK_COLORS[c%NUM_MASK_COLORS], 0.1, false, true)
  );
}



void ImageCore::ActiveMask_SetLocked(const bool tf)
{
  if( m_active_maskid < 0 || m_mask_data.size() <= m_active_maskid ) return;
  m_mask_data[m_active_maskid].m_b_locked = tf;
}



void ImageCore::ActiveMask_SetAlpha(const double alpha)
{
  if( m_active_maskid < 0 || m_mask_data.size() <= m_active_maskid ) return;
  m_mask_data[m_active_maskid].m_alpha = alpha;
}



void ImageCore::ActiveMask_SetColor(const EVec3i &c)
{
  if( m_active_maskid < 0 || m_mask_data.size() <= m_active_maskid ) return;
  m_mask_data[m_active_maskid].m_color = c;
}



void ImageCore::ActiveMask_SetRendSurf(const bool tf)
{
  if( m_active_maskid < 0 || m_mask_data.size() <= m_active_maskid ) return;
  MaskData &trgtMsk = m_mask_data[m_active_maskid];

  trgtMsk.m_b_drawsurface = tf;

  if( tf == true && !trgtMsk.m_surface.IsInitialized())
  {
    const int N = GetNumVoxels();

    short *v = new short[N];

    for( int i=0; i < N; ++i )
    {
      v[i] = ( m_vol_mask[i] == m_active_maskid ) ? 255 : 0;
    }

    trgtMsk.m_surface = marchingcubes::MarchingCubes(m_reso, m_pitch, v, 128);
    trgtMsk.m_surface.Smoothing(2);

    delete[] v;
  }
}



void  ImageCore::ClearMaskSurface(int trgtid)
{
  if( trgtid < 0 || m_mask_data.size() <= trgtid ) return;
  MaskData &trgtMsk = m_mask_data[trgtid];

  trgtMsk.m_b_drawsurface = false;
  trgtMsk.m_surface.Clear();
}



void ImageCore::SaveVolumeAsTraw3dss(const char *fname) const
{
  std::string f = std::string(fname);
  if (f.length() < 9 || f.substr(f.length() - 9, 9) != "traw3D_ss") f += ".traw3D_ss";
  SaveTraw3d<short>(f, m_reso, m_pitch, m_vol_orig);
}



// m_vol_flagを初期化
// voxel at locked mask --> 0
// otherwise --> 1
void ImageCore::InitializeVolFlgByLockedMask(int fore_maskid )
{
  const int num_voxels = GetNumVoxels();

  //vector[]のアクセスが遅いので配列を作成
  byte masklocked[256] = {};
  for( int i=0; i < (int)m_mask_data.size(); ++i )
    masklocked[i] = m_mask_data[i].m_b_locked ? 255 : 0;

#pragma omp parallel for
  for (int i = 0; i < num_voxels; ++i)
  {
    m_vol_flag[i] = ( m_vol_mask[i]==fore_maskid ) ? 255 :
                    ( masklocked[m_vol_mask[i]]  ) ? 0   : 1;
  }

  m_vol_flag.SetUpdated();
}



bool ImageCore::IsForeVoxelExistInVolFlg() const
{
  const int num_voxels = GetNumVoxels();
  for (int i = 0; i < num_voxels; ++i)
  {
    if (m_vol_flag[i] == 255) return true;
  }
  return false;
}



