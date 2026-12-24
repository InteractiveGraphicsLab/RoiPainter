#pragma unmanaged
#include "ModeSegLocalRGrow.h"
#include "OglForCLI.h"
#include "ImageCore.h"
#include "ModeCore.h"
#include "CrssecCore.h"
#include "tvolumeutil.h"
#include <algorithm>
#include <climits>

#pragma managed
#include "FormMain.h"
#include "FormVisParam.h"
#include "FormSegLocalRGrow.h"
#include "formutil.h"
#pragma unmanaged

using namespace RoiPainter4D;



ModeSegLocalRGrow::ModeSegLocalRGrow()
{
  std::cout << "ModeSegLocalRGrow\n";
  m_active_id << -1, -1;
}



void ModeSegLocalRGrow::StartMode()
{
  //initialize field
  m_bL = m_bR = m_bM = false;
  m_b_drag_cp = m_b_draw_stroke = m_b_cursor_on_crssec = false;
  m_active_id << -1, -1;
  m_seeds.clear();
  m_stroke.clear();

  //init vol_flg 0:locked, 1:others
  ImageCore::InitializeFlg4dByMask();

  FormSegLocalRGrow_Show();
  const float  max_radius = ImageCore::GetCuboid()[0];
  const EVec2i minmax     = ImageCore::GetVolMinMax();
  FormSegLocalRGrow_setSliderRange(max_radius, minmax[0], minmax[1]);
  FormSegLocalRGrow_updateAllItems();

  //4D volume (cpu) --> vis volume (gpu)
  UpdateImageCoreVisVolumes();
}



bool ModeSegLocalRGrow::CanEndMode()
{
  if (m_seeds.empty()) return true;
  return ShowMsgDlg_YesNo(MESSAGE_TRASH_LEAVE, "Leaving?");
}



void ModeSegLocalRGrow::FinishSegmentation()
{
  if (!ImageCore::IsForeVoxelExist_Flg4d())
  {
    ShowMsgDlg_OK(MESSAGE_NO_FOREGROUND, "no foreground");
    return;
  }

  ImageCore::SetForegroundAsNewMask();
  m_seeds.clear(); //CanEndMode で確認のダイアログが出ないように
  ModeCore::ModeSwitch(MODE_VIS_MASK);
}



void ModeSegLocalRGrow::CancelSegmentation()
{
  const char* msg = "現在のシードと分割結果を破棄してよいですか\nDo you want to cancel current segmentation?";
  if (!m_seeds.empty() && !ShowMsgDlg_YesNo(msg, "cancel?")) return;

  m_seeds.clear(); //CanEndMode で、もう一度確認のダイアログが出ないように
  ModeCore::ModeSwitch(MODE_VIS_MASK);
}



///////////////////////////////////////////////////////////////////////////////
//Mouse Listeners//////////////////////////////////////////////////////////////

void ModeSegLocalRGrow::LBtnDown(const EVec2i &p, OglForCLI *ogl)
{
  m_bL = true;

  if (IsCtrlKeyOn())
  {
    m_stroke.clear();
    m_b_draw_stroke = true;
    return;
  }

  if (!IsShiftKeyOn())
  {
    ogl->BtnDown_Trans(p);
    return;
  }

  EVec3f ray_pos, ray_dir, pos;
  ogl->GetCursorRay(p, ray_pos, ray_dir);

  const EVec2i id = PickCp(ray_pos, ray_dir);
  if (id[0] != -1)
  {
    //cp の上 : その cp をアクティブにする
    m_active_id = id;
    m_b_drag_cp = true;
  }
  else if (PickCrssec(ray_pos, ray_dir, pos) == CRSSEC_NON)
  {
    //何もない所 : アクティブを解除する
    m_active_id << -1, -1;
  }
  else if (IsActiveSeedExist())
  {
    //断面の上（アクティブあり）: アクティブな cp の後ろに cp を追加する
    m_active_id[1] = m_seeds[m_active_id[0]].InsertCp(m_active_id[1], pos);
    m_b_drag_cp = true;
  }
  else
  {
    //断面の上（アクティブなし）: 新しいシードを作る
    AddNewSeed(pos);
    m_b_drag_cp = true;
  }

  FormSegLocalRGrow_updateAllItems();
}



