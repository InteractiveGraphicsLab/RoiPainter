#ifndef COMMON_KCURVES_H_
#define COMMON_KCURVES_H_
#pragma unmanaged


//Eigen
#include <Dense>
#include <Geometry>
#include <Sparse>

#include <Core>
#include <iostream>
#include <vector>


namespace KCurves
{
  typedef Eigen::Vector2f EVec2f;
  typedef Eigen::SparseMatrix<float> ESpMat;
  typedef Eigen::Triplet<float>      ETrip;

  static const int NUMBER_ITERATION = 15;



  inline float SolveCubic01(float a, float b, float c)
  {
    auto f = [&](float x)
    {
      return x * x * x + a * x * x + b * x + c;
    };

    // Appendix A により符号反転は保証されている
    float left  = 0.0f, f_left  = f(left );
    float right = 1.0f, f_right = f(right);
    if (f_left * f_right >= 0.0f) return 0.5;

    for (int i = 0; i < 20; ++i)
    {
      float mid = 0.5f * (left + right);
      float f_mid = f(mid);

      if (f_left * f_mid <= 0)
      {
        right = mid;
        f_right = f_mid;
      }
      else
      {
        left = mid;
        f_left = f_mid;
      }
    }
    return 0.5f * (left + right);
  }



  inline float TriangleArea(const EVec2f& p0, const EVec2f& p1, const EVec2f& p2)
  {
    EVec2f v1 = p1 - p0;
    EVec2f v2 = p2 - p0;
    const float cross = v1[0] * v2[1] - v1[1] * v2[0];
    return 0.5f * std::abs(cross);
  }



  // 2次ベジエ列（i 本目の制御点は Ci0[i], Ci1[i], Ci2[i]）から出力を作る
  // out_cps    : 制御点を (Ci0[i], Ci1[i], Ci2[i]) の順に並べたもの（size: 3 * Ci0.size()）
  // out_points : 各ベジエを num_sample 点でサンプリングした点列（各ベジエの終点 t=1 は含まない）
  inline void SampleQuadBeziers(
      const std::vector<EVec2f>& Ci0,
      const std::vector<EVec2f>& Ci1,
      const std::vector<EVec2f>& Ci2,
      int num_sample,
      std::vector<EVec2f>& out_cps,
      std::vector<EVec2f>& out_points)
  {
    const int num_beziers = (int)Ci0.size();

    out_cps.clear();
    out_points.clear();
    for (int i = 0; i < num_beziers; ++i)
    {
      out_cps.push_back(Ci0[i]);
      out_cps.push_back(Ci1[i]);
      out_cps.push_back(Ci2[i]);

      for (int j = 0; j < num_sample; ++j)
      {
        float t = j * 1.0f / num_sample;
        EVec2f p = (1 - t) * (1 - t) * Ci0[i] 
                  +  2 * t * (1 - t) * Ci1[i]
                  +      t * t       * Ci2[i];
        out_points.push_back(p);
      }
    }
  }



