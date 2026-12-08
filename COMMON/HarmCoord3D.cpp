#pragma unmanaged
#include "./HarmCoord3D.h"



// note : map[i,j,k] corresponds to [ map_pos + map_pitch * (i+0.5,j+0.5,k+0.5) ]
// note : (x,y,z) in 3d space corresponds to map[i,j,k]
//       (i.j,k) = (int)( ((x,y,z) - map_pos) / map_pitch );



// init map from cage
static void InitVoxelSpace(
  const TMesh& cage,
    const int LATTICE_RESOLUTION,
    EVec3i& map_reso,
    float&  map_pitch,
    EVec3f& map_pos,
    std::vector<byte>& map_flag)
{
  // compute pitch / resolution / origin (position) of voxel space
  EVec3f bbmin, bbmax;
  cage.GetBoundingBox(bbmin, bbmax);
  EVec3f bbsize = bbmax - bbmin;

  map_pitch = max3(bbsize[0], bbsize[1], bbsize[2]) / (LATTICE_RESOLUTION - 2);
  map_pos << bbmin[0] - map_pitch,
             bbmin[1] - map_pitch,
             bbmin[2] - map_pitch;

  map_reso << (int)(bbsize[0] / map_pitch + 0.9999f) + 2,
              (int)(bbsize[1] / map_pitch + 0.9999f) + 2,
              (int)(bbsize[2] / map_pitch + 0.9999f) + 2;

  // generate flag volume (0:out,1:inside,2:boundary)

  const int W  = map_reso[0];
  const int H  = map_reso[1];
  const int D  = map_reso[2];
  const int WH = W * H;
  map_flag.resize(W * H * D);

  TMesh trans_cage = cage;
  trans_cage.Translate(-map_pos);
  EVec3f pitch(map_pitch, map_pitch, map_pitch);
  trans_cage.GenBinaryVolume(map_reso, pitch, map_flag.data()); // 0:out, 1:in

  for (int z = 1; z < D - 1; ++z)
  {
    for (int y = 1; y < H - 1; ++y)
    {
      for (int x = 1; x < W - 1; ++x)
      {
        int i = x + y * W + z * WH;
        if (map_flag[i] != 1) continue;

        if (map_flag[i - 1 ] == 0 || map_flag[i + 1 ] == 0 ||
            map_flag[i - W ] == 0 || map_flag[i + W ] == 0 ||
            map_flag[i - WH] == 0 || map_flag[i + WH] == 0)
        {
          map_flag[i] = 2; // set as boundary
        }
      }
    }
  }

  std::cout << "compute Harmonic coordinate volume configuration\n";
  std::cout << map_reso.transpose() << "\n";
  std::cout << map_pos.transpose() << "\n";
  std::cout << "pitch  =  " << map_pitch << "\n";
}



static void SetBoundaryCondition(
    const EVec3i& reso,
    const float pitch,
    const EVec3f& map_pos,
    const byte* map_flg, // 0:out, 1:in, 2:boundary
    const EVec3f& x0, const EVec3f& x1, const EVec3f& x2,
    float* map_hc)
{
  EVec3f bbmin, bbmax;
  CalcBoundingBox(x0, x1, x2, bbmin, bbmax);
  bbmin -= EVec3f::Constant(pitch * 1.5f);
  bbmax += EVec3f::Constant(pitch * 1.5f);

  // set boundary condition value
  const int W  = reso[0];
  const int H  = reso[1];
  const int D  = reso[2];
  const int WH = W * H;

  for (int z = 0; z < D; ++z)
  {
    for (int y = 0; y < H; ++y)
    {
      for (int x = 0; x < W; ++x)
      {
        int i = x + y * W + z * WH;
        if (map_flg[i] != 2) continue;

        const EVec3f p((x + 0.5f) * pitch + map_pos[0],
                       (y + 0.5f) * pitch + map_pos[1],
                       (z + 0.5f) * pitch + map_pos[2]);

        if (!IsInCuboid(p, bbmin, bbmax)) continue;

        // barycentric coordinateを計算し三角形の中に入っていたら値 1-s-tを登録
        float s, t, dist;
        if (CalcBarycentricCoordinate(p, x0, x1, x2, s, t, dist) &&
            dist < 1.5 * pitch &&
            -0.0f <= s && s <= 1.0f && -0.0f <= t && t <= 1.0f &&
            s + t <= 1.00f)
        {
          map_hc[i] = 1 - s - t;
        }
      }
    }
  }
}