void ModeSegLocalRGrow::LBtnUp(const EVec2i &p, OglForCLI *ogl)
{
  if (m_b_draw_stroke)
  {
    EVec3f cuboid = ImageCore::GetCuboid();
    CrssecCore::GenerateCurvedCrssec(cuboid, ogl->GetCamPos(), m_stroke);
  }

  m_bL = m_b_draw_stroke = m_b_drag_cp = false;
  ogl->BtnUp();
}



void ModeSegLocalRGrow::RBtnDown(const EVec2i &p, OglForCLI *ogl)
{
  m_bR = true;

  if (!IsShiftKeyOn())
  {
    ogl->BtnDown_Rot(p);
    return;
  }

  if (m_bL) return; //左ドラッグ中は削除しない（制御点の番号がずれるため）

  EVec3f ray_pos, ray_dir;
  ogl->GetCursorRay(p, ray_pos, ray_dir);

  const EVec2i id = PickCp(ray_pos, ray_dir);
  if (id[0] == -1) return;

  RemoveCp(id);
  FormSegLocalRGrow_updateAllItems();
}



void ModeSegLocalRGrow::RBtnUp(const EVec2i &p, OglForCLI *ogl)
{
  m_bR = false;
  ogl->BtnUp();
}



void ModeSegLocalRGrow::MBtnDown(const EVec2i &p, OglForCLI *ogl)
{
  m_bM = true;
  ogl->BtnDown_Zoom(p);
}



void ModeSegLocalRGrow::MBtnUp(const EVec2i &p, OglForCLI *ogl)
{
  m_bM = false;
  ogl->BtnUp();
}



void ModeSegLocalRGrow::MouseMove(const EVec2i &p, OglForCLI *ogl)
{
  EVec3f ray_pos, ray_dir, pos;
  ogl->GetCursorRay(p, ray_pos, ray_dir);

  if (!m_bL && !m_bR && !m_bM)
  {
    //プレビュー線のためにカーソル位置を更新して再描画する（shift を押しているときだけ表示する）
    if (!IsActiveSeedExist()) return;
    m_b_cursor_on_crssec = (PickCrssec(ray_pos, ray_dir, m_cursor_pos) != CRSSEC_NON);
    if (IsShiftKeyOn()) FormMain_RedrawMainPanel();
    return;
  }

  if (m_b_draw_stroke)
  {
    m_stroke.push_back(ray_pos + 0.1f * ray_dir);
  }
  else if (m_b_drag_cp)
  {
    if (PickCrssec(ray_pos, ray_dir, pos) != CRSSEC_NON)
    {
      m_seeds[m_active_id[0]].SetCpPosition(m_active_id[1], pos);
    }
  }
  else
  {
    ogl->MouseMove(p);
  }
}



void ModeSegLocalRGrow::MouseWheel(const EVec2i &p, short z_delta, OglForCLI *ogl)
{
  EVec3f ray_pos, ray_dir, pos;
  ogl->GetCursorRay(p, ray_pos, ray_dir);

  //アクティブなシードが断面より手前でレイに当たっていれば、その半径を変える
  float depth = FLT_MAX;
  const bool b_tube   = IsActiveSeedExist() && m_seeds[m_active_id[0]].PickTube(ray_pos, ray_dir, depth);
  const bool b_crssec = PickCrssec(ray_pos, ray_dir, pos) != CRSSEC_NON;

  if (b_tube && (!b_crssec || depth < (pos - ray_pos).norm()))
  {
    LocalRGrowSeed& seed = m_seeds[m_active_id[0]];
    const float delta = IsAltKeyOn() ? z_delta * 0.1f : z_delta * 0.001f;
    seed.SetRadius(seed.GetRadius() + delta);
    FormSegLocalRGrow_updateSliders();
  }
  else
  {
    WheelingCrssecOrZoom(p, z_delta, ogl);
  }
}



