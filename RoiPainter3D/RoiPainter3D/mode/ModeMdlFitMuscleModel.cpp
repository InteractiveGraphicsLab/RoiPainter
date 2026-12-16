#include "ModeMdlFitMuscleModel.h"
#include "BlenderAttachmentJson.h"
#include "OglForCLI.h"
#include "ModeCommonTools.h"
#include "ImageCore.h"
#include "ModeCore.h"
#include "tmarchingcubes.h"
#include "tcolor.h"
#include <algorithm>
#include <tuple>
#include <chrono>
#include <cmath>
#include <cstdlib>
#include <Cholesky>
#include <numeric>
#include <queue>
#include <random>
#include <set>
#include <Sparse>
#include <SparseCholesky>

#pragma managed
#include "FormMdlFitMuscleModel.h"
#include "../FormVisParam.h"
#include "../FormMain.h"
#pragma unmanaged


using namespace RoiPainter3D;
using namespace marchingcubes;


ModeMdlFitMuscleModel::ModeMdlFitMuscleModel()
{
  m_bL = m_bR = m_bM = false;
  
}

namespace
{
static int PickLandmark(const EVec3f& ray_pos, const EVec3f& ray_dir, const std::vector<EVec3f>& lmk, const float lmk_radius)
{
  float min_depth = FLT_MAX;
  int min_ID = -1;

  for (size_t i = 0; i < lmk.size(); ++i)
  {
    if (DistRayAndPoint(ray_pos, ray_dir, lmk[i]) > lmk_radius) continue;

    float d = (ray_pos - lmk[i]).norm();
    if (d < min_depth)
    {
      min_ID = i;
      min_depth = d;
    }
  }
  return min_ID;
}


static void PickToEraseLandmark(
  const EVec3f& ray_pos,
  const EVec3f& ray_dir,
  std::vector<EVec3f>& lmk,
  const float lmk_radius)
{
  int id = PickLandmark(ray_pos, ray_dir, lmk, lmk_radius);
  if (id != -1)
    lmk.erase(lmk.begin() + id);
}


// オーバーライド
} // namespace

void ModeMdlFitMuscleModel::LBtnUp(const EVec2i& p, OglForCLI* ogl)
{
  m_bL = false;
  ogl->BtnUp();
  m_drag_ct_lmk_id = -1;
  m_drag_model_lmk_id = -1;
  RedrawScene();
}


void ModeMdlFitMuscleModel::RBtnUp(const EVec2i& p, OglForCLI* ogl) 
{
  m_bR = false;
  ogl->BtnUp();
}


void ModeMdlFitMuscleModel::MBtnUp(const EVec2i& p, OglForCLI* ogl) 
{
  m_bM = false;
  ogl->BtnUp();
}


void ModeMdlFitMuscleModel::LBtnDown(const EVec2i& p, OglForCLI* ogl) 
{
  m_bL = true;
  EVec3f ray_pos, ray_dir, iso_pos, model_pos;
  ogl->GetCursorRay(p, ray_pos, ray_dir);
  if (IsShiftKeyOn()) 
  {
    m_drag_ct_lmk_id = PickLandmark(ray_pos, ray_dir, m_ct_landmarks, m_landmark_marker_radius);
    if (m_drag_ct_lmk_id != -1) return;

    if (PickIsoSurface(ray_pos, ray_dir, iso_pos))
    {
      if (!(PickObjModels(ray_pos, ray_dir, model_pos) && ((model_pos - ray_pos).norm() - (iso_pos - ray_pos).norm()) < 0))
      {
        m_ct_landmarks.push_back(iso_pos);
        m_drag_ct_lmk_id = (int)m_ct_landmarks.size() - 1;
      }
    }

    m_drag_model_lmk_id = PickLandmark(ray_pos, ray_dir, m_original_landmarks, m_landmark_marker_radius);
    if (m_drag_model_lmk_id != -1) return;

    if (PickObjModels(ray_pos, ray_dir, model_pos))
    {
      if (!(PickIsoSurface(ray_pos, ray_dir, iso_pos) && ((iso_pos - ray_pos).norm() - (model_pos - ray_pos).norm()) < 0))
      {
        m_original_landmarks.push_back(model_pos);
        m_drag_model_lmk_id = (int)m_original_landmarks.size() - 1;
      }
    }

  }
  else
  {
    ogl->BtnDown_Trans(p);
  }
}


void ModeMdlFitMuscleModel::RBtnDown(const EVec2i& p, OglForCLI* ogl) 
{
  m_bR = true;
  EVec3f ray_pos, ray_dir, pos;
  ogl->GetCursorRay(p, ray_pos, ray_dir);
  if (IsShiftKeyOn())
  {
    PickToEraseLandmark(ray_pos, ray_dir, m_ct_landmarks, m_landmark_marker_radius);
    PickToEraseLandmark(ray_pos, ray_dir, m_original_landmarks, m_landmark_marker_radius);
    RedrawScene();
  }
  else
  {
    ogl->BtnDown_Rot(p);
  }
}


void ModeMdlFitMuscleModel::MBtnDown(const EVec2i& p, OglForCLI* ogl) 
{
  m_bM = true;
  ogl->BtnDown_Zoom(p);
}


void ModeMdlFitMuscleModel::LBtnDclk(const EVec2i& p, OglForCLI* ogl) {}
void ModeMdlFitMuscleModel::RBtnDclk(const EVec2i& p, OglForCLI* ogl) {}
void ModeMdlFitMuscleModel::MBtnDclk(const EVec2i& p, OglForCLI* ogl) {}


void ModeMdlFitMuscleModel::MouseMove(const EVec2i& p, OglForCLI* ogl) 
{
  if (!m_bL && !m_bR && !m_bM) return;
  EVec3f ray_pos, ray_dir, pos;
  ogl->GetCursorRay(p, ray_pos, ray_dir);

  if (m_drag_ct_lmk_id != -1)
  {
    if (PickIsoSurface(ray_pos, ray_dir, pos))
      m_ct_landmarks[m_drag_ct_lmk_id] = pos;
  }

  if (m_drag_model_lmk_id != -1)
  {
    if (PickObjModels(ray_pos, ray_dir, pos))
      m_original_landmarks[m_drag_model_lmk_id] = pos;
  }
  ogl->MouseMove(p);
  RedrawScene();
}


void ModeMdlFitMuscleModel::MouseWheel(const EVec2i& p, short z_delta, OglForCLI* ogl) {}


void ModeMdlFitMuscleModel::KeyDown(int nChar) {}
void ModeMdlFitMuscleModel::KeyUp(int nChar) {}


bool ModeMdlFitMuscleModel::CanLeaveMode() 
{
  return true;
}


void ModeMdlFitMuscleModel::StartMode() 
{
  ImageCore::GetInst()->InitializeVolFlgByLockedMask();

  m_bL = m_bR = m_bM = false;
  formMdlFitMuscle_Show();

  m_drag_ct_lmk_id = -1;
  m_drag_model_lmk_id = -1;
  m_landmark_marker_radius = ImageCore::GetInst()->GetPitch()[0]*4;
  m_landmark_marker_mesh.InitializeAsSphere(m_landmark_marker_radius, 10, 10);

  m_show_deformed_landmarks = false;
  m_isosurface_transparent = false;
  m_show_isosurface = true;
  m_import_models_as_white = false;
  m_models_transparent = false;


  formVisParam_UnlockPitchBox();

}


namespace
{
enum class LandmarkColor { Red, Blue };

static void DrawLandmarks(const TMesh& lmk_mesh, const std::vector<EVec3f>& lmks, LandmarkColor color)
{
  for (const EVec3f& lmk : lmks)
  {
    glPushMatrix();
    glTranslated(lmk[0], lmk[1], lmk[2]);

    if (color == LandmarkColor::Red)
      lmk_mesh.Draw(COLOR_R, COLOR_R, COLOR_W, COLOR_SHIN64);
    else if (color == LandmarkColor::Blue)
      lmk_mesh.Draw(COLOR_B, COLOR_B, COLOR_W, COLOR_SHIN64);
    else
      lmk_mesh.Draw();

    glPopMatrix();
  }
}

static float COLOR_Wtrans[4] = { 1.0f, 1.0f, 1.0f, 1.0f };

struct PairedMuscleColor
{
  const wchar_t* english;
  const wchar_t* japanese;
  unsigned left_rgb;
  unsigned right_rgb;
};

constexpr unsigned skull_rgb = 0xEFE9D9;
constexpr PairedMuscleColor paired_muscle_colors[] = {
  {L"Styloid_process", L"茎状突起", skull_rgb, skull_rgb},
  // Masticatory muscles
  {L"Temporalis", L"側頭筋", 0x4785CB, 0xDD782E},
  {L"Temporalis_Deep_part", L"側頭筋_深部", 0x6756A3, 0xAC4852},
  {L"Medial_pterygoid", L"内側翼突筋", 0x41A8AA, 0xDDB239},
  {L"Masseter", L"咬筋", 0x5871B6, 0xD85043},
  {L"Masseter_Deep_part", L"咬筋_深部", 0x87B2DD, 0xEEA66B},
  {L"Lateral_pterygoid_Superior_head", L"外側翼突筋_上頭", 0x867DC6, 0xD46A88},
  {L"Lateral_pterygoid_Inferior_head", L"外側翼突筋_下頭", 0x427E89, 0xB56438},

  // Pharynx
  {L"Superior_pharyngeal_constrictor_Glossopharyngeal_part", L"上咽頭収縮筋_舌咽頭部", 0x579BC5, 0xEA9951},
  {L"Superior_pharyngeal_constrictor_Buccopharyngeal_part", L"上咽頭収縮筋_頬咽頭部", 0x746AB2, 0xC45663},
  {L"Inferior_pharyngeal_constrictor_Oblique_part", L"下咽頭収縮筋_斜走部", 0x4F6F9C, 0xB45932},
  {L"Middle_pharyngeal_constrictor_Ceratopharyngeal_part", L"中咽頭収縮筋_大角咽頭部", 0x2E9694, 0xD4A237},
  {L"Middle_pharyngeal_constrictor_Chondropharyngeal_part", L"中咽頭収縮筋_小角咽頭部", 0x9C9BDB, 0xECB399},
  {L"Palatopharyngeus", L"口蓋咽頭筋", 0x4963A9, 0xC44247},
  {L"Stylopharyngeus", L"茎突咽頭筋", 0x81C7C3, 0xF0C65E},

  // Tongue muscles
  {L"Genioglossus", L"オトガイ舌筋", 0x427AB8, 0xD25735},
  {L"Superior_longitudinal_tongue_muscle", L"上縦舌筋", 0x55B5C4, 0xEDB63E},
  {L"Inferior_longitudinal_tongue_muscle", L"下縦舌筋", 0x6A5A97, 0xA4474C},
  {L"Palatoglossus", L"口蓋舌筋", 0x789ED0, 0xED9978},
  {L"Vertical_tongue_muscle", L"垂直舌筋", 0x487D86, 0xB87A32},
  {L"Transverse_tongue_muscle", L"横舌筋", 0x7D77C1, 0xCF6684},
  {L"Hyoglossus_Anterior_part", L"舌骨舌筋_前", 0x37958E, 0xD48735},
  {L"Hyoglossus_Posterior_part", L"舌骨舌筋_後", 0x4D6598, 0xB64C3F},
  {L"Styloglossus", L"茎突舌筋", 0xA0B8E1, 0xF5C591},

  // Suprahyoid muscles and associated structures
  {L"Geniohyoid", L"オトガイ舌骨筋", 0x50A2CC, 0xED843B},
  {L"Thyrohyoid", L"甲状舌骨筋", 0x5F59AB, 0xBF4B57},
  {L"Fibrous_pulley", L"繊維性滑車", 0xA5BECC, 0xDDBF9C},
  {L"Stylohyoid", L"茎突舌骨筋", 0x50AE9E, 0xE8A83D},
  {L"Digastric", L"顎二腹筋", 0x526EA7, 0xC96036},
  {L"Mylohyoid", L"顎舌骨筋", 0x9696D2, 0xE58681},

  // Infrahyoid muscles
  {L"Omohyoid", L"肩甲舌骨筋", 0x4098A2, 0xDF9A2E},
  {L"Sternothyroid", L"胸骨甲状筋", 0x6E63A4, 0xBB5768},
  {L"Sternohyoid", L"胸骨舌骨筋", 0x6298D3, 0xEF805A},

  // Soft palate
  {L"Musculus_uvulae", L"口蓋垂筋", 0x94B5DA, 0xF0BB78},
  {L"Tensor_veli_palatini", L"口蓋帆張筋", 0x5073A6, 0xC46451},
  {L"Levator_veli_palatini", L"口蓋帆挙筋", 0x51A99E, 0xD9A443},
};

struct UnpairedModelColor
{
  const wchar_t* english;
  const wchar_t* japanese;
  unsigned rgb;
};

constexpr UnpairedModelColor unpaired_model_colors[] = {
  {L"Inferior_pharyngeal_constrictor_Transverse_part", L"下咽頭収縮筋_横走部", 0x78923C},
  {L"Pharyngobasilar_fascia", L"咽頭頭底板", 0xB1BD69},
  {L"Longitudinal_muscle_layer", L"縦走筋", 0x567A48},
  {L"Circular_muscle_layer", L"輪層筋", 0xA1A849},
  {L"Skull", L"頭蓋骨", skull_rgb},
  {L"Mandible", L"下顎骨", 0xD8CABB},
  {L"Hyoid_bone", L"舌骨", 0xF3E2C1},
  {L"Cervical_vertebrae", L"頚椎", 0xC8BFB1},
  {L"Thyroid_cartilage", L"甲状軟骨", 0xBCC2BD},
  {L"Cricoid_cartilage", L"輪状軟骨", 0xA4AAA8},
};

static bool MatchesModelName(const std::wstring& name, const wchar_t* english, const wchar_t* japanese)
{
  return name == japanese || CompareStringOrdinal(name.c_str(), -1, english, -1, TRUE) == CSTR_EQUAL;
}

static unsigned FindTemplateModelRgb(std::wstring name)
{
  if (name.size() >= 4 && CompareStringOrdinal(name.c_str() + name.size() - 4, -1, L".obj", -1, TRUE) == CSTR_EQUAL)
    name.resize(name.size() - 4);

  if (name.size() >= 2 && name[name.size() - 2] == L'_')
  {
    const wchar_t suffix = name.back();
    const bool left = suffix == L'L' || suffix == L'l' || suffix == L'左';
    const bool right = suffix == L'R' || suffix == L'r' || suffix == L'右';
    if (left || right)
    {
      name.resize(name.size() - 2);
      for (const auto& entry : paired_muscle_colors)
      {
        if (MatchesModelName(name, entry.english, entry.japanese))
          return left ? entry.left_rgb : entry.right_rgb;
      }
    }
  }
  else
  {
    for (const auto& entry : unpaired_model_colors)
    {
      if (MatchesModelName(name, entry.english, entry.japanese))
        return entry.rgb;
    }
  }
  return 0x969696;
}

constexpr GLfloat front_key_light[] = {-0.32f, 0.42f, 1.0f, 0.0f};

static void SetViewLighting(float fill_strength, float specular_strength, const GLfloat* key_direction)
{
  const GLfloat fill[] = {fill_strength, fill_strength, fill_strength, 1.0f};
  constexpr GLfloat key_diffuse[] = {1.0f, 1.0f, 1.0f, 1.0f};
  const GLfloat key_specular[] = {specular_strength, specular_strength, specular_strength, 1.0f};
  constexpr GLfloat black[] = {0.0f, 0.0f, 0.0f, 1.0f};

  glEnable(GL_LIGHTING);
  glEnable(GL_LIGHT0);
  glDisable(GL_LIGHT1);
  glDisable(GL_LIGHT2);
  glLightModelfv(GL_LIGHT_MODEL_AMBIENT, fill);
  glLightModeli(GL_LIGHT_MODEL_TWO_SIDE, GL_TRUE);
  glLightfv(GL_LIGHT0, GL_AMBIENT, black);
  glLightfv(GL_LIGHT0, GL_DIFFUSE, key_diffuse);
  glLightfv(GL_LIGHT0, GL_SPECULAR, key_specular);
  glMaterialfv(GL_FRONT_AND_BACK, GL_EMISSION, black);

  // Define the light in view coordinates, independent of the current camera transform.
  glMatrixMode(GL_MODELVIEW);
  glPushMatrix();
  glLoadIdentity();
  glLightfv(GL_LIGHT0, GL_POSITION, key_direction);
  glPopMatrix();
}

static void DrawIsoSurface(const TTriangleSoup& isosurface, const bool transparent_flg)
{
  if (isosurface.m_num_triangles == 0) return;

  constexpr GLfloat olive[] = {0.30f, 0.40f, 0.10f, 1.0f};
  constexpr GLfloat neutral[] = {0.46f, 0.46f, 0.46f, 1.0f};
  const GLfloat* tint = transparent_flg ? neutral : olive;

  glPushAttrib(GL_LIGHTING_BIT | GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_TRANSFORM_BIT);
  SetViewLighting(0.70f, 0.70f, front_key_light);

  if (transparent_flg)
  {
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE);
  }
  isosurface.Draw(tint, tint, COLOR_W, COLOR_SHIN64);
  glPopAttrib();
}


} // namespace

