#pragma unmanaged

#include "tvolumeloader.h"
#include "../tdcmtk.h"

#undef min
#undef max

#include <cfloat>
#include <memory>
#include <limits>
#include <iterator>
#include <sstream>
#include <zlib.h>



//------------------------------------------------------------------
// mha の読み書き
//
// ヘッダの例（SaveMha3d はこの形式で書き出す）
//   ObjectType = Image
//   NDims = 3
//   BinaryData = True
//   BinaryDataByteOrderMSB = False
//   CompressedData = False
//   TransformMatrix = 1 0 0 0 1 0 0 0 1
//   Offset = 0 0 0
//   CenterOfRotation = 0 0 0
//   AnatomicalOrientation = RAI
//   ElementSpacing = 0.46800000000000003 0.46800000000000003 0.5
//   DimSize = 512 512 320
//   ElementType = MET_UCHAR
//   ElementDataFile = LOCAL   ← この行の直後からボクセルデータ
//------------------------------------------------------------------
static bool t_ReadMhaBoolean(std::istream& fields, bool& value)
{
  std::string text;
  fields >> text;
  if (text == "True" || text == "true" || text == "1") value = true;
  else if (text == "False" || text == "false" || text == "0") value = false;
  else return false;
  return true;
}



// Parse only supported, local, little-endian 3D MHA payloads.
// Validate the header before allocation and require the complete payload.
bool LoadMha3d(
    const std::string& fname,
    EVec3i& reso, 
    EVec3f& pitch,
    std::unique_ptr<byte[]>& volume_b, 
    std::unique_ptr<short[]>& volume_s)
{
  std::ifstream input(fname, std::ios::binary);
  reso = EVec3i::Zero();
  pitch = EVec3f::Ones(); // ElementSpacing is optional in MetaImage.
  volume_b.reset();
  volume_s.reset();
  int dimensions = 0;
  std::string type, line;
  bool compressed = false, local_data = false;
  while (std::getline(input, line))
  {
    const size_t equal = line.find('=');
    if (equal == std::string::npos) continue;
    std::string key, value;
    std::istringstream(line.substr(0, equal)) >> key;
    std::istringstream fields(line.substr(equal + 1));
    if (key == "NDims") fields >> dimensions;
    else if (key == "DimSize") fields >> reso[0] >> reso[1] >> reso[2];
    else if (key == "ElementSpacing") fields >> pitch[0] >> pitch[1] >> pitch[2];
    else if (key == "ElementType") fields >> type;
    else if (key == "CompressedData")
    {
      if (!t_ReadMhaBoolean(fields, compressed)) return false;
    }
    else if (key == "BinaryData" || key == "BinaryDataByteOrderMSB" || key == "ElementByteOrderMSB")
    {
      bool enabled;
      if (!t_ReadMhaBoolean(fields, enabled)) return false;
      if ((key == "BinaryData" && !enabled) || (key != "BinaryData" && enabled)) return false;
    }
    else if (key == "ElementNumberOfChannels")
    {
      int channels = 0;
      fields >> channels;
      if (channels != 1) return false;
    }
    else if (key == "ElementDataFile")
    {
      fields >> value;
      local_data = value == "LOCAL";
      break;
    }
    if (!fields) return false;
  }
  if (!local_data || dimensions != 3 || reso.minCoeff() <= 0 ||
      !pitch.allFinite() || pitch.minCoeff() <= 0 ||
      (type != "MET_UCHAR" && type != "MET_SHORT")) return false;

  size_t num_voxels = 1;
  for (int axis = 0; axis < 3; ++axis)
  {
    if (num_voxels > (size_t)std::numeric_limits<int>::max() / reso[axis]) return false;
    num_voxels *= reso[axis];
  }
  const size_t num_bytes = num_voxels * (type == "MET_SHORT" ? sizeof(short) : sizeof(byte));
  if (num_bytes > std::numeric_limits<uLongf>::max()) return false;

  std::unique_ptr<byte[]> bytes;
  std::unique_ptr<short[]> shorts;
  if (type == "MET_UCHAR") bytes = std::make_unique<byte[]>(num_voxels);
  else shorts = std::make_unique<short[]>(num_voxels);
  char* destination = type == "MET_UCHAR" ? reinterpret_cast<char*>(bytes.get())
                                         : reinterpret_cast<char*>(shorts.get());
  if (compressed)
  {
    const std::vector<byte> payload((std::istreambuf_iterator<char>(input)), {});
    if (payload.empty() || payload.size() > std::numeric_limits<uLong>::max()) return false;
    uLongf actual_size = static_cast<uLongf>(num_bytes);
    if (uncompress(reinterpret_cast<Bytef*>(destination), &actual_size,
        payload.data(), static_cast<uLong>(payload.size())) != Z_OK || actual_size != num_bytes)
      return false;
  }
  else if (!input.read(destination, static_cast<std::streamsize>(num_bytes))) return false;

  volume_b = std::move(bytes);
  volume_s = std::move(shorts);
  return true;
}