void ModeSegLocalRGrow::KeyDown(int nChar)
{
  if (nChar == VK_ESCAPE || nChar == 'N')
  {
    m_active_id << -1, -1;
    FormSegLocalRGrow_updateAllItems();
  }
}



void ModeSegLocalRGrow::DrawScene(const EVec3f &cam_pos, const EVec3f &cam_center)
{
  if (m_b_draw_stroke) DrawPolyLine(EVec3f(1, 1, 0), 3, m_stroke);

  BindAllVolumes();
  DrawCrssecSeg(!IsSpaceKeyOn());

  if (FormVisParam_bRendVol() && !IsSpaceKeyOn())
  {
    DrawVolumeSeg(cam_pos, cam_center);
  }

  if (IsSpaceKeyOn()) return;

  const float cp_radius = GetCpRadius();
  for (const auto& s : m_seeds) s.DrawCps(cp_radius);

  if (!IsActiveSeedExist()) return;

  const LocalRGrowSeed& seed = m_seeds[m_active_id[0]];
  seed.DrawActiveCp(m_active_id[1], cp_radius);

  const bool b_btn = m_bL || m_bR || m_bM;
  if (IsShiftKeyOn() && m_b_cursor_on_crssec && !b_btn)
  {
    seed.DrawPreviewLine(m_active_id[1], m_cursor_pos);
  }

  seed.DrawTube(); //半透明なので最後に描く
}



///////////////////////////////////////////////////////////////////////////////
//Seed operations//////////////////////////////////////////////////////////////

bool ModeSegLocalRGrow::IsActiveSeedExist() const
{
  return 0 <= m_active_id[0] && m_active_id[0] < (int)m_seeds.size();
}



// 新しいシードを作ってアクティブにする
// 閾値と半径は、シードがあれば最後のものから引き継ぐ
// なければ、閾値はクリックした位置の値 -100 から最大値まで、半径はボリュームの x 方向の 5%
void ModeSegLocalRGrow::AddNewSeed(const EVec3f& pos)
{
  if (!m_seeds.empty())
  {
    const LocalRGrowSeed& last = m_seeds.back();
    const float radius = last.GetRadius();
    const short min_v  = last.GetMinV();
    const short max_v  = last.GetMaxV();
    m_seeds.push_back(LocalRGrowSeed(pos, radius, min_v, max_v));
  }
  else
  {
    const EVec2i minmax = ImageCore::GetVolMinMax();
    const int    value  = ImageCore::GetVoxelValue(FormVisParam_getframeI(), pos);
    const float  radius = ImageCore::GetCuboid()[0] * 0.05f;
    const short  min_v  = (short)std::max(value - 100, minmax[0]);
    const short  max_v  = (short)minmax[1];
    m_seeds.push_back(LocalRGrowSeed(pos, radius, min_v, max_v));
  }
  m_active_id << (int)m_seeds.size() - 1, 0;
}



// 全シードの cp のうち、レイに当たる最も手前のものを返す（なければ (-1,-1)）
// 断面より奥にある（見えない）cp は取らない。断面上の cp は取れるよう cp の半径分の余裕を持たせる
EVec2i ModeSegLocalRGrow::PickCp(const EVec3f& ray_pos, const EVec3f& ray_dir) const
{
  const float cp_radius = GetCpRadius();

  EVec3f crssec_pos;
  float min_depth = FLT_MAX;
  if (PickCrssec(ray_pos, ray_dir, crssec_pos) != CRSSEC_NON)
  {
    min_depth = (crssec_pos - ray_pos).norm() + cp_radius;
  }

  EVec2i id(-1, -1);

  for (int i = 0; i < (int)m_seeds.size(); ++i)
  {
    float depth;
    const int cp_idx = m_seeds[i].PickCp(ray_pos, ray_dir, cp_radius, depth);
    if (cp_idx == -1 || min_depth <= depth) continue;

    min_depth = depth;
    id << i, cp_idx;
  }
  return id;
}