static void SetBoundaryCondition(
    const EVec3i& reso,
    const float pitch,
    const EVec3f& map_pos,
    const byte* map_flg, // 0:out, 1:in, 2:boundary
    const TMesh& cage,
    const int piv_cage_vi,
    float* map_hc)
{
  // init map_hc
  memset(map_hc, 0, sizeof(float) * reso[0] * reso[1] * reso[2]);

  // 対象となる三角形を境界制約として描画
  for (int pi = 0; pi < cage.GetNumPolys(); ++pi)
  {
    const int* poly = cage.m_polys[pi].idx;
    const EVec3f& x0 = cage.m_verts[poly[0]];
    const EVec3f& x1 = cage.m_verts[poly[1]];
    const EVec3f& x2 = cage.m_verts[poly[2]];

    if (poly[0] == piv_cage_vi)
      SetBoundaryCondition(reso, pitch, map_pos, map_flg, x0, x1, x2, map_hc);
    else if (poly[1] == piv_cage_vi)
      SetBoundaryCondition(reso, pitch, map_pos, map_flg, x1, x2, x0, map_hc);
    else if (poly[2] == piv_cage_vi)
      SetBoundaryCondition(reso, pitch, map_pos, map_flg, x2, x0, x1, map_hc);
  }
}



static void LaplacianSmoothing(
    const EVec3i& reso,
    const byte* map_flg, // 0:out, 1:in, 2:boundary
    const int NUM_ITER,
    float* map_hc) // contains values only at boundary
{
  const int W  = reso[0];
  const int H  = reso[1];
  const int D  = reso[2];
  const int WH = W * H;

  float* tmp = new float[W * H * D];
  memcpy(tmp, map_hc, sizeof(float) * W * H * D);

  for (int iter = 0; iter < NUM_ITER; ++iter)
  {
    for (int z = 1; z < D - 1; ++z)
      for (int y = 1; y < H - 1; ++y)
        for (int x = 1; x < W - 1; ++x)
        {
          int i = x + y * W + z * WH;
          if (map_flg[i] != 1) continue;

          tmp[i] = (map_hc[i - 1 ] + map_hc[i + 1 ] +
                    map_hc[i - W ] + map_hc[i + W ] +
                    map_hc[i - WH] + map_hc[i + WH]) / 6.0f;
        }
    memcpy(map_hc, tmp, sizeof(float) * W * H * D);
  }

  delete[] tmp;
  std::cout << "-*-";
}



// 解像度を1/2にした階層を作る（coarse_reso = (fine_reso + 1) / 2）
// 8個のchild cellsをまわる...
// flag: ひとつでもboundary ならboundaryに，それ以外は child (2x,2y,2z) のflagを引き継ぐ
// val : boundary cellの平均を入れる（in/out cellには0を入れる）
static void Downsample(
    const EVec3i& fine_reso,
    const std::vector<byte>&  fine_flg,
    const std::vector<float>& fine_val,
    EVec3i& coarse_reso,
    std::vector<byte>&  coarse_flg,
    std::vector<float>& coarse_val)
{
  const int fW  = fine_reso[0];
  const int fH  = fine_reso[1];
  const int fD  = fine_reso[2];
  const int cW  = coarse_reso[0] = (fine_reso[0] + 1) / 2;
  const int cH  = coarse_reso[1] = (fine_reso[1] + 1) / 2;
  const int cD  = coarse_reso[2] = (fine_reso[2] + 1) / 2;
  const int fWH = fW * fH;
  const int cWH = cW * cH;

  coarse_flg.assign(cWH * cD, 0);
  coarse_val.assign(cWH * cD, 0.0f);
  std::vector<byte> sum(cWH * cD, 0);

  // fine boundary cell --> coarse cell
  for (int z = 0; z < fD; ++z)
  for (int y = 0; y < fH; ++y)
  for (int x = 0; x < fW; ++x)
  {
    const int fi = x + y * fW + z * fWH;
    if (fine_flg[fi] != 2) continue;

    const int ci = (x / 2) + (y / 2) * cW + (z / 2) * cWH;
    coarse_flg[ci]  = 2;
    sum[ci]        += 1;
    coarse_val[ci] += fine_val[fi];
  }

  // boundary valueを平均値に
  for (int z = 0; z < cD; ++z)
  for (int y = 0; y < cH; ++y)
  for (int x = 0; x < cW; ++x)
  {
    const int ci = x + y * cW + z * cWH;
    if (coarse_flg[ci] == 2)
      coarse_val[ci] /= (float)sum[ci];
    else
      coarse_flg[ci] = fine_flg[2 * x + 2 * y * fW + 2 * z * fWH];
  }
}



