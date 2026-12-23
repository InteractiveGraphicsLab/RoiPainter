#pragma unmanaged

#include "tvolumeutil.h"
#include "tqueue.h"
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

  // int で W*H*D を計算するので、桁あふれする大きさは読まない
  if ((long long)W * H * D > 1024LL * 1024 * 1024)
  {
    std::cout << "volume size is too big (over 1G voxels)\n";
    fclose(fp);
    return false;
  }

  img = new T[W * H * D];
  if (fread(img, sizeof(T), W * H * D, fp) != W * H * D)
  {
    fclose(fp);
    delete[] img;
    img = nullptr;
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
  if (dcmtk.getPitchX() < 0.0 || dcmtk.getPitchY() < 0.0 || dcmtk.getSliceThickness() < 0.0)
  {
    std::cout << "pitch is not found in dicom, set to 1\n";
  }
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
  if (first.getPitchX() == -1.0 || first.getPitchY() == -1.0)
  {
    std::cout << "pitch x/y is not found in dicom, set to 1\n";
  }

  // N枚読んで、volumeを作りつつ、z方向のpitchを計算
  img = new short[W * H * num_slices];
  double z_pos0 = 0, z_pos1 = 0;
  for (int z = 0; z < num_slices; ++z)
  {
    Tdcmtk slice(fnames[z].c_str());
    int w = 0, h = 0, f = 0;
    slice.getSize(w, h, f);
    if (w != W || h != H || f > 1)
    {
      std::cout << "strange input (size differs or multi-frame) : " << fnames[z] << "\n";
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



//------------------------------------------------------------------
// ボリューム処理
//------------------------------------------------------------------



void Erode3D(const EVec3i& reso, byte* vol)
{
  const int W = reso[0];
  const int H = reso[1];
  const int D = reso[2];
  const int WH = W * H, WHD = W * H * D;

  for (int z = 0; z < D; ++z)
  {
    for (int y = 0; y < H; ++y)
    {
      for (int x = 0; x < W; ++x)
      {
        int idx = x + y * W + z * WH;
        if (vol[idx] != 255) continue;

        if (x == 0 || y == 0 || z == 0 || x == W - 1 || y == H - 1 || z == D - 1 ||
            vol[idx - 1] <= 1 || vol[idx - W] <= 1 || vol[idx - WH] <= 1 ||
            vol[idx + 1] <= 1 || vol[idx + W] <= 1 || vol[idx + WH] <= 1)
        {
          vol[idx] = 2;
        }
      }
    }
  }

  for (int i = 0; i < WHD; ++i) if (vol[i] == 2) vol[i] = 1;
}



void Dilate3D(const EVec3i& reso, byte* vol)
{
  const int W = reso[0];
  const int H = reso[1];
  const int D = reso[2];
  const int WH = W * H, WHD = W * H * D;

  for (int z = 0; z < D; ++z)
  {
    for (int y = 0; y < H; ++y)
    {
      for (int x = 0; x < W; ++x)
      {
        int idx = x + y * W + z * WH;
        if (vol[idx] != 1) continue;

        if ((x > 0 && vol[idx - 1 ] == 255) || (x < W - 1 && vol[idx + 1 ] == 255) ||
            (y > 0 && vol[idx - W ] == 255) || (y < H - 1 && vol[idx + W ] == 255) ||
            (z > 0 && vol[idx - WH] == 255) || (z < D - 1 && vol[idx + WH] == 255))
        {
          vol[idx] = 2;
        }
      }
    }
  }
  for (int i = 0; i < WHD; ++i) if (vol[i] == 2) vol[i] = 255;
}



// 1 本の線の上で、値が 1 のボクセルを前後 n ボクセルずつ膨張させる
// line[i * step] が線の i 番目のボクセル（i = 0, ..., len-1）。buf は len 個確保済み
static void DilateLine(const int len, const int step, const int n, byte* line, byte* buf)
{
  //前から：直前の 1 からの距離が n 以下なら 1
  int dist = n + 1;
  for (int i = 0; i < len; ++i)
  {
    dist = line[i * step] ? 0 : dist + 1;
    buf[i] = (dist <= n) ? 1 : 0;
  }

  //後ろから：直後の 1 からの距離が n 以下なら 1
  dist = n + 1;
  for (int i = len - 1; i >= 0; --i)
  {
    dist = line[i * step] ? 0 : dist + 1;
    if (dist <= n) buf[i] = 1;
  }

  for (int i = 0; i < len; ++i) line[i * step] = buf[i];
}



void DilateLockedRegion(const EVec3i& reso, const int n, byte* vol_flg)
{
  if (n <= 0) return;

  const int W = reso[0];
  const int H = reso[1];
  const int D = reso[2];
  const int WH = W * H, WHD = W * H * D;

  //ロック（0）を 1、それ以外を 0 にした作業用のボリューム
  std::vector<byte> locked(WHD);
  byte* lock = locked.data();
  for (int i = 0; i < WHD; ++i) lock[i] = (vol_flg[i] == 0) ? 1 : 0;

  //x, y, z の順に 1 次元の膨張をかける（一辺 2n+1 の立方体での膨張と同じになる）
#pragma omp parallel for
  for (int z = 0; z < D; ++z)
  {
    std::vector<byte> buf(W);
    for (int y = 0; y < H; ++y) DilateLine(W, 1, n, &lock[y * W + z * WH], buf.data());
  }

#pragma omp parallel for
  for (int z = 0; z < D; ++z)
  {
    std::vector<byte> buf(H);
    for (int x = 0; x < W; ++x) DilateLine(H, W, n, &lock[x + z * WH], buf.data());
  }

#pragma omp parallel for
  for (int y = 0; y < H; ++y)
  {
    std::vector<byte> buf(D);
    for (int x = 0; x < W; ++x) DilateLine(D, WH, n, &lock[x + y * W], buf.data());
  }

  for (int i = 0; i < WHD; ++i) if (lock[i]) vol_flg[i] = 0;
}



void GenVolFlgFromMask(
    const EVec3i& reso,
    const byte* vol_mask,
    const byte* lockedid_table,
    const int trgt_mask_id,
    byte* vol_flg)
{
  const int num_voxels = reso[0] * reso[1] * reso[2];

#pragma omp parallel for
  for (int i = 0; i < num_voxels; ++i)
  {
    vol_flg[i] = (vol_mask[i] == trgt_mask_id      ) ? 255 :
                 (lockedid_table[vol_mask[i]] ) ?   0 : 1;
  }
}



void RelabelMask(
    const EVec3i& reso,
    const byte* old2new_id,
    byte* vol_mask)
{
  const int num_voxels = reso[0] * reso[1] * reso[2];

#pragma omp parallel for
  for (int i = 0; i < num_voxels; ++i)
  {
    vol_mask[i] = old2new_id[vol_mask[i]];
  }
}



void Thresholding3D(
    const EVec3i& reso,
    const short* img,
    const short min_v,
    const short max_v,
    byte* vol_flg)
{
  const int num_voxels = reso[0] * reso[1] * reso[2];

#pragma omp parallel for
  for (int i = 0; i < num_voxels; ++i) if (vol_flg[i] != 0)
  {
    vol_flg[i] = (min_v <= img[i] && img[i] <= max_v) ? 255 : 1;
  }
}



void RegionGrow3D_6(
    const EVec3i& reso,
    const short* img,
    const short min_v,
    const short max_v,
  const std::vector<EVec4i>& seeds, // xi, yi, zi, Ii
    const int max_iteration,
    byte* vol_flg)
{
  const int W = reso[0];
  const int H = reso[1];
  const int D = reso[2];
  const int WH = W * H, WHD = W * H * D;

  // 0 以外を 1（背景）に戻す
  for (int i = 0; i < WHD; ++i) vol_flg[i] = (vol_flg[i] == 0) ? 0 : 1;

  // シードをキューに入れる
  TQueue<EVec4i> Q;
  for (const auto& p : seeds)
  {
    const int I = p[3];
    if (vol_flg[I] != 0 && min_v <= img[I] && img[I] <= max_v)
    {
      Q.push_back(p);
      vol_flg[I] = 255;
    }
  }

  int num_iter = 0;
  while (!Q.empty())
  {
    const int x = Q.front()[0];
    const int y = Q.front()[1];
    const int z = Q.front()[2];
    const int I = Q.front()[3];
    Q.pop_front();

    //grow to 6  neighbors
    int K;
    K = I- 1; if ( x> 0  && vol_flg[K]==1 && min_v<=img[K] && img[K]<=max_v) { vol_flg[K]=255; Q.push_back(EVec4i(x-1, y , z , K)); }
    K = I- W; if ( y> 0  && vol_flg[K]==1 && min_v<=img[K] && img[K]<=max_v) { vol_flg[K]=255; Q.push_back(EVec4i( x ,y-1, z , K)); }
    K = I-WH; if ( z> 0  && vol_flg[K]==1 && min_v<=img[K] && img[K]<=max_v) { vol_flg[K]=255; Q.push_back(EVec4i( x , y ,z-1, K)); }
    K = I+ 1; if ( x<W-1 && vol_flg[K]==1 && min_v<=img[K] && img[K]<=max_v) { vol_flg[K]=255; Q.push_back(EVec4i(x+1, y , z , K)); }
    K = I+ W; if ( y<H-1 && vol_flg[K]==1 && min_v<=img[K] && img[K]<=max_v) { vol_flg[K]=255; Q.push_back(EVec4i( x ,y+1, z , K)); }
    K = I+WH; if ( z<D-1 && vol_flg[K]==1 && min_v<=img[K] && img[K]<=max_v) { vol_flg[K]=255; Q.push_back(EVec4i( x , y ,z+1, K)); }

    ++num_iter;
    if (num_iter >= max_iteration) break;
  }
}



void RegionGrow3D_26(
    const EVec3i& reso,
    const short* img,
    const short min_v,
    const short max_v,
    const std::vector<EVec4i>& seeds, // xi, yi, zi, Ii
    const int max_iteration,
    byte* vol_flg)
{
  const int W = reso[0];
  const int H = reso[1];
  const int D = reso[2];
  const int WH = W * H, WHD = W * H * D;

  // 0 以外を 1（背景）に戻す
  for (int i = 0; i < WHD; ++i) vol_flg[i] = (vol_flg[i] == 0) ? 0 : 1;

  // シードをキューに入れる
  TQueue<EVec4i> Q;
  for (const auto& p : seeds)
  {
    const int I = p[3];
    if (vol_flg[I] != 0 && min_v <= img[I] && img[I] <= max_v)
    {
      Q.push_back(p);
      vol_flg[I] = 255;
    }
  }

  int num_iter = 0;
  while (!Q.empty())
  {
    const int x = Q.front()[0];
    const int y = Q.front()[1];
    const int z = Q.front()[2];
    const int I = Q.front()[3];
    Q.pop_front();

    //grow to 26  neighbors
    int K;
    K = I-1-W-WH; if (x> 0 &&y> 0 &&z> 0 && vol_flg[K] == 1 && min_v<=img[K] && img[K]<=max_v) { vol_flg[K] = 255; Q.push_back(EVec4i(x-1, y-1, z-1, K)); }
    K = I  -W-WH; if (       y> 0 &&z> 0 && vol_flg[K] == 1 && min_v<=img[K] && img[K]<=max_v) { vol_flg[K] = 255; Q.push_back(EVec4i(x  , y-1, z-1, K)); }
    K = I+1-W-WH; if (x<W-1&&y> 0 &&z> 0 && vol_flg[K] == 1 && min_v<=img[K] && img[K]<=max_v) { vol_flg[K] = 255; Q.push_back(EVec4i(x+1, y-1, z-1, K)); }
    K = I-1  -WH; if (x> 0        &&z> 0 && vol_flg[K] == 1 && min_v<=img[K] && img[K]<=max_v) { vol_flg[K] = 255; Q.push_back(EVec4i(x-1, y  , z-1, K)); }
    K = I    -WH; if (              z> 0 && vol_flg[K] == 1 && min_v<=img[K] && img[K]<=max_v) { vol_flg[K] = 255; Q.push_back(EVec4i(x  , y  , z-1, K)); }
    K = I+1  -WH; if (x<W-1       &&z> 0 && vol_flg[K] == 1 && min_v<=img[K] && img[K]<=max_v) { vol_flg[K] = 255; Q.push_back(EVec4i(x+1, y  , z-1, K)); }
    K = I-1+W-WH; if (x> 0 &&y<H-1&&z> 0 && vol_flg[K] == 1 && min_v<=img[K] && img[K]<=max_v) { vol_flg[K] = 255; Q.push_back(EVec4i(x-1, y+1, z-1, K)); }
    K = I  +W-WH; if (       y<H-1&&z> 0 && vol_flg[K] == 1 && min_v<=img[K] && img[K]<=max_v) { vol_flg[K] = 255; Q.push_back(EVec4i(x  , y+1, z-1, K)); }
    K = I+1+W-WH; if (x<W-1&&y<H-1&&z> 0 && vol_flg[K] == 1 && min_v<=img[K] && img[K]<=max_v) { vol_flg[K] = 255; Q.push_back(EVec4i(x+1, y+1, z-1, K)); }

    K = I-1-W   ; if (x> 0 &&y> 0        && vol_flg[K] == 1 && min_v<=img[K] && img[K]<=max_v) { vol_flg[K] = 255; Q.push_back(EVec4i(x-1, y-1, z  , K)); }
    K = I  -W   ; if (       y> 0        && vol_flg[K] == 1 && min_v<=img[K] && img[K]<=max_v) { vol_flg[K] = 255; Q.push_back(EVec4i(x  , y-1, z  , K)); }
    K = I+1-W   ; if (x<W-1&&y> 0        && vol_flg[K] == 1 && min_v<=img[K] && img[K]<=max_v) { vol_flg[K] = 255; Q.push_back(EVec4i(x+1, y-1, z  , K)); }
    K = I-1     ; if (x> 0               && vol_flg[K] == 1 && min_v<=img[K] && img[K]<=max_v) { vol_flg[K] = 255; Q.push_back(EVec4i(x-1, y  , z  , K)); }
    //K = I       ; if (                   && vol_flg[K] == 1 && min_v<=img[K] && img[K]<=max_v) { vol_flg[K] = 255; Q.push_back(EVec4i(x  , y  , z  , K)); }
    K = I+1     ; if (x<W-1              && vol_flg[K] == 1 && min_v<=img[K] && img[K]<=max_v) { vol_flg[K] = 255; Q.push_back(EVec4i(x+1, y  , z  , K)); }
    K = I-1+W   ; if (x> 0 &&y<H-1       && vol_flg[K] == 1 && min_v<=img[K] && img[K]<=max_v) { vol_flg[K] = 255; Q.push_back(EVec4i(x-1, y+1, z  , K)); }
    K = I  +W   ; if (       y<H-1       && vol_flg[K] == 1 && min_v<=img[K] && img[K]<=max_v) { vol_flg[K] = 255; Q.push_back(EVec4i(x  , y+1, z  , K)); }
    K = I+1+W   ; if (x<W-1&&y<H-1       && vol_flg[K] == 1 && min_v<=img[K] && img[K]<=max_v) { vol_flg[K] = 255; Q.push_back(EVec4i(x+1, y+1, z  , K)); }

    K = I-1-W+WH; if (x> 0 &&y> 0 &&z<D-1&& vol_flg[K] == 1 && min_v<=img[K] && img[K]<=max_v) { vol_flg[K] = 255; Q.push_back(EVec4i(x-1, y-1, z+1, K)); }
    K = I  -W+WH; if (       y> 0 &&z<D-1&& vol_flg[K] == 1 && min_v<=img[K] && img[K]<=max_v) { vol_flg[K] = 255; Q.push_back(EVec4i(x  , y-1, z+1, K)); }
    K = I+1-W+WH; if (x<W-1&&y> 0 &&z<D-1&& vol_flg[K] == 1 && min_v<=img[K] && img[K]<=max_v) { vol_flg[K] = 255; Q.push_back(EVec4i(x+1, y-1, z+1, K)); }
    K = I-1  +WH; if (x> 0        &&z<D-1&& vol_flg[K] == 1 && min_v<=img[K] && img[K]<=max_v) { vol_flg[K] = 255; Q.push_back(EVec4i(x-1, y  , z+1, K)); }
    K = I    +WH; if (              z<D-1&& vol_flg[K] == 1 && min_v<=img[K] && img[K]<=max_v) { vol_flg[K] = 255; Q.push_back(EVec4i(x  , y  , z+1, K)); }
    K = I+1  +WH; if (x<W-1       &&z<D-1&& vol_flg[K] == 1 && min_v<=img[K] && img[K]<=max_v) { vol_flg[K] = 255; Q.push_back(EVec4i(x+1, y  , z+1, K)); }
    K = I-1+W+WH; if (x> 0 &&y<H-1&&z<D-1&& vol_flg[K] == 1 && min_v<=img[K] && img[K]<=max_v) { vol_flg[K] = 255; Q.push_back(EVec4i(x-1, y+1, z+1, K)); }
    K = I  +W+WH; if (       y<H-1&&z<D-1&& vol_flg[K] == 1 && min_v<=img[K] && img[K]<=max_v) { vol_flg[K] = 255; Q.push_back(EVec4i(x  , y+1, z+1, K)); }
    K = I+1+W+WH; if (x<W-1&&y<H-1&&z<D-1&& vol_flg[K] == 1 && min_v<=img[K] && img[K]<=max_v) { vol_flg[K] = 255; Q.push_back(EVec4i(x+1, y+1, z+1, K)); }

    ++num_iter;
    if (num_iter >= max_iteration) break;
  }
}



void RegionGrow4D(
    const EVec3i& reso,
    const std::vector<short*>& img4d,
    const short min_v,
    const short max_v,
    const std::vector<EVec4i>& seeds, // xi, yi, zi, fi
    const std::vector<byte*>& flg4d)
{
  const int W = reso[0];
  const int H = reso[1];
  const int D = reso[2];
  const int WH = W * H, WHD = W * H * D;
  const int num_frames = (int)flg4d.size();

  // 0 以外を 1（背景）に戻す
#pragma omp parallel for
  for (int f = 0; f < num_frames; ++f)
  {
    byte* flg3d = flg4d[f];
    for (int i = 0; i < WHD; ++i) flg3d[i] = (flg3d[i] == 0) ? 0 : 1;
  }

  // シードをキューに入れる
  TQueue<EVec4i> Q;
  for (const auto& p : seeds)
  {
    const int f = p[3];
    const int I = p[0] + p[1] * W + p[2] * WH;
    if (flg4d[f][I] != 0 && min_v <= img4d[f][I] && img4d[f][I] <= max_v)
    {
      Q.push_back(p);
      flg4d[f][I] = 255;
    }
  }

  while (!Q.empty())
  {
    const int x = Q.front()[0];
    const int y = Q.front()[1];
    const int z = Q.front()[2];
    const int f = Q.front()[3];
    const int I = x + y * W + z * WH;
    Q.pop_front();

    const short* img3d = img4d[f];
    byte*        flg3d = flg4d[f];

    //grow to 6  neighbors
    int K;
    K = I- 1; if ( x> 0  && flg3d[K]==1 && min_v<=img3d[K] && img3d[K]<=max_v) { flg3d[K]=255; Q.push_back(EVec4i(x-1, y , z , f)); }
    K = I- W; if ( y> 0  && flg3d[K]==1 && min_v<=img3d[K] && img3d[K]<=max_v) { flg3d[K]=255; Q.push_back(EVec4i( x ,y-1, z , f)); }
    K = I-WH; if ( z> 0  && flg3d[K]==1 && min_v<=img3d[K] && img3d[K]<=max_v) { flg3d[K]=255; Q.push_back(EVec4i( x , y ,z-1, f)); }
    K = I+ 1; if ( x<W-1 && flg3d[K]==1 && min_v<=img3d[K] && img3d[K]<=max_v) { flg3d[K]=255; Q.push_back(EVec4i(x+1, y , z , f)); }
    K = I+ W; if ( y<H-1 && flg3d[K]==1 && min_v<=img3d[K] && img3d[K]<=max_v) { flg3d[K]=255; Q.push_back(EVec4i( x ,y+1, z , f)); }
    K = I+WH; if ( z<D-1 && flg3d[K]==1 && min_v<=img3d[K] && img3d[K]<=max_v) { flg3d[K]=255; Q.push_back(EVec4i( x , y ,z+1, f)); }

    //grow to previous / next frame
    if (f > 0            && flg4d[f-1][I] == 1 && min_v <= img4d[f-1][I] && img4d[f-1][I] <= max_v) { flg4d[f-1][I] = 255; Q.push_back(EVec4i(x, y, z, f-1)); }
    if (f < num_frames-1 && flg4d[f+1][I] == 1 && min_v <= img4d[f+1][I] && img4d[f+1][I] <= max_v) { flg4d[f+1][I] = 255; Q.push_back(EVec4i(x, y, z, f+1)); }
  }
}



void FillHole3D(const EVec3i& reso, byte* vol)
{
  const int W = reso[0];
  const int H = reso[1];
  const int D = reso[2];
  const int WH = W * H, WHD = W * H * D;
  TQueue<EVec3i> Q(WHD / 3);

  for (int y = 0; y < H; ++y)
    for (int x = 0; x < W; ++x)
    {
      if (vol[x + y * W + 0 * WH] == 0) Q.push_back(EVec3i(x, y, 0));
      if (vol[x + y * W + (D - 1) * WH] == 0) Q.push_back(EVec3i(x, y, (D - 1)));
    }

  for (int z = 0; z < D; ++z)
    for (int y = 0; y < H; ++y)
    {
      if (vol[0 + y * W + z * WH] == 0) Q.push_back(EVec3i(0, y, z));
      if (vol[(W - 1) + y * W + z * WH] == 0) Q.push_back(EVec3i(W - 1, y, z));
    }

  for (int z = 0; z < D; ++z)
    for (int x = 0; x < W; ++x)
    {
      if (vol[x + 0 * W + z * WH] == 0) Q.push_back(EVec3i(x, 0, z));
      if (vol[x + (H - 1) * W + z * WH] == 0) Q.push_back(EVec3i(x, H - 1, z));
    }

  for (int i = 0; i < Q.size(); ++i) vol[Q[i].x() + Q[i].y() * W + Q[i].z() * WH] = 2;

  // region growing for background
  while (!Q.empty())
  {
    const int x = Q.front().x();
    const int y = Q.front().y();
    const int z = Q.front().z();
    const int I = x + y * W + z * WH;
    Q.pop_front();

    if (x !=   0   && !vol[I -  1]) { vol[I -  1] = 2; Q.push_back(EVec3i(x - 1, y, z)); }
    if (x != W - 1 && !vol[I +  1]) { vol[I +  1] = 2; Q.push_back(EVec3i(x + 1, y, z)); }
    if (y !=   0   && !vol[I -  W]) { vol[I -  W] = 2; Q.push_back(EVec3i(x, y - 1, z)); }
    if (y != H - 1 && !vol[I +  W]) { vol[I +  W] = 2; Q.push_back(EVec3i(x, y + 1, z)); }
    if (z !=   0   && !vol[I - WH]) { vol[I - WH] = 2; Q.push_back(EVec3i(x, y, z - 1)); }
    if (z != D - 1 && !vol[I + WH]) { vol[I + WH] = 2; Q.push_back(EVec3i(x, y, z + 1)); }
  }
  for (int i = 0; i < WHD; ++i) vol[i] = (vol[i] == 2) ? 0 : 255;
}



//////////////////////////////////////////////////////////////////////////
// Distance Transform ////////////////////////////////////////////////////
//
// grow distans transform volume (vol_dist)
// return minimum value of grown voxel
static float DistTransGrowFronteer(
    const int W, const int H, const int D,
    const EVec3f& pitch,
    std::deque<EVec4i>& Q1, //input : current fronteer
    std::deque<EVec4i>& Q2, //output: new fronteer
    float* vol_dist,
    byte*  vol_flg)
{
  const int WH = W*H, WHD = W*H*D;
  float pX   = pitch[0];
  float pY   = pitch[1];
  float pZ   = pitch[2];
  float pXY  = sqrt(pX*pX + pY*pY        );
  float pYZ  = sqrt(        pY*pY + pZ*pZ);
  float pXZ  = sqrt(pX*pX         + pZ*pZ);
  float pXYZ = sqrt(pX*pX + pY*pY + pZ*pZ);

  float min_dist = FLT_MAX;

  while(!Q1.empty())
  {
    const int x = Q1.front()[0];
    const int y = Q1.front()[1];
    const int z = Q1.front()[2];
    const int I = Q1.front()[3];
    Q1.pop_front();

    int K ;

    //1. vol[I]の26近傍を見て，距離が最小となるものを入れる
    //2. one ring分growさせる
    //calc Dist for voxel (x,y,z)
    //unisotropic volumeで、seedが曲線状なのでこの実装のほうが多少正確
    K = I-1-W-WH; if(x>0  &&y>0  &&z>0  && vol_flg[K]) vol_dist[I] = std::min( vol_dist[I], vol_dist[K] + pXYZ );
    K = I  -W-WH; if(       y>0  &&z>0  && vol_flg[K]) vol_dist[I] = std::min( vol_dist[I], vol_dist[K] + pYZ  );
    K = I+1-W-WH; if(x<W-1&&y>0  &&z>0  && vol_flg[K]) vol_dist[I] = std::min( vol_dist[I], vol_dist[K] + pXYZ );
    K = I-1  -WH; if(x>0         &&z>0  && vol_flg[K]) vol_dist[I] = std::min( vol_dist[I], vol_dist[K] + pXZ  );
    K = I    -WH; if(              z>0  && vol_flg[K]) vol_dist[I] = std::min( vol_dist[I], vol_dist[K] + pZ   );
    K = I+1  -WH; if(x<W-1       &&z>0  && vol_flg[K]) vol_dist[I] = std::min( vol_dist[I], vol_dist[K] + pXZ  );
    K = I-1+W-WH; if(x>0  &&y<H-1&&z>0  && vol_flg[K]) vol_dist[I] = std::min( vol_dist[I], vol_dist[K] + pXYZ );
    K = I  +W-WH; if(       y<H-1&&z>0  && vol_flg[K]) vol_dist[I] = std::min( vol_dist[I], vol_dist[K] + pYZ  );
    K = I+1+W-WH; if(x<W-1&&y<H-1&&z>0  && vol_flg[K]) vol_dist[I] = std::min( vol_dist[I], vol_dist[K] + pXYZ );

    K = I-1-W   ; if(x>0  &&y>0         && vol_flg[K]) vol_dist[I] = std::min( vol_dist[I], vol_dist[K] + pXY );
    K = I  -W   ; if(       y>0         && vol_flg[K]) vol_dist[I] = std::min( vol_dist[I], vol_dist[K] + pY  );
    K = I+1-W   ; if(x<W-1&&y>0         && vol_flg[K]) vol_dist[I] = std::min( vol_dist[I], vol_dist[K] + pXY );
    K = I-1     ; if(x>0                && vol_flg[K]) vol_dist[I] = std::min( vol_dist[I], vol_dist[K] + pX  );
    K = I+1     ; if(x<W-1              && vol_flg[K]) vol_dist[I] = std::min( vol_dist[I], vol_dist[K] + pX  );
    K = I-1+W   ; if(x>0  &&y<H-1       && vol_flg[K]) vol_dist[I] = std::min( vol_dist[I], vol_dist[K] + pXY );
    K = I  +W   ; if(       y<H-1       && vol_flg[K]) vol_dist[I] = std::min( vol_dist[I], vol_dist[K] + pY  );
    K = I+1+W   ; if(x<W-1&&y<H-1       && vol_flg[K]) vol_dist[I] = std::min( vol_dist[I], vol_dist[K] + pXY );

    K = I-1-W+WH; if(x>0  &&y>0  &&z<D-1&& vol_flg[K]) vol_dist[I] = std::min( vol_dist[I], vol_dist[K] + pXYZ );
    K = I  -W+WH; if(       y>0  &&z<D-1&& vol_flg[K]) vol_dist[I] = std::min( vol_dist[I], vol_dist[K] + pYZ  );
    K = I+1-W+WH; if(x<W-1&&y>0  &&z<D-1&& vol_flg[K]) vol_dist[I] = std::min( vol_dist[I], vol_dist[K] + pXYZ );
    K = I-1  +WH; if(x>0         &&z<D-1&& vol_flg[K]) vol_dist[I] = std::min( vol_dist[I], vol_dist[K] + pXZ  );
    K = I    +WH; if(              z<D-1&& vol_flg[K]) vol_dist[I] = std::min( vol_dist[I], vol_dist[K] + pZ   );
    K = I+1  +WH; if(x<W-1       &&z<D-1&& vol_flg[K]) vol_dist[I] = std::min( vol_dist[I], vol_dist[K] + pXZ  );
    K = I-1+W+WH; if(x>0  &&y<H-1&&z<D-1&& vol_flg[K]) vol_dist[I] = std::min( vol_dist[I], vol_dist[K] + pXYZ );
    K = I  +W+WH; if(       y<H-1&&z<D-1&& vol_flg[K]) vol_dist[I] = std::min( vol_dist[I], vol_dist[K] + pYZ  );
    K = I+1+W+WH; if(x<W-1&&y<H-1&&z<D-1&& vol_flg[K]) vol_dist[I] = std::min( vol_dist[I], vol_dist[K] + pXYZ );

    //grow fronteer to deque
    K = I-1-W-WH; if(x>0  &&y>0  &&z>0  &&!vol_flg[K]) { Q2.push_back(EVec4i(x-1, y-1, z-1, K)); vol_flg[K] = 1;}
    K = I  -W-WH; if(       y>0  &&z>0  &&!vol_flg[K]) { Q2.push_back(EVec4i(x  , y-1, z-1, K)); vol_flg[K] = 1;}
    K = I+1-W-WH; if(x<W-1&&y>0  &&z>0  &&!vol_flg[K]) { Q2.push_back(EVec4i(x+1, y-1, z-1, K)); vol_flg[K] = 1;}
    K = I-1  -WH; if(x>0         &&z>0  &&!vol_flg[K]) { Q2.push_back(EVec4i(x-1, y  , z-1, K)); vol_flg[K] = 1;}
    K = I    -WH; if(              z>0  &&!vol_flg[K]) { Q2.push_back(EVec4i(x  , y  , z-1, K)); vol_flg[K] = 1;}
    K = I+1  -WH; if(x<W-1       &&z>0  &&!vol_flg[K]) { Q2.push_back(EVec4i(x+1, y  , z-1, K)); vol_flg[K] = 1;}
    K = I-1+W-WH; if(x>0  &&y<H-1&&z>0  &&!vol_flg[K]) { Q2.push_back(EVec4i(x-1, y+1, z-1, K)); vol_flg[K] = 1;}
    K = I  +W-WH; if(       y<H-1&&z>0  &&!vol_flg[K]) { Q2.push_back(EVec4i(x  , y+1, z-1, K)); vol_flg[K] = 1;}
    K = I+1+W-WH; if(x<W-1&&y<H-1&&z>0  &&!vol_flg[K]) { Q2.push_back(EVec4i(x+1, y+1, z-1, K)); vol_flg[K] = 1;}

    K = I-1-W   ; if(x>0  &&y>0         &&!vol_flg[K]) { Q2.push_back(EVec4i(x-1, y-1, z  , K)); vol_flg[K] = 1;}
    K = I  -W   ; if(       y>0         &&!vol_flg[K]) { Q2.push_back(EVec4i(x  , y-1, z  , K)); vol_flg[K] = 1;}
    K = I+1-W   ; if(x<W-1&&y>0         &&!vol_flg[K]) { Q2.push_back(EVec4i(x+1, y-1, z  , K)); vol_flg[K] = 1;}
    K = I-1     ; if(x>0                &&!vol_flg[K]) { Q2.push_back(EVec4i(x-1, y  , z  , K)); vol_flg[K] = 1;}
    K = I+1     ; if(x<W-1              &&!vol_flg[K]) { Q2.push_back(EVec4i(x+1, y  , z  , K)); vol_flg[K] = 1;}
    K = I-1+W   ; if(x>0  &&y<H-1       &&!vol_flg[K]) { Q2.push_back(EVec4i(x-1, y+1, z  , K)); vol_flg[K] = 1;}
    K = I  +W   ; if(       y<H-1       &&!vol_flg[K]) { Q2.push_back(EVec4i(x  , y+1, z  , K)); vol_flg[K] = 1;}
    K = I+1+W   ; if(x<W-1&&y<H-1       &&!vol_flg[K]) { Q2.push_back(EVec4i(x+1, y+1, z  , K)); vol_flg[K] = 1;}

    K = I-1-W+WH; if(x>0  &&y>0  &&z<D-1&&!vol_flg[K]) { Q2.push_back(EVec4i(x-1, y-1, z+1, K)); vol_flg[K] = 1;}
    K = I  -W+WH; if(       y>0  &&z<D-1&&!vol_flg[K]) { Q2.push_back(EVec4i(x  , y-1, z+1, K)); vol_flg[K] = 1;}
    K = I+1-W+WH; if(x<W-1&&y>0  &&z<D-1&&!vol_flg[K]) { Q2.push_back(EVec4i(x+1, y-1, z+1, K)); vol_flg[K] = 1;}
    K = I-1  +WH; if(x>0         &&z<D-1&&!vol_flg[K]) { Q2.push_back(EVec4i(x-1, y  , z+1, K)); vol_flg[K] = 1;}
    K = I    +WH; if(              z<D-1&&!vol_flg[K]) { Q2.push_back(EVec4i(x  , y  , z+1, K)); vol_flg[K] = 1;}
    K = I+1  +WH; if(x<W-1       &&z<D-1&&!vol_flg[K]) { Q2.push_back(EVec4i(x+1, y  , z+1, K)); vol_flg[K] = 1;}
    K = I-1+W+WH; if(x>0  &&y<H-1&&z<D-1&&!vol_flg[K]) { Q2.push_back(EVec4i(x-1, y+1, z+1, K)); vol_flg[K] = 1;}
    K = I  +W+WH; if(       y<H-1&&z<D-1&&!vol_flg[K]) { Q2.push_back(EVec4i(x  , y+1, z+1, K)); vol_flg[K] = 1;}
    K = I+1+W+WH; if(x<W-1&&y<H-1&&z<D-1&&!vol_flg[K]) { Q2.push_back(EVec4i(x+1, y+1, z+1, K)); vol_flg[K] = 1;}

    min_dist = std::min( min_dist, vol_dist[I] );
  }
  return min_dist;
}



void CalcDistanceTransform(
    const EVec3f& pitch,
    const EVec3i& reso,
    const float  max_dist, //この値以上の領域は計算しない
    const std::vector<EVec4i>& seed_voxels, //xyzI
    float* vol_dt) //should be allocated
{
  const int W = reso[0];
  const int H = reso[1];
  const int D = reso[2];
  const int WHD = reso[0] * reso[1] * reso[2];

  //vol_flg -- 0:yet, 1:visited.
  byte* vol_flg = new byte[WHD];

  for(int i = 0; i < WHD; ++i)
  {
    vol_dt [i] = FLT_MAX;
    vol_flg[i] = 0;
  }

  std::deque<EVec4i> Q1, Q2;

  for (const auto& p : seed_voxels)
  {
    Q1.push_back(p);
    vol_dt [ p[3] ] = 0.0;
    vol_flg[ p[3] ] = 1  ;
  }

  while( !Q1.empty() || !Q2.empty() )
  {
    float min_dist;
    min_dist = DistTransGrowFronteer(W,H,D,pitch, Q1,Q2, vol_dt, vol_flg);
    if( min_dist > max_dist) break;
    min_dist = DistTransGrowFronteer(W,H,D,pitch, Q2,Q1, vol_dt, vol_flg);
    if( min_dist > max_dist) break;
  }

  delete[] vol_flg;
  std::cout << "...Distance Transform Done\n";
}



// レイとメッシュの交点（y の位置、法線の y 成分）から、重なった交点を取り除く
// レイが辺や頂点の上を通ると、隣接三角形と交わって同じ面を複数回数えるのでそれを除く処理
// + 1つ前に残した交点と向きが同じ交点は捨てる。
// + 最後に1つしか残らなければ、内側と外側を区切れないので全部捨てる
static void RemoveDuplicatedHits(std::multimap<float, float>& hits)
{
  if (hits.empty()) return;

  auto prev = hits.begin();
  auto it   = std::next(prev);
  while (it != hits.end())
  {
    if (prev->second * it->second > 0)
    {
      it = hits.erase(it);
    }
    else
    {
      prev = it;
      ++it;
    }
  }
  if (hits.size() == 1) hits.clear();
}



void GenBinaryVolume(
    const EVec3i& reso,
    const EVec3f& pitch,
    const std::vector<TTriangle>& triangles,
    byte* bin_vol)
{
  const int    W = reso[0];
  const int    H = reso[1];
  const int    D = reso[2];
  const int   WH = W * H;
  const int  WHD = W * H * D;
  const float px = pitch[0];
  const float py = pitch[1];
  const float pz = pitch[2];
  const EVec3f cuboid(W * px, H * py, D * pz);

  memset(bin_vol, 0, sizeof(byte) * WHD);
  if (triangles.empty()) return;

  // insert triangles in BINs -- divide xz space into (BIN_SIZE x BIN_SIZE)
  const int BIN_SIZE = 20;
  std::vector< std::vector<int> > poly_id_bins(BIN_SIZE * BIN_SIZE, std::vector<int>());

  EVec3f bb_min = triangles[0].m_verts[0];
  EVec3f bb_max = triangles[0].m_verts[0];

  for (int p = 0; p < (int)triangles.size(); ++p)
  {
    const EVec3f& v0 = triangles[p].m_verts[0];
    const EVec3f& v1 = triangles[p].m_verts[1];
    const EVec3f& v2 = triangles[p].m_verts[2];
    const EVec3f poly_min = v0.cwiseMin(v1).cwiseMin(v2);
    const EVec3f poly_max = v0.cwiseMax(v1).cwiseMax(v2);
    bb_min = bb_min.cwiseMin(poly_min);
    bb_max = bb_max.cwiseMax(poly_max);
    const int bin_x_start = Crop(0, BIN_SIZE - 1, (int)(poly_min[0] / cuboid[0] * BIN_SIZE));
    const int bin_z_start = Crop(0, BIN_SIZE - 1, (int)(poly_min[2] / cuboid[2] * BIN_SIZE));
    const int bin_x_end   = Crop(0, BIN_SIZE - 1, (int)(poly_max[0] / cuboid[0] * BIN_SIZE));
    const int bin_z_end   = Crop(0, BIN_SIZE - 1, (int)(poly_max[2] / cuboid[2] * BIN_SIZE));
    for (int z = bin_z_start; z <= bin_z_end; ++z)
      for (int x = bin_x_start; x <= bin_x_end; ++x)
        poly_id_bins[z * BIN_SIZE + x].push_back(p);
  }

  // ray casting along y axis to fill inside the mesh
#pragma omp parallel for
  for (int zI = 0; zI < D; ++zI)
  {
    const float z = (0.5f + zI) * pz;
    if (z < bb_min[2] || bb_max[2] < z) continue;

    for (int xI = 0; xI < W; ++xI)
    {
      const float x = (0.5f + xI) * px;
      if (x < bb_min[0] || bb_max[0] < x) continue;

      int bin_xi = (int)(x / cuboid[0] * BIN_SIZE);
      int bin_zi = (int)(z / cuboid[2] * BIN_SIZE);
      const std::vector<int>& bin = poly_id_bins[bin_zi * BIN_SIZE + bin_xi];

      std::multimap<float, float> blist;// (yPos, norm in ydir);

      for (const int pi : bin)
      {
        const EVec3f& v0 = triangles[pi].m_verts[0];
        const EVec3f& v1 = triangles[pi].m_verts[1];
        const EVec3f& v2 = triangles[pi].m_verts[2];
        float y;
        if (!IntersectRayYToTriangle(v0, v1, v2, x, z, y)) continue;

        // 法線の y 成分（向きの判定にだけ使うので正規化しない）
        const float norm_y = (v1 - v0).cross(v2 - v0)[1];
        blist.insert(std::make_pair(y, norm_y));
      }

      RemoveDuplicatedHits(blist);
      if (blist.empty()) continue;

      bool flag = false;
      int yI = 0;

      for (auto it = blist.begin(); it != blist.end(); ++it)
      {
        float piv_yi = flag ? (it->first / py - 0.500000f) : // fore to piv_y (y=1.5ならyi=1)
                              (it->first / py - 0.500001f);  // back to piv_y (y=1.5ならyi=0)
        //it->first / py = 0.5のときに、int castすると0になるのでfloatのまま利用

        for (; yI <= piv_yi && yI < H; ++yI) bin_vol[xI + yI * W + zI * WH] = flag;
        flag = !flag;
      }
      if (flag == true) std::cout << "error double check here!";
    }
  }
}



// 3D Sobel フィルタで勾配の大きさを求める
// 境界のボクセルでは、その軸方向の勾配を 0 にする
void Sobel3D(const EVec3i& reso, const short* vol, float* res)
{
  // [z][y][x]
  static const int sobel_x[3][3][3] = {
    { { -1,  0,  1 }, { -2,  0,  2 }, { -1,  0,  1 } },
    { { -2,  0,  2 }, { -4,  0,  4 }, { -2,  0,  2 } },
    { { -1,  0,  1 }, { -2,  0,  2 }, { -1,  0,  1 } } };
  static const int sobel_y[3][3][3] = {
    { { -1, -2, -1 }, {  0,  0,  0 }, {  1,  2,  1 } },
    { { -2, -4, -2 }, {  0,  0,  0 }, {  2,  4,  2 } },
    { { -1, -2, -1 }, {  0,  0,  0 }, {  1,  2,  1 } } };
  static const int sobel_z[3][3][3] = {
    { { -1, -2, -1 }, { -2, -4, -2 }, { -1, -2, -1 } },
    { {  0,  0,  0 }, {  0,  0,  0 }, {  0,  0,  0 } },
    { {  1,  2,  1 }, {  2,  4,  2 }, {  1,  2,  1 } } };

  const int W = reso[0];
  const int H = reso[1];
  const int D = reso[2];
  const int WH = W * H, WHD = WH * D;

#pragma omp parallel for
  for (int i = 0; i < WHD; ++i)
  {
    const int z = (i) / WH;
    const int y = (i - z * WH) / W;
    const int x = (i - z * WH - y * W);

    double gx = 0, gy = 0, gz = 0;

    for (int zz = -1; zz < 2; ++zz) if (0 <= z + zz && z + zz < D)
      for (int yy = -1; yy < 2; ++yy) if (0 <= y + yy && y + yy < H)
        for (int xx = -1; xx < 2; ++xx) if (0 <= x + xx && x + xx < W)
        {
          int I = i + xx + yy * W + zz * WH;
          gx += sobel_x[zz + 1][yy + 1][xx + 1] * vol[I];
          gy += sobel_y[zz + 1][yy + 1][xx + 1] * vol[I];
          gz += sobel_z[zz + 1][yy + 1][xx + 1] * vol[I];
        }

    // for boundary voxels
    if (x == 0 || x == W - 1) gx = 0;
    if (y == 0 || y == H - 1) gy = 0;
    if (z == 0 || z == D - 1) gz = 0;
    res[i] = (float)(sqrt(gx * gx + gy * gy + gz * gz) / 16.0);

    // if (res[i] > 40000) std::cout << x << " " << y << " " << z << "\n";
  }
}



//------------------------------------------------------------------
// 投げ縄の内側のボクセル
//------------------------------------------------------------------

// pos が投げ縄 lasso の内側にあるか判定する
// 断面の法線（axis）まわりに、pos から見た投げ縄の頂点の角度を足し合わせ、
// 一周（2π）していれば内側とする
static bool IsInsideLasso(
    const EVec3f& pos,
    const std::vector<EVec3f>& lasso,
    const CRSSEC_ID id)
{
  const int num_verts = (int)lasso.size();
  const EVec3f axis = (id == CRSSEC_XY) ? EVec3f(0, 0, 1) :
                      (id == CRSSEC_YZ) ? EVec3f(1, 0, 0) : EVec3f(0, 1, 0);

  double sum = 0;
  for (int i = 0; i < num_verts; ++i)
  {
    const int next = (i == num_verts - 1) ? 0 : i + 1;
    sum += CalcAngle(lasso[i] - pos, lasso[next] - pos, axis);
  }
  return fabs(2 * M_PI - fabs(sum)) < M_PI * 0.5;
}



void AddVoxelsInsideLasso(
    const CRSSEC_ID id,
    const EVec3i& reso,
    const EVec3f& pitch,
    const std::vector<EVec3f>& lasso_stroke,
    const bool b_fore,
    byte* vol_flg)
{
  const int W = reso[0];
  const int H = reso[1];
  const int D = reso[2];
  const int WH = W * H;

  // 頂点の間隔がおよそ 1 ボクセルになるようにリサンプルする
  const int num_verts = std::max(10, std::min((int)lasso_stroke.size(), (int)(VertsLength(lasso_stroke, true) / pitch[0])));
  const std::vector<EVec3f> lasso = VertsResample(num_verts, lasso_stroke);

  // 投げ縄のバウンディングボックス（ボクセル単位、1 ボクセル広げる）
  EVec3f bb_min_pos, bb_max_pos;
  CalcBoundingBox(lasso, bb_min_pos, bb_max_pos);
  EVec3i bb_min((int)(bb_min_pos[0] / pitch[0]), (int)(bb_min_pos[1] / pitch[1]), (int)(bb_min_pos[2] / pitch[2]));
  EVec3i bb_max((int)(bb_max_pos[0] / pitch[0]), (int)(bb_max_pos[1] / pitch[1]), (int)(bb_max_pos[2] / pitch[2]));
  bb_min[0] = std::max(0, bb_min[0] - 1);
  bb_min[1] = std::max(0, bb_min[1] - 1);
  bb_min[2] = std::max(0, bb_min[2] - 1);
  bb_max[0] = std::min(W - 1, bb_max[0] + 1);
  bb_max[1] = std::min(H - 1, bb_max[1] + 1);
  bb_max[2] = std::min(D - 1, bb_max[2] + 1);

  // 書き込む値（すでにこの値のボクセルと、0 のボクセルは変更しない）
  const byte target = b_fore ? 255 : 1;

  if (id == CRSSEC_XY)
  {
    const float zpos = lasso.front()[2];
    const int   zi   = Crop(0, D - 1, (int)(zpos / pitch[2]));

#pragma omp parallel for
    for (int yi = bb_min[1]; yi < bb_max[1]; ++yi)
    {
      for (int xi = bb_min[0]; xi < bb_max[0]; ++xi)
      {
        const int idx = xi + yi * W + zi * WH;
        if (vol_flg[idx] == 0 || vol_flg[idx] == target) continue;

        const EVec3f p((xi + 0.5f) * pitch[0], (yi + 0.5f) * pitch[1], zpos);
        if (IsInsideLasso(p, lasso, id)) vol_flg[idx] = target;
      }
    }
  }

  if (id == CRSSEC_YZ)
  {
    const float xpos = lasso.front()[0];
    const int   xi   = Crop(0, W - 1, (int)(xpos / pitch[0]));

#pragma omp parallel for
    for (int zi = bb_min[2]; zi < bb_max[2]; ++zi)
    {
      for (int yi = bb_min[1]; yi < bb_max[1]; ++yi)
      {
        const int idx = xi + yi * W + zi * WH;
        if (vol_flg[idx] == 0 || vol_flg[idx] == target) continue;

        const EVec3f p(xpos, (yi + 0.5f) * pitch[1], (zi + 0.5f) * pitch[2]);
        if (IsInsideLasso(p, lasso, id)) vol_flg[idx] = target;
      }
    }
  }

  if (id == CRSSEC_ZX)
  {
    const float ypos = lasso.front()[1];
    const int   yi   = Crop(0, H - 1, (int)(ypos / pitch[1]));

#pragma omp parallel for
    for (int zi = bb_min[2]; zi < bb_max[2]; ++zi)
    {
      for (int xi = bb_min[0]; xi < bb_max[0]; ++xi)
      {
        const int idx = xi + yi * W + zi * WH;
        if (vol_flg[idx] == 0 || vol_flg[idx] == target) continue;

        const EVec3f p((xi + 0.5f) * pitch[0], ypos, (zi + 0.5f) * pitch[2]);
        if (IsInsideLasso(p, lasso, id)) vol_flg[idx] = target;
      }
    }
  }
}