void ModeMdlFitMuscleModel::DrawModel(TMesh* model, bool draw_white_transparent) const
{
  const auto material = m_model_colors.find(model);
  if (material != m_model_colors.end())
  {
    const unsigned rgb = material->second;
    const float red = ((rgb >> 16) & 0xff) / 255.0f;
    const float green = ((rgb >> 8) & 0xff) / 255.0f;
    const float blue = (rgb & 0xff) / 255.0f;
    // The fill, diffuse, and specular peaks sum to less than one per channel.
    constexpr float fill_strength = 0.60f;
    constexpr float diffuse_scale = 0.27f;
    constexpr float specular_base = 0.045f;
    constexpr float specular_tint = 0.08f;
    const float diffuse[] = {
      red * diffuse_scale, green * diffuse_scale, blue * diffuse_scale, 1.0f
    };
    const float ambient[] = {red, green, blue, 1.0f};
    const float specular[] = {
      specular_base + red * specular_tint,
      specular_base + green * specular_tint,
      specular_base + blue * specular_tint,
      1.0f
    };
    constexpr float shininess[] = {48.0f};
    glPushAttrib(GL_LIGHTING_BIT | GL_TRANSFORM_BIT);
    SetViewLighting(fill_strength, 1.0f, front_key_light);
    model->Draw(diffuse, ambient, specular, shininess);
    glPopAttrib();
  }
  else if (draw_white_transparent)
  {
    glEnable(GL_LIGHTING);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE);
    model->Draw(COLOR_Wtrans, COLOR_Wtrans, COLOR_Wtrans, COLOR_SHIN64);
    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);
  }
  else
  {
    model->Draw(COLOR_GRAY, COLOR_GRAY, COLOR_W, COLOR_SHIN64);
  }
}

void ModeMdlFitMuscleModel::DrawOriginalModels()
{
  for (TMesh* model : m_original_models)
  {
    if (!IsModelVisible(model)) continue;
    DrawModel(model, m_models_transparent);
  }
}

void ModeMdlFitMuscleModel::DrawDeformedModels()
{
  // deform_model
  for (TMesh* model : m_deformed_models)
  {
    if (IsModelVisible(model))
      DrawModel(model, false);
  }

}

void ModeMdlFitMuscleModel::DrawScene(const EVec3f& cam_pos, const EVec3f& cam_center) 
{
  BindAllVolumes();
  
  DrawCrsSec_Standard();
  glEnable(GL_LIGHTING);

  // Landmark
  DrawLandmarks(m_landmark_marker_mesh, m_ct_landmarks, LandmarkColor::Red);
  if (!m_show_deformed_landmarks)
    DrawLandmarks(m_landmark_marker_mesh, m_original_landmarks, LandmarkColor::Blue);
  else
    DrawLandmarks(m_landmark_marker_mesh, m_deformed_landmarks, LandmarkColor::Blue);

  
  DrawOriginalModels();

  //DrawPCAAxes();
  
  DrawDeformedModels();

  // isosurface
  if (m_show_isosurface)
    DrawIsoSurface(m_isosurface, m_isosurface_transparent);
  if (m_show_imported_attachments)
    DrawImportedAttachments();


  if (formVisParam_bRendVol()) 
  {
    bool on_manip = formVisParam_bOnManip() || m_bL || m_bR || m_bM;
    DrawVolume_Standard(cam_pos, cam_center, on_manip);
  }
}
//

void ModeMdlFitMuscleModel::FinishSegmentation() 
{
  ImageCore::GetInst()->StoreForegroundAsNewMask();
  ModeCore::GetInst()->ModeSwitch(MODE_VIS_MASK);
  RedrawScene();
}


// PCA

namespace
{
static EVec3f ComputeLandmarkCentroid(const std::vector<EVec3f>& lmks)
{
  EVec3f pos_sum = EVec3f(0, 0, 0);
  for (const EVec3f lmk : lmks)
    pos_sum += lmk;

  return pos_sum / (float)lmks.size();
}


struct LandmarkPcaResult
{
  EVec3f centroid;
  EMat3f axes;
  EVec3f eigenvalues;
};

static LandmarkPcaResult ComputeLandmarkPca(const std::vector<EVec3f>& lmks)
{
  std::vector<EVec3f> center_lmks;
  LandmarkPcaResult result;
  EVec3f gravity_center = ComputeLandmarkCentroid(lmks);
  result.centroid = gravity_center;
  for (const EVec3f lmk : lmks)
    center_lmks.push_back(lmk - gravity_center);

  EMatXf lmk_mat(center_lmks.size(), 3);
  for (int i = 0; i < center_lmks.size(); i++)
    for (int j = 0; j < 3; j++)
      lmk_mat(i, j) = center_lmks[i][j];


  EMat3f cov_mat = (lmk_mat.transpose() * lmk_mat) / (float)center_lmks.size();

  Eigen::SelfAdjointEigenSolver<EMat3f> solver(cov_mat);

  result.axes = solver.eigenvectors();
  result.eigenvalues = solver.eigenvalues();
  return result;
}


static EMat3f ComputePcaAlignmentRotation(
  const LandmarkPcaResult& ct_pca,
  const LandmarkPcaResult& model_pca,
  const std::vector<EVec3f>& ct_landmarks,
  const std::vector<EVec3f>& model_landmarks,
  const float scale,
  double& landmark_rms)
{
  EMat3f best_rotation = EMat3f::Identity();
  double best_error = std::numeric_limits<double>::infinity();

  // PCA axes have arbitrary signs. Compare the four proper rotations using
  // landmark identities rather than their orientation in the input frames.
  for (int sign_mask = 0; sign_mask < 8; ++sign_mask)
  {
    EMat3f ct_axes = ct_pca.axes;
    for (int axis = 0; axis < 3; ++axis)
      if (sign_mask & (1 << axis)) ct_axes.col(axis) *= -1;

    const EMat3f rotation = ct_axes * model_pca.axes.transpose();
    if (rotation.determinant() <= 0.0f) continue;

    const EMat3d scaled_rotation = static_cast<double>(scale) * rotation.cast<double>();
    double error = 0.0;
    for (size_t i = 0; i < model_landmarks.size(); ++i)
    {
      const EVec3d model_offset = model_landmarks[i].cast<double>() - model_pca.centroid.cast<double>();
      const EVec3d ct_offset = ct_landmarks[i].cast<double>() - ct_pca.centroid.cast<double>();
      error += (scaled_rotation * model_offset - ct_offset).squaredNorm();
    }

    if (error < best_error)
    {
      best_error = error;
      best_rotation = rotation;
    }
  }

  landmark_rms = std::sqrt(best_error / model_landmarks.size());
  return best_rotation;
}

struct PcaAlignmentResult
{
  EMat3f rotation;
  EVec3f translation;
  float scale;
  double landmark_rms;
};

static bool ComputePcaAlignment(
  const std::vector<EVec3f>& ct_landmarks,
  const std::vector<EVec3f>& model_landmarks,
  const bool match_scale,
  PcaAlignmentResult& result)
{
  if (ct_landmarks.size() != model_landmarks.size() || model_landmarks.size() < 3)
  {
    std::cout << "[PCA] At least three landmarks with matching counts and anatomical order are required.\n";
    return false;
  }

  for (size_t i = 0; i < model_landmarks.size(); ++i)
    if (!ct_landmarks[i].allFinite() || !model_landmarks[i].allFinite())
    {
      std::cout << "[PCA] Landmark coordinates must be finite.\n";
      return false;
    }

  const LandmarkPcaResult ct_pca = ComputeLandmarkPca(ct_landmarks);
  const LandmarkPcaResult model_pca = ComputeLandmarkPca(model_landmarks);
  const float ct_spread = ct_pca.eigenvalues.sum();
  const float model_spread = model_pca.eigenvalues.sum();
  if (!ct_pca.axes.allFinite() || !model_pca.axes.allFinite() ||
    !std::isfinite(ct_spread) || !std::isfinite(model_spread) ||
    ct_spread <= 0.0f || model_spread <= 0.0f)
  {
    std::cout << "[PCA] Landmark PCA could not be computed from these points.\n";
    return false;
  }

  result.scale = match_scale ? std::sqrt(ct_spread / model_spread) : 1.0f;
  if (!std::isfinite(result.scale) || result.scale <= 0.0f) return false;
  result.rotation = ComputePcaAlignmentRotation(ct_pca, model_pca,
    ct_landmarks, model_landmarks, result.scale, result.landmark_rms);
  result.translation = ct_pca.centroid - result.scale * result.rotation * model_pca.centroid;
  return result.rotation.allFinite() && result.translation.allFinite() && std::isfinite(result.landmark_rms);
}

} // namespace

void ModeMdlFitMuscleModel::AlignTemplateByPca()
{
  PcaAlignmentResult alignment;
  if (!ComputePcaAlignment(m_ct_landmarks, m_original_landmarks, true, alignment)) return;
  m_registered_bone_vertices.clear();

  const size_t volume_revision = ImageCore::GetInst()->GetVolumeRevision();
  for (TMesh* model : m_original_models)
  {
    model->Scale(alignment.scale);
    model->Rotate(alignment.rotation);
    model->Translate(alignment.translation);
    UpdateImportedObjPose(model, alignment.scale * alignment.rotation, alignment.translation, volume_revision);
  }

  for (EVec3f& lmk : m_original_landmarks)
    lmk = alignment.scale * alignment.rotation * lmk + alignment.translation;

  std::cout << "[PCA] Landmark RMS: " << alignment.landmark_rms
    << " mm | Scale: " << alignment.scale << " | Rotation det: " << alignment.rotation.determinant() << "\n";
}

namespace
{
static void DrawSinglePCAAxis(const EVec3f& center, const EMat3f& axes, const EVec3f& evalues, float scale_multiplier)
{
  glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT | GL_LINE_BIT);
  glDisable(GL_LIGHTING);
  glDisable(GL_TEXTURE_2D);
  glLineWidth(5.0f);

  glBegin(GL_LINES);

  glColor3f(1.0f, 0.0f, 0.0f);
  EVec3f p1 = center + axes.col(2) * sqrt(evalues[2]) * scale_multiplier;
  glVertex3f(center[0], center[1], center[2]);
  glVertex3f(p1[0], p1[1], p1[2]);

  glColor3f(0.0f, 1.0f, 0.0f);
  EVec3f p2 = center + axes.col(1) * sqrt(evalues[1]) * scale_multiplier * 1.2f;
  glVertex3f(center[0], center[1], center[2]);
  glVertex3f(p2[0], p2[1], p2[2]);

  glColor3f(0.0f, 0.0f, 1.0f);
  EVec3f p3 = center + axes.col(0) * sqrt(evalues[0]) * scale_multiplier * 1.5f;
  glVertex3f(center[0], center[1], center[2]);
  glVertex3f(p3[0], p3[1], p3[2]);

  glEnd();

  glPopAttrib();
}

} // namespace

void ModeMdlFitMuscleModel::DrawPCAAxes()
{
  if (m_ct_landmarks.empty() || m_original_landmarks.empty()) return;

  const LandmarkPcaResult ct_pca = ComputeLandmarkPca(m_ct_landmarks);
  const LandmarkPcaResult model_pca = ComputeLandmarkPca(m_original_landmarks);

  EVec3f ct_center = ct_pca.centroid;
  EVec3f model_center = model_pca.centroid;

  DrawSinglePCAAxis(ct_center, ct_pca.axes, ct_pca.eigenvalues, 2.0f);

  DrawSinglePCAAxis(model_center, model_pca.axes, model_pca.eigenvalues, 2.0f);
}

//

void ModeMdlFitMuscleModel::ModelReset()
{
  m_imported_attachments.clear();
  m_missing_connection_count = 0;
  m_attachment_template_root.clear();
  m_bone_rbf_samples.clear();
  m_registered_bone_vertices.clear();
  m_imported_objs.clear();
  for (TMesh* model : m_original_models)
  {
    if (model != nullptr)
    {
      delete model;
      model = nullptr;
    }
  }
  
  for (TMesh* model : m_deformed_models)
  {
    if (model != nullptr)
    {
      delete model;
      model = nullptr;
    }
  }

  m_model_visibility_map.clear();
  m_model_colors.clear();
  m_model_names.clear();
  m_original_to_deformed.clear();
  m_original_models.clear();
  m_deformed_models.clear();
}


namespace
{
static void GenIsoSurfaceHalf(const EVec3i reso, const EVec3f pitch, const short* volume, const int isovalue, TTriangleSoup& mesh)
{
  const int W = reso[0], H = reso[1], D = reso[2];
  const int hW = W / 2, hH = H / 2, hD = D / 2;
  EVec3i rh(hW, hH, hD);
  EVec3f ph(pitch[0] * 2, pitch[1] * 2, pitch[2] * 2);

  short* vh = new short[hW * hH * hD];
  for (int z = 0; z < hD; ++z)
  {
    for (int y = 0; y < hH; ++y)
    {
      for (int x = 0; x < hW; ++x)
      {
        const int xx = 2 * x, yy = 2 * y, zz = 2 * z;
        long sum = 0;

        for (int dz = 0; dz < 2; ++dz)
          for (int dy = 0; dy < 2; ++dy)
            for (int dx = 0; dx < 2; ++dx)
              sum += volume[(zz + dz) * W * H +(yy + dy) * W + (xx + dx)];

        vh[z * hW * hH + y * hW + x] = static_cast<short>(sum / 8);
      }
    }
  }
  MarchingCubesPolygonSoup(rh, ph, vh, isovalue, 0, 0, mesh);

  delete[] vh;
}


} // namespace

void ModeMdlFitMuscleModel::GenIsoSurface(const int isovalue, bool full_resolution)
{
  m_registered_bone_vertices.clear();
  m_iso_volume_revision = ImageCore::GetInst()->GetVolumeRevision();
  m_iso_threshold = isovalue;


  const EVec3i reso = ImageCore::GetInst()->GetResolution();
  const EVec3f pitch = ImageCore::GetInst()->GetPitch();
  const bool use_half_resolution = !full_resolution && reso[0] % 2 == 0 && reso[1] % 2 == 0 && reso[2] % 2 == 0;

  short* volume = ImageCore::GetInst()->m_vol_orig;

  if (use_half_resolution)
    GenIsoSurfaceHalf(reso, pitch, volume, isovalue, m_isosurface);
  else
    MarchingCubesPolygonSoup(reso, pitch, volume, isovalue, 0, 0, m_isosurface);
  
}


bool ModeMdlFitMuscleModel::PickIsoSurface(const EVec3f& ray_pos, const EVec3f& ray_dir, EVec3f& pos)
{
  EVec3f p;
  bool pick = m_isosurface.PickByRay(ray_pos, ray_dir, p);

  pos = p;
  return pick;
}

bool ModeMdlFitMuscleModel::PickObjModels(const EVec3f& ray_pos, const EVec3f& ray_dir, EVec3f& pos)
{
  bool is_hit = false;
  float min_dist = std::numeric_limits<float>::max();
  EVec3f closest_pos;

  for (TMesh* model : m_original_models)
  {
    if (!m_model_visibility_map[model]) continue;

    EVec3f hit_pos;
    if (model->PickByRay(ray_pos, ray_dir, hit_pos))
    {
      EVec3f diff = hit_pos - ray_pos;
      float dist = diff.norm();

      if (dist < min_dist)
      {
        min_dist = dist;
        closest_pos = hit_pos;
        is_hit = true;
      }
    }
  }
  if (is_hit)
    pos = closest_pos;
  return is_hit;
}

// ImportLandmarks
namespace
{
static void ImportLandmarks(const std::string& fname, std::vector<EVec3f>& lmks)
{
  std::ifstream ifs(fname);
  if (ifs.fail())
  {
    std::cout << "error when opening " << "\n";
    return;
  }

  lmks.clear();

  int num_lmk;

  std::string str;

  ifs >> str >> num_lmk;
  lmks.resize(num_lmk);
  for (int i = 0; i < lmks.size(); i++)
    ReadFromFstream(ifs, lmks[i]);

  ifs.close();
}

} // namespace

