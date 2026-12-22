#ifndef COMMON_TMATH_H_
#define COMMON_TMATH_H_
#pragma unmanaged

//Eigen
#include <Dense>
#include <Geometry>

//stl
#include <algorithm>
#include <cfloat>
#include <climits>
#include <cmath>
#include <cstring>
#include <deque>
#include <fstream>
#include <iostream>
#include <list>
#include <map>
#include <sstream>
#include <string>
#include <vector>



//------------------------------------------------------------------
// 基本型・マクロ・変数
//------------------------------------------------------------------
typedef Eigen::Vector2i EVec2i;
typedef Eigen::Vector2d EVec2d;
typedef Eigen::Vector2f EVec2f;
typedef Eigen::Vector3i EVec3i;
typedef Eigen::Vector3d EVec3d;
typedef Eigen::Vector3f EVec3f;
typedef Eigen::Vector4i EVec4i;
typedef Eigen::Vector4d EVec4d;
typedef Eigen::Vector4f EVec4f;
typedef Eigen::Matrix2d EMat2d;
typedef Eigen::Matrix3f EMat3f;
typedef Eigen::Matrix3d EMat3d;
typedef Eigen::Matrix4f EMat4f;
typedef Eigen::Matrix4d EMat4d;
typedef Eigen::VectorXf EVecXf;
typedef Eigen::MatrixXf EMatXf;

#ifndef byte
typedef unsigned char byte;
#endif

#ifndef max3
#define max3(a,b,c)      std::max((a), std::max( (b),(c) ))
#endif

#ifndef min3
#define min3(a,b,c)      std::min((a), std::min( (b),(c) ))
#endif

#ifndef max3id
#define max3id(a,b,c)    ((a>=b&&a>=c)?0:(b>=c)?1:2)
#endif

#ifndef min3id
#define min3id(a,b,c)    ((a<=b&&a<=c)?0:(b<=c)?1:2)
#endif


template<class T>
inline T Crop(
    const T& minV, const T& maxV, const T& v)
{
  return std::min(maxV, std::max(minV, v));
}

enum CRSSEC_ID
{
  CRSSEC_NON,
  CRSSEC_XY,
  CRSSEC_YZ,
  CRSSEC_ZX,
  CRSSEC_CURVE
};


// 3 頂点からなる三角形
class TTriangle
{
public:
  EVec3f m_verts[3];

  TTriangle(){
    m_verts[0] = m_verts[1] = m_verts[2] = EVec3f(0, 0, 0);
  }

  TTriangle(const EVec3f& v0, const EVec3f& v1, const EVec3f& v2){
    m_verts[0] = v0;
    m_verts[1] = v1;
    m_verts[2] = v2;
  }
};


//------------------------------------------------------------------
// 線形代数・変換ツール・距離関連
//------------------------------------------------------------------
//    | a b | |s|    w1
//    | c d | |t|  = w2
inline bool SolveLinear2x2(
    const double a,  const double b,
    const double c,  const double d,
    const double w1, const double w2,
    double& s, double& t)
{
  double det = (a*d - b*c);
  if (det == 0) return false;
  det = 1.0 / det;
  s = (d*w1 - b*w2) * det;
  t = (-c*w1 + a*w2) * det;
  return true;
}



inline bool SolveLinear2x2(
    const float a,  const float b,
    const float c,  const float d,
    const float w1, const float w2,
    float& s, float& t)
{
  float det = (a*d - b*c);
  if (det == 0) return false;
  det = 1.0f / det;
  s = (d*w1 - b*w2) * det;
  t = (-c*w1 + a*w2) * det;
  return true;
}



// 4x4 の同次変換行列 m で点 v を変換する（Rv+t）
inline EVec3f Mult(const EMat4f& m, const EVec3f& v)
{
  return m.topLeftCorner(3, 3) * v + m.col(3).head(3);
}



inline EVec3d Mult(const EMat4d& m, const EVec3d& v)
{
  return m.topLeftCorner(3, 3) * v + m.col(3).head(3);
}



// 4x4 の同次変換行列 m で点 v を変換する（回転のみ）
inline EVec3f MultOnlyRot(const EMat4f& m, const EVec3f& v)
{
  return m.topLeftCorner(3, 3) * v;
}



inline EVec3d MultOnlyRot(const EMat4d& m, const EVec3d& v)
{
  return m.topLeftCorner(3, 3) * v;
}



inline float DistSq(const EVec3f& p1, const EVec3f& p2)
{
  return (p1 - p2).squaredNorm(); // EVec3fのコンストラクタは呼ばれないので十分速い
}



inline float Dist(const EVec3f& p1, const EVec3f& p2)
{
  return (p1 - p2).norm();  
}