bool LoadMha3dShort(
    const std::string& fname,
    EVec3i& reso,
    EVec3f& pitch,
    short*& img)
{
  std::unique_ptr<byte[]> volume_b;
  std::unique_ptr<short[]> volume_s;
  if (!LoadMha3d(fname, reso, pitch, volume_b, volume_s)) return false;

  if (volume_s != nullptr)
  {
    img = volume_s.release();
    return true;
  }

  const int num_voxels = reso[0] * reso[1] * reso[2];
  img = new short[num_voxels];
  for (int i = 0; i < num_voxels; ++i) img[i] = (short)volume_b[i];
  return true;
}



bool LoadMha3dByte(
    const std::string& fname,
    EVec3i& reso,
    EVec3f& pitch,
    byte*& img)
{
  std::unique_ptr<byte[]> volume_b;
  std::unique_ptr<short[]> volume_s;
  if (!LoadMha3d(fname, reso, pitch, volume_b, volume_s)) return false;

  if (volume_b != nullptr)
  {
    img = volume_b.release();
    return true;
  }

  const int num_voxels = reso[0] * reso[1] * reso[2];
  for (int i = 0; i < num_voxels; ++i)
  {
    if (volume_s[i] < 0 || volume_s[i] > 255) return false;
  }
  img = new byte[num_voxels];
  for (int i = 0; i < num_voxels; ++i) img[i] = (byte)volume_s[i];
  return true;
}



bool SaveMha3d(
    const std::string &fname,
    const EVec3i& reso,
    const EVec3f& pitch,
    const byte* volume_b,// 0 when use volume_short
    const short* volume_s // 0 when use volume_byte
)
{
  std::ofstream ofs(fname, std::ios_base::binary);
  if (!ofs)
  {
    std::cout << "can't open mha file " << fname << "\n";
    return false;
  }

  ofs << "ObjectType = Image\n";
  ofs << "NDims = 3\n";
  ofs << "BinaryData = True\n";
  ofs << "BinaryDataByteOrderMSB = False\n";
  ofs << "CompressedData = False\n";
  ofs << "TransformMatrix = 1 0 0 0 1 0 0 0 1\n";
  ofs << "Offset = 0 0 0\n";
  ofs << "CenterOfRotation = 0 0 0\n";

  ofs << "AnatomicalOrientation = RAI\n";
  ofs << "ElementSpacing  = " << pitch[0] << " " << pitch[1] << " " << pitch[2] << "\n";
  ofs << "DimSize = " << reso[0] << " " << reso[1] << " " << reso[2] << "\n";
  if (volume_b != 0) ofs << "ElementType = MET_UCHAR\n";
  else if (volume_s != 0) ofs << "ElementType = MET_SHORT\n";
  ofs << "ElementDataFile = LOCAL\n";

  const int WHD = reso[0] * reso[1] * reso[2];
  if (volume_b != 0)
  {
    ofs.write((char*)(volume_b), sizeof(byte) * WHD);
  }
  else if (volume_s != 0)
  {
    ofs.write((char*)(volume_s), sizeof(short) * WHD);
  }
  ofs.close();
  return true;
}



