#pragma unmanaged
#include "ImageCore.h"

#pragma managed
#include "formutil.h"
#pragma unmanaged

#include "../COMMON/tvolumeutil.h"
#include "tmarchingcubes.h"
#include "tcolor.h"
#include <deque>
#include <iostream>
#include <iomanip>



// static メンバ
EVec3i                ImageCore::m_reso;
EVec3f                ImageCore::m_pitch;
EVec2i                ImageCore::m_volume_minmax;
int                   ImageCore::m_active_maskid;
std::vector<MaskData> ImageCore::m_mask_data;
OglImage3D            ImageCore::m_vol;
OglImage3D            ImageCore::m_vol_flg;
OglImage3D            ImageCore::m_vol_mask;
OglImage1D            ImageCore::m_img_maskcolor;
void                (*ImageCore::m_progress_func)(float);
std::vector<byte*>    ImageCore::m_flg4d;
std::vector<byte*>    ImageCore::m_mask4d;
std::vector<short*>   ImageCore::m_img4d;



void ImageCore::Initialize()
{
  std::cout << "ImageCore Initialize-----\n";
  m_progress_func = nullptr;
  load4DCT(std::vector<std::string>(),
           std::vector<std::vector<std::string>>(), FT_NON);
  std::cout << "ImageCore Initialize-----DONE\n\n";
}



// 上の画像を作成する（ファントム画像）
// cpを配置するUIを
// shortest pathを解く　（C. Dについては考える）

static void CalcMinMaxValOfImg4D(
    const std::vector<short*> &img4d,
    const int num_voxel,
    short &min_val,
    short &max_val)
{
  const int num_frames = (int) img4d.size();
  std::vector<short> min_vals(num_frames, SHRT_MAX );
  std::vector<short> max_vals(num_frames, SHRT_MIN );

#pragma omp parallel for
  for (int fi = 0; fi < num_frames; ++fi)
  {
    short* img = img4d[fi];
    short& minv = min_vals[fi];
    short& maxv = max_vals[fi];

    for (int i = 0; i < num_voxel; ++i)
    {
      if(minv > img[i] ) minv = img[i];
      if(maxv < img[i] ) maxv = img[i];
    }
  }

  min_val = min_vals[0];
  max_val = max_vals[0];
  for (int fi = 1; fi < num_frames; ++fi)
  {
    if(min_val > min_vals[fi] ) min_val = min_vals[fi];
    if(max_val < max_vals[fi] ) max_val = max_vals[fi];
  }
}



