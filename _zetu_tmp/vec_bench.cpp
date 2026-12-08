// vector と生ポインタのアクセス速度比較（LaplacianSmoothing と同じ形の Jacobi 反復）
//
// Developer Command Prompt for VS で以下をそれぞれ実行して比べる
//   (1) ネイティブ Release   : cl /O2 /EHsc vec_bench.cpp                     && vec_bench
//   (2) /clr (マネージド)    : cl /O2 /EHsc /clr vec_bench.cpp                && vec_bench
//   (3) /clr + unmanaged    : cl /O2 /EHsc /clr /DUSE_UNMANAGED vec_bench.cpp && vec_bench
//   (4) Debug              : cl /Od /MDd /D_DEBUG /EHsc vec_bench.cpp        && vec_bench
//
// 4つの方法の checksum が一致していれば、計算内容は同じ

#if defined(_M_CEE) && defined(USE_UNMANAGED)
#pragma unmanaged
#endif

#include <chrono>
#include <cstdio>
#include <cstring>
#include <vector>

typedef unsigned char byte;

static const int W = 128;
static const int H = 128;
static const int D = 128;
static const int NUM_ITER = 200;



// 球の内側を 1、外周を 2（固定値 1.0）、外側を 0 とするフラグと初期値を作る
static void InitData(std::vector<byte>& flg, std::vector<float>& val)
{
  flg.assign(W * H * D, 0);
  val.assign(W * H * D, 0.0f);

  const float r = W * 0.45f;
  for (int z = 0; z < D; ++z)
  for (int y = 0; y < H; ++y)
  for (int x = 0; x < W; ++x)
  {
    const float dx = x - W / 2.0f;
    const float dy = y - H / 2.0f;
    const float dz = z - D / 2.0f;
    const float d  = dx * dx + dy * dy + dz * dz;
    const int i = x + y * W + z * W * H;
    if (d < (r - 1) * (r - 1))
    {
      flg[i] = 1;
    }
    else if (d < r * r)
    {
      flg[i] = 2;
      val[i] = (x < W / 2) ? 1.0f : 0.0f;
    }
  }
}



// A: 生ポインタ（現在の LaplacianSmoothing と同じ）
static void Smooth_RawPointer(const byte* flg, float* val)
{
  const int WH = W * H;
  float* tmp = new float[W * H * D];
  memcpy(tmp, val, sizeof(float) * W * H * D);

  for (int iter = 0; iter < NUM_ITER; ++iter)
  {
    for (int z = 1; z < D - 1; ++z)
    for (int y = 1; y < H - 1; ++y)
    for (int x = 1; x < W - 1; ++x)
    {
      int i = x + y * W + z * WH;
      if (flg[i] != 1) continue;
      tmp[i] = (val[i - 1 ] + val[i + 1 ] +
                val[i - W ] + val[i + W ] +
                val[i - WH] + val[i + WH]) / 6.0f;
    }
    memcpy(val, tmp, sizeof(float) * W * H * D);
  }
  delete[] tmp;
}



// B: ローカル vector を operator[] でアクセス
static void Smooth_VectorLocal(const byte* flg, float* val)
{
  const int WH = W * H;
  std::vector<float> tmp(val, val + W * H * D);

  for (int iter = 0; iter < NUM_ITER; ++iter)
  {
    for (int z = 1; z < D - 1; ++z)
    for (int y = 1; y < H - 1; ++y)
    for (int x = 1; x < W - 1; ++x)
    {
      int i = x + y * W + z * WH;
      if (flg[i] != 1) continue;
      tmp[i] = (val[i - 1 ] + val[i + 1 ] +
                val[i - W ] + val[i + W ] +
                val[i - WH] + val[i + WH]) / 6.0f;
    }
    memcpy(val, tmp.data(), sizeof(float) * W * H * D);
  }
}



// C: 引数の vector& を operator[] でアクセス（入出力もすべて vector）
static void Smooth_VectorRef(const std::vector<byte>& flg, std::vector<float>& val)
{
  const int WH = W * H;
  std::vector<float> tmp(val);

  for (int iter = 0; iter < NUM_ITER; ++iter)
  {
    for (int z = 1; z < D - 1; ++z)
    for (int y = 1; y < H - 1; ++y)
    for (int x = 1; x < W - 1; ++x)
    {
      int i = x + y * W + z * WH;
      if (flg[i] != 1) continue;
      tmp[i] = (val[i - 1 ] + val[i + 1 ] +
                val[i - W ] + val[i + W ] +
                val[i - WH] + val[i + WH]) / 6.0f;
    }
    val = tmp;
  }
}



// D: 確保は vector、ループ内は data() の生ポインタ
static void Smooth_VectorData(const byte* flg, float* val)
{
  const int WH = W * H;
  std::vector<float> tmp_buf(val, val + W * H * D);
  float* tmp = tmp_buf.data();

  for (int iter = 0; iter < NUM_ITER; ++iter)
  {
    for (int z = 1; z < D - 1; ++z)
    for (int y = 1; y < H - 1; ++y)
    for (int x = 1; x < W - 1; ++x)
    {
      int i = x + y * W + z * WH;
      if (flg[i] != 1) continue;
      tmp[i] = (val[i - 1 ] + val[i + 1 ] +
                val[i - W ] + val[i + W ] +
                val[i - WH] + val[i + WH]) / 6.0f;
    }
    memcpy(val, tmp, sizeof(float) * W * H * D);
  }
}



static double CheckSum(const std::vector<float>& val)
{
  double s = 0;
  for (int i = 0; i < (int)val.size(); ++i) s += val[i] * (i % 97 + 1);
  return s;
}



static double NowSec()
{
  using namespace std::chrono;
  return duration<double>(steady_clock::now().time_since_epoch()).count();
}



#if defined(_M_CEE) && defined(USE_UNMANAGED)
#pragma managed
#endif

int main()
{
#if defined(_M_CEE)
  printf("compiled with /clr");
#if defined(USE_UNMANAGED)
  printf(" (bench code is #pragma unmanaged)");
#endif
  printf("\n");
#endif
#if defined(_DEBUG)
  printf("_DEBUG build\n");
#endif

  std::vector<byte>  flg;
  std::vector<float> init_val;
  InitData(flg, init_val);

  const char* names[4] = {
    "A raw pointer       ",
    "B vector local []   ",
    "C vector& param []  ",
    "D vector + data()   " };

  for (int trial = 0; trial < 2; ++trial)
  {
    printf("---- trial %d ----\n", trial);
    for (int k = 0; k < 4; ++k)
    {
      std::vector<float> val = init_val;
      const double t0 = NowSec();
      if (k == 0) Smooth_RawPointer (flg.data(), val.data());
      if (k == 1) Smooth_VectorLocal(flg.data(), val.data());
      if (k == 2) Smooth_VectorRef  (flg, val);
      if (k == 3) Smooth_VectorData (flg.data(), val.data());
      const double t1 = NowSec();
      printf("%s : %7.3f sec  checksum %.6f\n", names[k], t1 - t0, CheckSum(val));
    }
  }
  return 0;
}