template<class T>
bool LoadTraw3d(
    const std::string &fname,
    EVec3i& reso,
    EVec3f& pitch,
    T*& img)
{
  FILE* fp = fopen(fname.c_str(), "rb");
  if (fp == 0) return false;

  int  W, H, D;
  double px, py, pz;
  fread(&W, sizeof(int), 1, fp);
  fread(&H, sizeof(int), 1, fp);
  fread(&D, sizeof(int), 1, fp);
  fread(&px, sizeof(double), 1, fp);
  fread(&py, sizeof(double), 1, fp);
  fread(&pz, sizeof(double), 1, fp);
  reso << W, H, D;
  pitch << (float)px, (float)py, (float)pz;

  img = new T[W * H * D];
  if (fread(img, sizeof(T), W * H * D, fp) != W * H * D)
  {
    fclose(fp);
    delete[] img;
    return false;
  }

  fclose(fp);
  return true;
}



template<class T>
bool SaveTraw3d(
    const std::string &fname,
    const EVec3i& reso,
    const EVec3f& pitch,
    const T* img)
{
  const int W = reso[0];
  const int H = reso[1];
  const int D = reso[2];
  const double px = pitch[0];
  const double py = pitch[1];
  const double pz = pitch[2];

  FILE* fp = fopen(fname.c_str(), "wb");
  if (fp == 0) return false;
  fwrite(&W, sizeof(int), 1, fp);
  fwrite(&H, sizeof(int), 1, fp);
  fwrite(&D, sizeof(int), 1, fp);
  fwrite(&px, sizeof(double), 1, fp);
  fwrite(&py, sizeof(double), 1, fp);
  fwrite(&pz, sizeof(double), 1, fp);
  fwrite(img, sizeof(T), W * H * D, fp);
  fclose(fp);
  return true;
}



//明示的インスタンス化
template bool LoadTraw3d(const std::string &fname, EVec3i &reso, EVec3f &pitch, short*& img);
template bool LoadTraw3d(const std::string &fname, EVec3i &reso, EVec3f &pitch, byte*& img);
template bool SaveTraw3d(const std::string &fname, const EVec3i& reso, const EVec3f& pitch, const short* img);
template bool SaveTraw3d(const std::string &fname, const EVec3i& reso, const EVec3f& pitch, const byte* img);



// raw8bit（ヘッダなし、1ボクセル1byte、立方体）を読み、short のボリュームとして返す
// 解像度はファイルサイズの立方根から決める。ピッチは (1,1,1)
bool LoadRaw8bit3d(
    const std::string& fname,
    EVec3i& reso,
    EVec3f& pitch,
    short*& img)
{
  std::ifstream input(fname, std::ios::binary | std::ios::ate);
  if (!input) return false;
  const long long file_size = (long long)input.tellg();
  const int W = (int)std::round(std::cbrt((double)file_size));
  if ((long long)W * W * W != file_size) return false;
  reso << W, W, W;
  pitch << 1, 1, 1;

  const int num_voxels = W * W * W;
  std::vector<byte> data(num_voxels);
  input.seekg(0);
  if (!input.read((char*)data.data(), num_voxels)) return false;
  img = new short[num_voxels];
  for (int i = 0; i < num_voxels; ++i) 
    img[i] = (short)data[i];
  return true;
}



// 3D DICOM（マルチフレーム）1ファイルを読み、short のボリュームとして返す
// ピッチが取得できない（負の値）軸は 1 にする
bool LoadDcm3d(
    const std::string& fname,
    EVec3i& reso,
    EVec3f& pitch,
    short*& img)
{
  Tdcmtk dcmtk(fname.c_str());
  int W = 0, H = 0, D = 0;
  dcmtk.getSize(W, H, D);
  if (W <= 0 || H <= 0 || D <= 0) return false;

  const double px = (dcmtk.getPitchX() < 0.0) ? 1.0 : dcmtk.getPitchX();
  const double py = (dcmtk.getPitchY() < 0.0) ? 1.0 : dcmtk.getPitchY();
  const double pz = (dcmtk.getSliceThickness() < 0.0) ? 1.0 : dcmtk.getSliceThickness();
  reso << W, H, D;
  pitch << (float)px, (float)py, (float)pz;

  img = new short[W * H * D];
  if (!dcmtk.getPixels3DAs<short>(img))
  {
    delete[] img;
    img = nullptr;
    return false;
  }
  return true;
}



