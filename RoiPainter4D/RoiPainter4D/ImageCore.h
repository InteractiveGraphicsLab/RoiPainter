//----------------------------------------------------------
//RoiPainter4D: 4DCT analysis software
//Copyright (C) 2017, Takashi  Ijiri, Tomofumi Narita
//This program is released under GNU GPL v3.
//See README and LICENSE for detail.
//
//class ImageCore :
//CT画像などの画像を管理するクラス
//メンバも関数もすべて static（インスタンスは作らない）。最初に main() から Initialize() を呼ぶこと
//オリジナル画像はshort配列で保持
//GPUへ転送するため8bitにトーンマッピングする
//----------------------------------------------------------
#ifndef IMAGECORE_H_
#define IMAGECORE_H_

#pragma unmanaged
#include "OglImage.h"
#include "tmesh.h"
#include <vector>
#include <tuple>



enum LOAD_FILE_TYPE {
  FT_NON,
  FT_TRAW3D,
  FT_RAW8BIT,
  FT_DCM3D,
  FT_DCM2D,
  FT_MHA
};



// マスク（領域）1つ分の情報（マスク ID は ImageCore::m_mask_data の添字）
class MaskData
{
public:
  std::string m_name;
  EVec3i m_color;
  double m_alpha;
  bool   m_b_locked;

  MaskData(std::string name, EVec3i color, double alpha, bool b_locked = false)
  {
    m_name     = name;
    m_color    = color;
    m_alpha    = alpha;
    m_b_locked = b_locked;
  }
};



class ImageCore
{
private:
  static EVec3i m_reso         ; //解像度 x,y,z
  static EVec3f m_pitch        ; //pitch  x,y,z
  static EVec2i m_volume_minmax;

  static int                    m_active_maskid; // selected mask id ( -1:none, 0...:mask_id)
  static std::vector<MaskData>  m_mask_data    ;

  //3D volume to send GPU
  static OglImage3D m_vol;
  static OglImage3D m_vol_flg;
  static OglImage3D m_vol_mask;
  static OglImage1D m_img_maskcolor; // func: maskID  --> color

  // 進捗を知らせる関数（Form 側からセットしてもらう。）
  static void (*m_progress_func)(float);

public:
  //4D volumes (CPUに保持)
  static std::vector< byte*  > m_flg4d ; //flag volume (典型例 0:locked, 1:背景,  255前景)
  static std::vector< byte*  > m_mask4d; //mask volume (mask id)
  static std::vector< short* > m_img4d ; //orig volume

  // main() で一度だけ呼ぶ（このタイミングでは Form を作って Show してはいけない）
  static void Initialize();

  static void SetProgressFunc(void (*progress_func)(float)) { m_progress_func = progress_func; }

  //Image IO
  static void load4DCT(std::vector<std::string> &files, std::vector<std::vector<std::string>> &filesInDirs, LOAD_FILE_TYPE type);
  static void SaveImg4D_traw3dss(std::string fname);
  static void SaveImg4D_mha     (std::string fname);

  //MASK IO -----------------------
  static void LoadMask_Msk4  (std::string fname);
  static bool LoadMask_MhaTrawub(std::vector<std::string> fnames);
  static void FlipMask4dInZ();
  static void SaveMask_Msk4  (std::string fname);
  static void SaveMask_Trawub(std::string fname);
  static void SaveMask_Mha   (std::string fname);

  //Mesh (Mask) IO ----------------
  static void importObjOne(const std::string& fname, const int frameI);
  static void importObjAll(const std::vector<std::string>& fnames);
  static void ExportMaskCentroid(const std::string& fname);
  static void ExportMaskEigenvalue(const std::string& fname);

  // Mask Operation ----------------
  static void SelectedMsk_delete();
  static void SelectedMsk_merge(const int& trgtMaskID);
  static void SelectedMsk_erodeOne(const int frameI);
  static void SelectedMsk_dilateOne(const int frameI);
  static void SelectedMsk_fillHoleOne(const int frameI);
  static void SelectedMsk_erodeAll();
  static void SelectedMsk_dilateAll();
  static void SelectedMsk_fillHoleAll();
  static void SelectedMsk_expObjOne(const std::string& fname, const int& frameI);
  static void SelectedMsk_expObjAll(const std::string& fname);
  static void SelectedMsk_SetColor(const EVec3i color);
  static void SelectedMsk_SetLocked(const bool   tf);
  static void SelectedMsk_SetAlpha(const float  alpha);
  static void SetSelectMaskId(const int    idx);