/*
3D画像の読み込み

FT_TRAW3D         : 複数指定されたTRAW3D_FILEを読み込む
FT_3D_DICOM_FLIES : 複数指定されたDicom File(3D)を読み込む
FT_2D_DICOM_FLIES : slice(連番・複数)が入ったフォルダを、複数用意しこれを4DCTとして読み込む，
                    filesには複数フォルダがはいったひとつのフォルダを指定する

※ この関数はコンストラクタから呼ばれるため、外のシングルトンにはアクセスしないこと
   (初期化時のping pongを避ける)
*/
void ImageCore::load4DCT(
  std::vector<std::string>              &files,       //used for  FT_TRAW3D/FT_3D_DICOM_FLIES
  std::vector<std::vector<std::string>> &filesInDirs, //used for  FT_2D_DICOM_FLIES
  LOAD_FILE_TYPE type)
{
  //clear 4d ct volume
  for (int i = 0; i < m_img4d.size(); ++i) delete[] m_img4d[i];
  for (int i = 0; i < m_flg4d.size(); ++i) delete[] m_flg4d[i];
  for (int i = 0; i < m_mask4d.size(); ++i) delete[] m_mask4d[i];
  m_img4d.clear();
  m_mask4d.clear();
  m_flg4d.clear();

  m_pitch << 1, 1, 1;
  m_reso  << 0, 0, 0;

  if (     type == FT_DCM2D  ) Load4DImgDcmSlices(filesInDirs, m_reso, m_pitch, m_img4d);
  else if (type == FT_DCM3D  ) Load4DImgDcm      (files, m_reso, m_pitch, m_img4d);
  else if (type == FT_TRAW3D ) Load4DImgTraw3D   (files, m_reso, m_pitch, m_img4d);
  else if (type == FT_RAW8BIT) Load4DImgRaw8bit  (files, m_reso, m_pitch, m_img4d);
  else if (type == FT_MHA    ) Load4DImgMha      (files, m_reso, m_pitch, m_img4d);

  std::cout <<  " m_img4d.size() " << m_img4d.size() << "\n";

  bool is_defoult_voxel = false;
  if (m_img4d.size() == 0 || m_reso[0] == 0 || m_reso[1] == 0 || m_reso[2] == 0)
  {
    //load default file
    for (int i = 0; i < 10; ++i)
    {
      short *img;
      float theta = (float)(i*M_PI / 50.0);
      GenDefaultVolume(i * 2.0f, theta, m_reso, m_pitch, img);
      m_img4d.push_back(img);
    }
    is_defoult_voxel = true;
  }

  //get min and max (for Window level range)
  const int W = m_reso[0];
  const int H = m_reso[1];
  const int D = m_reso[2], WHD = W*H*D;

  short min_val, max_val;
  CalcMinMaxValOfImg4D(m_img4d, WHD, min_val, max_val);
  m_volume_minmax[0] = min_val;
  m_volume_minmax[1] = max_val;
  std::cout << "Window Level is (" <<m_volume_minmax[0] << "," << m_volume_minmax[1] << ")\n";

  //allocate other fields
  for (int i = 0; i < (int)m_img4d.size(); ++i)
  {
    m_flg4d .push_back(new byte[WHD]);
    m_mask4d.push_back(new byte[WHD]);
    memset(m_flg4d .back(), 0, sizeof(byte)*WHD);
    memset(m_mask4d.back(), 0, sizeof(byte)*WHD);
  }

  m_vol.Allocate(W, H, D);
  m_vol_flg.Allocate(W, H, D);
  m_vol_mask.Allocate(W, H, D);
  m_vol.SetValue(m_img4d[0], (short)m_volume_minmax[0], (short)m_volume_minmax[1]);
  m_vol_flg.SetValue(m_flg4d[0]);
  m_vol_mask.SetValue(m_mask4d[0]);

  //set mask[0]
  m_mask_data.clear();
  m_mask_data.push_back(MaskData("bckGrnd", EVec3i(0, 0, 0), 0));

  //transfer functions
  m_img_maskcolor.Allocate(256);
  m_img_maskcolor[0] = m_img_maskcolor[1] = m_img_maskcolor[2] = m_img_maskcolor[3] = 0;
  for (int i = 1; i < 256; ++i)
  {
    m_img_maskcolor[4 * i + 0] = (i % 7) * 64;
    m_img_maskcolor[4 * i + 1] = (i % 2) * 255;
    m_img_maskcolor[4 * i + 2] = (i % 5) * 128;
    m_img_maskcolor[4 * i + 3] = 255;
  }

  //message on pich
  if( !is_defoult_voxel )
  {
    if(m_pitch[0] == 1 && m_pitch[1] == 1 && m_pitch[2] == 1)
    {
      std::cout << "Please check dialog message...\n";
      ShowMsgDlg_OK("Opened successfully.\n\nPlease check Pitch!\nピッチが正しいか（上下前後左右に歪んでいないか）確認してください。", "Message");
    }
    else if(type == FT_DCM2D || type == FT_DCM3D)
    {
      std::cout << "Please check dialog message...\n";
      ShowMsgDlg_OK("Pitch情報をdicomより読み込みました．念のため正しいか(画像がゆがんでないか)を確認してください．", "Message");
    }
  }
}



void ImageCore::SelectedMsk_SetColor ( const EVec3i color ){
  if (m_active_maskid < 0 || m_mask_data.size() <= m_active_maskid) return;
  m_mask_data[m_active_maskid].m_color = color;
}



void ImageCore::SelectedMsk_SetLocked( const bool   tf    ){
  if (m_active_maskid < 0 || m_mask_data.size() <= m_active_maskid) return;
  m_mask_data[m_active_maskid].m_b_locked = tf;
}



void ImageCore::SelectedMsk_SetAlpha ( const float  alpha ){
  if (m_active_maskid < 0 || m_mask_data.size() <= m_active_maskid) return;
  m_mask_data[m_active_maskid].m_alpha = alpha;
}



void ImageCore::SetSelectMaskId      ( const int    idx   ){
  if (idx < 0 || m_mask_data.size() <= idx) return;
  m_active_maskid = idx;
}



void ImageCore::SelectedMsk_delete() {
  if (m_active_maskid < 0 || m_mask_data.size() <= m_active_maskid) return;

  if (m_active_maskid == 0)
  {
    ShowMsgDlg_OK("0th region (background) cannot be removed", "caution");
    return;
  }

  // 削除する ID --> 0、それより大きい ID --> 1 つ詰める
  std::vector<byte> old2new_id(256);
  for (int i = 0; i < 256; ++i)
  {
    old2new_id[i] = (i <  m_active_maskid) ? i :
                    (i == m_active_maskid) ? 0 : i - 1;
  }

  const int num_frames = GetNumFrames();
  for (int fi = 0; fi < num_frames; ++fi)
  {
    RelabelMask(m_reso, old2new_id.data(), m_mask4d[fi]);
    ReportProgress(fi/(float)num_frames);
  }
  ReportProgress(0);

  m_mask_data.erase(m_mask_data.begin() + m_active_maskid);
  --m_active_maskid;
}



