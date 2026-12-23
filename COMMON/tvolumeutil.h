#ifndef COMMON_TVOLUMEUTIL_H_
#define COMMON_TVOLUMEUTIL_H_
#pragma unmanaged

#include <memory>
#include "tmath.h"



//------------------------------------------------------------------
// ボリュームの読み込み・保存
//------------------------------------------------------------------



void GenDefaultVolume(
  const float trans_x,
  const float theta,
  EVec3i& reso,
  EVec3f& pitch,
  short*& img
);

// TODO: 外からは LoadMha3dByte / LoadMha3dShort を使うようにして、これは cpp に移し非公開にする
bool LoadMha3d(
  const std::string &fname,
  EVec3i& reso,
  EVec3f& pitch,
  std::unique_ptr<byte[]>& volume_b,
  std::unique_ptr<short[]>& volume_s
);

bool LoadMha3dShort(
  const std::string& fname,
  EVec3i& reso,
  EVec3f& pitch,
  short*& img);

bool LoadMha3dByte(
  const std::string& fname,
  EVec3i& reso,
  EVec3f& pitch,
  byte*& img);

bool SaveMha3d(
  const std::string &fname,
  const EVec3i& reso,
  const EVec3f& pitch,
  const byte* volume_b,// 0 when use volume_short
  const short* volume_s // 0 when use volume_byte
);

template<class T>
bool LoadTraw3d(
  const std::string &fname,
  EVec3i& reso,
  EVec3f& pitch,
  T*& img);

template<class T>
bool SaveTraw3d(
  const std::string &fname,
  const EVec3i& reso,
  const EVec3f& pitch,
  const T* img);

// raw8bit（ヘッダなし、1ボクセル1byte、立方体）を読み、short のボリュームとして返す
bool LoadRaw8bit3d(
  const std::string& fname,
  EVec3i& reso,
  EVec3f& pitch,
  short*& img);

// 3D DICOM（マルチフレーム）1ファイルを読み、short のボリュームとして返す
bool LoadDcm3d(
  const std::string& fname,
  EVec3i& reso,
  EVec3f& pitch,
  short*& img);

// 2D DICOM スライスの束（1スライス1ファイル）を読み、short のボリュームとして返す
bool LoadDcm3dSlices(
  const std::vector<std::string>& fnames,
  EVec3i& reso,
  EVec3f& pitch,
  short*& img);


//////////////////////////////////////////////
// 4DCT Loaders ///////////////////////////////
bool Load4DImgTraw3D(
  const std::vector<std::string>& fnames,
  EVec3i& reso,
  EVec3f& pitch,
  std::vector<short*>& img4D
);

bool Load4DImgMha(
  const std::vector<std::string>& fnames,
  EVec3i& reso,
  EVec3f& pitch,
  std::vector<short*>& img4D
);

bool Load4DImgRaw8bit(
  const std::vector<std::string>& fnames,
  EVec3i& reso,
  EVec3f& pitch,
  std::vector<short*>& img4D
);

bool Load4DImgDcmSlices(
  const std::vector<std::vector<std::string>>& fnames_in_dirs,
  EVec3i& reso,
  EVec3f& pitch,
  std::vector<short*>& img4D
);

bool Load4DImgDcm(
  const std::vector<std::string>& fnames,
  EVec3i& reso,
  EVec3f& pitch,
  std::vector<short*>& img4D
);




//------------------------------------------------------------------
// ボリューム処理
//------------------------------------------------------------------
template<class T>
void FlipVolumeInZ(
    const int W, const int H, const int D, T* img)
{
  const int WH = W * H;
  T* tmp = new T[WH];
  for (int i = 0; i < D / 2; ++i)
  {
    T* img1 = &(img[i * WH]);
    T* img2 = &(img[(D - 1 - i) * WH]);
    memcpy( tmp, img1, sizeof(T) * WH);
    memcpy(img1, img2, sizeof(T) * WH);
    memcpy(img2,  tmp, sizeof(T) * WH);
  }
  delete[] tmp;
}



template<class T>
void FlipVolumeInZ(
    const EVec3i& reso, T* img)
{
  FlipVolumeInZ<T>(reso[0], reso[1], reso[2], img);
}



// voxel value (input/output)
//   0 : never change
//   1 : background
// 255 : foreground
void Erode3D(const EVec3i& reso, byte* vol);

// voxel value (input/output)
//   0 : never change
//   1 : background
// 255 : foreground
void Dilate3D(const EVec3i& reso, byte* vol);