// 粗い階層の値を，細かい階層の内側(flag == 1)ボクセルの初期値としてコピーする（最近傍）
static void UpsampleToInner(
    const EVec3i& coarse_reso,
    const std::vector<float>& coarse_val,
    const EVec3i& fine_reso,
    const std::vector<byte>&  fine_flg,
    std::vector<float>& fine_val)
{
  const int cW  = coarse_reso[0];
  const int cWH = coarse_reso[0] * coarse_reso[1];
  const int fW  = fine_reso[0];
  const int fH  = fine_reso[1];
  const int fD  = fine_reso[2];

  for (int z = 0; z < fD; ++z)
  for (int y = 0; y < fH; ++y)
  for (int x = 0; x < fW; ++x)
  {
    const int fi = x + y * fW + z * fW * fH;
    if (fine_flg[fi] != 1) continue;
    fine_val[fi] = coarse_val[(x / 2) + (y / 2) * cW + (z / 2) * cWH];
  }
}



static void LaplacianSmoothing_multilevel(
    const EVec3i& reso,
    const int smoothing_iter_n,
    const int max_lv,
    const std::vector<byte>& map_flg, // 0:out, 1:in, 2:boundary
    std::vector<float>& map_hc)       // contains values only at boundary
{
  // level 0 : map_flg はコピー，map_hc は move して借りる（最後に戻す）
  std::vector<EVec3i>             maps_reso;
  std::vector<std::vector<byte>>  maps_flag;
  std::vector<std::vector<float>> maps_val;
  maps_reso.push_back(reso);
  maps_flag.push_back(map_flg);
  maps_val .push_back(std::move(map_hc));

  // down sampling
  for (int lv = 1; lv < max_lv; ++lv)
  {
    EVec3i coarse;
    std::vector<byte>  flg;
    std::vector<float> val;
    Downsample(maps_reso[lv - 1], maps_flag[lv - 1], maps_val[lv - 1], coarse, flg, val);

    maps_reso.push_back(coarse);
    maps_flag.push_back(std::move(flg));
    maps_val .push_back(std::move(val));
  }

  // smoothing and upsampling
  for (int lv = max_lv - 1; lv >= 0; --lv)
  {
    // Smoothing [lv]
    LaplacianSmoothing(maps_reso[lv], maps_flag[lv].data(), smoothing_iter_n, maps_val[lv].data());
    if (lv == 0) break;

    // upsampling [lv] --> [lv - 1] 
    UpsampleToInner(maps_reso[lv    ], maps_val[lv], 
                    maps_reso[lv - 1], maps_flag[lv - 1], maps_val[lv - 1]);
  }

  map_hc = std::move(maps_val[0]);
}



// boundary voxel の値を，その周囲 ±6 voxel 以内の外側(flag == 0)voxel にコピーする
// （複数の boundary から届く外側 voxel には，走査順で最後の boundary の値が入る）
static void CopyBoundaryValueToOutside(
    const EVec3i& reso,
    const byte* map_flg, // 0:out, 1:in, 2:boundary
    float* map_hc)
{
  const int W = reso[0];
  const int H = reso[1];
  const int D = reso[2];

  for (int z = 0; z < D; ++z)
  for (int y = 0; y < H; ++y)
  for (int x = 0; x < W; ++x)
  {
    int i = x + y * W + z * W * H;
    if (map_flg[i] != 2) continue;

    for (int zz = z - 6; zz <= z + 6; ++zz) if (0 <= zz && zz < D)
    for (int yy = y - 6; yy <= y + 6; ++yy) if (0 <= yy && yy < H)
    for (int xx = x - 6; xx <= x + 6; ++xx) if (0 <= xx && xx < W)
    {
      int ii = xx + yy * W + zz * W * H;
      if (map_flg[ii] == 0)
        map_hc[ii] = map_hc[i];
    }
  }
}