//distance between ray(ray_pos + t * ray_dir) and a point
inline float DistRayAndPoint(
    const EVec3f& ray_pos,
    const EVec3f& ray_dir,
    const EVec3f& point)
{
  float t = (point - ray_pos).dot(ray_dir) / ray_dir.dot(ray_dir);
  return (ray_pos + t * ray_dir - point).norm();
}



inline float DistPointAndLineSegmSq(
    const EVec3f& p,
    const EVec3f& line_p0,
    const EVec3f& line_p1,
    EVec3f& nearestpos)
{
  EVec3f dir = (line_p1 - line_p0);
  if (dir.norm() == 0)
  {
    nearestpos = line_p0;
    return DistSq(p, nearestpos);
  }

  float t = dir.dot( p - line_p0 ) / dir.dot( line_p1 - line_p0 );
  nearestpos = (t < 0) ? line_p0 :
               (t > 1) ? line_p1 : line_p0 + t * dir;
  return DistSq(p, nearestpos);
}



// 
// ray  (ray_pos + t * ray_dir)
// line (line_p0 - line_p1    )
// 
// 計算過程 :  
//   h0 = ray_pos + t0 * ray_dir
//   h1 = line_p0 + t1 * (line_p1 - line_p0)
//   solve (h1-h0)*ray_dir = 0 , (h1-h0)*(line_p1-line_p0) = 0
//
inline float DistRayAndLineSegm(
    const EVec3f& ray_pos, 
    const EVec3f& ray_dir,
    const EVec3f& line_p0, 
    const EVec3f& line_p1, 
    EVec3f& nearest_pos)
{
  const EVec3f dr = ray_dir;
  const EVec3f dl = line_p1 - line_p0;

  float a = dr.dot(dr), b = -dr.dot(dl), b0 = dr.dot(line_p0 - ray_pos);
  float c = dl.dot(dr), d = -dl.dot(dl), b1 = dl.dot(line_p0 - ray_pos);

  float t0, t1;
  if (!SolveLinear2x2( a, b, c, d, b0, b1, t0, t1))
  {
    t1 = 0; // 並行なのでどこでも同じ
  }
  
  nearest_pos = (t1 < 0) ? line_p0 :
                (t1 > 1) ? line_p1 : line_p0 + t1 * dl;
  return DistRayAndPoint(ray_pos, ray_dir, nearest_pos);
}



inline EVec3f ProjectPointToPlane(
    const EVec3f& plane_pos,
    const EVec3f& plane_norm,
    const EVec3f& point)
{
  float n2 = plane_norm.squaredNorm();
  if (n2 == 0) return EVec3f(0, 0, 0);
  float t = plane_norm.dot(plane_pos - point) / n2;
  return point + t * plane_norm;
}



//------------------------------------------------------------------
// 角度・回転
//------------------------------------------------------------------
//2D座標系において左回りが正（右ねじ座標系でz(0,0,1)を軸にして右回りが正）
inline double CalcAngle(const EVec2d& d1, const EVec2d& d2)
{
  double l = d1.norm() * d2.norm();
  if (l == 0) return 0;

  double cosT = Crop<double>(-1., 1., (d1.dot(d2)) / l);

  if (d1[0] * d2[1] - d1[1] * d2[0] >= 0)
    return  acos(cosT);
  else
    return -acos(cosT);
}


 
// v1 から v2 への角度 [-π, π]。axis 周りの右ねじ方向が正
// （axis は符号を決めるためだけに使う。v1, v2 が axis に直交していれば axis 周りの回転角そのもの）
inline double CalcAngle(
    const EVec3f& v1,
    const EVec3f& v2,
    const EVec3f& axis)
{
  double v1_len = v1.norm();
  double v2_len = v2.norm();
  if (v1_len == 0 || v2_len == 0) return 0;
  double cosT = v1.dot(v2) / v1_len / v2_len;
  if (cosT >=  1.0) cosT = 1;
  if (cosT <= -1.0) cosT = -1;

  if (axis.dot(v1.cross(v2)) >= 0) return acos(cosT);
  else return -acos(cosT);
}



inline EMat3f CalcRotationMat(
    const EVec3f& v1,
    const EVec3f& v2,
    const EVec3f& axis)
{
  double t = CalcAngle(v1,v2,axis);
  return Eigen::AngleAxis<float>((float)t, axis).matrix();
}



//3この角度の平均をとる
//（単純な平均ではなく、一度単位ベクトルにして、その和の偏角を利用）
inline float CalcAverageAngle3(float t0, float t1, float t2)
{
  float x = cos(t0) + cos(t1) + cos(t2);
  float y = sin(t0) + sin(t1) + sin(t2);
  float t = atan2(y, x);
  return t;
}



