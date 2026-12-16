#pragma once

#include "ModeInterface.h"
#include "tmesh.h"
#include "ttrianglesoup.h"
#include <vector>
#include <string>
#include <map>
#include <memory>
#include <windows.h>

struct BoneRbfRunTiming
{
  std::size_t bone_count = 0;
  std::size_t sample_count = 0;
  std::size_t attachment_control_count = 0;
  std::wstring skipped_optional_parts;
  std::wstring cartilage_status;
  std::size_t connection_count = 0;
  std::size_t missing_connection_count = 0;
  double max_connection_error_mm = 0.0;
  double sampling_ms = 0.0;
  double registration_ms = 0.0;
  double rbf_ms = 0.0;
  double rbf_solve_ms = 0.0;
  bool reused_samples = false;
  bool reused_registration = false;
};

struct BoneRbfOptions
{
  int sample_count = 0; // Zero selects the standard per-part counts.
  bool use_attachments = true;
  bool SeedStandardSamples() const { return sample_count == 0 && use_attachments; }
};

class ModeMdlFitMuscleModel : public ModeInterface
{
private:
	// 等値面
	TTriangleSoup m_isosurface;
	bool m_isosurface_transparent;
	bool m_show_isosurface;

	// Landmark
	int m_drag_ct_lmk_id;
	int m_drag_model_lmk_id;
	std::vector <EVec3f> m_ct_landmarks;
	std::vector <EVec3f> m_original_landmarks;
	std::vector <EVec3f> m_deformed_landmarks;
	bool m_show_deformed_landmarks;

	// mesh
	TMesh m_landmark_marker_mesh;
	float m_landmark_marker_radius;

	// .obj model
	std::vector<TMesh*> m_original_models;
	std::vector<TMesh*> m_deformed_models;
	bool m_import_models_as_white = false;
	bool m_models_transparent;
	std::map<TMesh*, TMesh*> m_original_to_deformed;
	std::map<TMesh*, bool> m_model_visibility_map;
	std::map<TMesh*, unsigned> m_model_colors;
	std::map<TMesh*, std::string> m_model_names;

	struct ImportedObj
	{
		std::wstring name, root;
		std::string path;
		EMat3f linear = EMat3f::Identity();
		EVec3f translation = EVec3f::Zero();
		size_t aligned_volume = 0;
	};
	std::map<TMesh*, ImportedObj> m_imported_objs;
	struct AttachmentSurfacePoint
	{
		TMesh* mesh;
		int vertices[3];
		EVec3f weights;
		EVec3f Position(const EVec3f* positions) const;
	};
	struct ImportedAttachment
	{
		std::string id;
		AttachmentSurfacePoint source, target;
		bool direct_bone;
		bool continuity;
	};
	std::vector<ImportedAttachment> m_imported_attachments;
	std::size_t m_missing_connection_count = 0;
	std::wstring m_attachment_template_root;
	std::vector<AttachmentSurfacePoint> m_bone_rbf_samples;
	std::vector<TMesh*> m_sample_bones;
	BoneRbfOptions m_sample_options;
	std::map<TMesh*, std::vector<EVec3f>> m_registered_bone_vertices;
	int m_registered_bone_percentage = 0;
	int m_cartilage_thresholds[2] = {32768, 32768};
	size_t m_iso_volume_revision = 0;
	int m_iso_threshold = 0;
	bool m_show_imported_attachments = true;
	std::wstring m_attachment_workflow_error;

	std::vector<EVec3f> CollectVisibleModelVertices(int& bone_count) const;
	void DrawOriginalModels();
	void DrawDeformedModels();
	void DrawModel(TMesh* model, bool draw_white_transparent) const;
	void DrawImportedAttachments() const;
	void RebuildDeformedModels(const std::vector<TMesh*>& originals);
	void InstallDeformedModels(const std::vector<TMesh*>& originals, std::vector<std::unique_ptr<TMesh>>& copies);
	bool ComputeBoneRbfSamples(const std::vector<TMesh*>& bones, const BoneRbfOptions& options,
		std::vector<AttachmentSurfacePoint>& samples,
		std::wstring& error) const;
	bool CanReuseBoneRbfSamples(const std::vector<TMesh*>& bones, const BoneRbfOptions& options) const;
	bool ResolveBoneRbfRoot(bool use_attachments, std::wstring& root, std::wstring& error) const;
	void UpdateImportedObjPose(TMesh* mesh, const EMat3f& linear, const EVec3f& translation, size_t aligned_volume);
	std::vector<TMesh*> CollectRbfBones(const std::wstring& root) const;
	bool FailAttachmentWorkflow(const std::wstring& message);
	// Internal picking, correction and diagnostic drawing.
	bool PickIsoSurface(const EVec3f& ray_pos, const EVec3f& ray_dir, EVec3f& pos);
	bool PickObjModels(const EVec3f& ray_pos, const EVec3f& ray_dir, EVec3f& pos);
	void DrawPCAAxes();