void ModeMdlFitMuscleModel::ImportCTLandmarks(const std::string& fname)
{
  ImportLandmarks(fname, m_ct_landmarks);
  RedrawScene();
}

void ModeMdlFitMuscleModel::ImportModelLandmarks(const std::string& fname)
{
  ImportLandmarks(fname, m_original_landmarks);
  RedrawScene();
}

// ExportLandmarks
namespace
{
static void ExportLandmarks(const std::string& fname, const std::vector<EVec3f>& lmks)
{
  std::ofstream ofs(fname.c_str());
  if (!ofs.is_open())
  {
    std::cout << "error when opening " << fname << "\n";
    return;
  }
  ofs << "LandMarks " << (int)lmks.size() << "\n";
  for (int i = 0; i < lmks.size(); i++)
    WriteToFstream(ofs, lmks[i]);

  ofs.close();
}

} // namespace

void ModeMdlFitMuscleModel::ExportCTLandmarks(const std::string& fname)
{
  ExportLandmarks(fname, m_ct_landmarks);
}

void ModeMdlFitMuscleModel::ExportModelLandmarks(const std::string& fname)
{
  ExportLandmarks(fname, m_original_landmarks);
}
//

TMesh* ModeMdlFitMuscleModel::ImportObjFile(const std::string& fname, const std::wstring& model_name,
  const std::wstring& import_root)
{
  TMesh* newMesh = new TMesh(fname.c_str());
  if (newMesh->m_vSize > 0) {
    m_original_models.push_back(newMesh);
    m_model_visibility_map[newMesh] = true;
    auto& record = m_imported_objs[newMesh];
    record.name = model_name;
    record.root = import_root;
    record.path = fname;
    m_registered_bone_vertices.clear();
    m_bone_rbf_samples.clear();

    if (!m_import_models_as_white)
      m_model_colors.emplace(newMesh, FindTemplateModelRgb(model_name));

    return newMesh; 
  }
  else
  {
    delete newMesh;
    return nullptr; 
  }
}

bool ModeMdlFitMuscleModel::IsModelVisible(TMesh* mesh) const
{
  if (m_model_visibility_map.find(mesh) != m_model_visibility_map.end())
  {
    return m_model_visibility_map.find(mesh)->second;
  }
  return true;
}

namespace
{
static float EvaluateCubicRbfKernel(const  float r)
{
  if (r < 1e-6f)
    return 0.0f;
  return r * r * r;
}

struct RbfCoefficients
{
  EMatXf radial_weights;
  EMatXf affine_coefficients;
};

static RbfCoefficients ComputeRbfCoefficients(
  const std::vector<EVec3f>& src_lmks, const std::vector<EVec3f>& dst_lmks)
{
  size_t num_lmk = src_lmks.size();
  std::vector<EVec3f> dist;
  for (int i = 0; i < num_lmk; ++i)
    dist.push_back(dst_lmks[i] - src_lmks[i]);

  // RBF行列
  EMatXf K(num_lmk, num_lmk);
  for (size_t i = 0; i < num_lmk; ++i)
  {
    for (size_t j = 0; j < num_lmk; ++j)
    {
      float r = (src_lmks[i] - src_lmks[j]).norm();
      K(i, j) = EvaluateCubicRbfKernel(r);
    }
  }

  // アフィン項
  EMatXf P(num_lmk, 4);
  for (size_t i = 0; i < num_lmk; ++i)
  {
    P(i, 0) = 1.0f;
    P(i, 1) = src_lmks[i].x();
    P(i, 2) = src_lmks[i].y();
    P(i, 3) = src_lmks[i].z();
  }


  EMatXf L(num_lmk + 4, num_lmk + 4);
  L.setZero();
  L.block(0, 0, num_lmk, num_lmk) = K;
  L.block(0, num_lmk, num_lmk, 4) = P;
  L.block(num_lmk, 0, 4, num_lmk) = P.transpose();

  EMatXf Y(num_lmk + 4, 3);
  Y.setZero();

  for (size_t i = 0; i < num_lmk; ++i)
  {
    Y(i, 0) = dist[i].x();
    Y(i, 1) = dist[i].y();
    Y(i, 2) = dist[i].z();
  }

  EMatXf coeff = L.colPivHouseholderQr().solve(Y);
  RbfCoefficients result;
  result.radial_weights = coeff.topRows(num_lmk);
  result.affine_coefficients = coeff.bottomRows(4);
  return result;
}

static EVec3f EvaluateRbfDisplacement(
  const EVec3f& p, const std::vector<EVec3f>& src_lmks, const RbfCoefficients& coefficients)
{
  EVec3f displacement(0.0f, 0.0f, 0.0f);

  for (size_t i = 0; i < src_lmks.size(); ++i)
  {
    float r = (p - src_lmks[i]).norm();
    float phi = EvaluateCubicRbfKernel(r);

    displacement += coefficients.radial_weights.row(i).transpose() * phi;
  }

  //
  EVec4f p_affine;
  p_affine << 1.0f, p.x(), p.y(), p.z();

  displacement += coefficients.affine_coefficients.transpose() * p_affine;
  //
  return displacement;
}

static void ApplyRbfToMesh(TMesh& mesh, const std::vector<EVec3f>& landmarks, const RbfCoefficients& coefficients)
{

  for (int v = 0; v < mesh.m_vSize; ++v)
  {
    EVec3f p = mesh.m_vVerts[v];

    EVec3f displacement = EvaluateRbfDisplacement(p, landmarks, coefficients);
    mesh.m_vVerts[v] = p + displacement;
  }

  mesh.UpdateNormal();
}

static std::vector<EVec3f> DeformLandmarksByRbf(
  const std::vector<EVec3f>& landmarks, const RbfCoefficients& coefficients)
{
  std::vector<EVec3f> deformed;
  for (const EVec3f& landmark : landmarks)
  {
    const EVec3f displacement = EvaluateRbfDisplacement(landmark, landmarks, coefficients);
    deformed.push_back(landmark + displacement);
  }
  return deformed;
}

} // namespace

void ModeMdlFitMuscleModel::RebuildDeformedModels(const std::vector<TMesh*>& originals)
{
  std::vector<std::unique_ptr<TMesh>> copies;
  copies.reserve(originals.size());
  for (const TMesh* model : originals)
  {
    auto copy = std::make_unique<TMesh>();
    copy->Set(*model);
    copies.push_back(std::move(copy));
  }
  InstallDeformedModels(originals, copies);
}

void ModeMdlFitMuscleModel::InstallDeformedModels(const std::vector<TMesh*>& originals,
  std::vector<std::unique_ptr<TMesh>>& copies)
{
  // Allocate replacement metadata before releasing the previous result.
  std::vector<TMesh*> models;
  std::map<TMesh*, TMesh*> pairs;
  auto colors = m_model_colors;
  models.reserve(copies.size());
  for (auto* old : m_deformed_models) colors.erase(old);
  for (size_t i = 0; i < copies.size(); ++i)
  {
    auto* model = copies[i].get();
    models.push_back(model);
    pairs.emplace(originals[i], model);
    const auto color = m_model_colors.find(originals[i]);
    if (color != m_model_colors.end()) colors.emplace(model, color->second);
  }

  m_deformed_models.swap(models);
  m_original_to_deformed.swap(pairs);
  m_model_colors.swap(colors);
  for (auto& copy : copies) copy.release();
  copies.clear();
  for (auto* old : models)
  {
    m_model_visibility_map.erase(old);
    m_model_names.erase(old);
    delete old;
  }
}

void ModeMdlFitMuscleModel::FitModelsByRbf()
{
  if (m_original_landmarks.size() != m_ct_landmarks.size())
    return;
  const RbfCoefficients coefficients = ComputeRbfCoefficients(m_original_landmarks, m_ct_landmarks);
  RebuildDeformedModels(m_original_models);
  for (TMesh* model : m_deformed_models)
    ApplyRbfToMesh(*model, m_original_landmarks, coefficients);
  m_deformed_landmarks = DeformLandmarksByRbf(m_original_landmarks, coefficients);
  m_show_deformed_landmarks = true;
  RedrawScene();
}


// getter


TMesh* ModeMdlFitMuscleModel::GetDeformedPair(TMesh* original) const
{
  auto it = m_original_to_deformed.find(original);

  if (it == m_original_to_deformed.end())
    return nullptr;

  return it->second;
}

//


// setter
void ModeMdlFitMuscleModel::SetModelVisibility(TMesh* mesh, const bool isVisible)
{
  m_model_visibility_map[mesh] = isVisible;
}


void ModeMdlFitMuscleModel::SetTransparentFlg(const bool transparent_flg)
{
  m_isosurface_transparent = transparent_flg;
}


void ModeMdlFitMuscleModel::SetIsoDrawFlg(const bool iso_draw_flg)
{
  m_show_isosurface = iso_draw_flg;
}


void ModeMdlFitMuscleModel::SetModelColorFlg(const bool model_white_flg)
{
  m_import_models_as_white = model_white_flg;
}

void ModeMdlFitMuscleModel::SetModelTransFlg(const bool model_trans_flg)
{
  m_models_transparent = model_trans_flg;
}


//


void ModeMdlFitMuscleModel::RegisterModelName(TMesh* mesh, const std::string& name)
{
  if (mesh == nullptr)
    return;

  m_model_names[mesh] = name;
}

std::string ModeMdlFitMuscleModel::GetModelName(TMesh* mesh) const
{
  if (mesh == nullptr)
    return "<null>";
  auto it = m_model_names.find(mesh);
  if (it == m_model_names.end())
    return "<unknown>";

  return it->second;
}


namespace
{
struct TriangleAabbTree
{
  std::vector<EVec3f> centers, node_min, node_max;
  std::vector<int> order, left, right;
  int root = -1;
};
struct SurfacePointResult
{
  EVec3f point;
  float distance_sq;
  int triangle_id = -1;
};

static void GetTriangleBounds(const TTriangle& tri, EVec3f& bmin, EVec3f& bmax)
{
  bmin = tri.m_verts[0];
  bmax = tri.m_verts[0];

  for (int i = 1; i < 3; ++i)
  {
    for (int axis = 0; axis < 3; ++axis)
    {
      bmin[axis] = std::min(bmin[axis], tri.m_verts[i][axis]);
      bmax[axis] = std::max(bmax[axis], tri.m_verts[i][axis]);
    }
  }
}

static float PointAABBDistSq(const EVec3f& p, const EVec3f& bmin, const EVec3f& bmax)
{
  float dist_sq = 0.0f;
  for (int axis = 0; axis < 3; ++axis)
  {
    float diff = 0.0f;
    if (p[axis] < bmin[axis])
      diff = bmin[axis] - p[axis];
    else if (p[axis] > bmax[axis])
      diff = p[axis] - bmax[axis];

    dist_sq += diff * diff;
  }
  return dist_sq;
}

static EVec3f ClosestPointOnSegment(const EVec3f& p, const EVec3f& a, const EVec3f& b)
{
  const EVec3f ab = b - a;
  const float length_sq = ab.squaredNorm();

  if (length_sq < 1e-20f)
    return a;

  float t = (p - a).dot(ab) / length_sq;
  t = std::max(0.0f, std::min(1.0f, t));

  return a + t * ab;
}

static EVec3f ClosestPointOnTriangle(const EVec3f& p, const EVec3f& a, const EVec3f& b, const EVec3f& c)
{
  const EVec3f ab = b - a;
  const EVec3f ac = c - a;

  if (ab.cross(ac).squaredNorm() < 1e-20f)
  {
    const EVec3f q0 = ClosestPointOnSegment(p, a, b);
    const EVec3f q1 = ClosestPointOnSegment(p, b, c);
    const EVec3f q2 = ClosestPointOnSegment(p, c, a);

    const float d0 = (p - q0).squaredNorm();
    const float d1 = (p - q1).squaredNorm();
    const float d2 = (p - q2).squaredNorm();

    if (d0 <= d1 && d0 <= d2) return q0;
    if (d1 <= d2) return q1;
    return q2;
  
  }
  const EVec3f ap = p - a;
  const float d1 = ab.dot(ap);
  const float d2 = ac.dot(ap);

  if (d1 <= 0.0f && d2 <= 0.0f)
    return a;

  const EVec3f bp = p - b;
  const float d3 = ab.dot(bp);
  const float d4 = ac.dot(bp);

  if (d3 >= 0.0f && d4 <= d3)
    return b;

  const float vc = d1 * d4 - d3 * d2;
  if (vc <= 0.0f && d1 >= 0.0f && d3 <= 0.0f)
  {
    const float v = d1 / (d1 - d3);
    return a + v * ab;
  }

  const EVec3f cp = p - c;
  const float d5 = ab.dot(cp);
  const float d6 = ac.dot(cp);

  if (d6 >= 0.0f && d5 <= d6)
    return c;

  const float vb = d5 * d2 - d1 * d6;

  if (vb <= 0.0f && d2 >= 0.0f && d6 <= 0.0f)
  {
    const float w = d2 / (d2 - d6);
    return a + w * ac;
  }

  const float va = d3 * d6 - d5 * d4;

  if (va <= 0.0f && (d4 - d3) >= 0.0f && (d5 - d6) >= 0.0f)
  {
    const float w = (d4 - d3) / ((d4 - d3) + (d5 - d6));
    return b + w * (c - b);
  }

  const float denom = 1.0f / (va + vb + vc);
  const float v = vb * denom;
  const float w = vc * denom;

  return a + v * ab + w * ac;
}

static int BuildTriangleAABBTreeRecursive(
  const TTriangleSoup& mesh,
  const std::vector<EVec3f>& centers,
  std::vector<int>& order,
  std::vector<int>& left,
  std::vector<int>& right,
  std::vector<EVec3f>& node_min,
  std::vector<EVec3f>& node_max,
  int begin,
  int end,
  int depth)
{
  if (begin >= end)
    return -1;

  const int axis = depth % 3;
  const int mid = begin + (end - begin) / 2;

  std::nth_element(
    order.begin() + begin,
    order.begin() + mid,
    order.begin() + end,
    [&centers, axis](int a, int b)
    {
      return centers[a][axis] < centers[b][axis];
    });

  const int node = mid;
  const int tri_id = order[node];

  GetTriangleBounds(mesh.m_triangles[tri_id], node_min[node], node_max[node]);
  left[node] = BuildTriangleAABBTreeRecursive(mesh, centers, order, left, right, node_min, node_max, begin, mid, depth + 1);
  right[node] = BuildTriangleAABBTreeRecursive(mesh, centers, order, left, right, node_min, node_max, mid + 1, end, depth + 1);

  for (int side = 0; side < 2; ++side)
  {
    const int child = (side == 0) ? left[node] : right[node];
    if (child < 0)
      continue;

    for (int axis_idx = 0; axis_idx < 3; ++axis_idx)
    {
      node_min[node][axis_idx] = std::min(node_min[node][axis_idx], node_min[child][axis_idx]);
      node_max[node][axis_idx] = std::max(node_max[node][axis_idx], node_max[child][axis_idx]);
    }
  }
  return node;
}

static bool BuildTriangleAabbTree(const TTriangleSoup& mesh, TriangleAabbTree& tree)
{
  auto& centers = tree.centers;
  auto& order = tree.order;
  auto& left = tree.left;
  auto& right = tree.right;
  auto& node_min = tree.node_min;
  auto& node_max = tree.node_max;
  int& root = tree.root;
  root = -1;

  if (mesh.m_triangles == nullptr || mesh.m_num_triangles <= 0)
    return false;

  const int n = mesh.m_num_triangles;
  centers.resize(n);
  order.resize(n);
  left.assign(n, -1);
  right.assign(n, -1);
  node_min.resize(n);
  node_max.resize(n);

  for (int i = 0; i < n; ++i)
  {
    order[i] = i;

    centers[i] = (
      mesh.m_triangles[i].m_verts[0] +
      mesh.m_triangles[i].m_verts[1] +
      mesh.m_triangles[i].m_verts[2]) / 3.0f;
  }
  root = BuildTriangleAABBTreeRecursive(mesh, centers, order, left, right, node_min, node_max, 0, n, 0);

  return root >= 0;
}

static void SearchClosestPointOnTriangleAABBTreeRecursive(
  const TTriangleSoup& mesh,
  const EVec3f& p,
  const std::vector<int>& order,
  const std::vector<int>& left,
  const std::vector<int>& right,
  const std::vector<EVec3f>& node_min,
  const std::vector<EVec3f>& node_max,
  int node,
  EVec3f& closest_point,
  float& best_dist_sq, int& closest_triangle_id)
{
  if (node < 0)
    return;

  const float box_dist_sq = PointAABBDistSq(p, node_min[node], node_max[node]);
  if (box_dist_sq >= best_dist_sq)
    return;

  const int tri_id = order[node];
  const TTriangle& tri = mesh.m_triangles[tri_id];

  const EVec3f q = ClosestPointOnTriangle(p, tri.m_verts[0], tri.m_verts[1], tri.m_verts[2]);
  const float dist_sq = (p - q).squaredNorm();

  if (dist_sq < best_dist_sq)
  {
    best_dist_sq = dist_sq;
    closest_point = q;
    closest_triangle_id = tri_id;
  }
  const int left_child = left[node];
  const int right_child = right[node];

  float left_dist_sq = std::numeric_limits<float>::max();
  float right_dist_sq = std::numeric_limits<float>::max();

  if (left_child >= 0)
    left_dist_sq = PointAABBDistSq(p, node_min[left_child], node_max[left_child]);

  if (right_child >= 0)
    right_dist_sq = PointAABBDistSq(p, node_min[right_child], node_max[right_child]);

  if (left_dist_sq <= right_dist_sq)
  {
    SearchClosestPointOnTriangleAABBTreeRecursive(
      mesh, p, order, left, right, node_min, node_max, left_child, closest_point, best_dist_sq, closest_triangle_id);
    SearchClosestPointOnTriangleAABBTreeRecursive(
      mesh, p, order, left, right, node_min, node_max, right_child, closest_point, best_dist_sq, closest_triangle_id);
  }
  else
  {
    SearchClosestPointOnTriangleAABBTreeRecursive(
      mesh, p, order, left, right, node_min, node_max, right_child, closest_point, best_dist_sq, closest_triangle_id);
    SearchClosestPointOnTriangleAABBTreeRecursive(
      mesh, p, order, left, right, node_min, node_max, left_child, closest_point, best_dist_sq, closest_triangle_id);
  }
}

static bool FindCtSurfacePoint(
  const TTriangleSoup& mesh, const TriangleAabbTree& tree,
  const EVec3f& p, SurfacePointResult& result)
{
  if (tree.root < 0 || mesh.m_triangles == nullptr || mesh.m_num_triangles <= 0)
    return false;

  result.distance_sq = std::numeric_limits<float>::max();
  result.triangle_id = -1;

  SearchClosestPointOnTriangleAABBTreeRecursive(
    mesh, p, tree.order, tree.left, tree.right, tree.node_min, tree.node_max, tree.root,
    result.point, result.distance_sq, result.triangle_id);
  return result.distance_sq < std::numeric_limits<float>::max();
}

} // namespace