void ImageCore::SelectedMsk_merge(const int &trgtMaskID) {
  if (m_active_maskid < 0 || m_mask_data.size() <= m_active_maskid) return;

  if (m_active_maskid == 0 || trgtMaskID == 0)
  {
    ShowMsgDlg_OK("0th region (background) cannot be merged", "caution");
    return;
  }

  if (trgtMaskID == m_active_maskid)
  {
    ShowMsgDlg_OK("Cannot merge to itself", "caution");
    return;
  }

  std::cout << "active " << m_active_maskid << " trgt " << trgtMaskID << "\n";

  // trgtMaskID を active に吸収し、trgtMaskID より大きい ID を 1 つ詰める
  const int new_active = (m_active_maskid > trgtMaskID) ? m_active_maskid - 1 : m_active_maskid;
  std::vector<byte> old2new_id(256);
  for (int i = 0; i < 256; ++i)
  {
    old2new_id[i] = (i <  trgtMaskID) ? i :
                    (i == trgtMaskID) ? new_active : i - 1;
  }

  const int num_frames = GetNumFrames();
  for (int fi = 0; fi < num_frames; ++fi)
  {
    RelabelMask(m_reso, old2new_id.data(), m_mask4d[fi]);
    ReportProgress(fi/(float)num_frames);
  }
  ReportProgress(0);

  if (m_active_maskid > trgtMaskID) --m_active_maskid;
  m_mask_data.erase(m_mask_data.begin() + trgtMaskID);
}



static void ErodeTargetMask(
  const EVec3i resolution,
  const int    trgtmaskid,
  const byte* mask_locked,
  byte* mask3d
){
  const int num_voxels = resolution[0] * resolution[1] * resolution[2];
  byte* flgs = new byte[num_voxels];
  GenVolFlgFromMask(resolution, mask3d, mask_locked, trgtmaskid, flgs);

  Erode3D(resolution, flgs);

#pragma omp parallel for
  for (int i = 0; i < num_voxels; ++i) if (mask3d[i] == trgtmaskid)
  {
    if (flgs[i] == 1) mask3d[i] = 0;
  }

  delete[] flgs;
}



static void DilateTargetMask(
  const EVec3i resolution,
  const int    trgtmaskid,
  const byte* mask_locked,
  byte* mask3d
)
{
  const int num_voxels = resolution[0] * resolution[1] * resolution[2];

  byte* flgs = new byte[num_voxels];
  GenVolFlgFromMask(resolution, mask3d, mask_locked, trgtmaskid, flgs);

  Dilate3D(resolution, flgs);

#pragma omp parallel for
  for (int i = 0; i < num_voxels; ++i) {
    if (flgs[i] == 255) mask3d[i] = trgtmaskid;
  }

  delete[] flgs;
}



static void FillHoleTargetMask(
  const EVec3i resolution,
  const int    trgtmaskid,
  const byte* mask_locked,
  byte* mask3d
)
{
  const int num_voxels = resolution[0] * resolution[1] * resolution[2];
  byte* flgs = new byte[num_voxels];

#pragma omp parallel for
  for (int i = 0; i < num_voxels; ++i)
  {
    flgs[i] =(mask3d[i] == trgtmaskid ) ? 255 : 0;
  }

  FillHole3D(resolution, flgs);

#pragma omp parallel for
  for (int i = 0; i < num_voxels; ++i)
  {
    if (flgs[i] == 255 && !mask_locked[mask3d[i]] ) mask3d[i] = trgtmaskid;
  }

  delete[] flgs;
}



void ImageCore::SelectedMsk_erodeOne(const int frame_idx)
{
  if (m_active_maskid < 0 || m_mask_data.size() <= m_active_maskid) return;

  ErodeTargetMask( m_reso, m_active_maskid, GetLockedMaskIdTable().data(), m_mask4d[frame_idx]);
}



void ImageCore::SelectedMsk_dilateOne(const int frame_idx)
{
  if (m_active_maskid < 0 || m_mask_data.size() <= m_active_maskid) return;

  DilateTargetMask( m_reso, m_active_maskid, GetLockedMaskIdTable().data(), m_mask4d[frame_idx] );
}



void ImageCore::SelectedMsk_fillHoleOne(const int frame_idx)
{
  if (m_active_maskid < 0 || m_mask_data.size() <= m_active_maskid) return;

  FillHoleTargetMask( m_reso, m_active_maskid, GetLockedMaskIdTable().data(), m_mask4d[frame_idx]);
}



void ImageCore::SelectedMsk_erodeAll()
{
  if (m_active_maskid < 0 || m_mask_data.size() <= m_active_maskid) return;

  const int num_frames = GetNumFrames();
  for (int i = 0; i < num_frames; ++i){
    ErodeTargetMask( m_reso, m_active_maskid, GetLockedMaskIdTable().data(), m_mask4d[i]);
    ReportProgress(i/(float)num_frames);
  }
  ReportProgress(0);
}