// note : 画素の中心 (0.5)の位置に画素値があるとする
//
// x = v[0] をはさむ2つの画素を求めるなら...
// posx =  (v[0] - map_pos[0]) / map_pitch で、画素格子上における 画素位置が得られる
// posx = posx-0.5 で下図のように，ちょうど0,1,2に画素値がある空間における位置に変換できる
//
//              posx
//  0    1    2 |  3    4
//  +----+----+----+----+
//  pitch = 1のとき v[0] = 2.3なら  x0 = 1, x1 = 2, t = 0.8
//  pitch = 1のとき v[0] = 2.7なら  x0 = 2, x1 = 3, t = 0.2
static std::vector<float> GetHarmonicCoordinate(
    const EVec3i& map_reso,
    const float map_pitch,
    const EVec3f& map_pos,
    const std::vector<std::vector<float>>& map_hc,
    const EVec3f& v)
{
  const int W  = map_reso[0];
  const int H  = map_reso[1];
  const int D  = map_reso[2];
  const int WH = W * H;
  const float posx = (v[0] - map_pos[0]) / map_pitch - 0.5f;
  const float posy = (v[1] - map_pos[1]) / map_pitch - 0.5f;
  const float posz = (v[2] - map_pos[2]) / map_pitch - 0.5f;
  const int   x    = (int)posx;
  const int   y    = (int)posy;
  const int   z    = (int)posz;
  const float xt   = posx - x;
  const float yt   = posy - y;
  const float zt   = posz - z;

  const int N = (int)map_hc.size();
  std::vector<float> hc(N, 0);

  // tri linear補間を実施する（cageは十分大きく，はみ出す事は無い前提で実装する）
  if (x < 0 || y < 0 || z < 0 || W - 1 <= x || H - 1 <= y || D - 1 <= z)
  {
    std::cout << "ERROR ERROR ERROR cage is too small\n";
    return hc;
  }

  const int map_idx = x + y * W + z * W * H;

  for (int i = 0; i < N; ++i)
  {
    const float* val = map_hc[i].data();
    float v0 = (1 - yt) * ((1 - xt) * val[map_idx         ] + xt * val[map_idx + 1         ]) +
                    yt  * ((1 - xt) * val[map_idx + W     ] + xt * val[map_idx + 1 + W     ]);
    float v1 = (1 - yt) * ((1 - xt) * val[map_idx     + WH] + xt * val[map_idx + 1     + WH]) +
                    yt  * ((1 - xt) * val[map_idx + W + WH] + xt * val[map_idx + 1 + W + WH]);

    hc[i] = (1 - zt) * v0 + zt * v1;
  }

  return hc;
}



// 各頂点のharmonic coordinate (hc_i)に対して，
// argmin ||hc_i - hc_i'  ||^2 (現在のものとなるべく近くなるように，)
// subject to
//  ∑hc_i - 1     = 0 (総和が１になるように)
//  ∑hc_i x_i - v = 0 (計算結果がターゲットと一致するように)
//   hc_i >= 0         (非負)
//
//　二次計画法の有効制約法を利用
// Active Set Method
//
// ただし誤差により Σ hc_i < 1.0 となる点について，単純に上記を計算すると，
// 全体に少しずつ値が付き，すべての頂点に少しずつ依存する座標系ができる．これは望ましくないので
// 最大となる hc_(*i)に対して，hc_(*i) += 1 - Σ hc_i と不足分を足しておき、不足分が遠くのhc_iへ分散するのを防ぐ
static void RefineHarmonicCoordinate(
    const TMesh& cage,
    const std::vector<EVec3f>& verts,
    std::vector<std::vector<float>>& verts_hc)
{

  // ad-hocな前処理
  for (int vtx_idx = 0; vtx_idx < (int)verts_hc.size(); ++vtx_idx)
  {
    std::vector<float>& hc0 = verts_hc[vtx_idx];
    float sum    = 0;
    int   maxid  = 0;
    float maxval = hc0[0];
    for (int i = 0; i < (int)hc0.size(); ++i)
    {
      sum += hc0[i];
      if (maxval < hc0[i])
      {
        maxval = hc0[i];
        maxid  = i;
      }
    }

    if (sum < 1.0)
    {
      hc0[maxid] += 1.0f - sum;
    }
  }

  // 最適化
  for (int vtx_idx = 0; vtx_idx < (int)verts_hc.size(); ++vtx_idx)
  {
    const std::vector<float>& hc0 = verts_hc[vtx_idx];

    const int N = cage.GetNumVerts();
    Eigen::MatrixXd Q    = Eigen::MatrixXd::Zero(N, N);
    Eigen::MatrixXd A_eq = Eigen::MatrixXd::Zero(4, N);
    Eigen::MatrixXd A_ls = Eigen::MatrixXd::Zero(N, N);
    Eigen::VectorXd c    = Eigen::VectorXd::Zero(N);
    Eigen::VectorXd b_eq = Eigen::VectorXd::Zero(4);
    Eigen::VectorXd b_ls = Eigen::VectorXd::Zero(N);

    for (int i = 0; i < N; ++i)
    {
      Q(i, i) = 2;
      c[i] = 2 * hc0[i];
      A_eq(0, i) = 1;
      A_eq(1, i) = cage.m_verts[i][0];
      A_eq(2, i) = cage.m_verts[i][1];
      A_eq(3, i) = cage.m_verts[i][2];
      A_ls(i, i) = -1;
    }
    b_eq << 1.0, verts[vtx_idx][0], verts[vtx_idx][1], verts[vtx_idx][2];

    Eigen::VectorXd x_init = Eigen::VectorXd::Zero(N);
    for (int i = 0; i < N; ++i) x_init[i] = std::max(0.f, hc0[i]);

    Eigen::VectorXd new_hc =
        SolveQpActiveSetMethod(Q, c, A_eq, b_eq, A_ls, b_ls, x_init);

    for (int i = 0; i < N; ++i) verts_hc[vtx_idx][i] = (float)new_hc[i];
  }
}