void ModeMdlFitMuscleModel::AlignGroundTruthByPca()
{
  PcaAlignmentResult alignment;
  if (!ComputePcaAlignment(m_ct_landmarks, m_original_landmarks, false, alignment)) return;
  m_registered_bone_vertices.clear();

  for (TMesh* model : m_original_models)
  {
    model->Rotate(alignment.rotation);
    model->Translate(alignment.translation);
    UpdateImportedObjPose(model, alignment.rotation, alignment.translation, 0);
  }

  for (EVec3f& lmk : m_original_landmarks)
    lmk = alignment.rotation * lmk + alignment.translation;

  std::cout << "[GT PCA] Landmark RMS: " << alignment.landmark_rms
    << " mm | Scale: 1 | Rotation det: " << alignment.rotation.determinant() << "\n";
}


namespace
{
struct IcpParameters
{
  int max_iterations = 50;
  float max_correspondence_distance = 10.0f;
  float trim_ratio = 1.0f;
  float translation_tolerance = 0.001f;
  float rotation_tolerance = 1.0e-5f;
};
struct IcpCorrespondence
{
  EVec3f source, target;
  float dist_sq;
};
struct RigidTransform
{
  EMat3f rotation = EMat3f::Identity();
  EVec3f translation = EVec3f::Zero();
};

static std::vector<IcpCorrespondence> FindIcpCorrespondences(
  const std::vector<EVec3f>& source_points, const TTriangleSoup& surface,
  const TriangleAabbTree& tree, float max_correspondence_distance)
{
  std::vector<IcpCorrespondence> pairs;
  pairs.reserve(source_points.size());

  const float max_dist_sq =
    max_correspondence_distance *
    max_correspondence_distance;

  for (const EVec3f& p : source_points)
  {
    SurfacePointResult nearest;
    if (!FindCtSurfacePoint(surface, tree, p, nearest))
      continue;
    const EVec3f& q = nearest.point;
    const float dist_sq = nearest.distance_sq;

    if (dist_sq > max_dist_sq)
      continue;

    pairs.push_back({ p, q, dist_sq });
  }

  return pairs;
}

static size_t SelectIcpCorrespondences(std::vector<IcpCorrespondence>& pairs, float trim_ratio)
{
  const size_t keep_count = std::min(
    pairs.size(),
    std::max(
      size_t(20),
      static_cast<size_t>(
        pairs.size() * trim_ratio)));

  if (keep_count < pairs.size())
  {
    std::nth_element(
      pairs.begin(),
      pairs.begin() + keep_count,
      pairs.end(),
      [](const IcpCorrespondence& a,
        const IcpCorrespondence& b)
      {
        return a.dist_sq < b.dist_sq;
      });
  }


  return keep_count;
}

static RigidTransform EstimateRigidTransformFromPairs(
  const std::vector<IcpCorrespondence>& pairs, size_t keep_count)
{
  EVec3d source_center = EVec3d::Zero();
  EVec3d target_center = EVec3d::Zero();

  for (size_t i = 0; i < keep_count; ++i)
  {
    source_center += pairs[i].source.cast<double>();
    target_center += pairs[i].target.cast<double>();
  }

  source_center /= static_cast<double>(keep_count);
  target_center /= static_cast<double>(keep_count);


  EMat3d H = EMat3d::Zero();

  for (size_t i = 0; i < keep_count; ++i)
  {
    const EVec3d p =
      pairs[i].source.cast<double>() -
      source_center;

    const EVec3d q =
      pairs[i].target.cast<double>() -
      target_center;

    H.noalias() += p * q.transpose();
  }

  Eigen::JacobiSVD<EMat3d> svd(
    H,
    Eigen::ComputeFullU |
    Eigen::ComputeFullV);

  const EMat3d U = svd.matrixU();
  const EMat3d V = svd.matrixV();

  EMat3d D = EMat3d::Identity();

  // 鏡映を防ぐ
  if ((V * U.transpose()).determinant() < 0.0)
  {
    D(2, 2) = -1.0;
  }

  const EMat3d R_double =
    V * D * U.transpose();

  const EVec3d t_double =
    target_center -
    R_double * source_center;

  const EMat3f R = R_double.cast<float>();
  const EVec3f t = t_double.cast<float>();

  RigidTransform transform;
  transform.rotation = R;
  transform.translation = t;
  return transform;
}

static double ComputeIcpResidual(
  const std::vector<IcpCorrespondence>& pairs, size_t keep_count, const RigidTransform& step)
{
  const EMat3f& R = step.rotation;
  const EVec3f& t = step.translation;
  double error_sq_sum = 0.0;

  for (size_t i = 0; i < keep_count; ++i)
  {
    const EVec3f moved =
      R * pairs[i].source + t;

    error_sq_sum +=
      (moved - pairs[i].target).squaredNorm();
  }

  const double rms =
    std::sqrt(error_sq_sum / keep_count);


  return rms;
}

static void LogIcpIteration(int iter, size_t keep_count, double rms, const EVec3f& t)
{
  std::cout
    << "[GT ICP] Iteration " << iter + 1
    << " | Pairs: " << keep_count
    << " | RMS: " << rms << " mm"
    << " | Translation step: " << t.norm()
    << " mm\n";


}

static std::vector<EVec3f> SampleIcpPoints(const std::vector<EVec3f>& points, size_t sample_limit)
{
  const size_t sample_count = std::min(points.size(), sample_limit);
  std::vector<EVec3f> samples(points.begin(), points.begin() + sample_count);
  if (sample_count == 0 || sample_count == points.size())
    return samples;

  // Fixed-seed reservoir sampling selects distinct vertex indices for a reproducible ICP input.
  std::mt19937 generator(0);
  for (size_t i = sample_count; i < points.size(); ++i)
  {
    std::uniform_int_distribution<size_t> distribution(0, i);
    const size_t selected = distribution(generator);
    if (selected < sample_count)
      samples[selected] = points[i];
  }
  return samples;
}

static bool RunRigidIcp(
  std::vector<EVec3f>& source_points, int bone_count, const TTriangleSoup& surface,
  const TriangleAabbTree& tree, const IcpParameters& parameters, RigidTransform& transform)
{
  EMat3f& total_R = transform.rotation;
  EVec3f& total_t = transform.translation;

  bool updated = false;

  std::cout
    << "\n[GT ICP] Start\n"
    << "Bones: " << bone_count << "\n"
    << "Sample points: " << source_points.size() << "\n";

  for (int iter = 0; iter < parameters.max_iterations; ++iter)
  {
    

    std::vector<IcpCorrespondence> pairs = FindIcpCorrespondences(
      source_points, surface, tree, parameters.max_correspondence_distance);

    if (pairs.size() < 20)
    {
      std::cout
        << "[ICP] Too few correspondences\n";
      break;
    }


    const size_t keep_count = SelectIcpCorrespondences(pairs, parameters.trim_ratio);
    const RigidTransform step = EstimateRigidTransformFromPairs(pairs, keep_count);
    const EMat3f& R = step.rotation;
    const EVec3f& t = step.translation;

    if (!R.allFinite() || !t.allFinite())
    {
      std::cout << "[ICP] Invalid transformation\n";
      break;
    }


    const double rms = ComputeIcpResidual(pairs, keep_count, step);

    for (EVec3f& p : source_points)
    {
      p = R * p + t;
    }

    total_t = R * total_t + t;
    total_R = R * total_R;

    updated = true;

    LogIcpIteration(iter, keep_count, rms, t);

    const float rotation_change =
      (R - EMat3f::Identity()).norm();

    if (t.norm() < parameters.translation_tolerance &&
      rotation_change < parameters.rotation_tolerance)
    {
      std::cout << "[GT ICP] Converged\n";
      break;
    }
  }

  return updated;
}

} // namespace

std::vector<EVec3f> ModeMdlFitMuscleModel::CollectVisibleModelVertices(int& bone_count) const
{
  std::vector<EVec3f> source_points;

  bone_count = 0;

  for (TMesh* model : m_original_models)
  {
    if (model == nullptr ||
      model->m_vVerts == nullptr ||
      model->m_vSize <= 0)
    {
      continue;
    }

    // 現在の実装に合わせて表示中のモデルを骨とする
    if (!IsModelVisible(model))
      continue;

    bone_count++;

    // Collect visible bone vertices before selecting the ICP sample.
    for (int i = 0; i < model->m_vSize; ++i)
    {
      source_points.push_back(model->m_vVerts[i]);
    }
  }

  return source_points;
}

void ModeMdlFitMuscleModel::AlignGroundTruthByIcp()
{
  const IcpParameters parameters;
  int bone_count = 0;
  std::vector<EVec3f> source_points = CollectVisibleModelVertices(bone_count);
  constexpr size_t icp_sample_limit = 2000000;
  const size_t total_vertices = source_points.size();
  source_points = SampleIcpPoints(source_points, icp_sample_limit);
  std::cout << "[GT ICP] Input vertices: " << total_vertices
    << " | Sampled vertices: " << source_points.size() << " | Limit: " << icp_sample_limit << "\n";
  if (source_points.size() < 3)
  {
    std::cout << "[ICP] Not enough bone points\n";
    return;
  }

  TriangleAabbTree tree;

  if (!BuildTriangleAabbTree(m_isosurface, tree))
  {
    std::cout << "[ICP] CT surface is unavailable\n";
    return;
  }
  RigidTransform transform;
  if (!RunRigidIcp(source_points, bone_count, m_isosurface, tree, parameters, transform))
  {
    std::cout << "[GT ICP] No transformation applied\n";
    return;
  }

  m_registered_bone_vertices.clear();

  for (TMesh* model : m_original_models)
  {
    if (model == nullptr)
      continue;

    model->Rotate(transform.rotation);
    model->Translate(transform.translation);
    model->UpdateNormal();
    UpdateImportedObjPose(model, transform.rotation, transform.translation, 0);
  }

  // ランドマークも更新
  for (EVec3f& p : m_original_landmarks)
  {
    p = transform.rotation * p + transform.translation;
  }

  std::cout
    << "\n[GT ICP] Finished\n"
    << "Rotation:\n"
    << transform.rotation << "\n"
    << "Translation: "
    << transform.translation.transpose() << " mm\n";

  RedrawScene();
}