//------------------------------------------------------------------
// 交差判定
//------------------------------------------------------------------
inline bool IntersectRayToTriangle(
    const EVec3f& ray_pos,
    const EVec3f& ray_dir,
    const EVec3f& x0,
    const EVec3f& x1,
    const EVec3f& x2,
    EVec3f& pos)
{
  Eigen::Matrix3f A;
  A << x1[0] - x0[0], x2[0] - x0[0], -ray_dir[0],
       x1[1] - x0[1], x2[1] - x0[1], -ray_dir[1],
       x1[2] - x0[2], x2[2] - x0[2], -ray_dir[2];

  EVec3f stu = A.inverse()*(ray_pos - x0); // 逆行列がない場合は stu == Nan で以下はfalseに

  if (0 <= stu[0] && stu[0] <= 1 &&
      0 <= stu[1] && stu[1] <= 1 &&
      0 <= stu[0] + stu[1] && stu[0] + stu[1] <= 1)
  {
    pos = ray_pos + stu[2] * ray_dir;
    return true;
  }

  return false;
}



inline bool IntersectRayToQuad(
    const EVec3f& ray_pos,
    const EVec3f& ray_dir,
    const EVec3f& x0,
    const EVec3f& x1,
    const EVec3f& x2,
    const EVec3f& x3,
    EVec3f& pos)
{
  if (IntersectRayToTriangle(ray_pos, ray_dir, x0, x1, x2, pos)) return true;
  if (IntersectRayToTriangle(ray_pos, ray_dir, x0, x2, x3, pos)) return true;
  return false;
}



// intersection h = v0 + s(v1-v0) + t(v2-v0) = (x,y,z)
// (x, z), v0,v1,v2 are known, (s,t,y) are unknown
inline bool IntersectRayYToTriangle(
    const EVec3f& v0,
    const EVec3f& v1,
    const EVec3f& v2,
    const float  x,
    const float  z,
    float& y) //output
{
  //pre-check
  if ((x < v0[0] && x < v1[0] && x < v2[0]) || (x > v0[0] && x > v1[0] && x > v2[0])) return false;
  if ((z < v0[2] && z < v1[2] && z < v2[2]) || (z > v0[2] && z > v1[2] && z > v2[2])) return false;

  float s, t;
  if (!SolveLinear2x2(v1[0] - v0[0], v2[0] - v0[0],
                      v1[2] - v0[2], v2[2] - v0[2],
                      x - v0[0], z - v0[2], s, t)) return false;

  const float error = 0.000001f;
  if (s < -error || t < -error || s + t > 1 + error) return false;

  y = (1 - s - t) * v0[1] + s * v1[1] + t * v2[1];
  return true;
}



// p を三角形 (x0,x1,x2) の平面へ射影した点 h = x0 + s(x1-x0) + t(x2-x0) の s, t と
// 距離 dist = |h - p| を求める（重心座標は (1-s-t, s, t)）．縮退三角形なら false
//
// (h-p) * (x1-x0) = 0  --> d1d1 s + d1d2 t = d1 (p-x0)
// (h-p) * (x2-x0) = 0  --> d1d2 s + d2d2 t = d2 (p-x0)
// ただし d1 = (x1-x0), d2 = (x2-x0)
inline bool CalcBarycentricCoordinate(
    const EVec3f& p,
    const EVec3f& x0,
    const EVec3f& x1,
    const EVec3f& x2,
    float& s,
    float& t,
    float& dist)
{
  const EVec3f d1 = x1 - x0;
  const EVec3f d2 = x2 - x0;
  bool tf = SolveLinear2x2( d1.dot(d1), d1.dot(d2),
                            d1.dot(d2), d2.dot(d2),
                            d1.dot(p - x0), d2.dot(p - x0), s, t);

  if (!tf) return false;
  dist = (x0 + s * d1 + t * d2 - p).norm();
  return true;
}



inline bool IntersectRayToPlane(
    const EVec3f& ray_pos,
    const EVec3f& ray_dir,
    const EVec3f& plane_pos,
    const EVec3f& plane_norm,
    EVec3f& pos)
{
  float d_n = ray_dir.dot(plane_norm);
  if (std::abs(d_n) <= 0.000001f)
  {
    pos << 0, 0, 0;
    return false;
  }

  float t = -plane_norm.dot(ray_pos - plane_pos) / d_n;
  pos = ray_pos + t * ray_dir;
  return true;
}



inline bool IsInCuboid(
    const EVec3f& p,
    const EVec3f& bb_min,
    const EVec3f& bb_max)
{
  return
    bb_min[0] <= p[0] && p[0] <= bb_max[0] &&
    bb_min[1] <= p[1] && p[1] <= bb_max[1] &&
    bb_min[2] <= p[2] && p[2] <= bb_max[2];
}