// ロックされた領域（vol_flg が 0）を n ボクセル膨張させ、増えたところも 0 にする（ガード）
// 膨張は 26 近傍の膨張を n 回くり返したもの（一辺 2n+1 の立方体）と同じ。n <= 0 なら何もしない
// ボリュームの外はロックとみなさない
void DilateLockedRegion(const EVec3i& reso, const int n, byte* vol_flg);

// マスクから Erode3D / Dilate3D 用のフラグのボリュームを作る
//   vol_mask[i] == trgt_mask_id      --> 255（対象）
//   maskid_locked[vol_mask[i]] != 0  --> 0  （ロックされた領域）
//   それ以外                          --> 1  （背景）
// maskid_locked は 256 個（マスク ID ごとに、ロックされていれば 1）
void GenVolFlgFromMask(
    const EVec3i& reso,
    const byte* vol_mask,
    const byte* maskid_locked,
    const int trgt_mask_id,
    byte* vol_flg);

// 表に従ってマスクの ID を書き換える（vol_mask[i] = old2new_id[vol_mask[i]]）
// old2new_id は 256 個
void RelabelMask( const EVec3i& reso, const byte* old2new_id, byte* vol_mask);

// 閾値処理（img が [min_v, max_v] の中なら 255、外なら 1 にする）
// voxel value (input/output)
//   0 : never change
//   1 : background
// 255 : foreground
void Thresholding3D(
    const EVec3i& reso,
    const short* img,
    const short min_v,
    const short max_v,
    byte* vol_flg);

// 6 近傍の領域拡張（seeds から、img が [min_v, max_v] に入るボクセルへ広げる）
// voxel value (input/output)
//   0 : never change
//   1 : background（入力では 0 以外をすべて 1 に戻してから始める）
// 255 : foreground
// seeds         : シードのボクセル（xyzI）。条件に合わないシードは無視する
// max_iteration : キューから取り出す回数の上限（上限なしなら INT_MAX）
void RegionGrow3D_6(
    const EVec3i& reso,
    const short* img,
    const short min_v,
    const short max_v,
    const std::vector<EVec4i>& seeds,
    const int max_iteration,
    byte* vol_flg);

// 26 近傍の領域拡張（引数と vol_flg の意味は RegionGrow3D_6 と同じ）
void RegionGrow3D_26(
    const EVec3i& reso,
    const short* img,
    const short min_v,
    const short max_v,
    const std::vector<EVec4i>& seeds,
    const int max_iteration,
    byte* vol_flg);

// 4D の領域拡張（空間の 6 近傍と、前後のフレームの同じボクセルへ広げる）
// flg4d の各フレームの値の意味は RegionGrow3D_6 の vol_flg と同じ
// img4d, flg4d : フレームごとのボリューム（フレーム数は flg4d.size()）
// seeds        : シードのボクセル（x, y, z, フレーム番号）。条件に合わないシードは無視する
void RegionGrow4D(
    const EVec3i& reso,
    const std::vector<short*>& img4d,
    const short min_v,
    const short max_v,
    const std::vector<EVec4i>& seeds,
    const std::vector<byte*>& flg4d);

// voxel value (input/output)
//   0 : background
// 255 : foreground
void FillHole3D(const EVec3i& reso, byte* vol);

void CalcDistanceTransform(
    const EVec3f& pitch,
    const EVec3i& reso,
    const float  max_dist, //この値以上の領域は計算しない
    const std::vector<EVec4i>& seed_voxels, //xyzI
    float* vol_dt); //should be allocated

// 三角形の集まりで囲まれた領域の内側のボクセルを 1、外側を 0 にする（bin_vol は W*H*D 確保済み）
// xz 平面を BIN に分割して三角形を登録し、各 (x, z) から y 方向にレイを飛ばして交点の間を塗る
void GenBinaryVolume(
    const EVec3i& reso,
    const EVec3f& pitch,
    const std::vector<TTriangle>& triangles,
    byte* bin_vol);

// 3D Sobel フィルタで勾配の大きさを求める（res には vol と同じ数の要素を確保しておく）
void Sobel3D(const EVec3i& reso, const short* vol, float* res);

// 断面 id 上に描いた投げ縄 lasso_stroke の内側にあるボクセルのフラグを書き換える
//   b_fore = true  : 1   --> 255
//   b_fore = false : 255 --> 1
//   0 のボクセルは変更しない
void AddVoxelsInsideLasso(
    const CRSSEC_ID id,
    const EVec3i& reso,
    const EVec3f& pitch,
    const std::vector<EVec3f>& lasso_stroke,
    const bool b_fore,
    byte* vol_flg);



#endif