// cp を削除する。cp が 0 個になったシードは削除する
void ModeSegLocalRGrow::RemoveCp(const EVec2i& id)
{
  const bool b_empty = m_seeds[id[0]].RemoveCp(id[1]);

  if (b_empty)
  {
    m_seeds.erase(m_seeds.begin() + id[0]);
    if      (m_active_id[0] == id[0]) m_active_id << -1, -1;
    else if (m_active_id[0] >  id[0]) m_active_id[0] -= 1;
    return;
  }

  //アクティブなシードの cp を消したら、アクティブな cp の番号を合わせる
  if (m_active_id[0] == id[0] && id[1] <= m_active_id[1])
  {
    m_active_id[1] = std::max(0, m_active_id[1] - 1);
  }
}



///////////////////////////////////////////////////////////////////////////////
//for dialog///////////////////////////////////////////////////////////////////

// ダイアログのリストで選んだシードをアクティブにする（cp は最後のもの）
void ModeSegLocalRGrow::SetActiveSeedIdx(int seed_idx)
{
  if (seed_idx < 0 || (int)m_seeds.size() <= seed_idx)
  {
    m_active_id << -1, -1;
    return;
  }
  m_active_id << seed_idx, (int)m_seeds[seed_idx].GetCps().size() - 1;
}



void ModeSegLocalRGrow::SetActiveSeedMinV(short min_v)
{
  if (IsActiveSeedExist()) m_seeds[m_active_id[0]].SetMinV(min_v);
}



void ModeSegLocalRGrow::SetActiveSeedMaxV(short max_v)
{
  if (IsActiveSeedExist()) m_seeds[m_active_id[0]].SetMaxV(max_v);
}



void ModeSegLocalRGrow::SetActiveSeedRadius(float radius)
{
  if (IsActiveSeedExist()) m_seeds[m_active_id[0]].SetRadius(radius);
}



///////////////////////////////////////////////////////////////////////////////
//Segmentation/////////////////////////////////////////////////////////////////

// フレーム frame_idx で、シードごとにその範囲の内側だけで領域拡張して前景（255）にする
// 毎回、全シードで最初から計算し直す。何も取れなかったシードの番号を返す
std::vector<int> ModeSegLocalRGrow::RunLocalRegionGrow3D(const int frame_idx)
{
  const EVec3i reso    = ImageCore::GetResolution();
  const EVec3f pitch   = ImageCore::GetPitch();
  const int    WHD     = ImageCore::GetNumVoxels();
  const short* vol     = ImageCore::m_img4d[frame_idx];
  byte* vol_flg        = ImageCore::m_flg4d[frame_idx];

  //STEP0 前回の結果を消す（ロック（0）はそのまま、それ以外は 1）
  for (int i = 0; i < WHD; ++i) vol_flg[i] = (vol_flg[i] == 0) ? 0 : 1;

  //STEP1 ガード：ロック領域と、それを guard 回膨張させたところを 0（立入禁止）、それ以外を 1 にした作業用フラグを作る
  const int guard = FormSegLocalRGrow_GetGuardVoxels();
  std::vector<byte> guard_flg(WHD);
  for (int i = 0; i < WHD; ++i)
    guard_flg[i] = (vol_flg[i] == 0) ? 255 : 1;

  for (int k = 0; k < guard; ++k)
    Dilate3D(reso, guard_flg.data());

  for (int i = 0; i < WHD; ++i)
    guard_flg[i] = (guard_flg[i] == 255) ? 0 : 1;

  //STEP2 シードごとに、範囲の内側かつ立入禁止でないところで領域拡張する
  std::vector<byte> work(WHD);
  std::vector<int> empty_seeds;

  for (int si = 0; si < (int)m_seeds.size(); ++si)
  {
    const LocalRGrowSeed& seed = m_seeds[si];

    std::fill(work.begin(), work.end(), 0);
    seed.FillInside(reso, pitch, work.data());
    for (int i = 0; i < WHD; ++i) if (guard_flg[i] == 0) work[i] = 0;

    const std::vector<EVec4i> seed_voxels = seed.GetSeedVoxels(reso, pitch);
    RegionGrow3D(reso, vol, seed.GetMinV(), seed.GetMaxV(), seed_voxels, INT_MAX, work.data());

    int num_fore = 0;
    for (int i = 0; i < WHD; ++i) if (work[i] == 255)
    {
      vol_flg[i] = 255;
      ++num_fore;
    }
    if (num_fore == 0) empty_seeds.push_back(si);
  }
  return empty_seeds;
}



