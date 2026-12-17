//----------------------------------------------------------
//RoiPainter4D: 4DCT analysis software
//Copyright (C) 2017, Takashi  Ijiri, Tomofumi Narita
//This program is released under GNU GPL v3.
//See README and LICENSE for detail.
//
//class ImageCore :
//CT画像などの画像を管理するシングルトンクラス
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
  EVec3i m_reso         ; //解像度 x,y,z
  EVec3f m_pitch        ; //pitch  x,y,z
  EVec2i m_volume_minmax;

  int                    m_active_maskid; // selected mask id ( -1:none, 0...:mask_id)
  std::vector<MaskData>  m_mask_data    ;

  //3D volume to send GPU
  OglImage3D m_vol;
  OglImage3D m_vol_flg;
  OglImage3D m_vol_mask;
  OglImage1D m_img_maskcolor; // func: maskID  --> color

  // 進捗を知らせる関数（Form 側からセットしてもらう。）
  void (*m_progress_func)(float);

public:
  //4D volumes (CPUに保持)
  std::vector< byte*  > m_flg4d ; //flag volume (典型例 0:locked, 1:背景,  255前景)
  std::vector< byte*  > m_mask4d; //mask volume (mask id)
  std::vector< short* > m_img4d ; //orig volume

private:
  ImageCore();
public:
  ~ImageCore();

  void SetProgressFunc(void (*progress_func)(float)) { m_progress_func = progress_func; }

  static ImageCore* GetInst() {
    static ImageCore p;
    return &p;
  }

  //Image IO
  void load4DCT(std::vector<std::string> &files, std::vector<std::vector<std::string>> &filesInDirs, LOAD_FILE_TYPE type);
  void SaveImg4D_traw3dss(std::string fname);
  void SaveImg4D_mha     (std::string fname);

  //MASK IO -----------------------
  void LoadMask_Msk4  (std::string fname);
  bool LoadMask_MhaTrawub(std::vector<std::string> fnames);
  void FlipMask4dInZ();
  void SaveMask_Msk4  (std::string fname);
  void SaveMask_Trawub(std::string fname);
  void SaveMask_Mha   (std::string fname);

  //Mesh (Mask) IO ----------------
  void importObjOne(const std::string& fname, const int frameI);
  void importObjAll(const std::vector<std::string>& fnames);
  void ExportMaskCentroid(const std::string& fname);
  void ExportMaskEigenvalue(const std::string& fname);

  // Mask Operation ----------------
  void SelectedMsk_delete();
  void SelectedMsk_marge(const int& trgtMaskID);
  void SelectedMsk_erodeOne(const int frameI);
  void SelectedMsk_dilateOne(const int frameI);
  void SelectedMsk_fillHoleOne(const int frameI);
  void SelectedMsk_erodeAll();
  void SelectedMsk_dilateAll();
  void SelectedMsk_fillHoleAll();
  void SelectedMsk_expObjOne(const std::string& fname, const int& frameI);
  void SelectedMsk_expObjAll(const std::string& fname);
  void SelectedMsk_SetColor(const EVec3i color);
  void SelectedMsk_SetLocked(const bool   tf);
  void SelectedMsk_SetAlpha(const float  alpha);
  void SetSelectMaskId(const int    idx);

  const std::vector<MaskData>& GetMaskData() { return m_mask_data; }

  // マスク ID ごとのロックの表（ロックされていれば 1。256 個）
  std::vector<byte> GetLockedMaskIdTable() const
  {
    std::vector<byte> table(256, 0);
    for (int i = 0; i < (int)m_mask_data.size(); ++i) table[i] = m_mask_data[i].m_b_locked ? 1 : 0;
    return table;
  }
  int   GetSelectMaskIdx() { return m_active_maskid; }

  // 4D Image Get Info -------------------------
  EVec2i GetVolumeMinMax() const { return m_volume_minmax;}
  static EVec3i GetReso()  { return GetInst()->m_reso; }
  static EVec3f GetPitch() { return GetInst()->m_pitch; }
  int    GetNumVoxels() { return m_reso[0] * m_reso[1] * m_reso[2]; }
  int    GetNumFrames() { return (int)m_img4d.size(); }

  //return tapple {width, height, depth, num_voxel}
  std::tuple<int, int, int> GetResolution3() {
    return std::forward_as_tuple(m_reso[0], m_reso[1], m_reso[2]);
  }

  //return tapple {width, height, depth, width*height, width*height*depth}
  std::tuple<int, int, int, int, int> GetResolution5() {
    int WH = m_reso[0] * m_reso[1];
    int WHD = m_reso[0] * m_reso[1] * m_reso[2];
    return std::forward_as_tuple(m_reso[0], m_reso[1], m_reso[2], WH, WHD);
  }

  EVec3f GetCuboidF() {
    return EVec3f(m_pitch[0] * m_reso[0], m_pitch[1] * m_reso[1], m_pitch[2] * m_reso[2]);
  }

  static EVec3f GetCuboid() { return GetInst()->GetCuboidF(); }

  void SetPitch(const EVec3f& pitch) {
    m_pitch = pitch;
  }

  inline int GetVoxelIndex(const EVec3f& position) {
    const int x = Crop(0, m_reso[0] - 1, (int)(position[0] / m_pitch[0]));
    const int y = Crop(0, m_reso[1] - 1, (int)(position[1] / m_pitch[1]));
    const int z = Crop(0, m_reso[2] - 1, (int)(position[2] / m_pitch[2]));
    return x + y * m_reso[0] + z * m_reso[0] * m_reso[1];
  }

  inline EVec4i GetVoxelIndexXYZI(const EVec3f& position) {
    const int x = Crop(0, m_reso[0] - 1, (int)(position[0] / m_pitch[0]));
    const int y = Crop(0, m_reso[1] - 1, (int)(position[1] / m_pitch[1]));
    const int z = Crop(0, m_reso[2] - 1, (int)(position[2] / m_pitch[2]));
    return EVec4i(x, y, z, x + y * m_reso[0] + z * m_reso[0] * m_reso[1]);
  }

  short GetVoxelValue(const int frameI, const EVec3f& position) {
    return m_img4d[frameI][GetVoxelIndex(position)];
  }

  void UpdateVisVolume(int winlv_min, int winlv_max, int frame_idx);
  void UpdateImgMaskColor();

  // m_flg4d Operation ----------------------

  // mask[f][i] is locked     --> flg4d[f][i] =  0
  // mask[f][i] is not locked --> flg4d[f][i] =  1
  void InitializeFlg4dByMask(const int trgt_maskid = -1);

  // m_flg4d[i]==255 --> m_mask4d[i] = new_mask_id
  void SetForegroundAsNewMask();

  // m_flg4d の erosion / dilation / fill hole（0:変更しない, 1:背景, 255:前景）
  void Flg4d_ErodeOne(const int frame_idx);
  void Flg4d_ErodeAll();
  void Flg4d_DilateAll();
  void Flg4d_FillHoleAll();

  // m_flg4d に前景（255）があるか
  bool IsForeVoxelExist_Flg4d() const;

  void BindVolumes();

  std::vector<float> Calc8bitHistogram_visvol();

private:
  void ReportProgress(float rate) const { if (m_progress_func != nullptr) m_progress_func(rate); }
};



#endif