  // input : cps        2D control points,        size:N)
  // output: out_cps    2D Bezier control points, size:3 * N, each 3 construct quad bezier)
  // output: out_points 2D curve
  //
  // note
  // 各制御点 cps[i] に対して、2次ベジエ制御点 Ci0, Ci1, Ci2を生成する
  //
  // ただし，
  // C_i1 は上記の C1[i]に対応
  // C_i0, C_i+1,0 については、『C_i0 = C_i+1,0 = (1-λi) Ci + λi Ci+1 』と計算できるので
  // λiとC1[i]のみ保持する
  //
  //https://qiita.com/Rijicho_nl/items/05ee4c8d77e99e29daa5
  //
  inline void ComputeKCurves(
      const std::vector<EVec2f>& cps,
      int  num_sample, //sampling number of each curve segment
      std::vector<EVec2f>& out_cps,
      std::vector<EVec2f>& out_points)
  {
    if (cps.size() < 4) return;
    if (num_sample < 3) num_sample = 3;

    const int N = (int)cps.size();
    std::vector<float> lambda(N, 0.5f), ti(N);
    std::vector<EVec2f> Ci0(N), Ci1 = cps, Ci2(N);

    for (int iter = 0; iter < NUMBER_ITERATION; ++iter)
    {
      //1. update lambda (use 0.5 for the first iteration )
      // iter < ITER_NUM / 2 は、安定化のためのtrick
      if (iter != 0 && iter < NUMBER_ITERATION / 2)
      {
        for (int i = 0; i < N; ++i)
        {
          int next_i = (i + 1) % N;
          float A = sqrt(TriangleArea(Ci0[i], Ci1[i], Ci1[next_i]));
          float B = sqrt(TriangleArea(Ci0[i], Ci1[i], Ci1[next_i]));
          float C = sqrt(TriangleArea(Ci1[i], Ci1[next_i], Ci2[next_i]));
          lambda[i] = A / (B + C);
        }
      }

      //2. update Ci2, Ci+10
      for (int i = 0; i < N; ++i)
      {
        int next_i = (i + 1) % N;
        Ci2[i] = Ci0[next_i] = (1 - lambda[i]) * Ci1[i] + lambda[i] * Ci1[next_i];
      }

      //3. update ti
      for (int i = 0; i < N; ++i)
      {
        //solve eq(4)
        EVec2f Ci2_Ci0 = Ci2[i] - Ci0[i];
        EVec2f Ci0_pi = Ci0[i] - cps[i];
        float a = Ci2_Ci0.squaredNorm();
        float b = 3 * Ci2_Ci0.dot(Ci0_pi);
        float c = (3 * Ci0[i] - 2 * cps[i] - Ci2[i]).dot(Ci0_pi);
        float d = -Ci0_pi.squaredNorm();

        ti[i] = (a == 0) ? 0.5f : SolveCubic01(b / a, c / a, d / a);
      }

      //4. update C1
      ESpMat A(N, N);
      Eigen::VectorXf b1(N), b2(N);
      std::vector< Eigen::Triplet<float> > entries; //{row, col, val}

      for (int i = 0; i < N; ++i)
      {
        int nextI = (i + 1) % N;
        int prevI = (i - 1) < 0 ? N - 1 : i - 1;
        float t = ti[i];
        float a = (1 - lambda[prevI]) * (1 - t) * (1 - t);
        float b = lambda[i] * t * t;
        float c = lambda[prevI] * (1 - t) * (1 - t) + (2 - (1 + lambda[i]) * t) * t;

        entries.push_back(ETrip(i, prevI, a));
        entries.push_back(ETrip(i, i, c));
        entries.push_back(ETrip(i, nextI, b));
        b1[i] = cps[i][0];
        b2[i] = cps[i][1];
      }

      A.setFromTriplets(entries.begin(), entries.end());
      // solve Ax = b
      Eigen::SparseLU<ESpMat> LU(A);
      Eigen::VectorXf x = LU.solve(b1);
      Eigen::VectorXf y = LU.solve(b2);

      for (int i = 0; i < N; ++i) Ci1[i] << x[i], y[i];
    }

    SampleQuadBeziers(Ci0, Ci1, Ci2, num_sample, out_cps, out_points);
  }



