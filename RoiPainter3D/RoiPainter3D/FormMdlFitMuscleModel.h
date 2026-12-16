#pragma once

namespace RoiPainter3D {

	using namespace System;
	using namespace System::ComponentModel;
	using namespace System::Collections;
	using namespace System::Windows::Forms;
	using namespace System::Data;
	using namespace System::Drawing;

	/// <summary>
	/// FormMdlFitMuscleModel の概要
	/// </summary>
	public ref class FormMdlFitMuscleModel : public System::Windows::Forms::Form
	{


	private:
		static FormMdlFitMuscleModel^ m_singleton;
		FormMdlFitMuscleModel(void)
		{
			InitializeComponent();
			m_trackBar_isovalue->SetRange(-1500, 1500);
			m_trackBar_isovalue->Value = 300;
			m_textBox_isovalue->Text = (300).ToString();
			m_check_full_resolution_iso = gcnew CheckBox();
			m_check_full_resolution_iso->AutoSize = true;
			m_check_full_resolution_iso->Location = Point(161, 20);
			m_check_full_resolution_iso->Text = L"元解像度";
			m_check_full_resolution_iso->Checked = true;
			m_groopbox_isosurface->Controls->Add(m_check_full_resolution_iso);
		}


	public:
		static FormMdlFitMuscleModel^ getInst()
		{
			if (m_singleton == nullptr) m_singleton = gcnew FormMdlFitMuscleModel();
			return m_singleton;
		}


	protected:
		/// <summary>
		/// 使用中のリソースをすべてクリーンアップします。
		/// </summary>
		~FormMdlFitMuscleModel()
		{
			if (components)
			{
				delete components;
			}
		}
	private: System::Windows::Forms::Button^ m_btn_import_obj;
	private: System::Windows::Forms::Button^ m_btn_reset;
	private: System::Windows::Forms::GroupBox^ m_groopbox_isosurface;
	private: System::Windows::Forms::Button^ m_btn_gen_iso;
	private: System::Windows::Forms::CheckBox^ m_check_full_resolution_iso;
	private: System::Windows::Forms::TrackBar^ m_trackBar_isovalue;
	private: System::Windows::Forms::TextBox^ m_textBox_isovalue;
	private: System::Windows::Forms::Button^ m_btn_import_model_lmks;
	private: System::Windows::Forms::Button^ m_btn_export_model_lmks;



	private: System::Windows::Forms::Button^ m_btn_finish;
	private: System::Windows::Forms::TreeView^ m_treeView_models;


	private: System::Windows::Forms::CheckBox^ m_checkbox_select_all;
	private: System::Windows::Forms::Button^ m_btn_pca;
	private: System::Windows::Forms::Button^ m_btn_rbf;
	private: System::Windows::Forms::Button^ m_btn_export_model;
	private: System::Windows::Forms::Button^ m_btn_import_ct_lmks;
	private: System::Windows::Forms::Button^ m_btn_export_ct_lmks;
	private: System::Windows::Forms::CheckBox^ m_checkbox_transparent;
	private: System::Windows::Forms::Button^ m_btn_iso_reset;
	private: System::Windows::Forms::CheckBox^ m_checkbox_color;
	private: System::Windows::Forms::CheckBox^ m_checkbox_model_trans;
	private: System::Windows::Forms::Button^ m_btn_export_original;
	private: System::Windows::Forms::Button^ m_btn_gt_pca;
	private: System::Windows::Forms::Button^ m_btn_icp;
	private: System::Windows::Forms::GroupBox^ m_group_bone_rbf;
	private: System::Windows::Forms::Button^ m_btn_import_attachments;
	private: System::Windows::Forms::Button^ m_btn_preview_bone_samples;
	private: System::Windows::Forms::Button^ m_btn_bone_rbf;
	private: System::Windows::Forms::CheckBox^ m_check_show_attachment_points;
	private: System::Windows::Forms::Label^ m_label_bone_registration_percentage;
	private: System::Windows::Forms::NumericUpDown^ m_numeric_bone_registration_percentage;
	private: System::Windows::Forms::NumericUpDown^ m_numeric_bone_samples;
	private: System::Windows::Forms::CheckBox^ m_check_use_attachment_json;
	private: int m_thyroid_threshold = 32768;
	private: int m_cricoid_threshold = 32768;









	protected:

	protected:

	protected:

	private:
		/// <summary>
		/// 必要なデザイナー変数です。
		/// </summary>
		System::ComponentModel::Container ^components;

#pragma region Windows Form Designer generated code
		/// <summary>
		/// デザイナー サポートに必要なメソッドです。このメソッドの内容を
		/// コード エディターで変更しないでください。
		/// </summary>
		void InitializeComponent(void)
		{
			this->m_btn_import_obj = (gcnew System::Windows::Forms::Button());
			this->m_btn_reset = (gcnew System::Windows::Forms::Button());
			this->m_groopbox_isosurface = (gcnew System::Windows::Forms::GroupBox());
			this->m_btn_iso_reset = (gcnew System::Windows::Forms::Button());
			this->m_checkbox_transparent = (gcnew System::Windows::Forms::CheckBox());
			this->m_textBox_isovalue = (gcnew System::Windows::Forms::TextBox());
			this->m_trackBar_isovalue = (gcnew System::Windows::Forms::TrackBar());
			this->m_btn_gen_iso = (gcnew System::Windows::Forms::Button());
			this->m_btn_import_model_lmks = (gcnew System::Windows::Forms::Button());
			this->m_btn_export_model_lmks = (gcnew System::Windows::Forms::Button());
			this->m_btn_finish = (gcnew System::Windows::Forms::Button());
			this->m_treeView_models = (gcnew System::Windows::Forms::TreeView());
			this->m_checkbox_select_all = (gcnew System::Windows::Forms::CheckBox());
			this->m_btn_pca = (gcnew System::Windows::Forms::Button());
			this->m_btn_rbf = (gcnew System::Windows::Forms::Button());
			this->m_btn_export_model = (gcnew System::Windows::Forms::Button());
			this->m_btn_import_ct_lmks = (gcnew System::Windows::Forms::Button());
			this->m_btn_export_ct_lmks = (gcnew System::Windows::Forms::Button());
			this->m_checkbox_color = (gcnew System::Windows::Forms::CheckBox());
			this->m_checkbox_model_trans = (gcnew System::Windows::Forms::CheckBox());
			this->m_btn_export_original = (gcnew System::Windows::Forms::Button());
			this->m_btn_gt_pca = (gcnew System::Windows::Forms::Button());
			this->m_btn_icp = (gcnew System::Windows::Forms::Button());
			this->m_group_bone_rbf = (gcnew System::Windows::Forms::GroupBox());
			this->m_btn_import_attachments = (gcnew System::Windows::Forms::Button());
			this->m_btn_preview_bone_samples = (gcnew System::Windows::Forms::Button());
			this->m_btn_bone_rbf = (gcnew System::Windows::Forms::Button());
			this->m_check_show_attachment_points = (gcnew System::Windows::Forms::CheckBox());
			this->m_label_bone_registration_percentage = (gcnew System::Windows::Forms::Label());
			this->m_numeric_bone_registration_percentage = (gcnew System::Windows::Forms::NumericUpDown());
			this->m_groopbox_isosurface->SuspendLayout();
			this->m_group_bone_rbf->SuspendLayout();
			(cli::safe_cast<System::ComponentModel::ISupportInitialize^>(this->m_trackBar_isovalue))->BeginInit();
			this->SuspendLayout();
			// 
			// m_btn_import_obj
			// 
			this->m_btn_import_obj->Location = System::Drawing::Point(222, 132);
			this->m_btn_import_obj->Name = L"m_btn_import_obj";
			this->m_btn_import_obj->Size = System::Drawing::Size(108, 24);
			this->m_btn_import_obj->TabIndex = 0;
			this->m_btn_import_obj->Text = L"Import Obj";
			this->m_btn_import_obj->UseVisualStyleBackColor = true;
			this->m_btn_import_obj->Click += gcnew System::EventHandler(this, &FormMdlFitMuscleModel::m_btn_import_obj_Click);
			// 
			// m_btn_reset
			// 
			this->m_btn_reset->Location = System::Drawing::Point(336, 221);
			this->m_btn_reset->Name = L"m_btn_reset";
			this->m_btn_reset->Size = System::Drawing::Size(108, 24);
			this->m_btn_reset->TabIndex = 1;
			this->m_btn_reset->Text = L"Models Reset";
			this->m_btn_reset->UseVisualStyleBackColor = true;
			this->m_btn_reset->Click += gcnew System::EventHandler(this, &FormMdlFitMuscleModel::m_btn_reset_Click);
			// 
			// m_groopbox_isosurface
			// 
			this->m_groopbox_isosurface->Controls->Add(this->m_btn_iso_reset);
			this->m_groopbox_isosurface->Controls->Add(this->m_checkbox_transparent);
			this->m_groopbox_isosurface->Controls->Add(this->m_textBox_isovalue);
			this->m_groopbox_isosurface->Controls->Add(this->m_trackBar_isovalue);
			this->m_groopbox_isosurface->Controls->Add(this->m_btn_gen_iso);
			this->m_groopbox_isosurface->Location = System::Drawing::Point(34, 12);
			this->m_groopbox_isosurface->Name = L"m_groopbox_isosurface";
			this->m_groopbox_isosurface->Size = System::Drawing::Size(366, 114);
			this->m_groopbox_isosurface->TabIndex = 2;
			this->m_groopbox_isosurface->TabStop = false;
			this->m_groopbox_isosurface->Text = L"iso surface";
			// 
			// m_btn_iso_reset
			// 
			this->m_btn_iso_reset->Location = System::Drawing::Point(271, 18);
			this->m_btn_iso_reset->Name = L"m_btn_iso_reset";
			this->m_btn_iso_reset->Size = System::Drawing::Size(75, 23);
			this->m_btn_iso_reset->TabIndex = 5;
			this->m_btn_iso_reset->Text = L"iso reset";
			this->m_btn_iso_reset->UseVisualStyleBackColor = true;
			this->m_btn_iso_reset->Click += gcnew System::EventHandler(this, &FormMdlFitMuscleModel::m_btn_iso_reset_Click);
			// 
			// m_checkbox_transparent
			// 
			this->m_checkbox_transparent->AutoSize = true;
			this->m_checkbox_transparent->Location = System::Drawing::Point(70, 20);
			this->m_checkbox_transparent->Name = L"m_checkbox_transparent";
			this->m_checkbox_transparent->Size = System::Drawing::Size(85, 16);
			this->m_checkbox_transparent->TabIndex = 4;
			this->m_checkbox_transparent->Text = L"Transparent";
			this->m_checkbox_transparent->UseVisualStyleBackColor = true;
			// 
			// m_textBox_isovalue
			// 
			this->m_textBox_isovalue->Location = System::Drawing::Point(6, 18);
			this->m_textBox_isovalue->Name = L"m_textBox_isovalue";
			this->m_textBox_isovalue->Size = System::Drawing::Size(58, 19);
			this->m_textBox_isovalue->TabIndex = 2;
			this->m_textBox_isovalue->TextChanged += gcnew System::EventHandler(this, &FormMdlFitMuscleModel::m_textBox_isovalue_TextChanged);
			// 
			// m_trackBar_isovalue
			// 
			this->m_trackBar_isovalue->Location = System::Drawing::Point(24, 42);
			this->m_trackBar_isovalue->Name = L"m_trackBar_isovalue";
			this->m_trackBar_isovalue->Size = System::Drawing::Size(272, 45);
			this->m_trackBar_isovalue->TabIndex = 1;
			this->m_trackBar_isovalue->Scroll += gcnew System::EventHandler(this, &FormMdlFitMuscleModel::m_trackBar_isovalue_Scroll);
			// 
			// m_btn_gen_iso
			// 
			this->m_btn_gen_iso->Location = System::Drawing::Point(96, 87);
			this->m_btn_gen_iso->Name = L"m_btn_gen_iso";
			this->m_btn_gen_iso->Size = System::Drawing::Size(130, 22);
			this->m_btn_gen_iso->TabIndex = 0;
			this->m_btn_gen_iso->Text = L"Generate IsoSurface";
			this->m_btn_gen_iso->UseVisualStyleBackColor = true;
			this->m_btn_gen_iso->Click += gcnew System::EventHandler(this, &FormMdlFitMuscleModel::m_btn_gen_iso_Click);
			// 
			// m_btn_import_model_lmks
			// 
			this->m_btn_import_model_lmks->Location = System::Drawing::Point(222, 162);
			this->m_btn_import_model_lmks->Name = L"m_btn_import_model_lmks";
			this->m_btn_import_model_lmks->Size = System::Drawing::Size(108, 24);
			this->m_btn_import_model_lmks->TabIndex = 3;
			this->m_btn_import_model_lmks->Text = L"Import LMKs mdl";
			this->m_btn_import_model_lmks->UseVisualStyleBackColor = true;
			this->m_btn_import_model_lmks->Click += gcnew System::EventHandler(this, &FormMdlFitMuscleModel::m_btn_import_model_lmks_Click);
			// 
			// m_btn_export_model_lmks
			// 
			this->m_btn_export_model_lmks->Location = System::Drawing::Point(336, 162);
			this->m_btn_export_model_lmks->Name = L"m_btn_export_model_lmks";
			this->m_btn_export_model_lmks->Size = System::Drawing::Size(108, 24);
			this->m_btn_export_model_lmks->TabIndex = 4;
			this->m_btn_export_model_lmks->Text = L"Export LMKs mdl";
			this->m_btn_export_model_lmks->UseVisualStyleBackColor = true;
			this->m_btn_export_model_lmks->Click += gcnew System::EventHandler(this, &FormMdlFitMuscleModel::m_btn_export_model_lmks_Click);
			// 
			// m_btn_finish
			// 
			this->m_btn_finish->Location = System::Drawing::Point(222, 221);
			this->m_btn_finish->Name = L"m_btn_finish";
			this->m_btn_finish->Size = System::Drawing::Size(108, 24);
			this->m_btn_finish->TabIndex = 5;
			this->m_btn_finish->Text = L"Finish";
			this->m_btn_finish->UseVisualStyleBackColor = true;
			this->m_btn_finish->Click += gcnew System::EventHandler(this, &FormMdlFitMuscleModel::m_btn_finish_Click);
			// 
			// m_treeView_models
			// 
			this->m_treeView_models->CheckBoxes = true;
			this->m_treeView_models->Location = System::Drawing::Point(34, 132);
			this->m_treeView_models->Name = L"m_treeView_models";
			this->m_treeView_models->Size = System::Drawing::Size(165, 192);
			this->m_treeView_models->TabIndex = 6;
			this->m_treeView_models->AfterCheck += gcnew System::Windows::Forms::TreeViewEventHandler(this, &FormMdlFitMuscleModel::m_treeView_models_AfterCheck);
			// 
			// m_checkbox_select_all
			// 
			this->m_checkbox_select_all->AutoSize = true;
			this->m_checkbox_select_all->Checked = true;
			this->m_checkbox_select_all->CheckState = System::Windows::Forms::CheckState::Checked;
			this->m_checkbox_select_all->Location = System::Drawing::Point(34, 330);
			this->m_checkbox_select_all->Name = L"m_checkbox_select_all";
			this->m_checkbox_select_all->Size = System::Drawing::Size(74, 16);
			this->m_checkbox_select_all->TabIndex = 9;
			this->m_checkbox_select_all->Text = L"Select All";
			this->m_checkbox_select_all->ThreeState = true;
			this->m_checkbox_select_all->UseVisualStyleBackColor = true;
			this->m_checkbox_select_all->Click += gcnew System::EventHandler(this, &FormMdlFitMuscleModel::m_checkbox_select_all_Click);
			// 
			// m_btn_pca
			// 
			this->m_btn_pca->Location = System::Drawing::Point(222, 251);
			this->m_btn_pca->Name = L"m_btn_pca";
			this->m_btn_pca->Size = System::Drawing::Size(108, 24);
			this->m_btn_pca->TabIndex = 10;
			this->m_btn_pca->Text = L"PCA";
			this->m_btn_pca->UseVisualStyleBackColor = true;
			this->m_btn_pca->Click += gcnew System::EventHandler(this, &FormMdlFitMuscleModel::m_btn_pca_Click);
			// 
			// m_btn_rbf
			// 
			this->m_btn_rbf->Location = System::Drawing::Point(336, 251);
			this->m_btn_rbf->Name = L"m_btn_rbf";
			this->m_btn_rbf->Size = System::Drawing::Size(108, 24);
			this->m_btn_rbf->TabIndex = 11;
			this->m_btn_rbf->Text = L"Manual RBF";
			this->m_btn_rbf->UseVisualStyleBackColor = true;
			this->m_btn_rbf->Click += gcnew System::EventHandler(this, &FormMdlFitMuscleModel::m_btn_rbf_Click);
			// 
			// m_btn_export_model
			// 
			this->m_btn_export_model->Location = System::Drawing::Point(336, 132);
			this->m_btn_export_model->Name = L"m_btn_export_model";
			this->m_btn_export_model->Size = System::Drawing::Size(108, 24);
			this->m_btn_export_model->TabIndex = 12;
			this->m_btn_export_model->Text = L"Export Deform Model";
			this->m_btn_export_model->UseVisualStyleBackColor = true;
			this->m_btn_export_model->Click += gcnew System::EventHandler(this, &FormMdlFitMuscleModel::m_btn_export_model_Click);
			// 
			// m_btn_import_ct_lmks
			// 
			this->m_btn_import_ct_lmks->Location = System::Drawing::Point(222, 192);
			this->m_btn_import_ct_lmks->Name = L"m_btn_import_ct_lmks";
			this->m_btn_import_ct_lmks->Size = System::Drawing::Size(108, 24);
			this->m_btn_import_ct_lmks->TabIndex = 13;
			this->m_btn_import_ct_lmks->Text = L"Import LMKs CT";
			this->m_btn_import_ct_lmks->UseVisualStyleBackColor = true;
			this->m_btn_import_ct_lmks->Click += gcnew System::EventHandler(this, &FormMdlFitMuscleModel::m_btn_import_ct_lmks_Click);
			// 
			// m_btn_export_ct_lmks
			// 
			this->m_btn_export_ct_lmks->Location = System::Drawing::Point(336, 192);
			this->m_btn_export_ct_lmks->Name = L"m_btn_export_ct_lmks";
			this->m_btn_export_ct_lmks->Size = System::Drawing::Size(107, 23);
			this->m_btn_export_ct_lmks->TabIndex = 14;
			this->m_btn_export_ct_lmks->Text = L"Export LMKs CT";
			this->m_btn_export_ct_lmks->UseVisualStyleBackColor = true;
			this->m_btn_export_ct_lmks->Click += gcnew System::EventHandler(this, &FormMdlFitMuscleModel::m_btn_export_ct_lmks_Click);
			// 
			// m_checkbox_color
			// 
			this->m_checkbox_color->AutoSize = true;
			this->m_checkbox_color->Checked = true;
			this->m_checkbox_color->Location = System::Drawing::Point(224, 334);
			this->m_checkbox_color->Name = L"m_checkbox_color";
			this->m_checkbox_color->Size = System::Drawing::Size(70, 16);
			this->m_checkbox_color->TabIndex = 15;
			this->m_checkbox_color->Text = L"Color OBJ";
			this->m_checkbox_color->UseVisualStyleBackColor = true;
			// 
			// m_checkbox_model_trans
			// 
			this->m_checkbox_model_trans->AutoSize = true;
			this->m_checkbox_model_trans->Location = System::Drawing::Point(307, 334);
			this->m_checkbox_model_trans->Name = L"m_checkbox_model_trans";
			this->m_checkbox_model_trans->Size = System::Drawing::Size(87, 16);
			this->m_checkbox_model_trans->TabIndex = 16;
			this->m_checkbox_model_trans->Text = L"Model Trans";
			this->m_checkbox_model_trans->UseVisualStyleBackColor = true;
			// 
			// m_btn_export_original
			// 
			this->m_btn_export_original->Location = System::Drawing::Point(222, 282);
			this->m_btn_export_original->Name = L"m_btn_export_original";
			this->m_btn_export_original->Size = System::Drawing::Size(108, 23);
			this->m_btn_export_original->TabIndex = 17;
			this->m_btn_export_original->Text = L"Export Original";
			this->m_btn_export_original->UseVisualStyleBackColor = true;
			this->m_btn_export_original->Click += gcnew System::EventHandler(this, &FormMdlFitMuscleModel::m_btn_export_original_Click);
			// 
			// m_btn_gt_pca
			// 
			this->m_btn_gt_pca->Location = System::Drawing::Point(336, 282);
			this->m_btn_gt_pca->Name = L"m_btn_gt_pca";
			this->m_btn_gt_pca->Size = System::Drawing::Size(106, 22);
			this->m_btn_gt_pca->TabIndex = 18;
			this->m_btn_gt_pca->Text = L"GT PCA";
			this->m_btn_gt_pca->UseVisualStyleBackColor = true;
			this->m_btn_gt_pca->Click += gcnew System::EventHandler(this, &FormMdlFitMuscleModel::m_btn_gt_pca_Click);
			// 
			// m_btn_icp
			// 
			this->m_btn_icp->Location = System::Drawing::Point(222, 311);
			this->m_btn_icp->Name = L"m_btn_icp";
			this->m_btn_icp->Size = System::Drawing::Size(108, 23);
			this->m_btn_icp->TabIndex = 19;
			this->m_btn_icp->Text = L"ICP";
			this->m_btn_icp->UseVisualStyleBackColor = true;
			this->m_btn_icp->Click += gcnew System::EventHandler(this, &FormMdlFitMuscleModel::m_btn_icp_Click);
			// Bone-based RBF
			this->m_group_bone_rbf->Location = System::Drawing::Point(34, 358);
			this->m_group_bone_rbf->Name = L"m_group_bone_rbf";
			this->m_group_bone_rbf->Size = System::Drawing::Size(410, 135);
			this->m_group_bone_rbf->TabIndex = 24;
			this->m_group_bone_rbf->TabStop = false;
			this->m_group_bone_rbf->Text = L"Bone-based RBF";
			this->m_group_bone_rbf->Controls->Add(this->m_btn_import_attachments);
			this->m_group_bone_rbf->Controls->Add(this->m_btn_preview_bone_samples);
			this->m_group_bone_rbf->Controls->Add(this->m_btn_bone_rbf);
			this->m_group_bone_rbf->Controls->Add(this->m_check_show_attachment_points);
			this->m_group_bone_rbf->Controls->Add(this->m_label_bone_registration_percentage);
			this->m_group_bone_rbf->Controls->Add(this->m_numeric_bone_registration_percentage);
			auto cartilage = gcnew System::Windows::Forms::Button();
			cartilage->Location = System::Drawing::Point(10, 75);
			cartilage->Size = System::Drawing::Size(140, 24);
			cartilage->Text = L"CT軟骨の登録設定…";
			cartilage->Click += gcnew System::EventHandler(this, &FormMdlFitMuscleModel::m_btn_cartilage_thresholds_Click);
			this->m_group_bone_rbf->Controls->Add(cartilage);
			auto sample_label = gcnew System::Windows::Forms::Label();
			sample_label->AutoSize = true;
			sample_label->Location = System::Drawing::Point(164, 81);
			sample_label->Text = L"骨サンプル合計（0＝標準）";
			this->m_group_bone_rbf->Controls->Add(sample_label);
			this->m_numeric_bone_samples = gcnew System::Windows::Forms::NumericUpDown();
			this->m_numeric_bone_samples->Location = System::Drawing::Point(335, 77);
			this->m_numeric_bone_samples->Size = System::Drawing::Size(65, 20);
			this->m_numeric_bone_samples->Minimum = System::Decimal(0);
			this->m_numeric_bone_samples->Maximum = System::Decimal(10000);
			this->m_numeric_bone_samples->ThousandsSeparator = true;
			this->m_numeric_bone_samples->AccessibleName = L"骨サンプル合計";
			this->m_group_bone_rbf->Controls->Add(this->m_numeric_bone_samples);
			this->m_check_use_attachment_json = gcnew System::Windows::Forms::CheckBox();
			this->m_check_use_attachment_json->AutoSize = true;
			this->m_check_use_attachment_json->Checked = true;
			this->m_check_use_attachment_json->Location = System::Drawing::Point(12, 106);
			this->m_check_use_attachment_json->Text = L"起始停止JSONを使用（付着点・筋接続）";
			this->m_group_bone_rbf->Controls->Add(this->m_check_use_attachment_json);
			this->m_label_bone_registration_percentage->AutoSize = true;
			this->m_label_bone_registration_percentage->Location = System::Drawing::Point(196, 56);
			this->m_label_bone_registration_percentage->Text = L"Bone registration (%)";
			this->m_numeric_bone_registration_percentage->Location = System::Drawing::Point(335, 52);
			this->m_numeric_bone_registration_percentage->Size = System::Drawing::Size(65, 20);
			this->m_numeric_bone_registration_percentage->Minimum = System::Decimal(1);
			this->m_numeric_bone_registration_percentage->Maximum = System::Decimal(100);
			this->m_numeric_bone_registration_percentage->Value = System::Decimal(50);
			this->m_numeric_bone_registration_percentage->TabIndex = 4;
			this->m_numeric_bone_registration_percentage->AccessibleName = L"Bone registration percentage";
			this->m_btn_import_attachments->Location = System::Drawing::Point(10, 20);
			this->m_btn_import_attachments->Name = L"m_btn_import_attachments";
			this->m_btn_import_attachments->Size = System::Drawing::Size(155, 24);
			this->m_btn_import_attachments->TabIndex = 0;
			this->m_btn_import_attachments->Text = L"Import Attachments JSON";
			this->m_btn_import_attachments->UseVisualStyleBackColor = true;
			this->m_btn_import_attachments->Click += gcnew System::EventHandler(this, &FormMdlFitMuscleModel::m_btn_import_attachments_Click);
			this->m_btn_preview_bone_samples->Location = System::Drawing::Point(173, 20);
			this->m_btn_preview_bone_samples->Name = L"m_btn_preview_bone_samples";
			this->m_btn_preview_bone_samples->Size = System::Drawing::Size(130, 24);
			this->m_btn_preview_bone_samples->TabIndex = 1;
			this->m_btn_preview_bone_samples->Text = L"Preview Bone Samples";
			this->m_btn_preview_bone_samples->UseVisualStyleBackColor = true;
			this->m_btn_preview_bone_samples->Click += gcnew System::EventHandler(this, &FormMdlFitMuscleModel::m_btn_preview_bone_samples_Click);
			this->m_btn_bone_rbf->Location = System::Drawing::Point(311, 20);
			this->m_btn_bone_rbf->Name = L"m_btn_bone_rbf";
			this->m_btn_bone_rbf->Size = System::Drawing::Size(89, 24);
			this->m_btn_bone_rbf->TabIndex = 2;
			this->m_btn_bone_rbf->Text = L"Run Bone RBF";
			this->m_btn_bone_rbf->UseVisualStyleBackColor = true;
			this->m_btn_bone_rbf->Click += gcnew System::EventHandler(this, &FormMdlFitMuscleModel::m_btn_bone_rbf_Click);
			this->m_check_show_attachment_points->AutoSize = true;
			this->m_check_show_attachment_points->Checked = true;
			this->m_check_show_attachment_points->Location = System::Drawing::Point(12, 55);
			this->m_check_show_attachment_points->Name = L"m_check_show_attachment_points";
			this->m_check_show_attachment_points->TabIndex = 3;
			this->m_check_show_attachment_points->Text = L"Show attachment points";
			this->m_check_show_attachment_points->UseVisualStyleBackColor = true;
			this->m_check_show_attachment_points->CheckedChanged += gcnew System::EventHandler(this, &FormMdlFitMuscleModel::m_check_show_attachment_points_CheckedChanged);
			// 
			// FormMdlFitMuscleModel
			// 
			this->AutoScaleDimensions = System::Drawing::SizeF(6, 12);
			this->AutoScaleMode = System::Windows::Forms::AutoScaleMode::Font;
			this->ClientSize = System::Drawing::Size(500, 507);
			this->Controls->Add(this->m_group_bone_rbf);
			this->Controls->Add(this->m_btn_icp);
			this->Controls->Add(this->m_btn_gt_pca);
			this->Controls->Add(this->m_btn_export_original);
			this->Controls->Add(this->m_checkbox_model_trans);
			this->Controls->Add(this->m_checkbox_color);
			this->Controls->Add(this->m_btn_export_ct_lmks);
			this->Controls->Add(this->m_btn_import_ct_lmks);
			this->Controls->Add(this->m_btn_export_model);
			this->Controls->Add(this->m_btn_rbf);
			this->Controls->Add(this->m_btn_pca);
			this->Controls->Add(this->m_checkbox_select_all);
			this->Controls->Add(this->m_treeView_models);
			this->Controls->Add(this->m_btn_finish);
			this->Controls->Add(this->m_btn_export_model_lmks);
			this->Controls->Add(this->m_btn_import_model_lmks);
			this->Controls->Add(this->m_groopbox_isosurface);
			this->Controls->Add(this->m_btn_reset);
			this->Controls->Add(this->m_btn_import_obj);
			this->Name = L"FormMdlFitMuscleModel";
			this->Text = L"FormMdlFitMuscleModel";
			this->m_groopbox_isosurface->ResumeLayout(false);
			this->m_groopbox_isosurface->PerformLayout();
			this->m_group_bone_rbf->ResumeLayout(false);
			this->m_group_bone_rbf->PerformLayout();
			(cli::safe_cast<System::ComponentModel::ISupportInitialize^>(this->m_trackBar_isovalue))->EndInit();
			this->ResumeLayout(false);
			this->PerformLayout();

		}
#pragma endregion
	private: System::Void m_btn_import_obj_Click(System::Object^ sender, System::EventArgs^ e);
	private: System::Void m_btn_gen_iso_Click(System::Object^ sender, System::EventArgs^ e);
	private: System::Void m_trackBar_isovalue_Scroll(System::Object^ sender, System::EventArgs^ e);
	private: System::Void m_textBox_isovalue_TextChanged(System::Object^ sender, System::EventArgs^ e);
	private: System::Void m_btn_export_model_lmks_Click(System::Object^ sender, System::EventArgs^ e);
	private: System::Void m_btn_import_model_lmks_Click(System::Object^ sender, System::EventArgs^ e);
	private: System::Void m_btn_reset_Click(System::Object^ sender, System::EventArgs^ e);
	private: System::Void m_btn_finish_Click(System::Object^ sender, System::EventArgs^ e);
	private: System::Void m_treeView_models_AfterCheck(System::Object^ sender, System::Windows::Forms::TreeViewEventArgs^ e);
	private: System::Void m_checkbox_select_all_Click(System::Object^ seder, System::EventArgs^ e);
	private: System::Void m_btn_pca_Click(System::Object^ sender, System::EventArgs^ e);
	private: System::Void m_btn_rbf_Click(System::Object^ sender, System::EventArgs^ e);
	private: System::Void m_btn_export_model_Click(System::Object^ sender, System::EventArgs^ e);
	private: System::Void m_btn_export_ct_lmks_Click(System::Object^ sender, System::EventArgs^ e);
	private: System::Void m_btn_import_ct_lmks_Click(System::Object^ sender, System::EventArgs^ e);
	private: System::Void m_btn_iso_reset_Click(System::Object^ sender, System::EventArgs^ e);
  private: System::Void m_btn_export_original_Click(System::Object^ sender, System::EventArgs^ e);
  private: System::Void m_btn_gt_pca_Click(System::Object^ sender, System::EventArgs^ e);
	private: System::Void m_btn_icp_Click(System::Object^ sender, System::EventArgs^ e);
	private: System::Void m_btn_import_attachments_Click(System::Object^ sender, System::EventArgs^ e);
	private: System::Void m_btn_preview_bone_samples_Click(System::Object^ sender, System::EventArgs^ e);
	private: System::Void m_btn_bone_rbf_Click(System::Object^ sender, System::EventArgs^ e);
	private: System::Void m_btn_cartilage_thresholds_Click(System::Object^ sender, System::EventArgs^ e);
	private: System::Void m_check_show_attachment_points_CheckedChanged(System::Object^ sender, System::EventArgs^ e);

	private: void ImportModelFileNode(String^ filePath, TreeNode^ parentNode, String^ importRoot);
	private: void ExportModelTree(int rootIndex, String^ folderName, String^ emptyMessage);
	private: void ImportModelDirectory(String^ dirPath, TreeNode^ parentNode, String^ importRoot);
	private: void CreateDeformModelTreeView();
	private: void SetAllNodesCheckedState(TreeNodeCollection^ nodes, bool isChecked);
	private: void CountCheckedNodes(TreeNodeCollection^ nodes, int% totalCount, int% checkedCount);
	private: void UpdateMasterCheckboxState();

};

	inline void formMdlFitMuscle_Show() { FormMdlFitMuscleModel::getInst()->Show(); }
	inline void formMdlFitMuscle_Hide() { FormMdlFitMuscleModel::getInst()->Hide(); }


}