namespace
{
using MeshEdge = std::pair<int, int>;
// Edit registration settings here. The number of stages is the size of stiffness_stages.
struct BoneRegistrationParameters
{
  double control_percentage;
  int minimum_control_points = 20000;
  int iterations_per_stage = 8;
  std::vector<float> stiffness_stages = {12.0f, 4.0f, 1.5f};
};

struct AttachmentBoneRegistration
{
  TTriangleSoup template_surface, ct_surface;
  TriangleAabbTree template_tree, ct_tree;
  std::vector<EVec3f> registered_vertices;
  bool uses_bone_iso = true;
};

constexpr float bone_search_distance = 8.0f;
constexpr float bone_ambiguity_margin = 0.75f;
using AttachmentClock = std::chrono::steady_clock;

static double AttachmentElapsedMs(AttachmentClock::time_point start)
{
  return std::chrono::duration<double, std::milli>(AttachmentClock::now() - start).count();
}

static void CopyBoneSurface(const TMesh& mesh, TTriangleSoup& surface)
{
  surface.Allocate(mesh.m_pSize);
  for (int f = 0; f < mesh.m_pSize; ++f)
    for (int k = 0; k < 3; ++k)
      surface.m_triangles[f].m_verts[k] = mesh.m_vVerts[mesh.m_pPolys[f].idx[k]];
}

static std::vector<MeshEdge> CollectUniqueMeshEdges(const TMesh& mesh)
{
  std::vector<MeshEdge> edges;
  edges.reserve(static_cast<size_t>(mesh.m_pSize) * 3);
  for (int f = 0; f < mesh.m_pSize; ++f)
    for (int k = 0; k < 3; ++k)
    {
      const int a = mesh.m_pPolys[f].idx[k];
      const int b = mesh.m_pPolys[f].idx[(k + 1) % 3];
      if (a != b)
        edges.emplace_back(std::min(a, b), std::max(a, b));
    }
  std::sort(edges.begin(), edges.end());
  edges.erase(std::unique(edges.begin(), edges.end()), edges.end());
  return edges;
}

static void CollectCtSurfacesForBones(const TTriangleSoup& ct,
  std::vector<AttachmentBoneRegistration>& bones)
{
  std::vector<std::vector<int>> assigned_faces(bones.size());
  const float radius_sq = bone_search_distance * bone_search_distance;
  for (int face = 0; face < ct.m_num_triangles; ++face)
  {
    const TTriangle& tri = ct.m_triangles[face];
    if ((tri.m_verts[1] - tri.m_verts[0]).cross(tri.m_verts[2] - tri.m_verts[0]).squaredNorm() <= 1.0e-12f)
      continue;
    const EVec3f center = (tri.m_verts[0] + tri.m_verts[1] + tri.m_verts[2]) / 3.0f;
    float best = std::numeric_limits<float>::infinity(), second = best;
    size_t best_bone = bones.size();
    for (size_t i = 0; i < bones.size(); ++i)
    {
      const auto& bone = bones[i];
      if (!bone.uses_bone_iso) continue;
      const auto& tree = bone.template_tree;
      if (tree.root < 0 || PointAABBDistSq(center, tree.node_min[tree.root], tree.node_max[tree.root]) > radius_sq)
        continue;
      SurfacePointResult match;
      if (!FindCtSurfacePoint(bone.template_surface, tree, center, match) || match.distance_sq > radius_sq)
        continue;
      if (match.distance_sq < best)
      {
        second = best;
        best = match.distance_sq;
        best_bone = i;
      }
      else
        second = std::min(second, match.distance_sq);
    }
    if (best_bone < bones.size() && std::sqrt(second) - std::sqrt(best) > bone_ambiguity_margin)
      assigned_faces[best_bone].push_back(face);
  }
  for (size_t i = 0; i < bones.size(); ++i)
  {
    if (assigned_faces[i].empty())
      continue;
    bones[i].ct_surface.Allocate(static_cast<int>(assigned_faces[i].size()));
    for (size_t j = 0; j < assigned_faces[i].size(); ++j)
      bones[i].ct_surface.m_triangles[j] = ct.m_triangles[assigned_faces[i][j]];
    BuildTriangleAabbTree(bones[i].ct_surface, bones[i].ct_tree);
  }
}

static bool CollectCartilageTarget(const TTriangleSoup& surface, const EVec3f& offset,
  std::vector<AttachmentBoneRegistration>& bones, size_t index)
{
  auto& part = bones[index];
  const auto& tree = part.template_tree;
  if (tree.root < 0) return false;
  std::vector<TTriangle> assigned;
  for (int f = 0; f < surface.m_num_triangles; ++f)
  {
    auto triangle = surface.m_triangles[f];
    for (auto& vertex : triangle.m_verts) vertex += offset;
    if ((triangle.m_verts[1] - triangle.m_verts[0]).cross(triangle.m_verts[2] - triangle.m_verts[0]).squaredNorm() <= 1e-12f)
      continue;
    const EVec3f center = (triangle.m_verts[0] + triangle.m_verts[1] + triangle.m_verts[2]) / 3.0f;
    if (PointAABBDistSq(center, tree.node_min[tree.root], tree.node_max[tree.root]) > 36.0f) continue;
    SurfacePointResult match;
    if (!FindCtSurfacePoint(part.template_surface, tree, center, match) || match.distance_sq > 36.0f)
      continue;
    const float limit = std::sqrt(match.distance_sq) + bone_ambiguity_margin;
    bool isolated = true;
    for (size_t other = 0; other < bones.size(); ++other)
    {
      if (index == other) continue;
      const auto& neighbor = bones[other];
      const auto& neighbor_tree = neighbor.template_tree;
      if (neighbor_tree.root < 0 ||
          PointAABBDistSq(center, neighbor_tree.node_min[neighbor_tree.root], neighbor_tree.node_max[neighbor_tree.root]) > limit * limit)
        continue;
      SurfacePointResult competing;
      if (FindCtSurfacePoint(neighbor.template_surface, neighbor_tree, center, competing) &&
          competing.distance_sq <= limit * limit)
      {
        isolated = false;
        break;
      }
    }
    if (isolated) assigned.push_back(triangle);
  }
  if (assigned.empty()) return false;
  part.ct_surface.Allocate(static_cast<int>(assigned.size()));
  std::copy(assigned.begin(), assigned.end(), part.ct_surface.m_triangles);
  return BuildTriangleAabbTree(part.ct_surface, part.ct_tree);
}

static bool ExtractCartilageTarget(int threshold, std::vector<AttachmentBoneRegistration>& bones, size_t index)
{
  auto& part = bones[index];
  const auto& tree = part.template_tree;
  if (tree.root < 0) return false;
  const auto* image = ImageCore::GetInst();
  const EVec3i resolution = image->GetResolution();
  const EVec3f pitch = image->GetPitch();
  const short* voxels = image->m_vol_orig;
  if (!voxels || (pitch.array() <= 0).any() || !pitch.allFinite()) return false;

  EVec3i begin, end;
  for (int axis = 0; axis < 3; ++axis)
  {
    const float low = (tree.node_min[tree.root][axis] - bone_search_distance) / pitch[axis];
    const float high = (tree.node_max[tree.root][axis] + bone_search_distance) / pitch[axis];
    if (!std::isfinite(low) || !std::isfinite(high) || high < 0 || low >= resolution[axis]) return false;
    begin[axis] = static_cast<int>(std::max(0.0f, std::floor(low)));
    end[axis] = static_cast<int>(std::min(static_cast<float>(resolution[axis]), std::ceil(high) + 1));
  }
  const EVec3i size = end - begin;
  if ((size.array() < 3).any()) return false;
  std::vector<short> crop(static_cast<size_t>(size.x()) * size.y() * size.z());
  for (int z = 0; z < size.z(); ++z)
    for (int y = 0; y < size.y(); ++y)
    {
      const size_t from = (static_cast<size_t>(z + begin.z()) * resolution.y() + y + begin.y())
        * resolution.x() + begin.x();
      const size_t to = (static_cast<size_t>(z) * size.y() + y) * size.x();
      std::copy_n(voxels + from, size.x(), crop.data() + to);
    }
  const EVec3i inner_min = EVec3i::Ones(), inner_max = size - EVec3i::Constant(2);
  TTriangleSoup local;
  MarchingCubesPolygonSoup(size, pitch, crop.data(), static_cast<short>(threshold),
    inner_min.data(), inner_max.data(), local);
  const EVec3f offset = begin.cast<float>().cwiseProduct(pitch);
  return CollectCartilageTarget(local, offset, bones, index);
}


static bool FollowRegisteredSkull(const TMesh& styloid, const TMesh& skull,
  const AttachmentBoneRegistration& fit, const std::vector<EVec3f>& registered_skull,
  std::vector<EVec3f>& output)
{
  output.resize(styloid.m_vSize);
  for (int v = 0; v < styloid.m_vSize; ++v)
  {
    const EVec3f& p = styloid.m_vVerts[v];
    SurfacePointResult match;
    if (!FindCtSurfacePoint(fit.template_surface, fit.template_tree, p, match) || match.distance_sq > 144.0f)
      return false;
    const int* face = skull.m_pPolys[match.triangle_id].idx;
    const EVec3f& a = skull.m_vVerts[face[0]];
    const EVec3f ab = skull.m_vVerts[face[1]] - a, ac = skull.m_vVerts[face[2]] - a;
    const EVec3f normal = ab.cross(ac);
    const float area = normal.squaredNorm();
    if (area <= 0.0f) return false;
    const EVec3f ap = match.point - a;
    const float w1 = ap.cross(ac).dot(normal) / area;
    const float w2 = ab.cross(ap).dot(normal) / area;
    output[v] = p + (1 - w1 - w2) * (registered_skull[face[0]] - a)
      + w1 * (registered_skull[face[1]] - skull.m_vVerts[face[1]])
      + w2 * (registered_skull[face[2]] - skull.m_vVerts[face[2]]);
    if (!output[v].allFinite()) return false;
  }
  return true;
}

struct BoneControlInfluence
{
  int controls[4] = {-1, -1, -1, -1};
  float distances[4] = {FLT_MAX, FLT_MAX, FLT_MAX, FLT_MAX};
  float weights[4] = {0, 0, 0, 0};
};

struct BoneControlDistance
{
  float distance;
  int vertex, control;
  bool operator>(const BoneControlDistance& other) const
  {
    if (distance != other.distance)
      return distance > other.distance;
    if (vertex != other.vertex)
      return vertex > other.vertex;
    return control > other.control;
  }
};

static bool BuildBoneControlGraph(const TMesh& mesh, const std::vector<EVec3f>& positions, int limit,
  std::vector<int>& control_vertices, std::vector<MeshEdge>& edges,
  std::vector<BoneControlInfluence>& influences)
{
  if (mesh.m_vRingVs == nullptr)
    return false;
  const int n = mesh.m_vSize;
  if (limit >= n)
  {
    for (int i = 0; i < n; ++i)
      control_vertices.push_back(i);
    edges = CollectUniqueMeshEdges(mesh);
    return true;
  }

  // At least one control in every mesh component prevents interpolation across separate surfaces.
  std::vector<bool> visited(n, false);
  std::vector<int> pending, candidates;
  for (int seed = 0; seed < n; ++seed)
  {
    if (visited[seed])
      continue;
    control_vertices.push_back(seed);
    visited[seed] = true;
    pending.clear();
    pending.push_back(seed);
    for (size_t cursor = 0; cursor < pending.size(); ++cursor)
      for (int neighbor : mesh.m_vRingVs[pending[cursor]])
        if (!visited[neighbor])
        {
          visited[neighbor] = true;
          pending.push_back(neighbor);
        }
  }
  std::vector<int> control_at_vertex(n, -1);
  for (int vertex : control_vertices)
    control_at_vertex[vertex] = 0;
  for (int i = 0; i < n; ++i)
    if (control_at_vertex[i] < 0)
      candidates.push_back(i);
  std::mt19937 generator(0);
  std::shuffle(candidates.begin(), candidates.end(), generator);
  const size_t target_count = std::min(static_cast<size_t>(n),
    std::max(std::max(size_t(3), static_cast<size_t>(limit)), control_vertices.size()));
  control_vertices.insert(control_vertices.end(), candidates.begin(),
    candidates.begin() + (target_count - control_vertices.size()));
  for (size_t i = 0; i < control_vertices.size(); ++i)
    control_at_vertex[control_vertices[i]] = static_cast<int>(i);

  influences.resize(n);
  std::priority_queue<BoneControlDistance, std::vector<BoneControlDistance>,
    std::greater<BoneControlDistance>> queue;
  auto insert_distance = [&](int vertex, int control, float distance)
  {
    auto& influence = influences[vertex];
    int slot = 3;
    for (int k = 0; k < 4; ++k)
      if (influence.controls[k] == control)
      {
        if (distance >= influence.distances[k])
          return;
        slot = k;
        break;
      }
    if (distance > influence.distances[slot]
      || (distance == influence.distances[slot] && control >= influence.controls[slot]))
      return;
    influence.controls[slot] = control;
    influence.distances[slot] = distance;
    for (int k = slot; k > 0; --k)
    {
      if (influence.distances[k] > influence.distances[k - 1]
        || (influence.distances[k] == influence.distances[k - 1]
          && influence.controls[k] >= influence.controls[k - 1]))
        break;
      std::swap(influence.distances[k], influence.distances[k - 1]);
      std::swap(influence.controls[k], influence.controls[k - 1]);
    }
    queue.push({distance, vertex, control});
  };
  for (size_t i = 0; i < control_vertices.size(); ++i)
    insert_distance(control_vertices[i], static_cast<int>(i), 0.0f);
  while (!queue.empty())
  {
    const auto current = queue.top();
    queue.pop();
    const auto& influence = influences[current.vertex];
    bool active = false;
    for (int k = 0; k < 4; ++k)
      active = active || (influence.controls[k] == current.control
        && influence.distances[k] == current.distance);
    if (!active)
      continue;
    for (int neighbor : mesh.m_vRingVs[current.vertex])
    {
      const float length = std::max(1.0e-6f, (positions[neighbor] - positions[current.vertex]).norm());
      insert_distance(neighbor, current.control, current.distance + length);
    }
  }

  for (int i = 0; i < n; ++i)
  {
    auto& influence = influences[i];
    if (influence.controls[0] < 0)
      return false;
    const int owner = control_at_vertex[i] >= 0 ? control_at_vertex[i] : influence.controls[0];
    for (int neighbor : mesh.m_vRingVs[i])
    {
      if (neighbor <= i)
        continue;
      const int other = control_at_vertex[neighbor] >= 0 ? control_at_vertex[neighbor]
        : influences[neighbor].controls[0];
      if (owner != other)
        edges.emplace_back(std::min(owner, other), std::max(owner, other));
    }
    if (control_at_vertex[i] >= 0 || influence.distances[0] <= 1.0e-6f)
    {
      influence.controls[0] = owner;
      influence.weights[0] = 1.0f;
      continue;
    }
    float sum = 0;
    for (int k = 0; k < 4; ++k)
      if (influence.controls[k] >= 0)
      {
        const float ratio = influence.distances[0] / influence.distances[k];
        influence.weights[k] = ratio * ratio;
        sum += influence.weights[k];
      }
    for (float& weight : influence.weights)
      weight /= sum;
  }
  std::sort(edges.begin(), edges.end());
  edges.erase(std::unique(edges.begin(), edges.end()), edges.end());
  return true;
}

static std::vector<EVec3f> InterpolateBoneControlDisplacements(const std::vector<EVec3f>& rigid,
  const std::vector<BoneControlInfluence>& influences, const EMatXf& displacements)
{
  std::vector<EVec3f> result = rigid;
  for (size_t i = 0; i < rigid.size(); ++i)
  {
    if (influences.empty())
    {
      result[i] += displacements.row(static_cast<int>(i)).transpose();
      continue;
    }
    for (int k = 0; k < 4; ++k)
      if (influences[i].weights[k] > 0)
        result[i] += influences[i].weights[k] * displacements.row(influences[i].controls[k]).transpose();
  }
  return result;
}


static int ResolveBoneControlPointLimit(int vertex_count, const BoneRegistrationParameters& parameters)
{
  if (vertex_count < 0 || parameters.minimum_control_points < 0
    || !std::isfinite(parameters.control_percentage) || parameters.control_percentage <= 0.0
    || parameters.control_percentage > 100.0)
    return -1;
  const double requested = static_cast<double>(vertex_count) * parameters.control_percentage / 100.0;
  // Avoid rounding an integral count up by one due to floating-point error.
  const double tolerance = 8.0 * std::numeric_limits<double>::epsilon() * std::max(1.0, requested);
  const int percentage_count = std::max(vertex_count > 0 ? 1 : 0,
    static_cast<int>(std::ceil(requested - tolerance)));
  return std::min(vertex_count, std::max(parameters.minimum_control_points, percentage_count));
}

static bool FitBoneRigidly(const TMesh& mesh, const AttachmentBoneRegistration& bone,
  std::vector<EVec3f>& rigid)
{
  rigid.assign(mesh.m_vVerts, mesh.m_vVerts + mesh.m_vSize);
  std::vector<EVec3f> samples = SampleIcpPoints(rigid, 5000);
  const size_t minimum_pairs = std::max(size_t(3), samples.size() / 5);
  RigidTransform transform;
  for (int iteration = 0; iteration < 15; ++iteration)
  {
    auto matches = FindIcpCorrespondences(samples, bone.ct_surface, bone.ct_tree, bone_search_distance);
    if (matches.size() < minimum_pairs)
      return false;
    const size_t keep = SelectIcpCorrespondences(matches, 0.85f);
    const RigidTransform step = EstimateRigidTransformFromPairs(matches, keep);
    if (!step.rotation.allFinite() || !step.translation.allFinite())
      return false;
    for (EVec3f& p : samples)
      p = step.rotation * p + step.translation;
    transform.translation = step.rotation * transform.translation + step.translation;
    transform.rotation = step.rotation * transform.rotation;
    if (step.translation.norm() < 0.01f && (step.rotation - EMat3f::Identity()).norm() < 0.001f)
      break;
  }
  if (samples.size() == rigid.size())
    rigid = std::move(samples);
  else
    for (EVec3f& p : rigid)
      p = transform.rotation * p + transform.translation;
  return true;
}

static bool SolveBoneControlDisplacements(const std::vector<EVec3f>& reference,
  const std::vector<MeshEdge>& edges, const AttachmentBoneRegistration& bone,
  const BoneRegistrationParameters& parameters, EMatXf& displacement)
{
  const int count = static_cast<int>(reference.size());
  const size_t minimum_pairs = static_cast<size_t>(std::max(3, count / 5));
  using Matrix = Eigen::SparseMatrix<float>;
  using Triplet = Eigen::Triplet<float>;
  std::vector<Triplet> entries;
  entries.reserve(edges.size() * 4 + count);
  for (const auto& edge : edges)
  {
    entries.emplace_back(edge.first, edge.first, 1.0f);
    entries.emplace_back(edge.second, edge.second, 1.0f);
    entries.emplace_back(edge.first, edge.second, -1.0f);
    entries.emplace_back(edge.second, edge.first, -1.0f);
  }
  Matrix graph(count, count);
  graph.setFromTriplets(entries.begin(), entries.end());
  // All stages share the graph and diagonal pattern, including isolated controls.
  for (int i = 0; i < count; ++i)
    graph.coeffRef(i, i) += 0.0f;
  graph.makeCompressed();
  Eigen::SimplicialLDLT<Matrix> solver;
  solver.analyzePattern(graph);
  std::vector<EVec3f> positions = reference;
  displacement = EMatXf::Zero(count, 3);
  for (size_t stage = 0; stage < parameters.stiffness_stages.size(); ++stage)
  {
    const float stiffness = parameters.stiffness_stages[stage];
    std::cout << "[Bone registration] Stage: " << stage + 1 << "/" << parameters.stiffness_stages.size()
      << " | Stiffness: " << stiffness << std::endl;
    for (int iteration = 0; iteration < parameters.iterations_per_stage; ++iteration)
    {
      Matrix system = stiffness * graph;
      EMatXf rhs = EMatXf::Zero(count, 3);
      size_t match_count = 0;
      for (int i = 0; i < count; ++i)
      {
        system.coeffRef(i, i) += 0.05f;
        SurfacePointResult match;
        if (!FindCtSurfacePoint(bone.ct_surface, bone.ct_tree, positions[i], match)
          || match.distance_sq > 16.0f)
          continue;
        const float weight = 1.0f / (1.0f + match.distance_sq);
        system.coeffRef(i, i) += weight;
        rhs.row(i) = weight * (match.point - reference[i]).transpose();
        ++match_count;
      }
      if (match_count < minimum_pairs)
        return false;
      system.makeCompressed();
      solver.factorize(system);
      if (solver.info() != Eigen::Success)
        return false;
      displacement = solver.solve(rhs);
      if (solver.info() != Eigen::Success || !displacement.allFinite())
        return false;
      float max_step = 0.0f;
      for (int i = 0; i < count; ++i)
      {
        const EVec3f next = reference[i] + displacement.row(i).transpose();
        max_step = std::max(max_step, (next - positions[i]).norm());
        positions[i] = next;
      }
      if (max_step < 0.01f)
        break;
    }
  }
  return true;
}

static bool RegisterBoneToCtSurface(const TMesh& mesh, AttachmentBoneRegistration& bone,
  const BoneRegistrationParameters& parameters)
{
  bone.registered_vertices.clear();
  const int control_limit = ResolveBoneControlPointLimit(mesh.m_vSize, parameters);
  if (bone.ct_tree.root < 0 || mesh.m_vSize < 3 || control_limit < 0
    || parameters.iterations_per_stage < 1 || parameters.stiffness_stages.empty())
    return false;
  for (float stiffness : parameters.stiffness_stages)
    if (!std::isfinite(stiffness) || stiffness <= 0.0f)
      return false;

  std::vector<EVec3f> rigid;
  if (!FitBoneRigidly(mesh, bone, rigid))
    return false;
  std::vector<int> control_vertices;
  std::vector<MeshEdge> edges;
  std::vector<BoneControlInfluence> influences;
  if (!BuildBoneControlGraph(mesh, rigid, control_limit, control_vertices, edges, influences))
    return false;
  std::vector<EVec3f> reference;
  reference.reserve(control_vertices.size());
  for (int vertex : control_vertices)
    reference.push_back(rigid[vertex]);
  std::cout << "[Bone registration] Vertices: " << mesh.m_vSize << " | Controls: " << control_vertices.size()
    << " | Percentage: " << parameters.control_percentage << "% | Minimum: " << parameters.minimum_control_points
    << " | Iterations/stage: " << parameters.iterations_per_stage << std::endl;
  EMatXf displacement;
  if (!SolveBoneControlDisplacements(reference, edges, bone, parameters, displacement))
    return false;
  bone.registered_vertices = InterpolateBoneControlDisplacements(rigid, influences, displacement);
  return true;
}

} // namespace