  //memo
  //
  // 参照論文: "Kappa-Curves: Interpolating B-splines with Local Curvature Control" (2017)
  //
  // Step 4の線形システムについて
  //
  // 論文中の式 pi = α c(i-1,1) + β c(i,1) + γ c(i+1,1) は以下のように導出される。
  //
  // ★ 2次元ベジエの式3より
  // pi = (1 - ti)^2 * c(i,0) + 2 ti (1 - ti) * c(i,1) + ti^2 * c(i,2)
  //
  // ★接続条件の定義 (Eq.5)
  // c(i,2) =     (1 - λi) * c( i ,1) +     λi * c(i+1,1)
  // c(i,0) = (1 - λ(i-1)) * c(i-1,1) + λ(i-1) * c( i ,1),  c(i,0) = c(i-1,2)
  //
  // 上記 Eq.5 を Eq.3 へ代入して整理
  // pi = [ (1-λ(i-1))(1-ti)^2 ]                       * c(i-1,1)  <-- α(i)
  //    + [ λ(i-1)(1-ti)^2 + 2ti(1-ti) + (1-λi)ti^2 ] * c( i ,1)  <-- β(i)
  //    + [ λi * ti^2 ]                                * c(i+1,1)  <-- γ(i)
  //
  //
  // ◯ 開いた曲線の場合 p0, p1, ..., pN に対して、
  // (1)p0, pN は端点としてよけ、p1～p(N-1)のそれぞれに2Dベジエ曲線を作る
  // (2) Step 4の線形システムは、以下のようになる
  //
  //
  // (*)p1 において  c(1,0),c(1,1), c(1,2)によりベジエができるが、c(1,0)が端点（p0) になるので、、、
  //
  // pi = (1 - ti)^2 * c(i,0) + 2 ti (1 - ti) * c(i,1) + ti^2 * c(i,2)
  // c(i,2) =     (1 - λi) * c( i ,1) +     λi * c(i+1,1)
  // c(i,0) = p0
  // これを代入すると、、
  // pi = (1 - ti)^2 * p0
  //    + [ 2ti(1 - ti) + (1 - λi)ti^2 ] * c( i ,1)
  //    + [ λi * ti^2 ]                  * c(i+1,1)
  //
  // (*)p(N-1)では c(N-1,0),c(N-1,1), c(N-1,2)によりベジエができるが、
  // c(N-1,2)が端点（pN) になるので、、、
  //
  // pi = (1 - ti)^2 * c(i,0) + 2 ti (1 - ti) * c(i,1) + ti^2 * c(i,2)
  // c(i,0) = (1 - λ(i-1)) * c(i-1,1) + λ(i-1) * c( i ,1)
  // c(i,2) = pN
  // これを代入すると、、
  // pi = [ (1 - λ(i-1))(1 - ti)^2 ]         * c(i-1,1)
  //    + [ λ(i-1)(1 - ti)^2 + 2ti(1 - ti) ] * c( i ,1)
  //    + [ ti^2 ]                            * pN
  //
  // N=1の時の対応
  // pi = (1 - ti)^2 * start_cp + 2 ti (1 - ti) * c(1,1) + ti^2 * end_cp
  // c(1,1) = ( pi - (1 - ti)^2 * start_cp - ti^2 * end_cp ) / ( 2 ti (1 - ti) )