	ModeMdlFitMuscleModel();
public:
	static ModeMdlFitMuscleModel* GetInst()
	{
		static ModeMdlFitMuscleModel p;
		return &p;
	}

	// オーバーライド
	void LBtnUp(const EVec2i& p, OglForCLI* ogl);
	void RBtnUp(const EVec2i& p, OglForCLI* ogl);
	void MBtnUp(const EVec2i& p, OglForCLI* ogl);
	void LBtnDown(const EVec2i& p, OglForCLI* ogl);
	void RBtnDown(const EVec2i& p, OglForCLI* ogl);
	void MBtnDown(const EVec2i& p, OglForCLI* ogl);
	void LBtnDclk(const EVec2i& p, OglForCLI* ogl);
	void RBtnDclk(const EVec2i& p, OglForCLI* ogl);
	void MBtnDclk(const EVec2i& p, OglForCLI* ogl);
	void MouseMove(const EVec2i& p, OglForCLI* ogl);
	void MouseWheel(const EVec2i& p, short z_delta, OglForCLI* ogl);

	void KeyDown(int nChar);
	void KeyUp(int nChar);

	bool CanLeaveMode();
	void StartMode();

	void DrawScene(const EVec3f& cam_pos, const EVec3f& cam_center);
	//

	void FinishSegmentation();

	void ModelReset();
	bool IsModelVisible(TMesh* mesh) const;

	void GenIsoSurface(const int isovalue, bool full_resolution = false);

	void ImportCTLandmarks(const std::string& fname);
	void ExportCTLandmarks(const std::string& fname);

	void ImportModelLandmarks(const std::string& fname);
	void ExportModelLandmarks(const std::string& fname);

	TMesh* ImportObjFile(const std::string& fname, const std::wstring& model_name, const std::wstring& import_root);
	
	void AlignTemplateByPca();

	void FitModelsByRbf();
	bool ImportAttachmentLandmarks(const std::wstring& filename);
	bool GenerateBoneRbfSamples(const BoneRbfOptions& options);
	void SetCartilageThresholds(int thyroid, int cricoid);
	struct BoneRbfRunResult
	{
		BoneRbfRunTiming timing;
		std::wstring error;

	private:
		friend class ModeMdlFitMuscleModel;
		std::size_t volume_revision = 0;
		int registration_percentage = 0;
		BoneRbfOptions options;
		std::vector<TMesh*> sample_bones;
		std::vector<TMesh*> originals;
		std::vector<std::unique_ptr<TMesh>> deformed;
		std::vector<AttachmentSurfacePoint> samples;
		std::map<TMesh*, std::vector<EVec3f>> registered_bones;
	};
	// The modal progress dialog prevents edits while this reads the template and CT surface.
	bool ComputeRegisteredBoneRbf(int registration_percentage, const BoneRbfOptions& options,
		std::size_t volume, BoneRbfRunResult& result) const;
	bool ApplyRegisteredBoneRbf(BoneRbfRunResult& result);
	void SetShowImportedAttachments(bool show);
	std::wstring GetAttachmentWorkflowError() const;

	void AlignGroundTruthByPca();
	void AlignGroundTruthByIcp();

	void RegisterModelName(TMesh* mesh, const std::string& name);
	std::string GetModelName(TMesh* mesh) const;

	// getter
	TMesh* GetDeformedPair(TMesh* original) const;

	// setter
	void SetModelVisibility(TMesh* mesh, const bool isVisible);
	void SetTransparentFlg(const bool transparent_flg);
	void SetIsoDrawFlg(const bool iso_draw_flg);
	void SetModelColorFlg(const bool model_white_flg);
	void SetModelTransFlg(const bool model_trans_flg);
};

#pragma managed