// レイと直方体 [0, cuboid] の交点を求める（スラブ法）
//   near_pos : レイが直方体に入る点
//   far_pos  : レイが直方体から出る点
// 交わるときに true を返す
// ※ レイを直線として扱うので、始点より後ろの交点も返す
inline bool IntersectRayToCuboid(
    const EVec3f& cuboid,
    const EVec3f& ray_pos,
    const EVec3f& ray_dir,
    EVec3f& near_pos,
    EVec3f& far_pos)
{
  if (ray_dir.norm() == 0) return false;

  // 各軸の2枚の面（座標 0 と cuboid）の間にいる区間 [t0, t1] の共通部分を求める
  float t_near = -FLT_MAX;
  float t_far  =  FLT_MAX;
  for (int xyz = 0; xyz < 3; ++xyz)
  {
    if (ray_dir[xyz] == 0)
    {
      // この軸の面と平行：2枚の面の間を通らなければ交わらない
      if (ray_pos[xyz] < 0 || cuboid[xyz] < ray_pos[xyz]) return false;
      continue;
    }
    const float t0 = (0           - ray_pos[xyz]) / ray_dir[xyz];
    const float t1 = (cuboid[xyz] - ray_pos[xyz]) / ray_dir[xyz];
    t_near = std::max(t_near, std::min(t0, t1));
    t_far  = std::min(t_far , std::max(t0, t1));
  }

  // ある軸の区間から出た後に別の軸の区間に入る（共通部分が空）なら交わらない
  if (t_near > t_far) return false;

  near_pos = ray_pos + t_near * ray_dir;
  far_pos  = ray_pos + t_far  * ray_dir;
  return true;
}



// cp_idx = -1 if no control point is picked
inline bool PickControlPoints(
    const  EVec3f& cam_pos,
    const  EVec3f& ray_dir,
    const  std::vector<EVec3f>& cps,
    float  cp_radius,
    int&   cp_idx)
{
  cp_idx = -1;
  float min_depth = FLT_MAX;

  for (int i = 0; i < (int)cps.size(); ++i)
  {
    if (DistRayAndPoint(cam_pos, ray_dir, cps[i]) > cp_radius) continue;

    float d = (cam_pos - cps[i]).norm();
    if (d < min_depth)
    {
      min_depth = d;
      cp_idx = i;
    }
  }
  return cp_idx != -1;
}



// 点 (x, y) が、閉じたストローク（最後の点と最初の点をつないだ多角形）の内側にあるか
// 点から見た各辺の角度を足し合わせて（回転数で）判定する。stroke は 3 点以上
inline bool IsInClosedStroke(const double x, const double y, const std::vector<EVec2i>& stroke)
{
  EVec2d d1, d2;
  d1 << stroke.back ()[0] - x, stroke.back ()[1] - y;
  d2 << stroke.front()[0] - x, stroke.front()[1] - y;
  double sum = CalcAngle(d1, d2);

  for (int i = 1; i < (int)stroke.size(); ++i)
  {
    d1 << stroke[i - 1][0] - x, stroke[i - 1][1] - y;
    d2 << stroke[i    ][0] - x, stroke[i    ][1] - y;
    sum += CalcAngle(d1, d2);
  }

  return fabs(sum) > M_PI * 1.5;
}



//------------------------------------------------------------------
// 点群・ポリライン (Verts*)
//------------------------------------------------------------------

template<class T>
inline T CalcCentroid(
    const std::vector<T>& vs)
{
  T gc(0, 0, 0);
  if (vs.size() == 0) return gc;

  for (const auto& p : vs) gc += p;
  gc /= (float)vs.size();
  return gc;
}



// 点群 vs の共分散行列 (1/N) Σ (p-c)(p-c)^T
inline EMat3f CalcCovMatrix(const std::vector<EVec3f>& vs)
{
  EMat3f A = EMat3f::Zero();
  if (vs.empty()) return A;

  const EVec3f c = CalcCentroid(vs);
  for (const auto& p : vs) 
  {
    A += (p - c) * (p - c).transpose(); // v x v.t 
  }
  return A / (float)vs.size();
}



//calc length of a polyline
inline float VertsLength( 
    const std::vector<EVec3f>& verts,
    bool is_closed = false)
{
  const int N = (int)verts.size();
  float d = 0;
  if (is_closed && N >= 2) d += Dist(verts.back(), verts.front());

  for (int i = 1; i < N; ++i) d += Dist(verts[i], verts[i - 1]);

  return d;
}