namespace
{
static std::wstring ToWideUtf8(const std::string& text)
{
  if (text.empty()) return {};
  const int count = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, text.data(),
    static_cast<int>(text.size()), nullptr, 0);
  if (count <= 0) return {};
  std::wstring value(count, L'\0');
  MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, text.data(), static_cast<int>(text.size()),
    &value[0], count);
  return value;
}

static std::wstring AttachmentMeshName(std::wstring name)
{
  const auto separator = name.find_last_of(L"/\\");
  if (separator != std::wstring::npos) name.erase(0, separator + 1);
  if (name.size() >= 4 && CompareStringOrdinal(name.c_str() + name.size() - 4, -1, L".obj", -1, TRUE) == CSTR_EQUAL)
    name.resize(name.size() - 4);

  if (name.size() >= 2 && name[name.size() - 2] == L'_')
  {
    const wchar_t side = name.back();
    const bool left = side == L'L' || side == L'l' || side == L'左';
    const bool right = side == L'R' || side == L'r' || side == L'右';
    if (left || right)
    {
      const std::wstring base = name.substr(0, name.size() - 2);
      for (const auto& entry : paired_muscle_colors)
        if (MatchesModelName(base, entry.english, entry.japanese))
          return std::wstring(entry.english) + (left ? L"_L" : L"_R");
    }
  }
  for (const auto& entry : unpaired_model_colors)
    if (MatchesModelName(name, entry.english, entry.japanese)) return entry.english;
  return name;
}

struct BoneRbfPart
{
  const wchar_t* name;
  int sample_count;
};

constexpr BoneRbfPart bone_rbf_parts[] = {
  {L"Skull", 96}, {L"Mandible", 80}, {L"Cervical_vertebrae", 120}, {L"Hyoid_bone", 40},
  {L"Thyroid_cartilage", 32}, {L"Cricoid_cartilage", 24},
  {L"Styloid_process_L", 8}, {L"Styloid_process_R", 8}
};

static int CartilageSlot(const std::wstring& name)
{
  if (name == L"Thyroid_cartilage") return 0;
  if (name == L"Cricoid_cartilage") return 1;
  return -1;
}

static bool IsStyloidProcess(const std::wstring& name)
{
  return name == L"Styloid_process_L" || name == L"Styloid_process_R";
}

static int BoneRbfSampleCount(const std::wstring& name)
{
  for (const auto& part : bone_rbf_parts)
    if (name == part.name) return part.sample_count;
  return 0;
}

static bool IsRegisteredSurfaceMatch(const TMesh& mesh, const TriangleAabbTree& tree, const EVec3f& point,
  const EVec3f (&corners)[3], float tolerance, int (&indices)[3])
{
  if (tree.root < 0 || !point.allFinite()) return false;
  const float distance_sq = tolerance * tolerance;
  std::vector<int> remaining{tree.root};
  while (!remaining.empty())
  {
    const int node = remaining.back();
    remaining.pop_back();
    if (PointAABBDistSq(point, tree.node_min[node], tree.node_max[node]) > distance_sq) continue;
    const int* face = mesh.m_pPolys[tree.order[node]].idx;
    int order[] = {0, 1, 2};
    do
    {
      bool matches = true;
      for (int i = 0; i < 3; ++i)
        matches = matches && (mesh.m_vVerts[face[order[i]]] - corners[i]).squaredNorm() <= distance_sq;
      if (matches)
      {
        for (int i = 0; i < 3; ++i) indices[i] = face[order[i]];
        return true;
      }
    }
    while (std::next_permutation(order, order + 3));
    if (tree.left[node] >= 0) remaining.push_back(tree.left[node]);
    if (tree.right[node] >= 0) remaining.push_back(tree.right[node]);
  }
  return false;
}

// The OBJ loader splits quads and only uses the first four vertices of larger faces.
// Keep a Blender anchor on a differently tessellated polygon by verifying its original vertex IDs.
static std::vector<std::vector<int>> ReadObjPolygons(const std::string& filename)
{
  std::ifstream input(filename.c_str());
  std::vector<std::vector<int>> polygons;
  std::string line;
  int vertex_count = 0;
  while (std::getline(input, line))
  {
    const auto start = line.find_first_not_of(" \t");
    if (start == std::string::npos || start + 1 >= line.size() ||
        (line[start + 1] != ' ' && line[start + 1] != '\t')) continue;
    if (line[start] == 'v') { ++vertex_count; continue; }
    if (line[start] != 'f') continue;
    std::istringstream tokens(line.substr(start + 1));
    std::vector<int> vertices;
    std::string token;
    while (tokens >> token)
    {
      if (token[0] == '#') break;
      const char* first = token.c_str();
      char* end = nullptr;
      const long id = std::strtol(first, &end, 10);
      if (end == first || (*end != '\0' && *end != '/') || id == 0 ||
          id > vertex_count || id < -vertex_count)
      {
        vertices.clear();
        break;
      }
      vertices.push_back(static_cast<int>(id > 0 ? id - 1 : vertex_count + id));
    }
    if (vertices.size() >= 4) polygons.push_back(std::move(vertices));
  }
  return polygons;
}

static bool MatchObjPolygon(const TMesh& mesh, const std::vector<std::vector<int>>& polygons,
  const EVec3f (&corners)[3], float tolerance, int (&indices)[3])
{
  const float distance_sq = tolerance * tolerance;
  for (const auto& polygon : polygons)
  {
    int match[] = {-1, -1, -1};
    for (int vertex : polygon)
    {
      if (vertex >= mesh.m_vSize) continue;
      for (int i = 0; i < 3; ++i)
        if (match[i] < 0 && (mesh.m_vVerts[vertex] - corners[i]).squaredNorm() <= distance_sq)
          match[i] = vertex;
    }
    if (match[0] >= 0 && match[1] >= 0 && match[2] >= 0 &&
        match[0] != match[1] && match[0] != match[2] && match[1] != match[2])
    {
      std::copy(match, match + 3, indices);
      return true;
    }
  }
  return false;
}

static double BoneRbfKernel(double squared_distance)
{
  return squared_distance * std::sqrt(squared_distance);
}

struct BoneRbfTerm
{
  Eigen::Vector3d point;
  double factor;
};

struct BoneRbfConstraint
{
  std::vector<BoneRbfTerm> terms;
  Eigen::Vector3d displacement = Eigen::Vector3d::Zero();
};

struct BoneRbfBasis
{
  Eigen::Vector3d point;
  Eigen::Vector3d coefficient;
};

struct BoneRbfField
{
  std::vector<BoneRbfBasis> bases;
  Eigen::Matrix<double, 4, 3> affine;

  Eigen::Vector3d Evaluate(const Eigen::Vector3d& point) const
  {
    Eigen::Vector3d result = affine.transpose() * Eigen::Vector4d(1.0, point.x(), point.y(), point.z());
    for (const auto& basis : bases)
      result += basis.coefficient * BoneRbfKernel((point - basis.point).squaredNorm());
    return result;
  }
};

static double CoupledBoneRbfKernel(const BoneRbfConstraint& lhs, const BoneRbfConstraint& rhs)
{
  double value = 0.0;
  for (const auto& a : lhs.terms)
    for (const auto& b : rhs.terms)
      value += a.factor * b.factor * BoneRbfKernel((a.point - b.point).squaredNorm());
  return value;
}

static bool SolveDenseBoneRbfWeights(const std::vector<BoneRbfConstraint>& constraints,
  const Eigen::MatrixXd& affine, const Eigen::MatrixXd& rhs, Eigen::MatrixXd& weights)
{
  using Index = Eigen::MatrixXd::Index;
  const auto pivot = affine.transpose().colPivHouseholderQr();
  if (pivot.rank() < 4) return false;
  const auto& order = pivot.colsPermutation().indices();
  const Index count = affine.rows() - 4;
  Eigen::Matrix4d anchor_affine, anchor_kernel;
  Eigen::Matrix<double, 4, 3> anchor_rhs;
  for (Index i = 0; i < 4; ++i)
  {
    anchor_affine.row(i) = affine.row(order[i]);
    anchor_rhs.row(i) = rhs.row(order[i]);
    for (Index j = 0; j < 4; ++j)
      anchor_kernel(i, j) = CoupledBoneRbfKernel(constraints[order[i]], constraints[order[j]]);
  }
  const auto inverse = anchor_affine.inverse().eval();
  Eigen::Matrix<double, Eigen::Dynamic, 4, Eigen::RowMajor> mixing(count, 4), links(count, 4), mixed_kernel(count, 4);
  Eigen::MatrixXd solution(count, 3);
  for (Index i = 0; i < count; ++i)
  {
    const Index row = order[i + 4];
    mixing.row(i) = affine.row(row) * inverse;
    mixed_kernel.row(i) = mixing.row(i) * anchor_kernel;
    solution.row(i) = rhs.row(row) - mixing.row(i) * anchor_rhs;
    for (Index j = 0; j < 4; ++j)
      links(i, j) = CoupledBoneRbfKernel(constraints[row], constraints[order[j]]);
  }
  if (!mixing.allFinite() || !solution.allFinite()) return false;

  // Eliminate the four affine side conditions before factoring the same
  // cubic kernel. This avoids column-pivoted QR on the large saddle system.
  Eigen::MatrixXd reduced(count, count);
  #pragma omp parallel for schedule(guided)
  for (Index j = 0; j < count; ++j)
    for (Index i = j; i < count; ++i)
      reduced(i, j) = CoupledBoneRbfKernel(constraints[order[i + 4]], constraints[order[j + 4]])
        - mixing.row(i).dot(links.row(j)) - mixing.row(j).dot(links.row(i))
        + mixing.row(i).dot(mixed_kernel.row(j));
  // Numerically dependent stitches need a tiny diagonal shift. The caller
  // still checks the original targets and stitches against the solved field.
  reduced.diagonal().array() += 1e-10;
  // The bundled Eigen 3.2 LLT wrapper copies its input, so factor in place.
  if (Eigen::internal::llt_inplace<double, Eigen::Lower>::blocked(reduced) >= 0) return false;
  reduced.triangularView<Eigen::Lower>().solveInPlace(solution);
  reduced.transpose().triangularView<Eigen::Upper>().solveInPlace(solution);
  const Eigen::Matrix<double, 4, 3> anchor_weights = -mixing.transpose() * solution;
  weights.resize(affine.rows() + 4, 3);
  for (Index i = 0; i < 4; ++i) weights.row(order[i]) = anchor_weights.row(i);
  for (Index i = 0; i < count; ++i) weights.row(order[i + 4]) = solution.row(i);
  weights.bottomRows(4) = inverse * (anchor_rhs - links.transpose() * solution - anchor_kernel * anchor_weights);
  return weights.allFinite();
}

static bool SolveRegisteredBoneRbf(const std::vector<BoneRbfConstraint>& constraints, BoneRbfField& field)
{
  using Index = Eigen::MatrixXd::Index;
  const Index n = static_cast<Index>(constraints.size());
  if (n < 4) return false;
  Eigen::MatrixXd affine = Eigen::MatrixXd::Zero(n, 4);
  Eigen::MatrixXd rhs = Eigen::MatrixXd::Zero(n + 4, 3);
  for (Index i = 0; i < n; ++i)
  {
    const auto& constraint = constraints[i];
    for (const auto& term : constraint.terms)
    {
      affine(i, 0) += term.factor;
      affine.block<1, 3>(i, 1) += term.factor * term.point.transpose();
    }
    rhs.row(i) = constraint.displacement.transpose();
  }
  if (!affine.allFinite() || !rhs.allFinite()) return false;
  Eigen::MatrixXd weights;
  if (n >= 1500)
  {
    if (!SolveDenseBoneRbfWeights(constraints, affine, rhs, weights)) return false;
  }
  else
  {
    if (affine.colPivHouseholderQr().rank() < 4) return false;
    Eigen::MatrixXd system = Eigen::MatrixXd::Zero(n + 4, n + 4);
    for (Index i = 0; i < n; ++i)
      for (Index j = 0; j <= i; ++j)
        system(i, j) = system(j, i) = CoupledBoneRbfKernel(constraints[i], constraints[j]);
    system.block(0, n, n, 4) = affine;
    system.block(n, 0, 4, n) = affine.transpose();
    if (!system.allFinite()) return false;

    // Allow repeated or cyclic stitches while measuring their final residuals.
    Eigen::ColPivHouseholderQR<Eigen::MatrixXd> solver(system);
    const Index rank = solver.rank();
    if (rank < 8) return false;
    const Eigen::MatrixXd transformed = solver.householderQ().setLength(rank).transpose() * rhs;
    Eigen::MatrixXd pivoted = Eigen::MatrixXd::Zero(n + 4, 3);
    pivoted.topRows(rank) = solver.matrixR().topLeftCorner(rank, rank).triangularView<Eigen::Upper>()
      .solve(transformed.topRows(rank));
    weights = solver.colsPermutation() * pivoted;
  }
  if (!weights.allFinite()) return false;

  // Collect coincident basis centers so each mesh vertex evaluates the kernel once per unique point.
  std::map<std::tuple<double, double, double>, size_t> centers;
  field.bases.clear();
  field.affine = weights.bottomRows(4);
  for (Index i = 0; i < n; ++i)
    for (const auto& term : constraints[i].terms)
    {
      if (term.factor == 0.0) continue;
      const auto key = std::make_tuple(term.point.x(), term.point.y(), term.point.z());
      const auto inserted = centers.emplace(key, field.bases.size());
      if (inserted.second) field.bases.push_back({term.point, Eigen::Vector3d::Zero()});
      field.bases[inserted.first->second].coefficient += term.factor * weights.row(i).transpose();
    }
  return true;
}

static EVec3f AttachmentCoordinate(const double (&point)[3])
{
  return EVec3f(static_cast<float>(point[0]), static_cast<float>(point[1]), static_cast<float>(point[2]));
}
} // namespace