  //
  // input : cps        2D control points,        size: N
  // output: out_cps    2D Bezier control points, size: 3 * (N-2), each 3 construct quad bezier
  // output: out_points 2D curve
  //
  // note
  // 各制御点 cps[i] に対して、2次ベジエ制御点 Ci0, Ci1, Ci2を生成する
  //
  // ただし，
  // cps[1  ]に対する曲線は、cps[0]=C10, C11, C12で決定される
  // cps[N-2]に対する曲線は、CN-2,0, CN-2,1, CN-2,2=cps[N-1]で決定される
  //
  inline void ComputeKCurvesOpen(
      const std::vector<EVec2f>& _cps,
      int  num_sample, //sampling number of each curve segment
      std::vector<EVec2f>& out_cps,
      std::vector<EVec2f>& out_points)
  {
    if (num_sample < 3) num_sample = 3;

    if (_cps.size() <= 1) return;

    if (_cps.size() == 2)
    {
      //直線
      out_cps.clear();
      out_cps.push_back(_cps[0]);
      out_cps.push_back(_cps[1]);
      out_points.clear();
      for (int j = 0; j < num_sample; ++j)
      {
        float t = j * 1.0f / num_sample;
        EVec2f p = (1 - t) * _cps[0] + t * _cps[1];
        out_points.push_back(p);
      }
      return;
    }

    //N 本の 2次ベジエを生成する
    const int N = (int)_cps.size() - 2;
    const EVec2f start_cp = _cps.front();
    const EVec2f end_cp = _cps.back();

    std::vector<EVec2f> cps(_cps.begin() + 1, _cps.end() - 1);
    std::vector<float>  lambda(N, 0.5f), ti(N);
    std::vector<EVec2f> Ci0(N), Ci1 = cps, Ci2(N);

    Ci0[0] = start_cp;
    Ci2[N - 1] = end_cp;

    for (int iter = 0; iter < NUMBER_ITERATION; ++iter)
    {
      //1. update lambda (use 0.5 for the first iteration )
      // iter < ITER_NUM / 2 は、安定化のためのtrick
      // lambda[N-1]は不要なことに注意
      if (iter != 0 && iter < NUMBER_ITERATION / 2)
      {
        for (int i = 0; i < N - 1; ++i)
        {
          float A = sqrt(TriangleArea(Ci0[i], Ci1[i], Ci1[i + 1]));
          float B = sqrt(TriangleArea(Ci0[i], Ci1[i], Ci1[i + 1]));
          float C = sqrt(TriangleArea(Ci1[i], Ci1[i + 1], Ci2[i + 1]));
          lambda[i] = A / (B + C);
        }
      }

      //2. update Ci2, Ci+1,0
      for (int i = 0; i < N - 1; ++i)
      {
        Ci2[i] = Ci0[i + 1] = (1 - lambda[i]) * Ci1[i] + lambda[i] * Ci1[i + 1];
      }
      Ci0[0] = start_cp;
      Ci2[N - 1] = end_cp;

      //3. update ti
      for (int i = 0; i < N; ++i)
      {
        //solve eq(4)
        EVec2f Ci2_Ci0 = Ci2[i] - Ci0[i];
        EVec2f Ci0_pi = Ci0[i] - cps[i];
        float a = Ci2_Ci0.squaredNorm();
        float b = 3 * Ci2_Ci0.dot(Ci0_pi);
        float c = (3 * Ci0[i] - 2 * cps[i] - Ci2[i]).dot(Ci0_pi);
        float d = -Ci0_pi.squaredNorm();
        ti[i] = (a == 0) ? 0.5f : SolveCubic01(b / a, c / a, d / a);
        if (std::isnan(ti[i])) ti[i] = 0.5f;
        ti[i] = std::max(1e-5f, std::min(1.0f - 1e-5f, ti[i]));
      }

      //4. update C1
      ESpMat A(N, N);
      Eigen::VectorXf b1(N), b2(N);
      std::vector< Eigen::Triplet<float> > entries; //{row, col, val}

      for (int i = 0; i < N; ++i)
      {
        const float t = ti[i];
        if (i == 0 && i == N - 1) // N =1 のとき
        {
          entries.push_back(ETrip(i, i, 2 * t * (1 - t)));
          b1[i] = cps[i][0] - (1 - t) * (1 - t) * start_cp[0] - t * t * end_cp[0];
          b2[i] = cps[i][1] - (1 - t) * (1 - t) * start_cp[1] - t * t * end_cp[1];
        }
        else if (i == 0)
        {
          const float b = 2 * t * (1 - t) + (1 - lambda[i]) * t * t;
          const float c = lambda[i] * t * t;
          entries.push_back(ETrip(i, i, b));
          entries.push_back(ETrip(i, i + 1, c));
          b1[i] = cps[i][0] - (1 - t) * (1 - t) * start_cp[0];
          b2[i] = cps[i][1] - (1 - t) * (1 - t) * start_cp[1];
        }
        else if (i == N - 1)
        {
          const float a = (1 - lambda[i - 1]) * (1 - t) * (1 - t);
          const float b = lambda[i - 1] * (1 - t) * (1 - t) + 2 * t * (1 - t);
          entries.push_back(ETrip(i, i - 1, a));
          entries.push_back(ETrip(i, i, b));
          b1[i] = cps[i][0] - t * t * end_cp[0];
          b2[i] = cps[i][1] - t * t * end_cp[1];
        }
        else
        {
          const float a = (1 - lambda[i - 1]) * (1 - t) * (1 - t);
          const float b = lambda[i - 1] * (1 - t) * (1 - t) + (2 - (1 + lambda[i]) * t) * t;
          const float c = lambda[i] * t * t;
          entries.push_back(ETrip(i, i - 1, a));
          entries.push_back(ETrip(i, i, b));
          entries.push_back(ETrip(i, i + 1, c));
          b1[i] = cps[i][0];
          b2[i] = cps[i][1];
        }
      }

      A.setFromTriplets(entries.begin(), entries.end());
      // solve Ax = b
      Eigen::SparseLU<ESpMat> LU(A);
      Eigen::VectorXf x = LU.solve(b1);
      Eigen::VectorXf y = LU.solve(b2);

      for (int i = 0; i < N; ++i) Ci1[i] << x[i], y[i];
    }

    SampleQuadBeziers(Ci0, Ci1, Ci2, num_sample, out_cps, out_points);
  }

}


#endif
