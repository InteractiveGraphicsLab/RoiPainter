#pragma once



namespace RoiPainter3D {
  using namespace System;
  using namespace System::ComponentModel;
  using namespace System::Collections;
  using namespace System::Windows::Forms;
  using namespace System::Data;
  using namespace System::Drawing;

  /// <summary>
  /// FormSegRGrow の概要
  /// </summary>
  public ref class FormSegRGrow : public System::Windows::Forms::Form
  {
  private:
    static FormSegRGrow^ m_singleton;
    FormSegRGrow(void)
    {
      InitializeComponent();
      this->ControlBox = false;
    }
  public:
    static FormSegRGrow^ GetInst()
    {
      if (m_singleton == nullptr) m_singleton = gcnew FormSegRGrow();
      return m_singleton;
    }

    void InitAllItems(short volMin, short volMax);
    bool DoLimitIteration(){ return checkBox_limititeration->Checked; }
    int  GetMaxIteration() { return trackBar_maxiteration->Value; }
    int  GetGuardVoxels () { return trackBar_guard->Value; }

  protected:
    /// <summary>
    /// 使用中のリソースをすべてクリーンアップします。
    /// </summary>
    ~FormSegRGrow()
    {
      if (components)
      {
        delete components;
      }
    }

  private:
    System::Windows::Forms::Label^ label1;
    System::Windows::Forms::Label^ label2;
    System::Windows::Forms::Label^ label3;
    System::Windows::Forms::Label^ label4;
    System::Windows::Forms::Label^ label_guard;

    System::Windows::Forms::Button^  btn_thresholding;
    System::Windows::Forms::Button^  btn_rgrow;
    System::Windows::Forms::Button^  btn_erode;
    System::Windows::Forms::Button^  btn_fillhole;
    System::Windows::Forms::Button^  btn_dilate;
    System::Windows::Forms::Button^  btn_finish;
    System::Windows::Forms::Button^  btn_cancel;
    System::Windows::Forms::CheckBox^ checkBox_limititeration;
    System::Windows::Forms::TextBox^  textBox_max;
    System::Windows::Forms::TextBox^  textBox_min;
    System::Windows::Forms::TextBox^  textBox_guard;
    System::Windows::Forms::TextBox^  textBox_maxiteration;
    System::Windows::Forms::TrackBar^ trackbar_max;
    System::Windows::Forms::TrackBar^ trackbar_min;
    System::Windows::Forms::TrackBar^ trackBar_guard;
    System::Windows::Forms::TrackBar^ trackBar_maxiteration;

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
      this->label1 = (gcnew System::Windows::Forms::Label());
      this->label2 = (gcnew System::Windows::Forms::Label());
      this->label3 = (gcnew System::Windows::Forms::Label());
      this->label4 = (gcnew System::Windows::Forms::Label());
      this->label_guard = (gcnew System::Windows::Forms::Label());
      this->btn_thresholding = (gcnew System::Windows::Forms::Button());
      this->btn_rgrow = (gcnew System::Windows::Forms::Button());
      this->btn_erode = (gcnew System::Windows::Forms::Button());
      this->btn_dilate = (gcnew System::Windows::Forms::Button());
      this->btn_fillhole = (gcnew System::Windows::Forms::Button());
      this->btn_cancel = (gcnew System::Windows::Forms::Button());
      this->btn_finish = (gcnew System::Windows::Forms::Button());
      this->trackbar_max = (gcnew System::Windows::Forms::TrackBar());
      this->trackbar_min = (gcnew System::Windows::Forms::TrackBar());
      this->trackBar_guard = (gcnew System::Windows::Forms::TrackBar());
      this->trackBar_maxiteration = (gcnew System::Windows::Forms::TrackBar());
      this->checkBox_limititeration = (gcnew System::Windows::Forms::CheckBox());
      this->textBox_max = (gcnew System::Windows::Forms::TextBox());
      this->textBox_min = (gcnew System::Windows::Forms::TextBox());
      this->textBox_guard = (gcnew System::Windows::Forms::TextBox());
      this->textBox_maxiteration = (gcnew System::Windows::Forms::TextBox());
      (cli::safe_cast<System::ComponentModel::ISupportInitialize^>(this->trackBar_maxiteration))->BeginInit();
      (cli::safe_cast<System::ComponentModel::ISupportInitialize^>(this->trackbar_max))->BeginInit();
      (cli::safe_cast<System::ComponentModel::ISupportInitialize^>(this->trackbar_min))->BeginInit();
      (cli::safe_cast<System::ComponentModel::ISupportInitialize^>(this->trackBar_guard))->BeginInit();
      this->SuspendLayout();
      // 
      // label1
      // 
      this->label1->AutoSize = true;
      this->label1->Font = (gcnew System::Drawing::Font(L"Consolas", 11.25F, System::Drawing::FontStyle::Regular, System::Drawing::GraphicsUnit::Point,
        static_cast<System::Byte>(0)));
      this->label1->Location = System::Drawing::Point(11, 5);
      this->label1->Name = L"label1";
      this->label1->Size = System::Drawing::Size(240, 72);
      this->label1->TabIndex = 0;
      this->label1->Text = L"Shift + L click : place seed\r\nShift + L drag  : move seed\r\nShift + R click : dele"
        L"te seed\r\nCtrl  + L drag  : cut stroke";
      // 
      // btn_thresholding
      // 
      this->btn_thresholding->Font = (gcnew System::Drawing::Font(L"メイリオ", 9.75F, System::Drawing::FontStyle::Bold, System::Drawing::GraphicsUnit::Point,
        static_cast<System::Byte>(128)));
      this->btn_thresholding->ImageAlign = System::Drawing::ContentAlignment::MiddleLeft;
      this->btn_thresholding->Location = System::Drawing::Point(24, 277);
      this->btn_thresholding->Name = L"btn_thresholding";
      this->btn_thresholding->Size = System::Drawing::Size(200, 28);
      this->btn_thresholding->TabIndex = 8;
      this->btn_thresholding->Text = L"Thresholding";
      this->btn_thresholding->TextAlign = System::Drawing::ContentAlignment::MiddleLeft;
      this->btn_thresholding->UseVisualStyleBackColor = true;
      this->btn_thresholding->Click += gcnew System::EventHandler(this, &FormSegRGrow::btn_thresholding_Click);
      // 
      // btn_rgrow
      // 
      this->btn_rgrow->Font = (gcnew System::Drawing::Font(L"メイリオ", 9.75F, System::Drawing::FontStyle::Bold, System::Drawing::GraphicsUnit::Point,
        static_cast<System::Byte>(128)));
      this->btn_rgrow->Location = System::Drawing::Point(24, 312);
      this->btn_rgrow->Name = L"btn_rgrow";
      this->btn_rgrow->Size = System::Drawing::Size(200, 28);
      this->btn_rgrow->TabIndex = 9;
      this->btn_rgrow->Text = L"Region Growing";
      this->btn_rgrow->TextAlign = System::Drawing::ContentAlignment::MiddleLeft;
      this->btn_rgrow->UseVisualStyleBackColor = true;
      this->btn_rgrow->Click += gcnew System::EventHandler(this, &FormSegRGrow::btn_rgrow_Click);
      // 
      // btn_erode
      // 
      this->btn_erode->Font = (gcnew System::Drawing::Font(L"メイリオ", 9.75F, System::Drawing::FontStyle::Bold, System::Drawing::GraphicsUnit::Point,
        static_cast<System::Byte>(128)));
      this->btn_erode->Location = System::Drawing::Point(12, 360);
      this->btn_erode->Name = L"btn_erode";
      this->btn_erode->Size = System::Drawing::Size(69, 25);
      this->btn_erode->TabIndex = 11;
      this->btn_erode->Text = L"erode";
      this->btn_erode->UseVisualStyleBackColor = true;
      this->btn_erode->Click += gcnew System::EventHandler(this, &FormSegRGrow::btn_erode_Click);
      // 
      // btn_fillhole
      // 
      this->btn_fillhole->Font = (gcnew System::Drawing::Font(L"メイリオ", 9.75F, System::Drawing::FontStyle::Bold, System::Drawing::GraphicsUnit::Point,
        static_cast<System::Byte>(128)));
      this->btn_fillhole->Location = System::Drawing::Point(162, 360);
      this->btn_fillhole->Name = L"btn_fillhole";
      this->btn_fillhole->Size = System::Drawing::Size(69, 25);
      this->btn_fillhole->TabIndex = 12;
      this->btn_fillhole->Text = L"fillhole";
      this->btn_fillhole->UseVisualStyleBackColor = true;
      this->btn_fillhole->Click += gcnew System::EventHandler(this, &FormSegRGrow::btn_fillhole_Click);
      // 
      // btn_dilate
      // 
      this->btn_dilate->Font = (gcnew System::Drawing::Font(L"メイリオ", 9.75F, System::Drawing::FontStyle::Bold, System::Drawing::GraphicsUnit::Point,
        static_cast<System::Byte>(128)));
      this->btn_dilate->Location = System::Drawing::Point(87, 360);
      this->btn_dilate->Name = L"btn_dilate";
      this->btn_dilate->Size = System::Drawing::Size(69, 25);
      this->btn_dilate->TabIndex = 13;
      this->btn_dilate->Text = L"dilate";
      this->btn_dilate->UseVisualStyleBackColor = true;
      this->btn_dilate->Click += gcnew System::EventHandler(this, &FormSegRGrow::btn_dilate_Click);
      // 
      // btn_finish
      // 
      this->btn_finish->Font = (gcnew System::Drawing::Font(L"游ゴシック", 11.25F, System::Drawing::FontStyle::Bold, System::Drawing::GraphicsUnit::Point,
        static_cast<System::Byte>(128)));
      this->btn_finish->Location = System::Drawing::Point(88, 400);
      this->btn_finish->Name = L"btn_finish";
      this->btn_finish->Size = System::Drawing::Size(167, 33);
      this->btn_finish->TabIndex = 14;
      this->btn_finish->Text = L"Finish ＆ Store ROI";
      this->btn_finish->UseVisualStyleBackColor = true;
      this->btn_finish->Click += gcnew System::EventHandler(this, &FormSegRGrow::btn_finish_Click);
      // 
      // btn_cancel
      // 
      this->btn_cancel->Font = (gcnew System::Drawing::Font(L"游ゴシック", 11.25F, System::Drawing::FontStyle::Bold, System::Drawing::GraphicsUnit::Point,
        static_cast<System::Byte>(128)));
      this->btn_cancel->Location = System::Drawing::Point(8, 402);
      this->btn_cancel->Name = L"btn_cancel";
      this->btn_cancel->Size = System::Drawing::Size(74, 28);
      this->btn_cancel->TabIndex = 17;
      this->btn_cancel->Text = L"Cancel";
      this->btn_cancel->UseVisualStyleBackColor = true;
      this->btn_cancel->Click += gcnew System::EventHandler(this, &FormSegRGrow::btn_cancel_Click);
      // 
      // checkBox_limititeration
      // 
      this->checkBox_limititeration->AutoSize = true;
      this->checkBox_limititeration->Location = System::Drawing::Point(14, 225);
      this->checkBox_limititeration->Name = L"checkBox_limititeration";
      this->checkBox_limititeration->Size = System::Drawing::Size(133, 16);
      this->checkBox_limititeration->TabIndex = 15;
      this->checkBox_limititeration->Text = L"Limit growth iteration";
      this->checkBox_limititeration->UseVisualStyleBackColor = true;
      // 
      // trackBar_maxiteration
      // 
      this->trackBar_maxiteration->Location = System::Drawing::Point(70, 242);
      this->trackBar_maxiteration->Name = L"trackBar_maxiteration";
      this->trackBar_maxiteration->Size = System::Drawing::Size(187, 45);
      this->trackBar_maxiteration->TabIndex = 7;
      this->trackBar_maxiteration->TickStyle = System::Windows::Forms::TickStyle::None;
      this->trackBar_maxiteration->Scroll += gcnew System::EventHandler(this, &FormSegRGrow::trackBar_maxiteration_Scroll);
      // 
      // textBox_maxiteration
      // 
      this->textBox_maxiteration->Location = System::Drawing::Point(12, 243);
      this->textBox_maxiteration->Name = L"textBox_maxiteration";
      this->textBox_maxiteration->ReadOnly = true;
      this->textBox_maxiteration->Size = System::Drawing::Size(54, 19);
      this->textBox_maxiteration->TabIndex = 7;
      // 
      // trackbar_max
      // 
      this->trackbar_max->BackColor = System::Drawing::SystemColors::Control;
      this->trackbar_max->Location = System::Drawing::Point(107, 140);
      this->trackbar_max->Name = L"trackbar_max";
      this->trackbar_max->Size = System::Drawing::Size(148, 45);
      this->trackbar_max->TabIndex = 3;
      this->trackbar_max->TickStyle = System::Windows::Forms::TickStyle::None;
      this->trackbar_max->Scroll += gcnew System::EventHandler(this, &FormSegRGrow::trackBar_max_Scroll);
      // 
      // trackbar_min
      // 
      this->trackbar_min->BackColor = System::Drawing::SystemColors::Control;
      this->trackbar_min->Location = System::Drawing::Point(107, 114);
      this->trackbar_min->Name = L"trackbar_min";
      this->trackbar_min->Size = System::Drawing::Size(148, 45);
      this->trackbar_min->TabIndex = 2;
      this->trackbar_min->TickStyle = System::Windows::Forms::TickStyle::None;
      this->trackbar_min->Scroll += gcnew System::EventHandler(this, &FormSegRGrow::trackbar_min_Scroll);
      // 
      // label4
      // 
      this->label4->AutoSize = true;
      this->label4->Font = (gcnew System::Drawing::Font(L"游ゴシック", 9.75F, System::Drawing::FontStyle::Bold, System::Drawing::GraphicsUnit::Point,
        static_cast<System::Byte>(128)));
      this->label4->Location = System::Drawing::Point(12, 140);
      this->label4->Name = L"label4";
      this->label4->Size = System::Drawing::Size(35, 17);
      this->label4->TabIndex = 4;
      this->label4->Text = L"max";
      // 
      // label3
      // 
      this->label3->AutoSize = true;
      this->label3->Font = (gcnew System::Drawing::Font(L"游ゴシック", 9.75F, System::Drawing::FontStyle::Bold, System::Drawing::GraphicsUnit::Point,
        static_cast<System::Byte>(128)));
      this->label3->Location = System::Drawing::Point(12, 115);
      this->label3->Name = L"label3";
      this->label3->Size = System::Drawing::Size(32, 17);
      this->label3->TabIndex = 1;
      this->label3->Text = L"min";
      // 
      // textBox_max
      // 
      this->textBox_max->Location = System::Drawing::Point(47, 140);
      this->textBox_max->Name = L"textBox_max";
      this->textBox_max->Size = System::Drawing::Size(54, 19);
      this->textBox_max->TabIndex = 6;
      this->textBox_max->TextChanged += gcnew System::EventHandler(this, &FormSegRGrow::textBox_max_TextChanged);
      this->textBox_max->KeyDown += gcnew System::Windows::Forms::KeyEventHandler(this, &FormSegRGrow::TextBox_KeyDown);
      this->textBox_max->Leave += gcnew System::EventHandler(this, &FormSegRGrow::textBox_max_Leave);
      // 
      // textBox_min
      // 
      this->textBox_min->Location = System::Drawing::Point(47, 115);
      this->textBox_min->Name = L"textBox_min";
      this->textBox_min->Size = System::Drawing::Size(54, 19);
      this->textBox_min->TabIndex = 5;
      this->textBox_min->TextChanged += gcnew System::EventHandler(this, &FormSegRGrow::textBox_min_TextChanged);
      this->textBox_min->KeyDown += gcnew System::Windows::Forms::KeyEventHandler(this, &FormSegRGrow::TextBox_KeyDown);
      this->textBox_min->Leave += gcnew System::EventHandler(this, &FormSegRGrow::textBox_min_Leave);
      // 
      // label2
      // 
      this->label2->AutoSize = true;
      this->label2->Font = (gcnew System::Drawing::Font(L"游ゴシック", 9.75F, System::Drawing::FontStyle::Bold, System::Drawing::GraphicsUnit::Point,
        static_cast<System::Byte>(128)));
      this->label2->Location = System::Drawing::Point(10, 93);
      this->label2->Name = L"label2";
      this->label2->Size = System::Drawing::Size(103, 17);
      this->label2->TabIndex = 16;
      this->label2->Text = L"Threshold 閾値";
      // 
      // label_guard
      // 
      this->label_guard->AutoSize = true;
      this->label_guard->Location = System::Drawing::Point(11, 174);
      this->label_guard->Name = L"label_guard";
      this->label_guard->Size = System::Drawing::Size(176, 12);
      this->label_guard->TabIndex = 30;
      this->label_guard->Text = L"guard around locked ROI (voxels)";
      // 
      // textBox_guard
      // 
      this->textBox_guard->Location = System::Drawing::Point(13, 193);
      this->textBox_guard->Name = L"textBox_guard";
      this->textBox_guard->Size = System::Drawing::Size(54, 19);
      this->textBox_guard->TabIndex = 31;
      this->textBox_guard->ReadOnly = true;
      this->textBox_guard->TabStop = false;
      this->textBox_guard->Text = L"0";
      // 
      // trackBar_guard
      // 
      this->trackBar_guard->Location = System::Drawing::Point(73, 191);
      this->trackBar_guard->Name = L"trackBar_guard";
      this->trackBar_guard->Size = System::Drawing::Size(178, 45);
      this->trackBar_guard->TabIndex = 32;
      this->trackBar_guard->TickStyle = System::Windows::Forms::TickStyle::None;
      this->trackBar_guard->Scroll += gcnew System::EventHandler(this, &FormSegRGrow::trackBar_guard_Scroll);
      // 
      // FormSegRGrow
      // 
      this->AutoScaleDimensions = System::Drawing::SizeF(6, 12);
      this->AutoScaleMode = System::Windows::Forms::AutoScaleMode::Font;
      this->ClientSize = System::Drawing::Size(265, 449);
      this->Controls->Add(this->btn_thresholding);
      this->Controls->Add(this->trackbar_max);
      this->Controls->Add(this->label2);
      this->Controls->Add(this->textBox_min);
      this->Controls->Add(this->textBox_maxiteration);
      this->Controls->Add(this->textBox_max);
      this->Controls->Add(this->checkBox_limititeration);
      this->Controls->Add(this->label3);
      this->Controls->Add(this->label4);
      this->Controls->Add(this->btn_finish);
      this->Controls->Add(this->btn_cancel);
      this->Controls->Add(this->trackbar_min);
      this->Controls->Add(this->btn_dilate);
      this->Controls->Add(this->btn_fillhole);
      this->Controls->Add(this->btn_erode);
      this->Controls->Add(this->btn_rgrow);
      this->Controls->Add(this->label1);
      this->Controls->Add(this->trackBar_maxiteration);
      this->Controls->Add(this->trackBar_guard);
      this->Controls->Add(this->textBox_guard);
      this->Controls->Add(this->label_guard);
      this->Name = L"FormSegRGrow";
      this->Text = L"FormSegRGrow";
      (cli::safe_cast<System::ComponentModel::ISupportInitialize^>(this->trackBar_maxiteration))->EndInit();
      (cli::safe_cast<System::ComponentModel::ISupportInitialize^>(this->trackbar_max))->EndInit();
      (cli::safe_cast<System::ComponentModel::ISupportInitialize^>(this->trackbar_min))->EndInit();
      (cli::safe_cast<System::ComponentModel::ISupportInitialize^>(this->trackBar_guard))->EndInit();
      this->ResumeLayout(false);
      this->PerformLayout();

    }
#pragma endregion
  private:
    System::Void textBox_min_TextChanged(System::Object^  sender, System::EventArgs^  e) ;
    System::Void TextBox_KeyDown(System::Object^  sender, System::Windows::Forms::KeyEventArgs^  e);
    System::Void textBox_min_Leave(System::Object^  sender, System::EventArgs^  e);
    System::Void textBox_max_TextChanged(System::Object^  sender, System::EventArgs^  e);
    System::Void textBox_max_Leave(System::Object^  sender, System::EventArgs^  e);
    System::Void trackbar_min_Scroll(System::Object^ sender, System::EventArgs^ e);
    System::Void trackBar_max_Scroll(System::Object^  sender, System::EventArgs^  e) ;
    System::Void trackBar_guard_Scroll(System::Object^  sender, System::EventArgs^  e);
    System::Void btn_thresholding_Click(System::Object^  sender, System::EventArgs^  e) ;
    System::Void btn_rgrow_Click(System::Object^  sender, System::EventArgs^  e) ;
    System::Void btn_erode_Click(System::Object^  sender, System::EventArgs^  e) ;
    System::Void btn_dilate_Click(System::Object^  sender, System::EventArgs^  e) ;
    System::Void btn_fillhole_Click(System::Object^  sender, System::EventArgs^  e);
    System::Void btn_finish_Click(System::Object^  sender, System::EventArgs^  e) ;
    System::Void btn_cancel_Click(System::Object^  sender, System::EventArgs^  e);
    System::Void trackBar_maxiteration_Scroll(System::Object^  sender, System::EventArgs^  e) ;
};

  inline void FormSegRGrow_Show() { FormSegRGrow::GetInst()->Show(); }
  inline void FormSegRGrow_Hide() { FormSegRGrow::GetInst()->Hide(); }
  inline void FormSegRGrow_InitAllItems(short volMin, short volMax) { FormSegRGrow::GetInst()->InitAllItems(volMin, volMax); }
  inline bool FormSegRGrow_DoLimitIteration(){ return FormSegRGrow::GetInst()->DoLimitIteration(); }
  inline int  FormSegRGrow_GetMaxIteration() { return FormSegRGrow::GetInst()->GetMaxIteration(); }
  inline int  FormSegRGrow_GetGuardVoxels () { return FormSegRGrow::GetInst()->GetGuardVoxels(); }
}