  static const std::vector<MaskData>& GetMaskData() { return m_mask_data; }

  // マスク ID ごとのロックの表（ロックされていれば 1。256 個）
  static std::vector<byte> GetLockedMaskIdTable()
  {
    std::vector<byte> table(256, 0);
    for (int i = 0; i < (int)m_mask_data.size(); ++i) table[i] = m_mask_data[i].m_b_locked ? 1 : 0;
    return table;
  }
  static int   GetSelectMaskIdx() { return m_active_maskid; }

  // 4D Image Get Info -------------------------
  static EVec2i GetVolumeMinMax() { return m_volume_minmax;}
  static EVec3i GetReso()  { return m_reso; }
  static EVec3f GetPitch() { return m_pitch; }
  static int    GetNumVoxels() { return m_reso[0] * m_reso[1] * m_reso[2]; }
  static int    GetNumFrames() { return (int)m_img4d.size(); }

  //return tapple {width, height, depth, num_voxel}
  static std::tuple<int, int, int> GetResolution3() {
    return std::forward_as_tuple(m_reso[0], m_reso[1], m_reso[2]);
  }

  //return tapple {width, height, depth, width*height, width*height*depth}
  static std::tuple<int, int, int, int, int> GetResolution5() {
    int WH = m_reso[0] * m_reso[1];
    int WHD = m_reso[0] * m_reso[1] * m_reso[2];
    return std::forward_as_tuple(m_reso[0], m_reso[1], m_reso[2], WH, WHD);
  }

  static EVec3f GetCuboid() {
    return EVec3f(m_pitch[0] * m_reso[0], m_pitch[1] * m_reso[1], m_pitch[2] * m_reso[2]);
  }

  static void SetPitch(const EVec3f& pitch) {
    m_pitch = pitch;
  }

  static int GetVoxelIndex(const EVec3f& position) {
    const int x = Crop(0, m_reso[0] - 1, (int)(position[0] / m_pitch[0]));
    const int y = Crop(0, m_reso[1] - 1, (int)(position[1] / m_pitch[1]));
    const int z = Crop(0, m_reso[2] - 1, (int)(position[2] / m_pitch[2]));
    return x + y * m_reso[0] + z * m_reso[0] * m_reso[1];
  }

  static EVec4i GetVoxelIndexXYZI(const EVec3f& position) {
    const int x = Crop(0, m_reso[0] - 1, (int)(position[0] / m_pitch[0]));
    const int y = Crop(0, m_reso[1] - 1, (int)(position[1] / m_pitch[1]));
    const int z = Crop(0, m_reso[2] - 1, (int)(position[2] / m_pitch[2]));
    return EVec4i(x, y, z, x + y * m_reso[0] + z * m_reso[0] * m_reso[1]);
  }

  static short GetVoxelValue(const int frameI, const EVec3f& position) {
    return m_img4d[frameI][GetVoxelIndex(position)];
  }

  static void UpdateVisVolume(int winlv_min, int winlv_max, int frame_idx);
  static void UpdateImgMaskColor();

  // m_flg4d Operation ----------------------

  // mask[f][i] is locked     --> flg4d[f][i] =  0
  // mask[f][i] is not locked --> flg4d[f][i] =  1
  static void InitializeFlg4dByMask(const int trgt_maskid = -1);

  // m_flg4d[i]==255 --> m_mask4d[i] = new_mask_id
  static void SetForegroundAsNewMask();

  // m_flg4d の erosion / dilation / fill hole（0:変更しない, 1:背景, 255:前景）
  static void Flg4d_ErodeOne(const int frame_idx);
  static void Flg4d_ErodeAll();
  static void Flg4d_DilateAll();
  static void Flg4d_FillHoleAll();

  // m_flg4d に前景（255）があるか
  static bool IsForeVoxelExist_Flg4d();

  static void BindVolumes();

  static std::vector<float> Calc8bitHistogram_visvol();

private:
  static void ReportProgress(float rate) { if (m_progress_func != nullptr) m_progress_func(rate); }
};



#endif


