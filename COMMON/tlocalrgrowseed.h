#ifndef COMMON_TLOCALRGROWSEED_H_
#define COMMON_TLOCALRGROWSEED_H_
#pragma unmanaged

//stl
#include <vector>
#include <string>
#include <iosfwd>

//COMMON
#include "tmath.h"



//-----------------------------------------------------------------------------
// class LocalRGrowSeed
// Local Region Growing のシード（3D / 4D 共通）
//  - 制御点 (cp) が 1 個 : 球
//  - 制御点 (cp) が 2 個以上 : 折れ線を中心とするチューブ（両端は半球）
//  - 範囲 : 折れ線からの距離 <= m_radius
//  - 閾値 [m_min_v, m_max_v] を持つ
// 描画関数は OpenGL を使う（実装は cpp 側）
//-----------------------------------------------------------------------------
class LocalRGrowSeed
{
  std::vector<EVec3f> m_cps;
  float m_radius;
  short m_min_v;
  short m_max_v;

public:
  LocalRGrowSeed(const EVec3f& pos, float radius, short min_v, short max_v);

  //getter
  const std::vector<EVec3f>& GetCps() const { return m_cps; }
  float GetRadius() const { return m_radius; }
  short GetMinV  () const { return m_min_v ; }
  short GetMaxV  () const { return m_max_v ; }

  //setter
  void SetRadius(float radius);
  void SetMinV  (short min_v) { m_min_v = min_v; }
  void SetMaxV  (short max_v) { m_max_v = max_v; }
  void SetCpPosition(int cp_idx, const EVec3f& pos);

  // アクティブな cp の後ろに cp を挿入し、挿入した位置の番号を返す
  // （アクティブな cp が始点なら、始点の前に挿入する）
  int  InsertCp(int active_cp_idx, const EVec3f& pos);

  // cp を削除する。cp が 0 個になったら true を返す（シードごと消す合図）
  bool RemoveCp(int cp_idx);

private:
  //geometry
  bool IsInside(const EVec3f& p) const;
  void GetBoundBox(EVec3f& bb_min, EVec3f& bb_max) const;

public:
  // 範囲の内外を表すボリュームを作る（内側 = 1、外側 = 0）。ボクセルの中心が IsInside なら内側
  // vol は呼び出し側で確保しておく（W*H*D）
  void GenInOutVol(const EVec3i& reso, const EVec3f& pitch, byte* vol) const;

  // 領域拡張のシードにするボクセル（折れ線を半ボクセル間隔でたどる。両端の cp を含む）
  std::vector<EVec4i> GetSeedVoxels(const EVec3i& reso, const EVec3f& pitch) const;

  // レイに最も近い（手前の）cp の番号を返す（なければ -1）。depth はカメラからの距離
  int  PickCp(const EVec3f& ray_pos, const EVec3f& ray_dir, float cp_radius, float& depth) const;

  // レイがチューブ（球）に当たるか。depth はおおよその手前の表面までの距離
  bool PickTube(const EVec3f& ray_pos, const EVec3f& ray_dir, float& depth) const;

  //IO（1 シード分。形式は SaveLocalRGrowSeeds の説明を参照）
  void WriteToStream (std::ostream& os) const;
  bool ReadFromStream(std::istream& is); // 読めなければ false を返し、自分は変えない

  //draw
  void DrawCps        (float cp_radius) const;
  void DrawActiveCp   (int cp_idx, float cp_radius) const;
  void DrawTube       () const; // 半透明なので最後に描く
  void DrawPreviewLine(int active_cp_idx, const EVec3f& cursor_pos) const;

private:
  int GetInsertIdx(int active_cp_idx) const;
};



// シードの列をテキストファイルに保存する / 読み込む（3D / 4D 共通）
// 形式（位置は mm）:
//   LocalRGrowSeeds 1               <- 見出しとバージョン
//   num_seeds 2
//   seed 5.0 -100 3000 2            <- 半径 min max cp の数
//   12.5 30.2 40.0                  <- cp の位置（cp の数だけ）
//   20.0 31.0 40.5
//   seed ...
bool SaveLocalRGrowSeeds(const std::string& fname, const std::vector<LocalRGrowSeed>& seeds);
bool LoadLocalRGrowSeeds(const std::string& fname, std::vector<LocalRGrowSeed>& seeds); // 失敗したら seeds は変えない



#endif
