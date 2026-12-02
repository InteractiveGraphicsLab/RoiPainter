#pragma unmanaged
#include "ttrianglesoup.h"

//3rdparty/glew
#include "gl/glew.h"
#include <gl/gl.h>
#include <gl/glu.h>

//COMMON
#include "tmath.h"



void TTriangleSoup::Clear()
{
  m_triangles.clear();
  m_normals.clear();
}



void TTriangleSoup::Allocate(int num_triangles, const EVec3f* triangle_vertex_array)
{
  Clear();
  m_triangles.resize(num_triangles);
  m_normals.resize(num_triangles);

  if (triangle_vertex_array == nullptr) return;

  for (int i = 0; i < num_triangles; ++i)
  {
    m_triangles[i].m_verts[0] = triangle_vertex_array[3 * i + 0];
    m_triangles[i].m_verts[1] = triangle_vertex_array[3 * i + 1];
    m_triangles[i].m_verts[2] = triangle_vertex_array[3 * i + 2];
  }
  UpdateNormal();
}



void TTriangleSoup::UpdateNormal()
{
  for (int i = 0; i < (int)m_triangles.size(); ++i)
  {
    const TTriangle& t = m_triangles[i];
    m_normals[i] = (t.m_verts[1] - t.m_verts[0]).cross(t.m_verts[2] - t.m_verts[0]);
    float l = m_normals[i].norm();
    if (l != 0) m_normals[i] /= l;
  }
}



// 三角形ごとの法線（m_normals）で描く
void TTriangleSoup::Draw() const
{
  if (m_triangles.empty()) return;

  glBegin(GL_TRIANGLES);
  for (int i = 0; i < (int)m_triangles.size(); ++i)
  {
    const TTriangle& t = m_triangles[i];
    glNormal3fv(m_normals[i].data());
    glVertex3fv(t.m_verts[0].data());
    glVertex3fv(t.m_verts[1].data());
    glVertex3fv(t.m_verts[2].data());
  }
  glEnd();
}



void TTriangleSoup::Draw(
    const float* diff,
    const float* ambi,
    const float* spec,
    const float* shin) const
{
  glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR,  spec);
  glMaterialfv(GL_FRONT_AND_BACK, GL_DIFFUSE,   diff);
  glMaterialfv(GL_FRONT_AND_BACK, GL_AMBIENT,   ambi);
  glMaterialfv(GL_FRONT_AND_BACK, GL_SHININESS, shin);
  Draw();
}



bool TTriangleSoup::PickByRay(
    const EVec3f& ray_pos,
    const EVec3f& ray_dir,
    EVec3f& pos,
    int& pid) const
{
  float depth = FLT_MAX;
  EVec3f tmp_pos;
  pid = -1;

  for (int t = 0; t < (int)m_triangles.size(); ++t)
  {
    const EVec3f& x0 = m_triangles[t].m_verts[0];
    const EVec3f& x1 = m_triangles[t].m_verts[1];
    const EVec3f& x2 = m_triangles[t].m_verts[2];
    if (IntersectRayToTriangle(ray_pos, ray_dir, x0, x1, x2, tmp_pos))
    {
      float d = (tmp_pos - ray_pos).norm();
      if (d < depth)
      {
        depth = d;
        pos = tmp_pos;
        pid = t;
      }
    }
  }
  return depth != FLT_MAX;
}