//----------------------------------------------------------------------
// resampling a polyline into "n" section with equal interval
// This function returns n+1 points
// ---------------------------------------------------------------------
inline std::vector<EVec3f> VertsResample(
    const int n,
    const std::vector<EVec3f>& verts)
{
  std::vector<EVec3f> result;
  if (n < 0 || verts.empty()) return result;

  const float step = VertsLength(verts) / (float)n;
  if (verts.size() == 1 || n == 0 || step == 0)
  {
    result.resize(n + 1, verts[0]);
    return result;
  }

  result.push_back(verts[0]);
  float distance = 0;

  EVec3f pivot = verts[0];

  for (int index = 1; index < (int)verts.size();)
  {
    const float seg_len = Dist(verts[index], pivot);

    if (distance + seg_len >= step)
    {
      // pivot から進行方向へ、残り (step - distance) だけ進んだ点がサンプル点
      pivot += (verts[index] - pivot).normalized() * (step - distance);
      result.push_back(pivot);
      distance = 0;
    }
    else
    {
      distance += seg_len;
      pivot = verts[index];
      ++index;
    }
  }

  if ((int)result.size() < n + 1) result.push_back(verts.back());
  return result;
}



inline void VertsSmoothing(std::vector<EVec3f>& verts)
{
  const int N = (int)verts.size();
  if (N < 2) return;

  std::vector<EVec3f> tmp = verts;

  for (int i = 1; i < N - 1; ++i)
    tmp[i] = 0.5 * verts[i] + 0.25 * verts[i - 1] + 0.25 * verts[i + 1];
  verts = tmp;
}



inline void VertsSmoothing(const int times, std::vector<EVec3f>& verts)
{
  for (int i = 0; i < times; ++i) VertsSmoothing(verts);
}



inline void VertsGetNearestPoint(
    const int     vSize,
    const EVec3f* verts,
    const EVec3f&  pos,
    int& idx, float& dist_sq)
{
  dist_sq = FLT_MAX;
  idx  = -1;

  for ( int i = 0; i < vSize; ++i )
  {
    float d = DistSq( pos, verts[i] );
    if( d < dist_sq ) {
      dist_sq = d;
      idx = i;
    }
  }
}



//------------------------------------------------------------------
// バウンディングボックス
//------------------------------------------------------------------



// verts の各座標の最小値・最大値を bb_min, bb_max に入れる（EVec3f, EVec2i など）
// verts が空のときは bb_min = bb_max = 0
template<class T>
inline void CalcBoundingBox(
    const int N,
    const T* verts,
    T& bb_min,
    T& bb_max)
{
  bb_min = bb_max = T::Zero();
  if (N <= 0) return;

  bb_min = bb_max = verts[0];
  for (int i = 1; i < N; ++i)
  {
    bb_min = bb_min.cwiseMin(verts[i]);
    bb_max = bb_max.cwiseMax(verts[i]);
  }
}



template<class T>
inline void CalcBoundingBox(
    const std::vector<T>& verts,
    T& bb_min,
    T& bb_max)
{
  CalcBoundingBox((int)verts.size(), verts.data(), bb_min, bb_max);
}



// 3点 (三角形など) の bounding box
template<class T>
inline void CalcBoundingBox(
    const T& x0,
    const T& x1,
    const T& x2,
    T& bb_min,
    T& bb_max)
{
  bb_min = x0.cwiseMin(x1).cwiseMin(x2);
  bb_max = x0.cwiseMax(x1).cwiseMax(x2);
}



template<class T>
void GetMaxMinOfArray(
  const int N, const T* src, T& minV, T& maxV)
{
  if (N == 0) return;

  minV = src[0];
  maxV = src[0];
  for (int i = 0; i < N; ++i)
  {
    if (src[i] < minV) minV = src[i];
    if (src[i] > maxV) maxV = src[i];
  }
}



// 閉じたストロークの内側を 255、外側を 0 にした W x H の画像を作る
// stroke は画像と同じ座標系で 3 点以上（最後の点と最初の点をつないで閉じる）
inline std::vector<byte> GenStrokeInOutImage(const int W, const int H, const std::vector<EVec2i>& stroke)
{
  std::vector<byte> img(W * H, 0);
  byte* img_ptr = img.data();

  // ストロークを囲む範囲（1 画素広げる）だけを調べる
  EVec2i bb_min, bb_max;
  CalcBoundingBox(stroke, bb_min, bb_max);
  bb_min[0] = std::max(  0  , bb_min[0] - 1);
  bb_min[1] = std::max(  0  , bb_min[1] - 1);
  bb_max[0] = std::min(W - 1, bb_max[0] + 1);
  bb_max[1] = std::min(H - 1, bb_max[1] + 1);

#pragma omp parallel for
  for (int y = bb_min[1]; y < bb_max[1]; ++y)
  {
    for (int x = bb_min[0]; x < bb_max[0]; ++x)
    {
      if (IsInClosedStroke(x, y, stroke)) img_ptr[x + y * W] = 255;
    }
  }
  return img;
}



//------------------------------------------------------------------
// ファイル入出力
//------------------------------------------------------------------



inline void WriteToFstream(std::ofstream& fs, const EVec3f& v)
{
  fs << v[0] << " " << v[1] << " " << v[2] << "\n";
}