void ImageCore::SelectedMsk_dilateAll()
{
  if (m_active_maskid < 0 || m_mask_data.size() <= m_active_maskid) return;

  const int num_frames = GetNumFrames();
  for (int i = 0; i < num_frames; ++i){
    DilateTargetMask( m_reso, m_active_maskid, GetLockedMaskIdTable().data(), m_mask4d[i] );
    ReportProgress(i/(float)num_frames);
  }
  ReportProgress(0);
}



void ImageCore::SelectedMsk_fillHoleAll()
{
  if (m_active_maskid < 0 || m_mask_data.size() <= m_active_maskid) return;

  const int num_frames = GetNumFrames();
  for (int fI = 0; fI < num_frames; ++fI){
    FillHoleTargetMask( m_reso, m_active_maskid, GetLockedMaskIdTable().data(), m_mask4d[fI]);
    ReportProgress(fI/(float)num_frames);
  }
  ReportProgress(0);
}



void ImageCore::SelectedMsk_expObjOne(
    const std::string &fname,
    const int &frame_idx)
{
  if (m_active_maskid < 0 || m_mask_data.size() <= m_active_maskid) return;

  TMesh mesh = GenSurfaceFromMask(m_reso, m_pitch, m_mask4d[frame_idx], (byte)m_active_maskid);
  mesh.Smoothing(10);
  mesh.ExportObjNoTexCd(fname.c_str());
};



void ImageCore::SelectedMsk_expObjAll(const std::string &fname)
{
  if (m_active_maskid < 0 || m_mask_data.size() <= m_active_maskid) return;

  const int num_frames = GetNumFrames();

  for (int fi = 0; fi < num_frames; fi++)
  {
    TMesh mesh = GenSurfaceFromMask(m_reso, m_pitch, m_mask4d[fi], (byte)m_active_maskid);
    //mesh.Smoothing(2);

    std::string nameStr = fname.substr(0, fname.find_last_of("."));

    std::ostringstream ss;  //3桁になるよう0を付加 edit by kikuchi
#ifndef _DEBUG
    ss << std::setw(3) << std::setfill('0') << std::to_string(fi);
    nameStr += ss.str()+ ".obj";
    mesh.ExportObjNoTexCd(nameStr.c_str());
#endif
  }
};



// mesh の内側で、ロックされていないマスクのボクセルのフラグを 255 にする
// （flg3d は 0 に初期化しておくこと）
static void SetFlgInsideMesh(
  const TMesh& mesh,
  const EVec3i& reso,
  const EVec3f& pitch,
  const byte* mask3d,
  const byte* maskid_locked,
  byte* flg3d)
{
  const int num_voxels = reso[0] * reso[1] * reso[2];
  std::vector<byte> inside(num_voxels);
  mesh.GenBinaryVolume(reso, pitch, inside.data());

  const byte* in = inside.data();
  for (int i = 0; i < num_voxels; ++i)
  {
    if (in[i] && !maskid_locked[mask3d[i]]) flg3d[i] = 255;
  }
}



void ImageCore::importObjOne(const std::string& fname, const int frameI)
{
  TMesh mesh;
  if (!mesh.Init(fname.c_str()))
  {
    ShowMsgDlg_OK("objファイル読み込みに失敗しました. fails to load Obj file", "message");
    return;
  }

  const int num_voxels = GetNumVoxels();
  const int num_frames = GetNumFrames();
  for (int f = 0; f < num_frames; ++f) memset(m_flg4d[f], 0, sizeof(byte) * num_voxels);

  const std::vector<byte> maskid_locked = GetLockedMaskIdTable();
  SetFlgInsideMesh(mesh, m_reso, m_pitch, m_mask4d[frameI], maskid_locked.data(), m_flg4d[frameI]);

  SetForegroundAsNewMask();
}



// fnames[i] を i 番目のフレームに読み込む（フレーム数より多いファイルは無視）
void ImageCore::importObjAll(const std::vector<std::string>& fnames)
{
  const int num_voxels = GetNumVoxels();
  const int num_frames = GetNumFrames();
  for (int f = 0; f < num_frames; ++f) memset(m_flg4d[f], 0, sizeof(byte) * num_voxels);

  const std::vector<byte> maskid_locked = GetLockedMaskIdTable();

  const int num_files = std::min((int)fnames.size(), num_frames);
  for (int f = 0; f < num_files; ++f)
  {
    TMesh mesh;
    if (!mesh.Init(fnames[f].c_str()))
    {
      ShowMsgDlg_OK("objファイル読み込みに失敗しました. fails to load Obj file", "message");
      return;
    }
    SetFlgInsideMesh(mesh, m_reso, m_pitch, m_mask4d[f], maskid_locked.data(), m_flg4d[f]);
  }

  SetForegroundAsNewMask();
}



