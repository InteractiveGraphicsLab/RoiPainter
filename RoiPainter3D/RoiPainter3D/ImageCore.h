#ifndef MODE_IMAGECORE_H_
#define MODE_IMAGECORE_H_



//------------------------------------
//class ImageCore
//
//2018/10/31
//written by Takashi Ijiri
//
//This class manages following images,
//+ volumetric image
//+ maskId     image
//+ transfer functions (as images)
//メンバも関数もすべて static（インスタンスは作らない）。最初に main() から Initialize() を呼ぶこと
//-------------------------------------

#pragma unmanaged
#include "OglForCLI.h"
#include "OglImage.h"
#include "tmath.h"
#include "tmesh.h"
#include <vector>
#include <string>
#include <iostream>



// マスク（領域）1つ分の情報（マスク ID は ImageCore::m_mask_data の添字）
class MaskData
{
public:
  std::string m_name;
  TMesh  m_surface;       // m_b_drawsurface のときに生成して描く表面
  EVec3i m_color;
  double m_alpha;
  bool   m_b_drawsurface;
  bool   m_b_locked;

  MaskData(std::string name, EVec3i color, double alpha, bool b_drawsurface, bool b_locked = false)
  {
    m_name          = name;
    m_color         = color;
    m_alpha         = alpha;
    m_b_drawsurface = b_drawsurface;
    m_b_locked      = b_locked;
  }
};



class ImageCore
{
private:
  //volume info
  static EVec3i      m_reso ;
  static EVec3f      m_pitch;
  static EVec2i      m_vol_minmax ;
  static std::string m_filepath   ;

  static std::vector<MaskData> m_mask_data     ;
  static int m_active_maskid; // -1:none, 0...:maskID

public:
  //volume images
  static short      *m_vol_orig  ; // original volume (1D array representation)
  static float      *m_vol_origgm; // gradiente magnitude volume  (1D array representation)
  static OglImage3D  m_vol       ; // 8 bit bolume (tone mapping)
  static OglImage3D  m_vol_flag  ; // 8 bit flag volume
  static OglImage3D  m_vol_mask  ; // 8 bit mask volume
  static OglImage3D  m_vol_gm    ; // 8 bit gradient magnitude volume

  static OglImage1D m_img_maskcolor ; // func: maskID    --> color

  // main() で一度だけ呼ぶ（このタイミングでは Form を作って Show してはいけない）
  static void Initialize();

  //I/O Loaders volume
  // 読み込みに成功したら true。b_stack_order_known：スタック方向（z の向き）が dcm の属性値から決まったか
  static bool  LoadVolume(std::vector<std::string> fnames, std::string fext, bool& b_stack_order_known);
  static bool  LoadVolume(std::string fname, std::string fext, bool& b_stack_order_known);
  static void  FlipOrigVolumeInZ();
  static bool  LoadMask(const char* fname);
  static void  FlipMaskInZ();
  static void  SaveMask(const char* fname);
  static void  SaveVolumeAsTraw3dss(const char* fname);

  //update opengl volumes by linear tone mapping
  static void UpdateOGLVolume( short windowlv_min,  short windowlv_max);
  static void UpdateOGLMaskColorImg();

  //getter for Volume Info (resolution/pitch/cuboid)
  static EVec3f GetCuboid() {
    return EVec3f( (float)(m_reso[0] * m_pitch[0]),
                   (float)(m_reso[1] * m_pitch[1]),
                   (float)(m_reso[2] * m_pitch[2]));
  }

  static EVec3i GetResolution() { return m_reso; }

  static std::tuple<int, int, int> GetResolution3() {
    return std::forward_as_tuple( m_reso[0], m_reso[1], m_reso[2] ) ;
  }

  //return reso (W, H, D, WH, WHD)
  static std::tuple<int, int, int, int, int> GetResolution5()
  {
    const int WH = m_reso[0] * m_reso[1];
    const int WHD = WH * m_reso[2];
    return std::forward_as_tuple(m_reso[0], m_reso[1], m_reso[2], WH, WHD);
  }

  static std::string GetFilePath () { return m_filepath; }
  static int         GetNumVoxels() { return m_reso[0] * m_reso[1] * m_reso[2]; }
  static EVec2i      GetVolMinMax() { return m_vol_minmax; }
  static EVec3f      GetPitch    () { return m_pitch; }

  static void   SetPitch(const EVec3f pitch) { m_pitch = pitch; }

  //position --> voxel index
  static EVec4i GetVoxelIndex4i(const EVec3f& position)
  {
    const int x = Crop<int>(0, m_reso[0] - 1, (int)(position[0] / m_pitch[0]));
    const int y = Crop<int>(0, m_reso[1] - 1, (int)(position[1] / m_pitch[1]));
    const int z = Crop<int>(0, m_reso[2] - 1, (int)(position[2] / m_pitch[2]));
    return EVec4i(x, y, z, x + y * m_reso[0] + z * m_reso[0] * m_reso[1]);
  }

  static int GetVoxelIndex(const EVec3f& position)
  {
    return GetVoxelIndex4i(position)[3];
  }

  static short GetVoxelValue(const EVec3f& position)
  {
    return m_vol_orig[ GetVoxelIndex(position) ];
  }

  //generate new region by using all voxels with (m_volFlg[i] == 255)
  static void SetForegroundAsNewMask();

  ///////////////////////////////////////////////////////
  //mask manipuration
  static int  GetActiveMaskID() { return m_active_maskid; }
  static void SetActiveMaskID(int maskid) { m_active_maskid = maskid; }
  static const std::vector<MaskData> &GetMaskData(){ return m_mask_data; }

  // マスク ID ごとのロックの表（ロックされていれば 1。256 個）
  static std::vector<byte> GetLockedMaskIdTable()
  {
    std::vector<byte> table(256, 0);
    for (int i = 0; i < (int)m_mask_data.size(); ++i) table[i] = m_mask_data[i].m_b_locked ? 1 : 0;
    return table;
  }
  static void ClearMaskSurface(int trgtid);
  static void DrawMaskSurfaces();

  // manipuration for active (user-selected) mask id
  static void ActiveMask_SetLocked  (const bool   tf    );
  static void ActiveMask_SetRendSurf(const bool   tf    );
  static void ActiveMask_SetAlpha   (const double alpha );
  static void ActiveMask_SetColor   (const EVec3i &c    );
  static void ActiveMask_Delete   ( );
  static void ActiveMask_Erode    ( );
  static void ActiveMask_Dilate   ( );
  static void ActiveMask_ExportObj(const std::string &fname, const int smoothing_n);

  static void FillHole( std::set<int> &ids, int dilation_size);
  static void MergeMaskIDs ( std::set<int> &ids );

  static void InitializeVolFlgByLockedMask(int fore_maskid = -1);
  static bool IsForeVoxelExistInVolFlg();
  static void ExportMaskIDsAsOneMesh   ( std::set<int> mask_ids, const char *fname, const int smoothing_n );
  static void ExportAllMaskIdAsBmpSlice( const char *fname );
  static void ExportOneMaskIdAsBmpSlice( int mask_id, const char *fname);
  static void ExportVolumeAsBmpSlice   ( const char* fname, int xy_yz_zx /*0,1,2*/ );

private:
  static void UpdateGradMagnituteVolume();
};



#endif