inline void ReadFromFstream(std::ifstream& fs, EVec3f& v)
{
  fs >> v[0] >> v[1] >> v[2];
}



inline void WriteToFstream(std::ofstream& fs, const EMat4d& m)
{
  fs << m(0, 0) << " " << m(0, 1) << " " << m(0, 2) << " " << m(0, 3) << "\n";
  fs << m(1, 0) << " " << m(1, 1) << " " << m(1, 2) << " " << m(1, 3) << "\n";
  fs << m(2, 0) << " " << m(2, 1) << " " << m(2, 2) << " " << m(2, 3) << "\n";
  fs << m(3, 0) << " " << m(3, 1) << " " << m(3, 2) << " " << m(3, 3) << "\n";
}



inline void ReadFromFstream(std::ifstream& fs, EMat4d& m)
{
  fs >> m(0, 0) >> m(0, 1) >> m(0, 2) >> m(0, 3);
  fs >> m(1, 0) >> m(1, 1) >> m(1, 2) >> m(1, 3);
  fs >> m(2, 0) >> m(2, 1) >> m(2, 2) >> m(2, 3);
  fs >> m(3, 0) >> m(3, 1) >> m(3, 2) >> m(3, 3);
}



//空行読み飛ばし付き ReadLine
inline bool ReadNextLine(std::ifstream& file, std::string& line, std::stringstream& ss)
{
  line.clear();
  while (std::getline(file, line))
  {
    if (line.size() != 0) 
    {
      ss.clear();
      ss.str(line);
      return true;
    }
  }
  return false;
}



//------------------------------------------------------------------
// その他（未整理）
//------------------------------------------------------------------



///////////////////////////////////////////////////////////////////////////////
// Active Set Method //////////////////////////////////////////////////////////

//step1 solve
//
//  |Q     A_eq^T A_ls'^T|    |x     |      |c    |
//  |A_eq  0      0      |  x |lambda|   =  |b_eq |
//  |A_ls' 0      0      |    |mu    |      |b_ls'|
//
//  A_ls / b_ls / mu consists of active set
//  size of result_mu is same as b_ls(full) and 0 for non active
//
static void SolveQPActiveSetMethodStep1(
    const Eigen::MatrixXd& Q,
    const Eigen::VectorXd& c,
    const Eigen::MatrixXd& A_eq,
    const Eigen::VectorXd& b_eq,
    const Eigen::MatrixXd& A_ls,
    const Eigen::VectorXd& b_ls,
    const std::vector<int>&     b_active,
    Eigen::VectorXd& result_x,
    Eigen::VectorXd& result_lambda,
    Eigen::VectorXd& result_mu)
{
  const int rows_Q   = (int)Q   .rows();
  const int rows_Aeq = (int)A_eq.rows();
  const int rows_Als = (int)A_ls.rows();

  int rows_Als_active = 0;
  for ( const auto& it : b_active )
    if ( it ) ++ rows_Als_active;

  const int matrix_size = rows_Q + rows_Aeq + rows_Als_active;

  Eigen::MatrixXd M = Eigen::MatrixXd::Zero( matrix_size, matrix_size);
  Eigen::VectorXd b = Eigen::VectorXd::Zero( matrix_size );

  for ( int i = 0; i < rows_Q; ++i )
  {
    for ( int j = 0; j < rows_Q; ++j )
    {
      M(i,j) = Q(i,j);
    }
    b[i] = c[i];
  }

  for ( int i = 0; i < rows_Aeq; ++i )
  {
    for ( int j = 0; j < rows_Q; ++j )
    {
      M( rows_Q + i, j ) = M( j, rows_Q + i ) = A_eq(i,j);
    }
    b[ rows_Q+i ] = b_eq[i];
  }

  for ( int i = 0, idx = 0; i < rows_Als; ++i )
  {
    if ( !b_active[i] ) continue;

    for ( int j = 0; j < rows_Q; ++j )
    {
      M( rows_Q + rows_Aeq + idx, j ) = M( j, rows_Q + rows_Aeq + idx ) = A_ls( i, j);
    }
    b[ rows_Q + rows_Aeq + idx] = b_ls[i];
    ++idx;
  }

  //solve
  Eigen::VectorXd x = M.householderQr().solve(b);

  //output
  result_x      = Eigen::VectorXd::Zero( rows_Q   );
  result_lambda = Eigen::VectorXd::Zero( rows_Aeq );
  result_mu     = Eigen::VectorXd::Zero( rows_Als );

  for ( int i = 0; i < rows_Q  ; ++i )
    result_x[i]      = x[i       ];

  for ( int i = 0; i < rows_Aeq; ++i )
    result_lambda[i] = x[i+rows_Q];

  for ( int i = 0, idx = 0; i < rows_Als; ++i )
  {
    result_mu[i] = (b_active[i] ) ? x[ rows_Q + rows_Aeq + idx] : 0;
    if ( b_active[i] ) ++idx;
  }
}