// 2D DICOM スライスの束（1スライス1ファイル）を読み、short のボリュームとして返す
// 位置が減っていく順に並んでいたら、z 方向を反転する
bool LoadDcm3dSlices(
    const std::vector<std::string>& fnames,
    EVec3i& reso,
    EVec3f& pitch,
    short*& img)
{
  const int num_slices = (int)fnames.size();
  if (num_slices < 2) return false;

  // 1枚目のスライスから解像度とピッチを取得する
  Tdcmtk first(fnames[0].c_str());
  int W = 0, H = 0, num_frames = 0;
  first.getSize(W, H, num_frames);
  if (W <= 0 || H <= 0) return false;

  reso << W, H, num_slices;
  pitch[0] = (first.getPitchX() == -1.0) ? 1.0f : (float)first.getPitchX();
  pitch[1] = (first.getPitchY() == -1.0) ? 1.0f : (float)first.getPitchY();

  // N枚読んで、volumeを作りつつ、z方向のpitchを計算
  img = new short[W * H * num_slices];
  double z_pos0 = 0, z_pos1 = 0;
  for (int z = 0; z < num_slices; ++z)
  {
    Tdcmtk slice(fnames[z].c_str());
    int w = 0, h = 0, f = 0;
    slice.getSize(w, h, f);
    if (w != W || h != H)
    {
      delete[] img;
      img = nullptr;
      return false;
    }

    if (z == 0) z_pos0 = slice.getZPos();
    if (z == 1) z_pos1 = slice.getZPos();

    if (!slice.getPixelsAs<short>(&img[z * W * H]))
    {
      std::cout << "error = " << fnames[z] << "\n";
    }
  }

  pitch[2] = (float)std::fabs(z_pos0 - z_pos1);
  if (z_pos1 - z_pos0 < 0)
  {
    std::cout << "to Flipping volumes in stack direction! ";
    FlipVolumeInZ<short>(reso, img);
    std::cout << "Done\n";
  }
  return true;
}



bool Load4DImgTraw3D(
    const std::vector<std::string>& fnames,
    EVec3i& reso,
    EVec3f& pitch,
    std::vector<short*>& img4D)
{
  bool success = true;

  for (const auto &fname : fnames)
  {
    std::cout << "load " << fname;

    short* img = 0;
    EVec3i r;
    EVec3f p;
    if (!LoadTraw3d<short>(fname, r, p, img)) continue;

    if (img4D.empty())
    {
      reso = r;
      pitch = p;
    }
    img4D.push_back(img);

    if (reso != r)
    {
      success = false;
      break;
    }
  }

  if (!success)
  {
    for (int i = 0; i < (int)img4D.size(); ++i) delete[] img4D[i];
    img4D.clear();
    std::cout << "strange resolution\n";
    return false;
  }

  return true;
}



bool Load4DImgMha(
    const std::vector<std::string>& fnames,
    EVec3i& reso,
    EVec3f& pitch,
    std::vector<short*>& img4D)
{
  bool success = true;

  for (const auto &fname : fnames)
  {
    std::cout << "load " << fname;

    short* img = nullptr;
    EVec3i r;
    EVec3f p;
    if (!LoadMha3dShort(fname, r, p, img)) continue;

    if (img4D.empty())
    {
      reso = r;
      pitch = p;
    }
    img4D.push_back(img);

    if (reso != r)
    {
      success = false;
      break;
    }
  }

  if (!success)
  {
    for (int i = 0; i < (int)img4D.size(); ++i) delete[] img4D[i];
    img4D.clear();
    std::cout << "strange resolution\n";
    return false;
  }

  return true;
}