void ImageCore::ExportMaskCentroid(const std::string& fname)
{
  if (m_active_maskid < 0 || m_mask_data.size() <= m_active_maskid) return;

  const int num_frames = GetNumFrames();
  const int num_voxels = GetNumVoxels();
  const EVec3i reso = GetReso();
  const EVec3f pitch = GetPitch();

  const int w = reso[0];
  const int h = reso[1];
  const int d = reso[2];

  // get centroid
  std::vector<EVec3f> centroids(num_frames);

  for (int frame_idx = 0; frame_idx < num_frames; ++frame_idx)
  {
    int num_active_voxels = 0;
    EVec3f centroid = EVec3f(0.0f, 0.0f, 0.0f);

    for (int z = 0; z < d; ++z) {
      for (int y = 0; y < h; ++y) {
        for (int x = 0; x < w; ++x) {
          const int idx = (z * h * w) + (y * w) + x;
          if (m_mask4d[frame_idx][idx] == m_active_maskid)
          {
            ++num_active_voxels;
            centroid += EVec3f(static_cast<float>(x), static_cast<float>(y), static_cast<float>(z));
          }
        }
      }
    }

    if (num_active_voxels <= 0)
    {
      centroids[frame_idx] = EVec3f(0.0f, 0.0f, 0.0f);
      continue;
    }
    else
    {
      centroid /= (float) num_active_voxels;
      centroid = EVec3f(centroid[0] * pitch[0], centroid[1] * pitch[1], centroid[2] * pitch[2]);

      centroids[frame_idx] = centroid;
    }
  }

  // save as csv
  std::ofstream file(fname);
  if (!file)
  {
    std::cout << "Failed to save centroid.\n";
    return;
  }

  file << "\"centroid [x]\","
    << "\"centroid [y]\","
    << "\"centroid [z]\""
    << "\n";

  for (int frame_idx = 0; frame_idx < num_frames; ++frame_idx)
  {
    file << centroids[frame_idx][0];
    for (int i = 1; i < 3; ++i)
    {
      file << "," << centroids[frame_idx][i];
    }
    file << "\n";
  }
  file.close();

  std::cout << "Saved as \"" + fname + "\"\n";
}



void ImageCore::ExportMaskEigenvalue(const std::string& fname)
{
  if (m_active_maskid < 0 || m_mask_data.size() <= m_active_maskid) return;

  const int num_frames = GetNumFrames();
  const int num_voxels = GetNumVoxels();
  const EVec3i reso = GetReso();
  const EVec3f pitch = GetPitch();

  const int w = reso[0];
  const int h = reso[1];
  const int d = reso[2];

  // get eigenvalue
  std::vector<EVec3f> eigenvalues(num_frames);
  std::vector<Eigen::Matrix3f> eigenvectors(num_frames);

  for (int frame_idx = 0; frame_idx < num_frames; ++frame_idx)
  {
    std::vector<EVec3f> positions;

    for (int z = 0; z < d; ++z) {
      for (int y = 0; y < h; ++y) {
        for (int x = 0; x < w; ++x) {
          const int idx = (z * h * w) + (y * w) + x;
          if (m_mask4d[frame_idx][idx] == m_active_maskid)
          {
            positions.push_back(EVec3f(static_cast<float>(x) * pitch[0], static_cast<float>(y) * pitch[1], static_cast<float>(z) * pitch[2]));
          }
        }
      }
    }

    if (positions.size() <= 0)
    {
      eigenvalues[frame_idx] = EVec3f(-1.0f, -1.0f, -1.0f);
      continue;
    }
    else
    {
      Eigen::MatrixXf points(positions.size(), 3);
      for (int i = 0; i < positions.size(); ++i)
      {
        points.row(i) = positions[i].transpose();
      }

      // calc covariance
      EVec3f mean = points.colwise().mean();
      Eigen::MatrixXf centered = points.rowwise() - mean.transpose();
      Eigen::MatrixXf covariance = (centered.transpose() * centered) / ((float)centered.rows() - 1);

      // get eigenvalue
      Eigen::SelfAdjointEigenSolver<Eigen::MatrixXf> solver(covariance);
      if (solver.info() != 0)
      {
        std::cout << "Failed to calc eigenvalue.\n";
        eigenvalues[frame_idx] = EVec3f(-1.0f, -1.0f, -1.0f);
        continue;
      }

      eigenvalues[frame_idx] = solver.eigenvalues();
      eigenvectors[frame_idx] = solver.eigenvectors();
    }
  }

  // save as csv
  std::ofstream file(fname);
  if (!file)
  {
    std::cout << "Failed to save eigenvalue.\n";
    return;
  }

  file << "\"eigenvalue [x]\","
    << "\"eigenvalue [y]\","
    << "\"eigenvalue [z]\","
    << "\"first eigenvector [x]\","
    << "\"first eigenvector [y]\","
    << "\"first eigenvector [z]\","
    << "\"second eigenvector [x]\","
    << "\"second eigenvector [y]\","
    << "\"second eigenvector [z]\","
    << "\"third eigenvector [x]\","
    << "\"third eigenvector [y]\","
    << "\"third eigenvector [z]\""
    << "\n";

  for (int frame_idx = 0; frame_idx < num_frames; ++frame_idx)
  {
    file << eigenvalues[frame_idx][0];
    for (int i = 1; i < 3; ++i)
    {
      file << "," << eigenvalues[frame_idx][i];
    }
    for (int i = 0; i < 3; ++i)
    {
      for (int j = 0; j < 3; ++j)
      {
        file << "," << eigenvectors[frame_idx](i, j);
      }
    }
    file << "\n";
  }
  file.close();

  std::cout << "Saved as \"" + fname + "\"\n";
}