static void Debug_showDebugInfo(
    const TMesh& cage,
    const std::vector<EVec3f>& verts,
    const std::vector<std::vector<float>>& verts_hc)
{
  std::cout << "Debug_showDebugInfo\n";

  const int n_cagevtx = cage.GetNumVerts();

  for (int i = 0; i < (int)verts.size(); ++i)
  {
    float sum = 0;
    EVec3f p(0, 0, 0);
    bool isAllSemiPositive = true;
    for (int j = 0; j < n_cagevtx; ++j)
    {
      p += verts_hc[i][j] * cage.m_verts[j];
      sum += verts_hc[i][j];
      if (verts_hc[i][j] < -0.0000001f) isAllSemiPositive = false;
    }
    std::cout << "cagevtx[" << i << "](sum,diff,allposi)"
              << sum << " " << Dist(p, verts[i])
              << " posi:"   << isAllSemiPositive << "\n";
  }
}



std::vector<std::vector<float>> CalcHarmonicCoordinates(
    const TMesh& cage,
    const std::vector<EVec3f>& verts,
    const int LATTICE_RESOLUTION,
    const int SMOOTHING_LEVEL,
    const int Smoothing_ITER_N)
{
  std::cout << "System computes Harmonic Coordinate\n";
  const int num_verts = cage.GetNumVerts();

  // STEP 1 :  Initialize voxel space
  EVec3i map_reso;
  float  map_pitch;
  EVec3f map_pos;
  std::vector<byte> map_flag;
  InitVoxelSpace(cage, LATTICE_RESOLUTION, map_reso, map_pitch, map_pos, map_flag);

  // STEP 2 : create hc volume and set boundary condition 
  const int WHD = map_reso[0] * map_reso[1] * map_reso[2];
  std::vector<std::vector<float>> map_hc(num_verts, std::vector<float>(WHD));

  for (int ci = 0; ci < num_verts; ++ci)
  {
    float *trgt = map_hc[ci].data();
    SetBoundaryCondition(map_reso, map_pitch, map_pos, map_flag.data(), cage, ci, trgt);
  }

  // STEP 3 : compute harmonic function for each cage vertex
#pragma omp parallel for
  for (int ci = 0; ci < num_verts; ++ci)
  {
    std::cout << "LaplacianSmoothing_multilevel -- " << ci << "\n";
    LaplacianSmoothing_multilevel(map_reso, Smoothing_ITER_N, SMOOTHING_LEVEL, map_flag, map_hc[ci]);
    std::cout << " -- " << ci << "DONE \n";
  }

  // STEP 4 : boundaryの 外側に値をコピー　/ harmonic coodinate をサンプリング
  for (int ci = 0; ci < num_verts; ++ci)
  {
    CopyBoundaryValueToOutside(map_reso, map_flag.data(), map_hc[ci].data());
  }
  std::vector<std::vector<float>> verts_hc;
  for (int i = 0; i < (int)verts.size(); ++i)
    verts_hc.push_back(GetHarmonicCoordinate(map_reso, map_pitch, map_pos, map_hc, verts[i]));

  // STEP 5 : 総和が1になるように最適化
  std::cout << "System refine Harmonic Coordinate\n";
  RefineHarmonicCoordinate(cage, verts, verts_hc);

  Debug_showDebugInfo(cage, verts, verts_hc);

  return verts_hc;
}