bool Load4DImgRaw8bit(
    const std::vector<std::string>& fnames,
    EVec3i& reso,
    EVec3f& pitch,
    std::vector<short*>& img4D)
{
  bool success = true;

  for (const auto &fname : fnames)
  {
    std::cout << "load " << fname;

    short* img = nullptr;
    EVec3i r;
    EVec3f p;
    if (!LoadRaw8bit3d(fname, r, p, img)) continue;

    if (img4D.empty())
    {
      reso = r;
      pitch = p;
    }
    img4D.push_back(img);

    if (reso != r)
    {
      success = false;
      break;
    }
  }

  if (!success)
  {
    for (int i = 0; i < (int)img4D.size(); ++i) delete[] img4D[i];
    img4D.clear();
    std::cout << "strange resolution\n";
    return false;
  }

  return true;
}



bool Load4DImgDcmSlices(
    const std::vector<std::vector<std::string>>& fnames_in_dirs,
    EVec3i& reso,
    EVec3f& pitch,
    std::vector<short*>& img4D)
{
  bool success = true;

  for (const auto &fnames : fnames_in_dirs)
  {
    std::cout << "load " << fnames.size() << " slices";

    short* img = nullptr;
    EVec3i r;
    EVec3f p;
    if (!LoadDcm3dSlices(fnames, r, p, img)) continue;

    if (img4D.empty())
    {
      reso = r;
      pitch = p;
    }
    img4D.push_back(img);

    if (reso != r)
    {
      success = false;
      break;
    }
  }

  if (!success)
  {
    for (int i = 0; i < (int)img4D.size(); ++i) delete[] img4D[i];
    img4D.clear();
    std::cout << "strange resolution\n";
    return false;
  }

  return true;
}



bool Load4DImgDcm(
    const std::vector<std::string>& fnames,
    EVec3i& reso,
    EVec3f& pitch,
    std::vector<short*>& img4D)
{
  bool success = true;

  for (const auto &fname : fnames)
  {
    std::cout << "load " << fname;

    short* img = nullptr;
    EVec3i r;
    EVec3f p;
    if (!LoadDcm3d(fname, r, p, img)) continue;

    if (img4D.empty())
    {
      reso = r;
      pitch = p;
    }
    img4D.push_back(img);

    if (reso != r)
    {
      success = false;
      break;
    }
  }

  if (!success)
  {
    for (int i = 0; i < (int)img4D.size(); ++i) delete[] img4D[i];
    img4D.clear();
    std::cout << "strange resolution\n";
    return false;
  }

  return true;
}



void GenDefaultVolume(
    const float trans_x,
    const float theta,
    EVec3i &reso,
    EVec3f &pitch,
    short* &img)
{
  const int N = 120, R = N / 5;
  reso << N - 5, N, N + 5;
  pitch << 1, 1, 1;
  img = new short[reso[0] * reso[1] * reso[2]];

  EVec3f c1(2 * R, 2 * R, 2 * R), c2(3 * R, 3 * R, 3 * R);
  c1 = Eigen::AngleAxisf(theta, EVec3f(0, 0, 1)) * c1;
  c2 = Eigen::AngleAxisf(theta, EVec3f(0, 0, 1)) * c2;
  c1[0] += trans_x;
  c2[0] += trans_x;
  
  const int W = reso[0], WH = reso[0] * reso[1];
#pragma omp parallel for 
  for (int z = 0; z < reso[2]; ++z)
  {
    for (int y = 0; y < reso[1]; ++y)
    {
      for (int x = 0; x < reso[0]; ++x)
      {
        EVec3f p((float)x, (float)y, (float)z);
        float d1 = (p - c1).norm();
        float d2 = (p - c2).norm();
        float v = 3000 * exp(-(d1 - R) * (d1 - R) / 10) 
                + 3000 * exp(-(d2 - R) * (d2 - R) / 10);
        img[x + y * W + z * WH] = (short)(v - 1500.0f);
      }
    }
  }
}