static const char* MESSAGE_EMPTY_SEEDS =
    "以下のシードからは領域が取れませんでした（閾値・ロック・ガードを確認してください）\n"
    "No region was extracted from these seeds :";



void ModeSegLocalRGrow::RunLocalRegionGrow_OneFrame(const int frame_idx)
{
  if (m_seeds.empty()) return;
  if (frame_idx < 0 || ImageCore::GetNumFrames() <= frame_idx) return;

  const std::vector<int> empty_seeds = RunLocalRegionGrow3D(frame_idx);
  UpdateImageCoreVisVolumes();

  if (empty_seeds.empty()) return;

  std::string msg = MESSAGE_EMPTY_SEEDS;
  for (const int si : empty_seeds) msg += " sd_" + std::to_string(si);
  ShowMsgDlg_OK(msg.c_str(), "caution");
}



// フレームごとに順に計算する（作業用の配列が大きいので、フレームの並列化はしない）
void ModeSegLocalRGrow::RunLocalRegionGrow_AllFrame()
{
  if (m_seeds.empty()) return;

  //empty_frames[si] : シード si から何も取れなかったフレームの番号
  const int num_frames = ImageCore::GetNumFrames();
  std::vector<std::vector<int>> empty_frames(m_seeds.size());

  for (int f = 0; f < num_frames; ++f)
  {
    const std::vector<int> empty_seeds = RunLocalRegionGrow3D(f);
    for (const int si : empty_seeds) empty_frames[si].push_back(f);
    SetProgressValue((f + 1) / (float)num_frames);
  }
  SetProgressValue(0);
  UpdateImageCoreVisVolumes();

  std::string msg;
  for (int si = 0; si < (int)m_seeds.size(); ++si)
  {
    if (empty_frames[si].empty()) continue;
    msg += "\n sd_" + std::to_string(si) + " (frame";
    for (const int f : empty_frames[si]) msg += " " + std::to_string(f);
    msg += ")";
  }
  if (!msg.empty()) ShowMsgDlg_OK((MESSAGE_EMPTY_SEEDS + msg).c_str(), "caution");
}



// 今のシードを、読み込んだシードで置き換える
void ModeSegLocalRGrow::LoadSeeds(const std::string& fname)
{
  if (!LoadLocalRGrowSeeds(fname, m_seeds))
  {
    ShowMsgDlg_OK("シードファイルを読み込めませんでした\nFailed to load the seed file", "caution");
    return;
  }
  m_active_id << -1, -1;
}



void ModeSegLocalRGrow::SaveSeeds(const std::string& fname)
{
  if (!SaveLocalRGrowSeeds(fname, m_seeds))
  {
    ShowMsgDlg_OK("シードファイルを保存できませんでした\nFailed to save the seed file", "caution");
  }
}



#pragma managed