EVec3f ModeMdlFitMuscleModel::AttachmentSurfacePoint::Position(const EVec3f* positions) const
{
  return weights[0] * positions[vertices[0]] + weights[1] * positions[vertices[1]] +
    weights[2] * positions[vertices[2]];
}

void ModeMdlFitMuscleModel::UpdateImportedObjPose(TMesh* mesh, const EMat3f& linear,
  const EVec3f& translation, size_t aligned_volume)
{
  auto it = m_imported_objs.find(mesh);
  if (it == m_imported_objs.end()) return;
  auto& record = it->second;
  record.linear = (linear * record.linear).eval();
  record.translation = (linear * record.translation + translation).eval();
  record.aligned_volume = aligned_volume;
}

bool ModeMdlFitMuscleModel::FailAttachmentWorkflow(const std::wstring& message)
{
  m_attachment_workflow_error = message;
  return false;
}

std::wstring ModeMdlFitMuscleModel::GetAttachmentWorkflowError() const
{
  return m_attachment_workflow_error;
}

std::vector<TMesh*> ModeMdlFitMuscleModel::CollectRbfBones(const std::wstring& root) const
{
  std::vector<TMesh*> bones;
  for (const auto& part : bone_rbf_parts)
  {
    TMesh* mesh = nullptr;
    for (const auto& entry : m_imported_objs)
    {
      if (entry.second.root != root || AttachmentMeshName(entry.second.name) != part.name) continue;
      if (mesh != nullptr) return {};
      mesh = entry.first;
    }
    if (mesh == nullptr) continue;
    if (mesh->m_pSize <= 0) return {};
    bones.push_back(mesh);
  }
  return bones;
}

bool ModeMdlFitMuscleModel::ImportAttachmentLandmarks(const std::wstring& filename)
{
  m_attachment_workflow_error.clear();
  std::vector<blender_attachment::Pair> json;
  std::string error;
  if (!blender_attachment::ReadV7(filename, json, error))
    return FailAttachmentWorkflow(ToWideUtf8(error));

  std::map<std::wstring, std::map<std::wstring, TMesh*>> by_root;
  std::set<std::wstring> ambiguous_roots;
  for (const auto& entry : m_imported_objs)
  {
    const auto& model = entry.second;
    auto& files = by_root[model.root];
    if (!files.emplace(AttachmentMeshName(model.name), entry.first).second)
      ambiguous_roots.insert(model.root);
  }

  std::map<TMesh*, TriangleAabbTree> trees;
  std::map<TMesh*, std::vector<std::vector<int>>> obj_polygons;
  auto bind = [&](TMesh* mesh, const blender_attachment::SurfacePoint& input,
    AttachmentSurfacePoint& output, bool& polygon_anchor)
  {
    const auto& pose = m_imported_objs.at(mesh);
    const EVec3f point = pose.linear * AttachmentCoordinate(input.obj_coordinate) + pose.translation;
    const float tolerance = 0.002f * std::max(1.0f, pose.linear.col(0).norm());
    if (!point.allFinite() || !std::isfinite(tolerance)) return false;
    EVec3f corners[3];
    for (int i = 0; i < 3; ++i)
      corners[i] = pose.linear * AttachmentCoordinate(input.vertex_coordinates[i]) + pose.translation;
    auto inserted = trees.emplace(mesh, TriangleAabbTree{});
    if (inserted.second)
    {
      TTriangleSoup surface;
      CopyBoneSurface(*mesh, surface);
      BuildTriangleAabbTree(surface, inserted.first->second);
    }
    output.mesh = mesh;
    polygon_anchor = !IsRegisteredSurfaceMatch(*mesh, inserted.first->second, point, corners, tolerance, output.vertices);
    if (polygon_anchor)
    {
      auto entry = obj_polygons.find(mesh);
      if (entry == obj_polygons.end())
        entry = obj_polygons.emplace(mesh, ReadObjPolygons(pose.path)).first;
      if (!MatchObjPolygon(*mesh, entry->second, corners, tolerance, output.vertices)) return false;
    }
    output.weights = EVec3f(static_cast<float>(input.weights[0]), static_cast<float>(input.weights[1]),
      static_cast<float>(input.weights[2]));
    return (output.Position(mesh->m_vVerts) - point).norm() <= tolerance;
  };

  std::wstring root_with_points;
  std::wstring last_failure;
  std::vector<ImportedAttachment> imported;
  size_t skipped_for_missing_bones = 0;
  size_t skipped_connections = 0;
  for (const auto& root : by_root)
  {
    if (ambiguous_roots.count(root.first) || CollectRbfBones(root.first).empty()) continue;
    std::vector<ImportedAttachment> candidate;
    bool valid = true;
    size_t skipped = 0, missing_connections = 0;
    for (const auto& pair : json)
    {
      const auto source_name = AttachmentMeshName(ToWideUtf8(pair.source.source_obj));
      const auto target_name = AttachmentMeshName(ToWideUtf8(pair.target.source_obj));
      const bool direct_bone = pair.is_direct_bone && BoneRbfSampleCount(target_name) > 0;
      const auto source = root.second.find(source_name);
      const auto target = root.second.find(target_name);
      const bool missing_source = source == root.second.end();
      const bool missing_target = target == root.second.end();
      if (missing_source || missing_target)
      {
        if (pair.is_continuity) ++missing_connections;
        if ((missing_source && BoneRbfSampleCount(source_name) > 0) ||
            (missing_target && BoneRbfSampleCount(target_name) > 0))
        {
          ++skipped;
          continue;
        }
        if (!direct_bone) continue;
        last_failure = L"Load the matching template OBJ: " +
          (missing_source ? source_name : target_name);
        valid = false;
        break;
      }
      ImportedAttachment entry{};
      entry.id = pair.id;
      entry.direct_bone = direct_bone;
      entry.continuity = pair.is_continuity;
      bool source_polygon = false, target_polygon = false;
      if (!bind(source->second, pair.source, entry.source, source_polygon) ||
          !bind(target->second, pair.target, entry.target, target_polygon))
      {
        last_failure = L"Saved triangle does not match the imported OBJ: " + ToWideUtf8(pair.id) +
          L" (" + source_name + L" -> " + target_name + L").";
        valid = false;
        break;
      }
      if (source_polygon || target_polygon)
        std::cout << "[Bone RBF] " << pair.id << ": using the verified original OBJ polygon vertices.\n";
      candidate.push_back(std::move(entry));
    }
    if (!valid || candidate.empty()) continue;
    if (!imported.empty())
      return FailAttachmentWorkflow(L"More than one loaded template matches this JSON. Load one copy of the template.");
    root_with_points = root.first;
    imported = std::move(candidate);
    skipped_for_missing_bones = skipped;
    skipped_connections = missing_connections;
  }
  if (imported.empty())
    return FailAttachmentWorkflow(last_failure.empty() ?
      L"Load a matching template folder with at least one bone and OBJ meshes that match the attachment JSON." : last_failure);

  m_imported_attachments = std::move(imported);
  m_missing_connection_count = skipped_connections;
  m_attachment_template_root = std::move(root_with_points);
  m_bone_rbf_samples.clear();
  m_registered_bone_vertices.clear();
  std::cout << "[Bone RBF] Imported " << m_imported_attachments.size() << " of " << json.size()
    << " attachment pairs. Direct bone pairs: "
    << std::count_if(m_imported_attachments.begin(), m_imported_attachments.end(),
      [](const ImportedAttachment& point) { return point.direct_bone; })
    << ". Skipped for missing bones: " << skipped_for_missing_bones
    << ". Muscle connections: " << std::count_if(m_imported_attachments.begin(), m_imported_attachments.end(),
      [](const ImportedAttachment& point) { return point.continuity; })
    << ". Connections with missing meshes: " << m_missing_connection_count << '\n';
  RedrawScene();
  return true;
}

bool ModeMdlFitMuscleModel::ResolveBoneRbfRoot(bool use_attachments,
  std::wstring& root, std::wstring& error) const
{
  if (use_attachments && m_imported_attachments.empty())
  {
    error = L"Import the Blender attachment JSON, or turn off Use attachment JSON.";
    return false;
  }
  root = m_attachment_template_root;
  if (!root.empty()) return true;
  std::set<std::wstring> roots;
  for (const auto& entry : m_imported_objs)
    if (BoneRbfSampleCount(AttachmentMeshName(entry.second.name)) > 0)
      roots.insert(entry.second.root);
  if (roots.size() != 1)
  {
    error = roots.empty() ? L"Load a template folder with at least one supported bone." :
      L"Load one template folder for the bone-samples-only run.";
    return false;
  }
  root = *roots.begin();
  return true;
}

bool ModeMdlFitMuscleModel::CanReuseBoneRbfSamples(const std::vector<TMesh*>& bones,
  const BoneRbfOptions& options) const
{
  return !m_bone_rbf_samples.empty() && m_sample_bones == bones &&
    m_sample_options.sample_count == options.sample_count &&
    m_sample_options.SeedStandardSamples() == options.SeedStandardSamples();
}

bool ModeMdlFitMuscleModel::GenerateBoneRbfSamples(const BoneRbfOptions& options)
{
  m_attachment_workflow_error.clear();
  std::wstring root;
  if (!ResolveBoneRbfRoot(options.use_attachments, root, m_attachment_workflow_error)) return false;
  auto bones = CollectRbfBones(root);
  const bool has_skull = std::any_of(bones.begin(), bones.end(), [&](TMesh* mesh)
    { return AttachmentMeshName(m_imported_objs.at(mesh).name) == L"Skull"; });
  bones.erase(std::remove_if(bones.begin(), bones.end(), [&](TMesh* mesh)
  {
    const auto name = AttachmentMeshName(m_imported_objs.at(mesh).name);
    const int cartilage = CartilageSlot(name);
    return (cartilage >= 0 && m_cartilage_thresholds[cartilage] == 32768) ||
      (IsStyloidProcess(name) && !has_skull);
  }), bones.end());
  if (CanReuseBoneRbfSamples(bones, options)) return true;
  if (!ComputeBoneRbfSamples(bones, options, m_bone_rbf_samples, m_attachment_workflow_error))
    return false;
  m_sample_options = options;
  m_sample_bones = std::move(bones);
  return true;
}

void ModeMdlFitMuscleModel::SetCartilageThresholds(int thyroid, int cricoid)
{
  if (m_cartilage_thresholds[0] == thyroid && m_cartilage_thresholds[1] == cricoid) return;
  const int thresholds[] = {thyroid, cricoid};
  for (const auto& entry : m_imported_objs)
  {
    const int slot = CartilageSlot(AttachmentMeshName(entry.second.name));
    if (slot >= 0 && m_cartilage_thresholds[slot] != thresholds[slot])
      m_registered_bone_vertices.erase(entry.first);
  }
  std::copy(std::begin(thresholds), std::end(thresholds), m_cartilage_thresholds);
  m_bone_rbf_samples.clear();
}

static std::vector<int> AllocateBoneRbfSampleCounts(std::vector<int> counts, int total)
{
  if (total == 0) return counts;
  const int weight_sum = std::accumulate(counts.begin(), counts.end(), 0);
  std::vector<std::pair<int, size_t>> remainders;
  int remaining = total;
  for (size_t i = 0; i < counts.size(); ++i)
  {
    const int quota = total * counts[i];
    counts[i] = quota / weight_sum;
    remaining -= counts[i];
    remainders.emplace_back(quota % weight_sum, i);
  }
  std::stable_sort(remainders.begin(), remainders.end(),
    [](const auto& a, const auto& b) { return a.first > b.first; });
  for (int i = 0; i < remaining; ++i) ++counts[remainders[i].second];
  return counts;
}

bool ModeMdlFitMuscleModel::ComputeBoneRbfSamples(const std::vector<TMesh*>& bones,
  const BoneRbfOptions& options, std::vector<AttachmentSurfacePoint>& output, std::wstring& error) const
{
  if (bones.empty())
  {
    error = L"Bone sampling needs at least one available template bone.";
    return false;
  }
  if (options.sample_count < 0 || options.sample_count > 10000)
  {
    error = L"The total bone sample count must be between 0 (standard) and 10000.";
    return false;
  }
  std::vector<int> weights;
  for (TMesh* mesh : bones)
    weights.push_back(BoneRbfSampleCount(AttachmentMeshName(m_imported_objs.at(mesh).name)));
  const auto counts = AllocateBoneRbfSampleCounts(std::move(weights), options.sample_count);
  std::mt19937 random(29181);
  std::uniform_real_distribution<double> uniform(0.0, 1.0);
  std::vector<AttachmentSurfacePoint> samples;
  samples.reserve(std::accumulate(counts.begin(), counts.end(), 0));
  for (size_t part = 0; part < bones.size(); ++part)
  {
    TMesh* mesh = bones[part];
    const int count = counts[part];
    if (count == 0) continue;
    std::vector<int> faces;
    std::vector<double> cumulative_area;
    double area = 0.0;
    for (int f = 0; f < mesh->m_pSize; ++f)
    {
      const int* v = mesh->m_pPolys[f].idx;
      const double weight = (mesh->m_vVerts[v[1]] - mesh->m_vVerts[v[0]])
        .cross(mesh->m_vVerts[v[2]] - mesh->m_vVerts[v[0]]).norm();
      if (!std::isfinite(weight) || weight <= 0.0) continue;
      area += weight;
      faces.push_back(f);
      cumulative_area.push_back(area);
    }
    if (faces.empty() || !std::isfinite(area))
    {
      error = L"Bone mesh has no usable faces: " + m_imported_objs.at(mesh).name;
      return false;
    }
    struct Candidate
    {
      AttachmentSurfacePoint anchor;
      EVec3f position;
      float nearest_sq = std::numeric_limits<float>::infinity();
      bool selected = false;
    };
    std::vector<Candidate> candidates;
    const int candidate_count = count * (count > 512 ? 8 : 24);
    candidates.reserve(candidate_count);
    for (int i = 0; i < candidate_count; ++i)
    {
      const auto it = std::upper_bound(cumulative_area.begin(), cumulative_area.end(), uniform(random) * area);
      const int index = static_cast<int>(it != cumulative_area.end() ? it - cumulative_area.begin() : faces.size() - 1);
      const int* v = mesh->m_pPolys[faces[index]].idx;
      const float radius = static_cast<float>(std::sqrt(uniform(random)));
      const float fraction = static_cast<float>(uniform(random));
      const AttachmentSurfacePoint anchor{mesh, {v[0], v[1], v[2]},
        EVec3f(1.0f - radius, radius * (1.0f - fraction), radius * fraction)};
      candidates.push_back(Candidate{anchor, anchor.Position(mesh->m_vVerts)});
    }
    auto update_distances = [&](const EVec3f& position)
    {
      for (auto& candidate : candidates)
        if (!candidate.selected)
          candidate.nearest_sq = std::min(candidate.nearest_sq, (candidate.position - position).squaredNorm());
    };
    if (options.SeedStandardSamples())
      for (const auto& pair : m_imported_attachments)
        if (pair.direct_bone && pair.target.mesh == mesh)
          update_distances(pair.target.Position(mesh->m_vVerts));
    for (int i = 0; i < count; ++i)
    {
      auto best = candidates.end();
      for (auto candidate = candidates.begin(); candidate != candidates.end(); ++candidate)
        if (!candidate->selected && (best == candidates.end() || candidate->nearest_sq > best->nearest_sq))
          best = candidate;
      best->selected = true;
      samples.push_back(best->anchor);
      update_distances(best->position);
    }
  }
  output = std::move(samples);
  std::cout << "[Bone RBF] Generated " << output.size() << " bone samples.\n";
  return true;
}

