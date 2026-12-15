#pragma once



namespace RoiPainter4D {
  using namespace System;
  using namespace System::ComponentModel;
  using namespace System::Collections;
  using namespace System::Windows::Forms;
  using namespace System::Data;
  using namespace System::Drawing;



  /// <summary>
  /// FormRefCurveDeform の概要
  /// </summary>
  public ref class FormRefCurveDeform : public System::Windows::Forms::Form
  {
  private:
    static FormRefCurveDeform^ m_singleton;
    FormRefCurveDeform(void)
    {
      InitializeComponent();
      this->ControlBox = false;
    }

  public:
    static FormRefCurveDeform^ GetInst()
    {
      if (m_singleton == nullptr) {
        m_singleton = gcnew FormRefCurveDeform();
      }
      return m_singleton;
    }

    void InitAllItems();

  protected:
    /// <summary>
    /// 使用中のリソースをすべてクリーンアップします。
    /// </summary>
    ~FormRefCurveDeform()
    {
      if (components)
      {
        delete components;
      }
    }
  private: System::Windows::Forms::NumericUpDown^ m_numbox_cpsize;
  private: System::Windows::Forms::TrackBar^ m_trackbar_mcstride;

  private: System::Windows::Forms::Label^ label1;
  private: System::Windows::Forms::Label^ label2;
  private: System::Windows::Forms::Label^ label3;
  private: System::Windows::Forms::Label^ label4;
  private: System::Windows::Forms::Label^ label5;

  private: System::Windows::Forms::Button^ m_btn_reload_mesh;
  private: System::Windows::Forms::Button^ m_btn_sharestroke;
  private: System::Windows::Forms::Button^ m_btn_loadstate;
  private: System::Windows::Forms::Button^ m_btn_savestate;
  private: System::Windows::Forms::Button^ m_btn_flip_curve_normals;
  private: System::Windows::Forms::Button^ m_btn_genmesh;
  private: System::Windows::Forms::Button^ m_btn_deform;
  private: System::Windows::Forms::Button^ m_btn_undo;

  private: System::Windows::Forms::Button^ m_btn_copy_from_preframe;
  private: System::Windows::Forms::Button^ m_btn_copy_to_allframe;

  private: System::Windows::Forms::CheckBox^ m_cb_only_select_curve;
  private: System::Windows::Forms::Button^ m_btn_deform_all;
  private: System::Windows::Forms::Button^ m_btn_cancel;
  private: System::Windows::Forms::Button^ m_btn_finish;
  private: System::Windows::Forms::GroupBox^ groupBox1;
  private: System::Windows::Forms::Label^ label6;
  private: System::Windows::Forms::Label^ label7;
  private: System::Windows::Forms::Button^ m_btn_export_yaml_config;
  private: System::Windows::Forms::Button^ m_btn_import_mha_meshes;
  private: System::Windows::Forms::Button^ m_btn_toggle_curve_normals;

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
      this->m_btn_genmesh = (gcnew System::Windows::Forms::Button());
      this->m_btn_deform = (gcnew System::Windows::Forms::Button());
      this->m_btn_undo = (gcnew System::Windows::Forms::Button());
      this->m_btn_copy_from_preframe = (gcnew System::Windows::Forms::Button());
      this->m_btn_copy_to_allframe = (gcnew System::Windows::Forms::Button());
      this->m_numbox_cpsize = (gcnew System::Windows::Forms::NumericUpDown());
      this->m_cb_only_select_curve = (gcnew System::Windows::Forms::CheckBox());
      this->m_trackbar_mcstride = (gcnew System::Windows::Forms::TrackBar());
      this->label1 = (gcnew System::Windows::Forms::Label());
      this->label2 = (gcnew System::Windows::Forms::Label());
      this->label3 = (gcnew System::Windows::Forms::Label());
      this->label4 = (gcnew System::Windows::Forms::Label());
      this->label5 = (gcnew System::Windows::Forms::Label());
      this->m_btn_reload_mesh = (gcnew System::Windows::Forms::Button());
      this->m_btn_sharestroke = (gcnew System::Windows::Forms::Button());
      this->m_btn_loadstate = (gcnew System::Windows::Forms::Button());
      this->m_btn_savestate = (gcnew System::Windows::Forms::Button());
      this->m_btn_flip_curve_normals = (gcnew System::Windows::Forms::Button());
      this->m_btn_deform_all = (gcnew System::Windows::Forms::Button());
      this->m_btn_cancel = (gcnew System::Windows::Forms::Button());
      this->m_btn_finish = (gcnew System::Windows::Forms::Button());
      this->groupBox1 = (gcnew System::Windows::Forms::GroupBox());
      this->m_btn_toggle_curve_normals = (gcnew System::Windows::Forms::Button());
      this->label7 = (gcnew System::Windows::Forms::Label());
      this->label6 = (gcnew System::Windows::Forms::Label());
      this->m_btn_export_yaml_config = (gcnew System::Windows::Forms::Button());
      this->m_btn_import_mha_meshes = (gcnew System::Windows::Forms::Button());
      (cli::safe_cast<System::ComponentModel::ISupportInitialize^>(this->m_numbox_cpsize))->BeginInit();
      (cli::safe_cast<System::ComponentModel::ISupportInitialize^>(this->m_trackbar_mcstride))->BeginInit();
      this->groupBox1->SuspendLayout();
      this->SuspendLayout();
      //
      // m_btn_genmesh
      //
      this->m_btn_genmesh->Font = (gcnew System::Drawing::Font(L"MS UI Gothic", 9, System::Drawing::FontStyle::Regular, System::Drawing::GraphicsUnit::Point,
        static_cast<System::Byte>(128)));
      this->m_btn_genmesh->Location = System::Drawing::Point(8, 10);
      this->m_btn_genmesh->Name = L"m_btn_genmesh";
      this->m_btn_genmesh->Size = System::Drawing::Size(137, 26);
      this->m_btn_genmesh->TabIndex = 0;
      this->m_btn_genmesh->Text = L"Create Mesh Models";
      this->m_btn_genmesh->UseVisualStyleBackColor = true;
      this->m_btn_genmesh->Click += gcnew System::EventHandler(this, &FormRefCurveDeform::m_btn_genmesh_Click);
      //
      // m_btn_deform
      //
      this->m_btn_deform->Location = System::Drawing::Point(6, 18);
      this->m_btn_deform->Name = L"m_btn_deform";
      this->m_btn_deform->Size = System::Drawing::Size(138, 36);
      this->m_btn_deform->TabIndex = 1;
      this->m_btn_deform->Text = L"Deform Current Frame";
      this->m_btn_deform->UseVisualStyleBackColor = true;
      this->m_btn_deform->Click += gcnew System::EventHandler(this, &FormRefCurveDeform::m_btn_deform_Click);
      //
      // m_btn_undo
      //
      this->m_btn_undo->Location = System::Drawing::Point(156, 421);
      this->m_btn_undo->Name = L"m_btn_undo";
      this->m_btn_undo->Size = System::Drawing::Size(137, 26);
      this->m_btn_undo->TabIndex = 2;
      this->m_btn_undo->Text = L"UNDO";
      this->m_btn_undo->UseVisualStyleBackColor = true;
      this->m_btn_undo->Click += gcnew System::EventHandler(this, &FormRefCurveDeform::m_btn_undo_Click);
      //
      // m_btn_copy_from_preframe
      //
      this->m_btn_copy_from_preframe->Location = System::Drawing::Point(6, 95);
      this->m_btn_copy_from_preframe->Name = L"m_btn_copy_from_preframe";
      this->m_btn_copy_from_preframe->Size = System::Drawing::Size(138, 36);
      this->m_btn_copy_from_preframe->TabIndex = 1;
      this->m_btn_copy_from_preframe->Text = L"Copy curves from pre_frame";
      this->m_btn_copy_from_preframe->UseVisualStyleBackColor = true;
      this->m_btn_copy_from_preframe->Click += gcnew System::EventHandler(this, &FormRefCurveDeform::m_btn_copy_from_preframe_Click);
      //
      // m_btn_copy_to_allframe
      //
      this->m_btn_copy_to_allframe->Location = System::Drawing::Point(145, 56);
      this->m_btn_copy_to_allframe->Name = L"m_btn_copy_to_allframe";
      this->m_btn_copy_to_allframe->Size = System::Drawing::Size(135, 36);
      this->m_btn_copy_to_allframe->TabIndex = 1;
      this->m_btn_copy_to_allframe->Text = L"Copy curves in this frame to all frame";
      this->m_btn_copy_to_allframe->UseVisualStyleBackColor = true;
      this->m_btn_copy_to_allframe->Click += gcnew System::EventHandler(this, &FormRefCurveDeform::m_btn_copy_to_allframe_Click);
      //
      // m_numbox_cpsize
      //
      this->m_numbox_cpsize->Font = (gcnew System::Drawing::Font(L"MS UI Gothic", 11.5F));
      this->m_numbox_cpsize->Location = System::Drawing::Point(69, 67);
      this->m_numbox_cpsize->Minimum = System::Decimal(gcnew cli::array< System::Int32 >(4) { 1, 0, 0, 0 });
      this->m_numbox_cpsize->Name = L"m_numbox_cpsize";
      this->m_numbox_cpsize->Size = System::Drawing::Size(57, 23);
      this->m_numbox_cpsize->TabIndex = 25;
      this->m_numbox_cpsize->TextAlign = System::Windows::Forms::HorizontalAlignment::Right;
      this->m_numbox_cpsize->Value = System::Decimal(gcnew cli::array< System::Int32 >(4) { 10, 0, 0, 0 });
      this->m_numbox_cpsize->ValueChanged += gcnew System::EventHandler(this, &FormRefCurveDeform::m_numbox_cpsize_ValueChanged);
      //
      // m_cb_only_select_curve
      //
      this->m_cb_only_select_curve->AutoSize = true;
      this->m_cb_only_select_curve->Font = (gcnew System::Drawing::Font(L"MS UI Gothic", 8));
      this->m_cb_only_select_curve->Location = System::Drawing::Point(6, 179);
      this->m_cb_only_select_curve->Name = L"m_cb_only_select_curve";
      this->m_cb_only_select_curve->Size = System::Drawing::Size(148, 15);
      this->m_cb_only_select_curve->TabIndex = 27;
      this->m_cb_only_select_curve->Text = L"Show only selected stroke";
      this->m_cb_only_select_curve->UseVisualStyleBackColor = true;
      this->m_cb_only_select_curve->CheckedChanged += gcnew System::EventHandler(this, &FormRefCurveDeform::m_cb_onlyselectedcurve_CheckedChanged);
      //
      // m_trackbar_mcstride
      //
      this->m_trackbar_mcstride->LargeChange = 1;
      this->m_trackbar_mcstride->Location = System::Drawing::Point(153, 12);
      this->m_trackbar_mcstride->Maximum = 4;
      this->m_trackbar_mcstride->Minimum = 1;
      this->m_trackbar_mcstride->Name = L"m_trackbar_mcstride";
      this->m_trackbar_mcstride->Size = System::Drawing::Size(140, 45);
      this->m_trackbar_mcstride->TabIndex = 28;
      this->m_trackbar_mcstride->Value = 2;
      //
      // label1
      //
      this->label1->AutoSize = true;
      this->label1->Location = System::Drawing::Point(160, 45);
      this->label1->Name = L"label1";
      this->label1->Size = System::Drawing::Size(17, 12);
      this->label1->TabIndex = 29;
      this->label1->Text = L"x1";
      //
      // label2
      //
      this->label2->AutoSize = true;
      this->label2->Location = System::Drawing::Point(197, 45);
      this->label2->Name = L"label2";
      this->label2->Size = System::Drawing::Size(17, 12);
      this->label2->TabIndex = 29;
      this->label2->Text = L"x2";
      //
      // label3
      //
      this->label3->AutoSize = true;
      this->label3->Location = System::Drawing::Point(233, 45);
      this->label3->Name = L"label3";
      this->label3->Size = System::Drawing::Size(17, 12);
      this->label3->TabIndex = 29;
      this->label3->Text = L"x4";
      //
      // label4
      //
      this->label4->AutoSize = true;
      this->label4->Location = System::Drawing::Point(17, 72);
      this->label4->Name = L"label4";
      this->label4->Size = System::Drawing::Size(46, 12);
      this->label4->TabIndex = 26;
      this->label4->Text = L"CP size:";
      //
      // label5
      //
      this->label5->AutoSize = true;
      this->label5->Location = System::Drawing::Point(271, 45);
      this->label5->Name = L"label5";
      this->label5->Size = System::Drawing::Size(17, 12);
      this->label5->TabIndex = 29;
      this->label5->Text = L"x8";
      //
      // m_btn_reload_mesh
      //
      this->m_btn_reload_mesh->Font = (gcnew System::Drawing::Font(L"MS UI Gothic", 9, System::Drawing::FontStyle::Regular, System::Drawing::GraphicsUnit::Point,
        static_cast<System::Byte>(128)));
      this->m_btn_reload_mesh->Location = System::Drawing::Point(8, 38);
      this->m_btn_reload_mesh->Name = L"m_btn_reload_mesh";
      this->m_btn_reload_mesh->Size = System::Drawing::Size(137, 26);
      this->m_btn_reload_mesh->TabIndex = 0;
      this->m_btn_reload_mesh->Text = L"Reload mesh";
      this->m_btn_reload_mesh->UseVisualStyleBackColor = true;
      this->m_btn_reload_mesh->Click += gcnew System::EventHandler(this, &FormRefCurveDeform::m_btn_reload_mesh_Click);
      //
      // m_btn_sharestroke
      //
      this->m_btn_sharestroke->Location = System::Drawing::Point(6, 56);
      this->m_btn_sharestroke->Name = L"m_btn_sharestroke";
      this->m_btn_sharestroke->Size = System::Drawing::Size(138, 36);
      this->m_btn_sharestroke->TabIndex = 1;
      this->m_btn_sharestroke->Text = L"Set as all frame curve";
      this->m_btn_sharestroke->UseVisualStyleBackColor = true;
      this->m_btn_sharestroke->Click += gcnew System::EventHandler(this, &FormRefCurveDeform::m_btn_sharestroke_Click);
      //
      // m_btn_loadstate
      //
      this->m_btn_loadstate->Location = System::Drawing::Point(8, 453);
      this->m_btn_loadstate->Name = L"m_btn_loadstate";
      this->m_btn_loadstate->Size = System::Drawing::Size(137, 26);
      this->m_btn_loadstate->TabIndex = 1;
      this->m_btn_loadstate->Text = L"Load state";
      this->m_btn_loadstate->UseVisualStyleBackColor = true;
      this->m_btn_loadstate->Click += gcnew System::EventHandler(this, &FormRefCurveDeform::m_btn_loadstate_Click);
      //
      // m_btn_savestate
      //
      this->m_btn_savestate->Location = System::Drawing::Point(8, 421);
      this->m_btn_savestate->Name = L"m_btn_savestate";
      this->m_btn_savestate->Size = System::Drawing::Size(137, 26);
      this->m_btn_savestate->TabIndex = 1;
      this->m_btn_savestate->Text = L"Save state";
      this->m_btn_savestate->UseVisualStyleBackColor = true;
      this->m_btn_savestate->Click += gcnew System::EventHandler(this, &FormRefCurveDeform::m_btn_savestate_Click);
      //
      // m_btn_flip_curve_normals
      //
      this->m_btn_flip_curve_normals->Location = System::Drawing::Point(145, 137);
      this->m_btn_flip_curve_normals->Name = L"m_btn_flip_curve_normals";
      this->m_btn_flip_curve_normals->Size = System::Drawing::Size(138, 36);
      this->m_btn_flip_curve_normals->TabIndex = 30;
      this->m_btn_flip_curve_normals->Text = L"Flip curve normals";
      this->m_btn_flip_curve_normals->UseVisualStyleBackColor = true;
      this->m_btn_flip_curve_normals->Click += gcnew System::EventHandler(this, &FormRefCurveDeform::m_btn_flip_curve_normals_Click);
      //
      // m_btn_deform_all
      //
      this->m_btn_deform_all->Location = System::Drawing::Point(145, 18);
      this->m_btn_deform_all->Name = L"m_btn_deform_all";
      this->m_btn_deform_all->Size = System::Drawing::Size(135, 36);
      this->m_btn_deform_all->TabIndex = 31;
      this->m_btn_deform_all->Text = L"Deform All Frame";
      this->m_btn_deform_all->UseVisualStyleBackColor = true;
      this->m_btn_deform_all->Click += gcnew System::EventHandler(this, &FormRefCurveDeform::m_btn_deform_all_Click);
      //
      // m_btn_cancel
      //
      this->m_btn_cancel->Location = System::Drawing::Point(8, 484);
      this->m_btn_cancel->Name = L"m_btn_cancel";
      this->m_btn_cancel->Size = System::Drawing::Size(137, 26);
      this->m_btn_cancel->TabIndex = 32;
      this->m_btn_cancel->Text = L"Cancel";
      this->m_btn_cancel->UseVisualStyleBackColor = true;
      this->m_btn_cancel->Click += gcnew System::EventHandler(this, &FormRefCurveDeform::m_cancel_Click);
      //
      // m_btn_finish
      //
      this->m_btn_finish->Location = System::Drawing::Point(158, 484);
      this->m_btn_finish->Name = L"m_btn_finish";
      this->m_btn_finish->Size = System::Drawing::Size(135, 26);
      this->m_btn_finish->TabIndex = 33;
      this->m_btn_finish->Text = L"Finish Segmentation";
      this->m_btn_finish->UseVisualStyleBackColor = true;
      this->m_btn_finish->Click += gcnew System::EventHandler(this, &FormRefCurveDeform::m_finish_Click);
      //
      // groupBox1
      //
      this->groupBox1->Controls->Add(this->m_btn_toggle_curve_normals);
      this->groupBox1->Controls->Add(this->label7);
      this->groupBox1->Controls->Add(this->label6);
      this->groupBox1->Controls->Add(this->m_btn_sharestroke);
      this->groupBox1->Controls->Add(this->m_btn_copy_from_preframe);
      this->groupBox1->Controls->Add(this->m_btn_flip_curve_normals);
      this->groupBox1->Controls->Add(this->m_btn_deform_all);
      this->groupBox1->Controls->Add(this->m_btn_deform);
      this->groupBox1->Controls->Add(this->m_cb_only_select_curve);
      this->groupBox1->Controls->Add(this->m_btn_copy_to_allframe);
      this->groupBox1->Location = System::Drawing::Point(8, 96);
      this->groupBox1->Name = L"groupBox1";
      this->groupBox1->Size = System::Drawing::Size(285, 290);
      this->groupBox1->TabIndex = 34;
      this->groupBox1->TabStop = false;
      this->groupBox1->Text = L"Stroke ＆ Deformation";
      //
      // m_btn_toggle_curve_normals
      //
      this->m_btn_toggle_curve_normals->Location = System::Drawing::Point(6, 137);
      this->m_btn_toggle_curve_normals->Name = L"m_btn_toggle_curve_normals";
      this->m_btn_toggle_curve_normals->Size = System::Drawing::Size(138, 36);
      this->m_btn_toggle_curve_normals->TabIndex = 34;
      this->m_btn_toggle_curve_normals->Text = L"Toggle curve normals";
      this->m_btn_toggle_curve_normals->UseVisualStyleBackColor = true;
      this->m_btn_toggle_curve_normals->Click += gcnew System::EventHandler(this, &FormRefCurveDeform::m_btn_toggle_curve_normals_Click);
      //
      // label7
      //
      this->label7->AutoSize = true;
      this->label7->Font = (gcnew System::Drawing::Font(L"ＭＳ ゴシック", 9, System::Drawing::FontStyle::Regular, System::Drawing::GraphicsUnit::Point,
        static_cast<System::Byte>(128)));
      this->label7->Location = System::Drawing::Point(4, 242);
      this->label7->Name = L"label7";
      this->label7->Size = System::Drawing::Size(179, 36);
      this->label7->TabIndex = 33;
      this->label7->Text = L"Shift + 左 click - 制御点追加\r\nShift + 左 drag - 制御点移動 \r\nShift + 右 down - 制御点削除";
      this->label7->Click += gcnew System::EventHandler(this, &FormRefCurveDeform::label7_Click);
      //
      // label6
      //
      this->label6->AutoSize = true;
      this->label6->Font = (gcnew System::Drawing::Font(L"ＭＳ ゴシック", 9, System::Drawing::FontStyle::Regular, System::Drawing::GraphicsUnit::Point,
        static_cast<System::Byte>(128)));
      this->label6->Location = System::Drawing::Point(4, 197);
      this->label6->Name = L"label6";
      this->label6->Size = System::Drawing::Size(137, 36);
      this->label6->TabIndex = 32;
      this->label6->Text = L"　 赤: 選択中のcurve\r\n　 黄: 未選択のcurve\r\n緑/青: all frame curve\r\n";
      this->label6->Click += gcnew System::EventHandler(this, &FormRefCurveDeform::label6_Click);
      //
      // m_btn_export_yaml_config
      //
      this->m_btn_export_yaml_config->Location = System::Drawing::Point(8, 392);
      this->m_btn_export_yaml_config->Name = L"m_btn_export_yaml_config";
      this->m_btn_export_yaml_config->Size = System::Drawing::Size(137, 23);
      this->m_btn_export_yaml_config->TabIndex = 35;
      this->m_btn_export_yaml_config->Text = L"Export YAML config...";
      this->m_btn_export_yaml_config->UseVisualStyleBackColor = true;
      this->m_btn_export_yaml_config->Click += gcnew System::EventHandler(this, &FormRefCurveDeform::m_btn_export_yaml_config_Click);
      //
      // m_btn_import_mha_meshes
      //
      this->m_btn_import_mha_meshes->Location = System::Drawing::Point(156, 392);
      this->m_btn_import_mha_meshes->Name = L"m_btn_import_mha_meshes";
      this->m_btn_import_mha_meshes->Size = System::Drawing::Size(137, 23);
      this->m_btn_import_mha_meshes->TabIndex = 34;
      this->m_btn_import_mha_meshes->Text = L"Import MHA meshes...";
      this->m_btn_import_mha_meshes->UseVisualStyleBackColor = true;
      this->m_btn_import_mha_meshes->Click += gcnew System::EventHandler(this, &FormRefCurveDeform::m_btn_import_mha_meshes_Click);
      //
      // FormRefCurveDeform
      //
      this->AutoScaleDimensions = System::Drawing::SizeF(6, 12);
      this->AutoScaleMode = System::Windows::Forms::AutoScaleMode::Font;
      this->ClientSize = System::Drawing::Size(300, 513);
      this->Controls->Add(this->m_btn_import_mha_meshes);
      this->Controls->Add(this->m_btn_export_yaml_config);
      this->Controls->Add(this->groupBox1);
      this->Controls->Add(this->m_btn_finish);
      this->Controls->Add(this->m_btn_undo);
      this->Controls->Add(this->m_btn_cancel);
      this->Controls->Add(this->label5);
      this->Controls->Add(this->label3);
      this->Controls->Add(this->m_btn_loadstate);
      this->Controls->Add(this->label2);
      this->Controls->Add(this->m_btn_savestate);
      this->Controls->Add(this->label1);
      this->Controls->Add(this->m_trackbar_mcstride);
      this->Controls->Add(this->label4);
      this->Controls->Add(this->m_numbox_cpsize);
      this->Controls->Add(this->m_btn_reload_mesh);
      this->Controls->Add(this->m_btn_genmesh);
      this->Name = L"FormRefCurveDeform";
      this->Text = L"RefCurveDeform";
      this->Load += gcnew System::EventHandler(this, &FormRefCurveDeform::FormRefCurveDeform_Load);
      (cli::safe_cast<System::ComponentModel::ISupportInitialize^>(this->m_numbox_cpsize))->EndInit();
      (cli::safe_cast<System::ComponentModel::ISupportInitialize^>(this->m_trackbar_mcstride))->EndInit();
      this->groupBox1->ResumeLayout(false);
      this->groupBox1->PerformLayout();
      this->ResumeLayout(false);
      this->PerformLayout();
    }
#pragma endregion
  private:
    System::Void m_numbox_cpsize_ValueChanged(System::Object^ sender, System::EventArgs^ e);
    System::Void m_cancel_Click         (System::Object^ sender, System::EventArgs^ e);
    System::Void m_finish_Click         (System::Object^ sender, System::EventArgs^ e);
    System::Void m_btn_genmesh_Click    (System::Object^ sender, System::EventArgs^ e);
    System::Void m_btn_reload_mesh_Click(System::Object^ sender, System::EventArgs^ e);
    System::Void m_btn_deform_Click     (System::Object^ sender, System::EventArgs^ e);
    System::Void m_btn_deform_all_Click(System::Object^ sender, System::EventArgs^ e);
    System::Void m_btn_loadstate_Click  (System::Object^ sender, System::EventArgs^ e);
    System::Void m_btn_savestate_Click  (System::Object^ sender, System::EventArgs^ e);
    System::Void m_btn_undo_Click       (System::Object^ sender, System::EventArgs^ e);
    System::Void m_btn_flip_curve_normals_Click (System::Object^ sender, System::EventArgs^ e);
    System::Void m_btn_toggle_curve_normals_Click (System::Object^ sender, System::EventArgs^ e);
    System::Void m_btn_copy_from_preframe_Click(System::Object^ sender, System::EventArgs^ e);
    System::Void m_btn_copy_to_allframe_Click(System::Object^ sender, System::EventArgs^ e);
    System::Void m_btn_sharestroke_Click(System::Object^ sender, System::EventArgs^ e);
    System::Void m_cb_onlyselectedcurve_CheckedChanged(System::Object^ sender, System::EventArgs^ e);
  public:
    int  GetCpSize (){ return static_cast<int>(m_numbox_cpsize->Value); }
    int  GetMcStride(){ return static_cast<int>(m_trackbar_mcstride->Value);}
    bool bVisOnlySelectedCurve(){
      return static_cast<bool>(m_cb_only_select_curve->Checked);
    }
  private: System::Void label6_Click(System::Object^ sender, System::EventArgs^ e) {
    }
  private: System::Void label7_Click(System::Object^ sender, System::EventArgs^ e) {
    }
  private: System::Void FormRefCurveDeform_Load(System::Object^ sender, System::EventArgs^ e) {
    }
  private: System::Void m_btn_export_yaml_config_Click(System::Object^ sender, System::EventArgs^ e);
  private: System::Void m_btn_import_mha_meshes_Click(System::Object^ sender, System::EventArgs^ e);
  };



  inline void FormRefCurveDeform_Show() { FormRefCurveDeform::GetInst()->Show(); }
  inline void FormRefCurveDeform_Hide() { FormRefCurveDeform::GetInst()->Hide(); }
  inline void FormRefCurveDeform_InitAllItems() { FormRefCurveDeform::GetInst()->InitAllItems(); }

  inline int  FormRefCurveDeform_GetCpSize()       { return FormRefCurveDeform::GetInst()->GetCpSize(); }
  inline bool FormRefCurveDeform_VisOnlySelCurve() { return FormRefCurveDeform::GetInst()->bVisOnlySelectedCurve(); }
  inline int  FormRefCurveDeform_GetMcStride()     { return FormRefCurveDeform::GetInst()->GetMcStride(); }
}