static void GetMinIdxAndValue(const Eigen::VectorXd& x, int& idx, double& value)
{
  idx = -1;
  value = DBL_MAX;
  for ( int i = 0; i < x.rows(); ++i) if ( x[i] < value)
  {
    value = x[i];
    idx = i;
  }
}



//solve
//
// argmin_{x}  1/2 <x,Qx> - cx
// subject to
//    A_eq   x - b_eq   =  0
//    A_less x - b_less <= 0
//
// x    : N - dimentional vector
// Q    : N x N
// A_ls : N_ls x N
// b_ls : N_ls - dimentional
// A_eq : N_eq x N
// b_eq : N_eq - dimebtional vector
//
// step1  solve linear system
// step2  check all constraints (A_less x - b_less <= 0  )
//   step 3-1. (if yes)
//      if ( all mu >= 0 ) --> finish
//      else inactivate i (argmin_i mu_i)
//   step 3-2. (if no )
//      perform projection
//
static Eigen::VectorXd SolveQpActiveSetMethod(
    const Eigen::MatrixXd& Q,
    const Eigen::VectorXd& c,
    const Eigen::MatrixXd& A_eq,
    const Eigen::VectorXd& b_eq,
    const Eigen::MatrixXd& A_ls,
    const Eigen::VectorXd& b_ls,
    const Eigen::VectorXd& x_init, bool b_vis_debug = false)
{
  std::cout << "-------------------------------------\n";
  std::cout << "-------SolveQp_ActiveSetMethod-------\n";

  //precheck the constraint (A_less * x <= b_less)
  bool is_xinit_in_const = true;
  for ( int i = 0; i < (int)A_ls.rows(); ++i )
    if ( A_ls.row(i) * x_init - b_ls[i] > 0 ) is_xinit_in_const = false;

  if ( !is_xinit_in_const )
    std::cout << "x_init does not satisfy the constraints \n";

  std::vector<int> b_active( A_ls.rows(), 0);
  int iteration = 0;

  Eigen::VectorXd curr_x = x_init;

  while ( true )
  {
    if( b_vis_debug ) std::cout << "-start iteration[" << iteration << "]-\n";

    //step1 solve KKT only with active set
    Eigen::VectorXd res_x, res_lambda, res_mu;
    SolveQPActiveSetMethodStep1( Q, c, A_eq, b_eq, A_ls, b_ls,
                                   b_active, res_x,res_lambda, res_mu);

    if( b_vis_debug ) std::cout << "step1. " << res_x.transpose() << "\n";

    //step2 check termination condition
    bool b_passallconsts = true;

    for ( int i = 0; i < (int)A_ls.rows() && b_passallconsts; ++i )
    {
      if ( !b_active[i] && A_ls.row(i) * res_x - b_ls[i] > 0 )
        b_passallconsts = false;
    }

    if ( b_passallconsts )
    {
      //step 3.1 check all mu
      double min_mu;
      int    min_mu_idx;
      GetMinIdxAndValue ( res_mu, min_mu_idx, min_mu);

      if( b_vis_debug ) std::cout << "step2. mu = " << res_mu.transpose() << "\n";
      if( b_vis_debug ) std::cout << "(min_mu, min_mu_idx)="
                                  << min_mu << " " <<  min_mu_idx << "\n";

      if ( min_mu >= 0 )
        return res_x; //finish
      else
        b_active[min_mu_idx] = 0; //deactivate min_mu_idx - th contraint
    }
    else
    {
      //step 3.2 projection
      // - keep the solution in A_less x <= b_less
      // - project onto the closest constraint
      int    projection_idx  = -1     ;
      double projection_dist = DBL_MAX;

      for ( int i = 0, s = (int)A_ls.rows(); i < s; ++i )
      {
        if ( b_active[i] ) continue;
        double ai_d = A_ls.row(i) * (res_x - curr_x);
        if ( ai_d <= 0 ) continue;

        double dist = (b_ls[i] - A_ls.row(i) * curr_x) / ai_d;
        if ( dist < projection_dist )
        {
          projection_dist = dist;
          projection_idx  = i;
        }
      }

      if ( projection_dist < 1.0 )
        b_active[projection_idx] = 1;
      else
        projection_dist = 1.0;

      if( b_vis_debug ) std::cout << "projection dist " << projection_dist << "\n";

      res_x = curr_x + projection_dist * (res_x - curr_x);
    }
    curr_x = res_x;

    //stdoutput for debug
    if( b_vis_debug ) std::cout << "updated solution x= " << curr_x.transpose() << "\n";
    ++iteration;
    if ( iteration > A_ls.rows()*2 )
      return curr_x;
  }
}



