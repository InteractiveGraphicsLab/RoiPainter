#ifndef COMMON_VOLUMELOADER_H_
#define COMMON_VOLUMELOADER_H_
#pragma unmanaged

#include "tmath.h"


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


#endif