void ImageCore::SaveMask_Msk4(std::string fname)
{
  FILE* fp;
  errno_t err;
  err = fopen_s(&fp, fname.c_str(), "wb");

  //1. version info
  int version = 0;
  fwrite(&version, sizeof(int), 1, fp);

  //2. reso info
  const int W = m_reso[0];
  const int H = m_reso[1];
  const int D = m_reso[2];
  const int F = (int)m_img4d.size();
  fwrite(&W, sizeof(int), 1, fp);
  fwrite(&H, sizeof(int), 1, fp);
  fwrite(&D, sizeof(int), 1, fp);
  fwrite(&F, sizeof(int), 1, fp);

  //3. mask data
  int maskN = (int)m_mask_data.size();
  fwrite(&maskN, sizeof(int), 1, fp);

  for (const auto &it : m_mask_data)
  {
    const int nLen = (int)it.m_name.length();
    fwrite(&nLen, sizeof(int), 1, fp);
    fwrite(it.m_name.c_str(), sizeof(char), nLen + 1, fp);

    const int iLock = it.m_b_locked;
    fwrite(&it.m_alpha, sizeof(double), 1, fp);
    fwrite(it.m_color.data(), sizeof(int), 3, fp);
    fwrite(&iLock, sizeof(int), 1, fp);

    std::cout << nLen << " " << it.m_name.c_str() << "\n";
  }

  //4. mask volume
  for (int f = 0; f < F; ++f)
  {
    std::cout << "Saved " << f << " / " << F << " frame.\n";
    fwrite(m_mask4d[f], sizeof(byte), W*H*D, fp);
  }

  fclose(fp);
  std::cout << "Finished save mask.\n";
}



void ImageCore::SaveMask_Trawub(std::string fname)
{
  const int F = (int)m_img4d.size();
  auto fnames = GenSerialFileNames(F, fname, ".traw3D_ub");

  for (int i = 0; i < F; ++i)
    SaveTraw3d<byte>(fnames[i], m_reso, m_pitch, m_mask4d[i]);
}



void ImageCore::SaveMask_Mha(std::string fname)
{
  const int F = (int)m_img4d.size();
  auto fnames = GenSerialFileNames(F, fname, ".mha");

  for(int i = 0; i < F; ++i)
    SaveMha3d(fnames[i], m_reso, m_pitch, m_mask4d[i], 0);
}



void ImageCore::SaveImg4D_traw3dss(std::string fname)
{
  const int F = (int)m_img4d.size();
  auto fnames = GenSerialFileNames(F, fname, ".traw3D_ss");

  for (int i = 0; i < F; ++i)
    SaveTraw3d<short>(fnames[i], m_reso, m_pitch, m_img4d[i]);
}



void ImageCore::SaveImg4D_mha(std::string fname)
{
  const int F = (int)m_img4d.size();
  auto fnames = GenSerialFileNames(F, fname, ".mha");

  for (int i = 0; i < F; ++i)
    SaveMha3d(fnames[i], m_reso, m_pitch, 0, m_img4d[i]);
}



void ImageCore::LoadMask_Msk4(std::string fname)
{
  FILE* fp;
  errno_t err;
  err = fopen_s(&fp, fname.c_str(), "rb");
  if (err != 0 || fp == nullptr) return;

  int version, W, H, D, F;

  //1. version
  fread(&version, sizeof(int), 1, fp);

  //2. resolution
  fread(&W, sizeof(int), 1, fp);
  fread(&H, sizeof(int), 1, fp);
  fread(&D, sizeof(int), 1, fp);
  fread(&F, sizeof(int), 1, fp);

  if (W != m_reso[0] || H != m_reso[1] || D != m_reso[2] || F != (int)m_img4d.size())
  {
    std::cout << m_reso.transpose() << "\n";
    std::cout << W << " " << H << " " << D << " " << F << "\n";

    ShowMsgDlg_OK("strange volume size", "caution");
    fclose(fp);
    return;
  }

  //3. mask data
  int maskN;
  fread(&maskN, sizeof(int), 1, fp);

  m_mask_data.clear();

  for (int i = 0; i < maskN; ++i)
  {
    int nLen;
    fread(&nLen, sizeof(int), 1, fp);

    char *name = new char[nLen + 1];
    fread(name, sizeof(char), nLen + 1, fp);

    int lock, col[3];
    double alpha;
    fread(&alpha, sizeof(double), 1, fp);
    fread(col, sizeof(int), 3, fp);
    fread(&lock, sizeof(int), 1, fp);

    m_mask_data.push_back(MaskData(std::string(name), EVec3i(col[0], col[1], col[2]), alpha, lock ? true : false));

    delete[] name;
  }

  //4. mask volume
  for (int f = 0; f < F; ++f)
  {
    fread(m_mask4d[f], sizeof(byte), W * H * D, fp);
  }
  fclose(fp);

}