//Given two sets pf points (x0, x1),
//compute translation t and rotation R to minimize
// Σ||R (x0-c0) - (x1-c1)||
// c0 and c1 are gravty centers of x0 and x1
//
// x0i' = R x0i - R c0 + c1 (Rot = R, trans = - R c0 + c1)
//
inline void CalcShapeMatching(
    const std::vector<EVec3f>& x0,
    const std::vector<EVec3f>& x1,
    EMat4f& mat) //output
{
  mat.setIdentity();

  const int N = std::min((int)x0.size(), (int)x1.size());
  if (N <= 3) return; //TODO N == 3の時は別の処理

  //calc gc
  EVec3f c0(0, 0, 0), c1(0, 0, 0);
  for (int i = 0; i < N; ++i)
  {
    c0 += x0[i];
    c1 += x1[i];
  }
  c0 /= (float)N;
  c1 /= (float)N;

  //calc Apq = Σ(x1i-c1)(x0i-c0)^T
  EMat3f Apq = EMat3f::Zero();
  for (int i = 0; i < N; ++i)
  {
    EVec3f p = x1[i] - c1, q = x0[i] - c0;
    Apq += p * q.transpose();
  }

  //AtA = V U Vt --> sqrt(AtA) = V sqrt(U) Vt
  EMat3f AtA = Apq.transpose() * Apq;
  Eigen::SelfAdjointEigenSolver<EMat3f> eigensolver(AtA);
  if (eigensolver.info() != Eigen::Success) return;
  EMat3f V = eigensolver.eigenvectors();
  EVec3f d = eigensolver.eigenvalues();

  //calc D^-1
  EMat3f D = EMat3f::Identity();
  D(0, 0) = (d[0] > 0) ? 1 / sqrt(d[0]) : 1 / 0.000001f;
  D(1, 1) = (d[1] > 0) ? 1 / sqrt(d[1]) : 1 / 0.000001f;
  D(2, 2) = (d[2] > 0) ? 1 / sqrt(d[2]) : 1 / 0.000001f;

  EMat3f sqrtAtA_inv = V * D * V.transpose();

  //R = Apq * (V sqrt(U) Vt) ^ -1
  mat.setIdentity();
  mat.block<3, 3>(0, 0) = Apq * sqrtAtA_inv;
  mat.block<3, 1>(0, 3) = -(Apq * sqrtAtA_inv) * c0 + c1;
}



// Given two triangles (x0, x1, x2) and (y0, y1, y2)
// compute rotation R and translation t that minimize
// Σ||R ( xi - cx ) - (yi - cy)||
// cx and cy are gravity center of xi and yi
//
// xi' = R xi - R cx + cy (Rot = R, trans = - R cx + cy)
inline static void CalcTriangleMatching(
    const std::vector<EVec3f>& x,
    const std::vector<EVec3f>& y,
    EMat4f& mat) //OUTPUT :mat4d
{
  const int N = std::min((int)x.size(), (int)y.size());
  if (N != 3) return;

  //calc gc
  EVec3f cx = (x[0] + x[1] + x[2]) / 3.0f;
  EVec3f cy = (y[0] + y[1] + y[2]) / 3.0f;

  //calc origin center point
  EVec3f x0 = x[0] - cx, x1 = x[1] - cx, x2 = x[2] - cx;
  EVec3f y0 = y[0] - cy, y1 = y[1] - cy, y2 = y[2] - cy;

  //calc normalized normal and rot axis
  EVec3f nx = ((x1 - x0).cross(x2 - x0));
  EVec3f ny = ((y1 - y0).cross(y2 - y0));
  EVec3f axis_nxny = nx.cross(ny);

  float len_nx = nx.norm();
  float len_ny = ny.norm();
  float len_axis_nxny = axis_nxny.norm();
  if (len_nx < 0.00001f || len_ny < 0.00001f || len_axis_nxny < 0.00001f) return;
  nx /= len_nx;
  ny /= len_ny;
  axis_nxny /= len_axis_nxny;

  EMat3f Rot1 = CalcRotationMat(nx, ny, axis_nxny);
  x0 = Rot1 * x0;
  x1 = Rot1 * x1;
  x2 = Rot1 * x2;

  float t0 = (float)CalcAngle(x0, y0, ny);
  float t1 = (float)CalcAngle(x1, y1, ny);
  float t2 = (float)CalcAngle(x2, y2, ny);
  float t = CalcAverageAngle3(t0, t1, t2);

  EMat3f Rot2 = Eigen::AngleAxis<float>(t, ny).matrix();

  //R = Apq * (V sqrt(U) Vt) ^ -1
  mat.setIdentity();
  mat.block<3, 3>(0, 0) = Rot2 * Rot1;
  mat.block<3, 1>(0, 3) = -(Rot2 * Rot1) * cx + cy;
}



#endif