bool ModeMdlFitMuscleModel::ComputeRegisteredBoneRbf(int registration_percentage,
  const BoneRbfOptions& options, size_t volume, BoneRbfRunResult& result) const
{
  result = {};
  result.volume_revision = volume;
  result.registration_percentage = registration_percentage;
  result.options = options;
  auto& timing = result.timing;
  auto fail = [&](const std::wstring& message)
  {
    result.error = message;
    return false;
  };
  if (registration_percentage < 1 || registration_percentage > 100)
    return fail(L"The bone registration percentage must be from 1 to 100.");
  if (options.sample_count < 0 || options.sample_count > 10000)
    return fail(L"The total bone sample count must be between 0 (standard) and 10000.");
  std::wstring root;
  if (!ResolveBoneRbfRoot(options.use_attachments, root, result.error)) return false;
  if (m_isosurface.m_num_triangles <= 0 || m_iso_volume_revision != volume)
    return fail(L"Generate the bone iso surface on the current CT first.");

  const auto bones = CollectRbfBones(root);
  if (bones.empty())
    return fail(L"Load at least one of the template bones before running Bone RBF.");
  if (options.use_attachments) timing.missing_connection_count = m_missing_connection_count;
  std::vector<TMesh*> models;
  for (TMesh* mesh : m_original_models)
  {
    const auto& record = m_imported_objs.at(mesh);
    if (record.root != root) continue;
    if (record.aligned_volume != volume || volume == 0)
      return fail(L"Run landmark PCA against the current CT after loading the template.");
    models.push_back(mesh);
  }
  const bool reuse_registered_bones = !m_registered_bone_vertices.empty() &&
    m_registered_bone_percentage == registration_percentage &&
    std::all_of(m_registered_bone_vertices.begin(), m_registered_bone_vertices.end(),
      [&](const auto& entry) { return std::find(bones.begin(), bones.end(), entry.first) != bones.end(); });
  const bool needs_cartilage = std::any_of(bones.begin(), bones.end(), [&](TMesh* mesh)
  {
    const int slot = CartilageSlot(AttachmentMeshName(m_imported_objs.at(mesh).name));
    return slot >= 0 && m_cartilage_thresholds[slot] != 32768 && !m_registered_bone_vertices.count(mesh);
  });
  timing.reused_registration = reuse_registered_bones && !needs_cartilage;
  if (!timing.reused_registration)
  {
    const auto started = AttachmentClock::now();
    if (reuse_registered_bones) result.registered_bones = m_registered_bone_vertices;
    std::vector<AttachmentBoneRegistration> fits(bones.size());
    std::vector<std::wstring> names;
    names.reserve(bones.size());
    size_t skull = bones.size();
    for (size_t i = 0; i < bones.size(); ++i)
    {
      names.push_back(AttachmentMeshName(m_imported_objs.at(bones[i]).name));
      if (names.back() == L"Skull") skull = i;
      fits[i].uses_bone_iso = CartilageSlot(names.back()) < 0 && !IsStyloidProcess(names.back());
      if (IsStyloidProcess(names.back())) continue;
      CopyBoneSurface(*bones[i], fits[i].template_surface);
      BuildTriangleAabbTree(fits[i].template_surface, fits[i].template_tree);
    }
    if (!reuse_registered_bones) CollectCtSurfacesForBones(m_isosurface, fits);
    const BoneRegistrationParameters parameters{static_cast<double>(registration_percentage)};
    for (size_t i = 0; i < bones.size(); ++i)
    {
      if (IsStyloidProcess(names[i]) || result.registered_bones.count(bones[i])) continue;
      const int cartilage = CartilageSlot(names[i]);
      if (cartilage >= 0)
      {
        const int threshold = m_cartilage_thresholds[cartilage];
        if (threshold == 32768) continue;
        const bool shared_surface = threshold == m_iso_threshold;
        const bool found = shared_surface
          ? CollectCartilageTarget(m_isosurface, EVec3f::Zero(), fits, i)
          : ExtractCartilageTarget(threshold, fits, i);
        std::cout << "[Bone RBF] " << GetModelName(bones[i]) << " threshold " << threshold
          << (shared_surface ? " (shared isosurface)" : " (local isosurface)") << ": "
          << fits[i].ct_surface.m_num_triangles << " target faces.\n";
        if (!found) continue;
      }
      std::cout << "[Bone RBF] Registering " << GetModelName(bones[i]) << " against "
        << fits[i].ct_surface.m_num_triangles << " CT faces.\n";
      if (!RegisterBoneToCtSurface(*bones[i], fits[i], parameters))
      {
        if (cartilage >= 0) continue;
        return fail(L"Registration failed for " + m_imported_objs.at(bones[i]).name +
          L". Check the PCA alignment and bone iso surface.");
      }
      result.registered_bones.emplace(bones[i], std::move(fits[i].registered_vertices));
    }
    if (!reuse_registered_bones && skull < bones.size())
    {
      const auto& registered_skull = result.registered_bones.at(bones[skull]);
      for (size_t i = 0; i < bones.size(); ++i)
      {
        if (!IsStyloidProcess(names[i])) continue;
        std::vector<EVec3f> positions;
        if (FollowRegisteredSkull(*bones[i], *bones[skull], fits[skull], registered_skull, positions))
          result.registered_bones.emplace(bones[i], std::move(positions));
      }
    }
    timing.registration_ms = AttachmentElapsedMs(started);
  }
  const auto& registered_bones = timing.reused_registration ? m_registered_bone_vertices : result.registered_bones;
  timing.bone_count = registered_bones.size();
  for (int slot = 0; slot < 2; ++slot)
  {
    if (m_cartilage_thresholds[slot] == 32768) continue;
    const wchar_t* name = slot == 0 ? L"Thyroid_cartilage" : L"Cricoid_cartilage";
    const auto it = std::find_if(bones.begin(), bones.end(), [&](TMesh* mesh)
      { return AttachmentMeshName(m_imported_objs.at(mesh).name) == name; });
    if (!timing.cartilage_status.empty()) timing.cartilage_status += L"\r\n";
    timing.cartilage_status += std::wstring(name) + L" " + std::to_wstring(m_cartilage_thresholds[slot]);
    if (it == bones.end()) timing.cartilage_status += L": template missing";
    else if (registered_bones.count(*it)) timing.cartilage_status += L": registered";
    else timing.cartilage_status += L": CT target or registration insufficient";
  }

  for (TMesh* mesh : bones)
  {
    if (registered_bones.count(mesh))
    {
      result.sample_bones.push_back(mesh);
      continue;
    }
    const auto& name = m_imported_objs.at(mesh).name;
    const int cartilage = CartilageSlot(AttachmentMeshName(name));
    if (cartilage >= 0 && m_cartilage_thresholds[cartilage] == 32768) continue;
    if (!timing.skipped_optional_parts.empty()) timing.skipped_optional_parts += L", ";
    timing.skipped_optional_parts += name;
  }
  timing.reused_samples = CanReuseBoneRbfSamples(result.sample_bones, options);
  if (!timing.reused_samples)
  {
    const auto started_sampling = AttachmentClock::now();
    if (!ComputeBoneRbfSamples(result.sample_bones, options, result.samples, result.error)) return false;
    timing.sampling_ms = AttachmentElapsedMs(started_sampling);
  }
  const auto& samples = timing.reused_samples ? m_bone_rbf_samples : result.samples;
  timing.sample_count = samples.size();

  const auto started_rbf = AttachmentClock::now();
  std::vector<EVec3f> from, to;
  from.reserve(samples.size() + (options.use_attachments ? m_imported_attachments.size() : 0));
  to.reserve(from.capacity());
  auto add_control = [&](const AttachmentSurfacePoint& point)
  {
    const auto registered = registered_bones.find(point.mesh);
    if (registered == registered_bones.end()) return true;
    const EVec3f source = point.Position(point.mesh->m_vVerts);
    const EVec3f target = point.Position(registered->second.data());
    if (!source.allFinite() || !target.allFinite()) return false;
    for (size_t i = 0; i < from.size(); ++i)
      if ((from[i] - source).squaredNorm() <= 1e-6f)
        return (to[i] - target).squaredNorm() <= 0.01f;
    from.push_back(source);
    to.push_back(target);
    return true;
  };
  if (options.use_attachments)
    for (const auto& pair : m_imported_attachments)
      if (pair.direct_bone && !add_control(pair.target))
        return fail(L"Conflicting or invalid bone attachment control: " + ToWideUtf8(pair.id));
  timing.attachment_control_count = from.size();
  for (const auto& point : samples)
    if (!add_control(point)) return fail(L"Conflicting or invalid bone sample.");

  if (from.size() < 4)
    return fail(L"Bone RBF needs at least four distinct non-coplanar controls.");
  const EVec3f center = std::accumulate(from.begin(), from.end(), EVec3f(0, 0, 0)) / static_cast<float>(from.size());
  float scale = 0.0f;
  for (const auto& point : from) scale = std::max(scale, (point - center).norm());
  if (!(scale > 0.0f) || !std::isfinite(scale))
    return fail(L"Bone RBF has an invalid control extent.");

  const Eigen::Vector3d origin = center.cast<double>();
  auto normalize = [&](const EVec3f& point) -> Eigen::Vector3d
  {
    return (point.cast<double>() - origin) / scale;
  };
  std::vector<BoneRbfConstraint> constraints;
  for (size_t i = 0; i < from.size(); ++i)
  {
    BoneRbfConstraint control;
    control.terms.push_back({normalize(from[i]), 1.0});
    control.displacement = (to[i].cast<double>() - from[i].cast<double>()) / scale;
    constraints.push_back(std::move(control));
  }

  std::vector<const ImportedAttachment*> connections;
  std::set<TMesh*> connected_meshes;
  auto add_endpoint = [&](const AttachmentSurfacePoint& point, double factor, BoneRbfConstraint& connection)
  {
    const auto fixed = registered_bones.find(point.mesh);
    if (fixed != registered_bones.end())
    {
      const EVec3f displacement = point.Position(fixed->second.data()) - point.Position(point.mesh->m_vVerts);
      connection.displacement -= factor * displacement.cast<double>() / scale;
      return;
    }
    const double weight_sum = point.weights.cast<double>().sum();
    for (int i = 0; i < 3; ++i)
      connection.terms.push_back({normalize(point.mesh->m_vVerts[point.vertices[i]]),
        factor * point.weights[i] / weight_sum});
  };
  if (options.use_attachments)
  for (const auto& pair : m_imported_attachments)
  {
    if (!pair.continuity) continue;
    connected_meshes.insert(pair.source.mesh);
    connected_meshes.insert(pair.target.mesh);
    connections.push_back(&pair);
    BoneRbfConstraint connection;
    const EVec3f source = pair.source.Position(pair.source.mesh->m_vVerts);
    const EVec3f target = pair.target.Position(pair.target.mesh->m_vVerts);
    // Rescale nearby pairs for the solve. This keeps the equal-displacement equation unchanged.
    const double factor = scale / std::max(0.5, static_cast<double>((source - target).norm()));
    add_endpoint(pair.source, factor, connection);
    add_endpoint(pair.target, -factor, connection);
    constraints.push_back(std::move(connection));
  }
  timing.connection_count = connections.size();

  BoneRbfField field;
  const auto started_solve = AttachmentClock::now();
  if (!SolveRegisteredBoneRbf(constraints, field))
    return fail(L"Bone RBF could not solve the selected control points. Check the point distribution and attachments.");
  timing.rbf_solve_ms = AttachmentElapsedMs(started_solve);
  std::vector<double> control_errors(from.size());
  #pragma omp parallel for if(from.size() >= 1500)
  for (int i = 0; i < static_cast<int>(from.size()); ++i)
    control_errors[i] = (field.Evaluate(normalize(from[i])) - constraints[i].displacement).norm() * scale;
  double max_error = 0.0;
  for (double error : control_errors)
  {
    if (!std::isfinite(error) || error > 0.25)
      return fail(L"Bone RBF did not reproduce its control targets. Check the point distribution.");
    max_error = std::max(max_error, error);
  }

  // Prepare positions before replacing a previous set of results.
  std::vector<TMesh*> outputs;
  std::vector<std::vector<EVec3f>> positions;
  std::map<TMesh*, size_t> output_indices;
  for (TMesh* mesh : models)
  {
    const auto name = AttachmentMeshName(m_imported_objs.at(mesh).name);
    if ((CartilageSlot(name) >= 0 || IsStyloidProcess(name)) &&
      registered_bones.count(mesh) == 0 && connected_meshes.count(mesh) == 0)
      continue;
    output_indices.emplace(mesh, outputs.size());
    outputs.push_back(mesh);
    const auto registered = registered_bones.find(mesh);
    if (registered != registered_bones.end())
    {
      positions.push_back(registered->second);
      continue;
    }
    positions.emplace_back();
    auto& vertices = positions.back();
    vertices.resize(mesh->m_vSize);
    #pragma omp parallel for if(mesh->m_vSize >= 4096)
    for (int i = 0; i < mesh->m_vSize; ++i)
    {
      const EVec3f p = mesh->m_vVerts[i];
      vertices[i] = (p.cast<double>() + scale * field.Evaluate(normalize(p))).cast<float>();
    }
    if (std::any_of(vertices.begin(), vertices.end(), [](const EVec3f& point) { return !point.allFinite(); }))
      return fail(L"Bone RBF returned an invalid muscle vertex.");
  }

  // Verify the connections on the actual triangle vertices that will be exported.
  for (const auto* pair : connections)
  {
    const auto a = output_indices.find(pair->source.mesh), b = output_indices.find(pair->target.mesh);
    if (a == output_indices.end() || b == output_indices.end())
      return fail(L"Missing output mesh for muscle connection: " + ToWideUtf8(pair->id));
    const EVec3f source_delta = pair->source.Position(positions[a->second].data()) -
      pair->source.Position(pair->source.mesh->m_vVerts);
    const EVec3f target_delta = pair->target.Position(positions[b->second].data()) -
      pair->target.Position(pair->target.mesh->m_vVerts);
    const double error = (source_delta - target_delta).norm();
    if (!std::isfinite(error) || error > 0.01)
      return fail(L"Bone RBF could not preserve muscle connection: " + ToWideUtf8(pair->id));
    timing.max_connection_error_mm = std::max(timing.max_connection_error_mm, error);
  }

  result.deformed.reserve(outputs.size());
  for (size_t i = 0; i < positions.size(); ++i)
  {
    auto model = std::make_unique<TMesh>();
    model->Set(*outputs[i]);
    std::copy(positions[i].begin(), positions[i].end(), model->m_vVerts);
    model->UpdateNormal();
    result.deformed.push_back(std::move(model));
  }
  result.originals = std::move(outputs);
  timing.rbf_ms = AttachmentElapsedMs(started_rbf);
  std::cout << "[Bone RBF] " << samples.size() << " bone samples; "
    << from.size() << " distinct bone input pairs; max bone residual " << max_error << " mm. "
    << timing.connection_count << " muscle connections; max connection residual "
    << timing.max_connection_error_mm << " mm.\n";
  return true;
}

bool ModeMdlFitMuscleModel::ApplyRegisteredBoneRbf(BoneRbfRunResult& result)
{
  if (result.volume_revision != ImageCore::GetInst()->GetVolumeRevision())
  {
    result.error = L"The CT changed during calculation. Generate the bone iso surface and run PCA again.";
    return false;
  }
  if (result.originals.empty() || result.originals.size() != result.deformed.size())
  {
    result.error = L"No complete Bone RBF result to display.";
    return false;
  }
  InstallDeformedModels(result.originals, result.deformed);
  if (!result.samples.empty())
  {
    m_bone_rbf_samples.swap(result.samples);
    m_sample_bones = std::move(result.sample_bones);
    m_sample_options = result.options;
  }
  if (!result.registered_bones.empty())
  {
    m_registered_bone_vertices.swap(result.registered_bones);
    m_registered_bone_percentage = result.registration_percentage;
  }
  m_show_deformed_landmarks = false;
  return true;
}

void ModeMdlFitMuscleModel::SetShowImportedAttachments(bool show)
{
  m_show_imported_attachments = show;
  RedrawScene();
}

void ModeMdlFitMuscleModel::DrawImportedAttachments() const
{
  if (m_imported_attachments.empty() && m_bone_rbf_samples.empty()) return;
  glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT | GL_POINT_BIT | GL_DEPTH_BUFFER_BIT);
  glDisable(GL_LIGHTING);
  glEnable(GL_DEPTH_TEST);
  glDepthFunc(GL_LEQUAL);
  glPointSize(6.0f);
  glBegin(GL_POINTS);
  for (const auto& pair : m_imported_attachments)
  {
    if (IsModelVisible(pair.source.mesh))
    {
      const EVec3f point = pair.source.Position(pair.source.mesh->m_vVerts);
      glColor3f(1.0f, 0.45f, 0.15f);
      glVertex3fv(point.data());
    }
    if (IsModelVisible(pair.target.mesh))
    {
      const EVec3f point = pair.target.Position(pair.target.mesh->m_vVerts);
      if (pair.direct_bone) glColor3f(0.2f, 1.0f, 0.35f);
      else glColor3f(0.7f, 0.45f, 1.0f);
      glVertex3fv(point.data());
    }
  }
  glColor3f(0.2f, 0.85f, 1.0f);
  for (const auto& sample : m_bone_rbf_samples)
    if (IsModelVisible(sample.mesh))
    {
      const EVec3f point = sample.Position(sample.mesh->m_vVerts);
      glVertex3fv(point.data());
    }
  glEnd();
  glPopAttrib();
}