// mha / traw3D_ub（拡張子で判定）のマスクを全フレーム分読み込み、今のマスクを置き換える
bool ImageCore::LoadMask_MhaTrawub(std::vector<std::string> fnames)
{
  int W, H, D, WH, WHD;
  std::tie(W, H, D, WH, WHD) = GetResolution5();
  int NUM_FRM = GetNumFrames();

  if (NUM_FRM != fnames.size())
  {
    ShowMsgDlg_OK("strange frame count", "caution");
    return false;
  }

  std::vector<std::unique_ptr<byte[]>> masks;
  //check resolution
  for (auto f : fnames)
  {
    EVec3f pitch;
    EVec3i reso ;
    std::unique_ptr<byte[]> data_b;

    std::string ext = f.substr(f.find_last_of('.') + 1);
    for (auto& c : ext) c = (char)tolower(c);

    if (ext == "mha")
    {
      std::unique_ptr<short[]> data_s;
      if (!LoadMha3d(f, reso, pitch, data_b, data_s)) data_b.reset();
    }
    else if (ext == "traw3d_ub")
    {
      byte* img = nullptr;
      if (LoadTraw3d<byte>(f, reso, pitch, img)) data_b.reset(img);
    }

    if (data_b == nullptr)
    {
      std::cout << "Fail to read mask file : " << f << "\n";
      return false;
    }
    if (reso[0] != W || reso[1] != H || reso[2] != D )
    {
      ShowMsgDlg_OK("strange resolution", "caution");
      return false;
    }

    masks.push_back(std::move(data_b)); //所有権を masksに渡す
  }

  int max_mask_id = 0;
  for (int f = 0; f < NUM_FRM; ++f)
  {
    memcpy(m_mask4d[f], masks[f].get(), sizeof(byte) * WHD);

    byte *m = m_mask4d[f];
    for( int i=0; i < WHD; ++i) max_mask_id = std::max(max_mask_id, (int)m[i]);
  }

  //generate mask
  m_mask_data.clear();
  m_mask_data.push_back(MaskData("bckGrnd", EVec3i(0, 0, 0), 0));
  for( int c = 1; c <= max_mask_id; ++c)
    m_mask_data.push_back(MaskData("region", MASK_COLORS[c % NUM_MASK_COLORS], 0.1, true));
  return true;
}



// 全フレームのマスクを z 方向に反転する
void ImageCore::FlipMask4dInZ()
{
  const int num_frames = GetNumFrames();
  for (int f = 0; f < num_frames; ++f) FlipVolumeInZ<byte>(m_reso, m_mask4d[f]);
}



void ImageCore::UpdateVisVolume(int winlv_min, int winlv_max, int frame_idx)
{
  if (frame_idx < 0 || m_img4d.size() - 1 < frame_idx) return;
  m_vol     .SetValue( m_img4d[frame_idx], (short)winlv_min, (short)winlv_max);
  m_vol_flg .SetValue( m_flg4d[frame_idx] );
  m_vol_mask.SetValue( m_mask4d[frame_idx]);
}



void ImageCore::UpdateImgMaskColor()
{
  m_img_maskcolor.SetZero();
  for (int i = 0; i < (int)m_mask_data.size(); ++i)
  {
    m_img_maskcolor[4 * i + 0] = m_mask_data[i].m_color[0];
    m_img_maskcolor[4 * i + 1] = m_mask_data[i].m_color[1];
    m_img_maskcolor[4 * i + 2] = m_mask_data[i].m_color[2];
    m_img_maskcolor[4 * i + 3] = (int)(m_mask_data[i].m_alpha * 255);
  }
  m_img_maskcolor.SetUpdated();
}



//------------------------------------------------------------------------
// generate new region by using all voxels with (m_volFlg[i] == 255)
// 現在の m_img4D_mask の 前景領域（255）をマスクとして登録
// IDは現在の登録マスク数
//------------------------------------------------------------------------
void ImageCore::SetForegroundAsNewMask()
{
  const int newid     = (int)m_mask_data.size();
  const int num_frame = GetNumFrames();
  const int num_voxel = GetNumVoxels();

  for (int fi = 0; fi < num_frame; ++fi)
  {
    byte* flg3d  = m_flg4d[fi];
    byte* mask3d = m_mask4d[fi];
#pragma omp parallel for
    for (int i = 0; i < num_voxel; ++i)
      if (flg3d[i] == 255)  mask3d[i] = newid ;

    ReportProgress(fi/(float)num_frame);
  }
  ReportProgress(0);

  //initial color
  static int c = 0;
  //store new region
  m_mask_data.push_back(MaskData("region", MASK_COLORS[c%NUM_MASK_COLORS], 0.1, true));
  c++;
}



// m_flg4d を初期化（全フレーム）
// voxel of trgt_maskid --> 255
// voxel at locked mask --> 0
// otherwise --> 1
void ImageCore::InitializeFlg4dByMask(const int trgt_maskid)
{
  const std::vector<byte> mask_locked = GetLockedMaskIdTable();

  const int num_frames = GetNumFrames();
  for (int f = 0; f < num_frames; ++f)
  {
    GenVolFlgFromMask(m_reso, m_mask4d[f], mask_locked.data(), trgt_maskid, m_flg4d[f]);
  }
}



// m_flg4d の erosion / dilation / fill hole
// m_flg4d : 0:background (never change), 1:background, 255:foreground
void ImageCore::Flg4d_ErodeOne(const int frame_idx)
{
  Erode3D(m_reso, m_flg4d[frame_idx]);
}



void ImageCore::Flg4d_ErodeAll()
{
  const int num_frames = (int)m_flg4d.size();
#pragma omp parallel for
  for (int fi = 0; fi < num_frames; ++fi)
    Erode3D(m_reso, m_flg4d[fi]);
}



void ImageCore::Flg4d_DilateAll()
{
  const int num_frames = (int)m_flg4d.size();
#pragma omp parallel for
  for (int fi = 0; fi < num_frames; ++fi)
    Dilate3D(m_reso, m_flg4d[fi]);
}



void ImageCore::Flg4d_FillHoleAll()
{
  const int num_frames = (int)m_flg4d.size();
  const int num_voxels = m_reso[0] * m_reso[1] * m_reso[2];

  std::cout << "RunFillHole3D_EachFrame...\n";

  byte* flgs = new byte[num_voxels];

  for (int fi = 0; fi < num_frames; fi++)
  {
    byte* flg3d = m_flg4d[fi];

#pragma omp parallel for
    for (int vi = 0; vi < num_voxels; ++vi)
      flgs[vi] = (flg3d[vi] == 255) ? 255 : 0;

    FillHole3D(m_reso, flgs);

#pragma omp parallel for
    for (int i = 0; i < num_voxels; ++i)
      if (flg3d[i] == 1)
        flg3d[i] = (flgs[i] == 255) ? 255 : 1;

    ReportProgress(fi / float(num_frames));
  }
  ReportProgress(0);

  delete[] flgs;

  std::cout << "...DONE...\n";
}



bool ImageCore::IsForeVoxelExist_Flg4d()
{
  const int num_frames = (int)m_flg4d.size();
  const int num_voxels = m_reso[0] * m_reso[1] * m_reso[2];

  bool b_foreexist = false;

  for (int fi = 0; fi < num_frames && !b_foreexist; ++fi)
  {
    for (int i = 0; i < num_voxels && !b_foreexist; ++i)
    {
      if (m_flg4d[fi][i] == 255) b_foreexist = true;
    }
  }
  return b_foreexist;
}



// ImageCore が持つボリュームを bind する（TEXTURE0, 2, 3, 6）
void ImageCore::BindVolumes()
{
  glActiveTextureARB(GL_TEXTURE0);
  m_vol.BindOgl();
  //glActiveTextureARB(GL_TEXTURE1);
  //ImageCore::m_volGmag.bindOgl();
  glActiveTextureARB(GL_TEXTURE2);
  m_vol_flg.BindOgl(false);
  glActiveTextureARB(GL_TEXTURE3);
  m_vol_mask.BindOgl(false);
  glActiveTextureARB(GL_TEXTURE6);
  m_img_maskcolor.BindOgl(false);
}



std::vector<float> ImageCore::Calc8bitHistogram_visvol()
{
  const int N = m_vol.GetW() * m_vol.GetH() * m_vol.GetD();

  std::vector<float> hist(256, 0);

  for (int i = 0; i < N; ++i)  hist[m_vol[i]] += 1;

  float maxV = 0;
  for (int i = 5; i < 256 - 5; ++i) maxV = std::max(maxV, hist[i]);
  for (int i = 0; i < 256; ++i) hist[i] /= maxV;
  return hist;
}



#pragma managed