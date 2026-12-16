#include "FormMdlFitMuscleModel.h"
#include "FormVisParam.h"
#include "FormMain.h"
#include <vcclr.h>
#include <exception>
#include <iostream>
#include <new>

#pragma unmanaged
#include "mode/ModeMdlFitMuscleModel.h"
#include "ImageCore.h"
#pragma managed

using namespace RoiPainter3D;
using namespace System::IO;
using namespace System::Runtime::InteropServices;


static TMesh* GetNodeMesh(TreeNode^ node)
{
  return (TMesh*)((IntPtr)node->Tag).ToPointer();
}

static void ExportTreeNode(TreeNode^ node, String^ current_path)
{
  if (node->Tag != nullptr)
  {
    TMesh* mesh = GetNodeMesh(node);
    String^ file_path = Path::Combine(current_path, node->Text->EndsWith(".obj") ? node->Text : node->Text + ".obj");
    IntPtr p = Marshal::StringToHGlobalAnsi(file_path);

    try
    {
      mesh->ExportObjNoTexCd((const char*)p.ToPointer());
    }
    finally
    {
      Marshal::FreeHGlobal(p);
    }
    return;
  }
  
  String^ folder_path = Path::Combine(current_path, node->Text);
  Directory::CreateDirectory(folder_path);
  for each (TreeNode ^ child in node->Nodes)
    ExportTreeNode(child, folder_path);
}


System::Void FormMdlFitMuscleModel::m_btn_import_obj_Click(System::Object^ sender, System::EventArgs^ e)
{
  ModeMdlFitMuscleModel::GetInst()->SetModelColorFlg(!m_checkbox_color->Checked);
  ModeMdlFitMuscleModel::GetInst()->SetModelTransFlg(m_checkbox_model_trans->Checked);

  FolderBrowserDialog^ fbd = gcnew FolderBrowserDialog();
  fbd->Description = "OBJファイルが含まれるフォルダを選択してください ";

  if (fbd->ShowDialog() == System::Windows::Forms::DialogResult::OK)
  {
    if (m_treeView_models->Nodes->Count == 0)
    {
      TreeNode^ before_root = gcnew TreeNode("Original");
      TreeNode^ after_root = gcnew TreeNode("Deform");
      before_root->Checked = true;
      after_root->Checked = true;
      m_treeView_models->Nodes->Add(before_root);
      m_treeView_models->Nodes->Add(after_root);
    }

    DirectoryInfo^ selected_directory = gcnew DirectoryInfo(fbd->SelectedPath);
    TreeNode^ import_root = gcnew TreeNode(selected_directory->Name);
    import_root->Checked = true;
    m_treeView_models->Nodes[0]->Nodes->Add(import_root);
    ImportModelDirectory(fbd->SelectedPath, import_root, fbd->SelectedPath);

  }
  UpdateMasterCheckboxState();
}


System::Void FormMdlFitMuscleModel::m_btn_reset_Click(System::Object^ sender, System::EventArgs^ e)
{
  ModeMdlFitMuscleModel::GetInst()->ModelReset();
  m_treeView_models->Nodes->Clear();

}


System::Void FormMdlFitMuscleModel::m_trackBar_isovalue_Scroll(System::Object^ sender, System::EventArgs^ e)
{
  m_textBox_isovalue->Text = m_trackBar_isovalue->Value.ToString();
}


System::Void FormMdlFitMuscleModel::m_btn_gen_iso_Click(System::Object^ sender, System::EventArgs^ e)
{
  int value = m_trackBar_isovalue->Value;
  ModeMdlFitMuscleModel::GetInst()->SetTransparentFlg(m_checkbox_transparent->Checked);
  ModeMdlFitMuscleModel::GetInst()->SetIsoDrawFlg(true);
  ModeMdlFitMuscleModel::GetInst()->GenIsoSurface(value, m_check_full_resolution_iso->Checked);
}


System::Void FormMdlFitMuscleModel::m_textBox_isovalue_TextChanged(System::Object^ sender, System::EventArgs^ e)
{
  int x;
  if (Int32::TryParse(m_textBox_isovalue->Text, x))
  {
    if (x < m_trackBar_isovalue->Minimum)
    {
      x = m_trackBar_isovalue->Minimum;
      m_textBox_isovalue->Text = (x).ToString();
    }
    else if (x > m_trackBar_isovalue->Maximum)
    {
      x = m_trackBar_isovalue->Maximum;
      m_textBox_isovalue->Text = (x).ToString();
    }
    m_trackBar_isovalue->Value = x;
  }
  else
  {
    m_textBox_isovalue->Text = m_trackBar_isovalue->Value.ToString();
  }
}



enum class LandmarkFileAction { ImportModel, ExportModel, ImportCt, ExportCt };

static void RunLandmarkFileDialog(LandmarkFileAction action)
{
  const bool importing = action == LandmarkFileAction::ImportModel || action == LandmarkFileAction::ImportCt;
  FileDialog^ dialog;
  if (importing)
    dialog = gcnew OpenFileDialog();
  else
    dialog = gcnew SaveFileDialog();
  dialog->Filter = "LMK info (*.txt)|*.txt";
  if (dialog->ShowDialog() == System::Windows::Forms::DialogResult::Cancel)
    return;
  // Preserve existing allocation behavior; resource-lifetime changes are a separate fix.
  IntPtr path = Marshal::StringToHGlobalAnsi(dialog->FileName);
  const std::string filename = static_cast<const char*>(path.ToPointer());
  ModeMdlFitMuscleModel* mode = ModeMdlFitMuscleModel::GetInst();
  switch (action)
  {
  case LandmarkFileAction::ImportModel: mode->ImportModelLandmarks(filename); break;
  case LandmarkFileAction::ExportModel: mode->ExportModelLandmarks(filename); break;
  case LandmarkFileAction::ImportCt: mode->ImportCTLandmarks(filename); break;
  case LandmarkFileAction::ExportCt: mode->ExportCTLandmarks(filename); break;
  }
}

System::Void FormMdlFitMuscleModel::m_btn_export_model_lmks_Click(System::Object^ sender, System::EventArgs^ e)
{
  RunLandmarkFileDialog(LandmarkFileAction::ExportModel);
}


System::Void FormMdlFitMuscleModel::m_btn_import_model_lmks_Click(System::Object^ sender, System::EventArgs^ e)
{
  RunLandmarkFileDialog(LandmarkFileAction::ImportModel);
}

System::Void FormMdlFitMuscleModel::m_btn_export_ct_lmks_Click(System::Object^ sender, System::EventArgs^ e)
{
  RunLandmarkFileDialog(LandmarkFileAction::ExportCt);
}

System::Void FormMdlFitMuscleModel::m_btn_import_ct_lmks_Click(System::Object^ sender, System::EventArgs^ e)
{
  RunLandmarkFileDialog(LandmarkFileAction::ImportCt);
}


System::Void FormMdlFitMuscleModel::m_btn_finish_Click(System::Object^ sender, System::EventArgs^ e)
{
  ModeMdlFitMuscleModel::GetInst()->FinishSegmentation();
}


void FormMdlFitMuscleModel::ImportModelFileNode(String^ f, TreeNode^ parentNode, String^ importRoot)
{
  FileInfo^ fi = gcnew FileInfo(f);
  TreeNode^ node = gcnew TreeNode(fi->Name);

  IntPtr mptr = Marshal::StringToHGlobalAnsi(f);
  try
  {
    std::string cppStr = static_cast<const char*>(mptr.ToPointer());

    pin_ptr<const wchar_t> model_name_chars = PtrToStringChars(node->Text);
    pin_ptr<const wchar_t> import_root_chars = PtrToStringChars(importRoot);
    TMesh* meshPtr = ModeMdlFitMuscleModel::GetInst()->ImportObjFile(
      cppStr, std::wstring(model_name_chars), std::wstring(import_root_chars));
    if (meshPtr != nullptr)
    {
      node->Tag = (IntPtr)meshPtr;
      node->Checked = true;

      IntPtr name_ptr = Marshal::StringToHGlobalAnsi(node->Text);

      try
      {
        std::string model_name = static_cast<const char*>(name_ptr.ToPointer());
        ModeMdlFitMuscleModel::GetInst()->RegisterModelName(meshPtr, model_name);
      }
      finally
      {
        Marshal::FreeHGlobal(name_ptr);
      }

      if (parentNode == nullptr) 
        m_treeView_models->Nodes->Add(node);
      else 
        parentNode->Nodes->Add(node);
    }
  }
  finally
  {
    Marshal::FreeHGlobal(mptr);
  }
}

void FormMdlFitMuscleModel::ImportModelDirectory(String^ dirPath, TreeNode^ parentNode, String^ importRoot)
{
  array<String^>^ dirs = Directory::GetDirectories(dirPath);
  for each(String ^ d in dirs)
  {
    DirectoryInfo^ di = gcnew DirectoryInfo(d);
    TreeNode^ node = gcnew TreeNode(di->Name);

    node->Checked = true;

    if (parentNode == nullptr)
      m_treeView_models->Nodes->Add(node);
    else
      parentNode->Nodes->Add(node);
    ImportModelDirectory(d, node, importRoot);
  }

  array<String^>^ files = Directory::GetFiles(dirPath, "*.obj");
  for each(String ^ f in files)
  {
    ImportModelFileNode(f, parentNode, importRoot);
  }
}

static void SyncNodeVisibilityToModel(TreeNode^ node)
{
  if (node->Tag != nullptr)
  {
    TMesh* mesh = GetNodeMesh(node);
    ModeMdlFitMuscleModel::GetInst()->SetModelVisibility(mesh, node->Checked);
  }
}

static TreeNode^ CloneDeformedTreeNode(TreeNode^ original_node, ModeMdlFitMuscleModel* mode)
{
  TreeNode^ deformed_node = gcnew TreeNode(original_node->Text);
  deformed_node->Checked = original_node->Checked;
  if (original_node->Tag != nullptr)
  {
    TMesh* original = GetNodeMesh(original_node);
    TMesh* deformed = mode->GetDeformedPair(original);
    if (deformed == nullptr) return nullptr;
    deformed_node->Tag = (IntPtr)deformed;
    mode->RegisterModelName(deformed, mode->GetModelName(original));
    mode->SetModelVisibility(deformed, deformed_node->Checked);
  }
  else
  {
    for each (TreeNode^ child in original_node->Nodes)
    {
      TreeNode^ deformed_child = CloneDeformedTreeNode(child, mode);
      if (deformed_child != nullptr) deformed_node->Nodes->Add(deformed_child);
    }
    if (deformed_node->Nodes->Count == 0) return nullptr;
  }

  if (original_node->IsExpanded) deformed_node->Expand();
  return deformed_node;
}



void FormMdlFitMuscleModel::CreateDeformModelTreeView()
{
  if (m_treeView_models->Nodes->Count < 2) return;
  TreeNode^ before_root = m_treeView_models->Nodes[0];
  TreeNode^ after_root = m_treeView_models->Nodes[1];
  ModeMdlFitMuscleModel* mode = ModeMdlFitMuscleModel::GetInst();
  after_root->Nodes->Clear();
  for each (TreeNode^ child in before_root->Nodes)
  {
    TreeNode^ deformed_child = CloneDeformedTreeNode(child, mode);
    if (deformed_child != nullptr) after_root->Nodes->Add(deformed_child);
  }
  UpdateMasterCheckboxState();
  RedrawScene();
}



static void SetNodeChecksRecursively(TreeNodeCollection^ nodes, bool isChecked)
{
  for each(TreeNode ^ node in nodes)
  {
    node->Checked = isChecked;
    if (node->Nodes->Count > 0)
      SetNodeChecksRecursively(node->Nodes, isChecked);

    SyncNodeVisibilityToModel(node);
  }
}

System::Void FormMdlFitMuscleModel::m_treeView_models_AfterCheck(System::Object^ sender, System::Windows::Forms::TreeViewEventArgs^ e)
{
  if (e->Action != TreeViewAction::Unknown)
    SetNodeChecksRecursively(e->Node->Nodes, e->Node->Checked);

  SyncNodeVisibilityToModel(e->Node);
  UpdateMasterCheckboxState();
  if (e->Action != TreeViewAction::Unknown)
    RedrawScene();
}


void FormMdlFitMuscleModel::SetAllNodesCheckedState(TreeNodeCollection^ nodes, bool isChecked)
{
  SetNodeChecksRecursively(nodes, isChecked);
}


System::Void FormMdlFitMuscleModel::m_checkbox_select_all_Click(System::Object^ seder, System::EventArgs^ e)
{
  if (m_checkbox_select_all->CheckState == CheckState::Indeterminate)
    m_checkbox_select_all->CheckState = CheckState::Unchecked;

  bool isChecked = (m_checkbox_select_all->CheckState == CheckState::Checked);
  SetAllNodesCheckedState(m_treeView_models->Nodes, isChecked);
  RedrawScene();
}


void FormMdlFitMuscleModel::CountCheckedNodes(TreeNodeCollection^ nodes, int% totalCount, int% checkedCount)
{
  for each (TreeNode ^ node in nodes)
  {
    if (node->Tag != nullptr)
    {
      totalCount++;
      if (node->Checked)
        checkedCount++;
    }
    if (node->Nodes->Count > 0)
      CountCheckedNodes(node->Nodes, totalCount, checkedCount);
  }
}

void FormMdlFitMuscleModel::UpdateMasterCheckboxState()
{
  int total = 0;
  int checked = 0;

  CountCheckedNodes(m_treeView_models->Nodes, total, checked);

  if (total == 0)
    m_checkbox_select_all->CheckState = CheckState::Unchecked;
  else if (checked == total)
    m_checkbox_select_all->CheckState = CheckState::Checked;
  else if (checked == 0)
    m_checkbox_select_all->CheckState = CheckState::Unchecked;
  else
    m_checkbox_select_all->CheckState = CheckState::Indeterminate;
}



System::Void FormMdlFitMuscleModel::m_btn_pca_Click(System::Object^ sender, System::EventArgs^ e)
{
  ModeMdlFitMuscleModel::GetInst()->AlignTemplateByPca();
}


System::Void FormMdlFitMuscleModel::m_btn_rbf_Click(System::Object^ sender, System::EventArgs^ e)
{
  ModeMdlFitMuscleModel::GetInst()->FitModelsByRbf();
  CreateDeformModelTreeView();
}

static void ShowAttachmentWorkflowError(FormMdlFitMuscleModel^ form, const std::wstring& error,
  String^ fallback, String^ details = nullptr)
{
  String^ message = error.empty() ? fallback : gcnew String(error.c_str());
  if (details != nullptr) message += "\r\n\r\n" + details;
  MessageBox::Show(form, message, "Bone-based RBF", MessageBoxButtons::OK, MessageBoxIcon::Warning);
}

System::Void FormMdlFitMuscleModel::m_btn_import_attachments_Click(System::Object^ sender, System::EventArgs^ e)
{
  OpenFileDialog dialog;
  dialog.Title = "Import attachment correspondences";
  dialog.Filter = "Attachment correspondences (*.json)|*.json";
  if (dialog.ShowDialog(this) != System::Windows::Forms::DialogResult::OK) return;

  ModeMdlFitMuscleModel* mode = ModeMdlFitMuscleModel::GetInst();
  pin_ptr<const wchar_t> filename = PtrToStringChars(dialog.FileName);
  if (!mode->ImportAttachmentLandmarks(std::wstring(filename)))
  {
    ShowAttachmentWorkflowError(this, mode->GetAttachmentWorkflowError(), "起始停止点の読み込みに失敗しました。");
    return;
  }
  mode->SetShowImportedAttachments(m_check_show_attachment_points->Checked);
}

System::Void FormMdlFitMuscleModel::m_btn_preview_bone_samples_Click(System::Object^ sender, System::EventArgs^ e)
{
  ModeMdlFitMuscleModel* mode = ModeMdlFitMuscleModel::GetInst();
  const BoneRbfOptions options{Decimal::ToInt32(m_numeric_bone_samples->Value),
    m_check_use_attachment_json->Checked};
  if (!mode->GenerateBoneRbfSamples(options))
  {
    ShowAttachmentWorkflowError(this, mode->GetAttachmentWorkflowError(), "骨の分散サンプルを生成できませんでした。");
    return;
  }
  m_check_show_attachment_points->Checked = true;
  RedrawScene();
}

// A WinForms modal dialog keeps pumping messages and prevents edits to the inputs
// while the worker reads the CT surface and template meshes.
ref class BoneRbfProgressDialog sealed : public Form
{
private:
  ModeMdlFitMuscleModel* m_mode;
  ModeMdlFitMuscleModel::BoneRbfRunResult* m_result;
  int m_registration_percentage;
  int m_sample_count;
  bool m_use_attachments;
  std::size_t m_volume_revision;
  BackgroundWorker^ m_worker;
  System::Windows::Forms::Timer^ m_timer;
  System::Diagnostics::Stopwatch^ m_stopwatch;
  Label^ m_elapsed;
  bool m_done;
  bool m_success;

  void UpdateElapsed(Object^ sender, EventArgs^ e)
  {
    m_elapsed->Text = String::Format(L"経過時間  {0:F0} 秒", m_stopwatch->Elapsed.TotalSeconds);
  }

  void Calculate(Object^ sender, DoWorkEventArgs^ e)
  {
    try
    {
      const BoneRbfOptions options{m_sample_count, m_use_attachments};
      e->Result = m_mode->ComputeRegisteredBoneRbf(m_registration_percentage, options, m_volume_revision, *m_result);
    }
    catch (const std::bad_alloc&)
    {
      m_result->error = L"骨登録または筋RBFの計算中にメモリを確保できませんでした。";
      e->Result = false;
    }
    catch (const std::exception& error)
    {
      std::cerr << "[Bone RBF] " << error.what() << '\n';
      m_result->error = L"骨登録または筋RBFの計算中にエラーが発生しました。";
      e->Result = false;
    }
  }

  void SetError(String^ error)
  {
    pin_ptr<const wchar_t> message = PtrToStringChars(error);
    m_result->error = static_cast<const wchar_t*>(message);
  }

  void Finish()
  {
    m_timer->Stop();
    m_stopwatch->Stop();
    m_done = true;
    Close();
  }

  void Complete(Object^ sender, RunWorkerCompletedEventArgs^ e)
  {
    if (e->Error != nullptr) SetError(e->Error->Message);
    else m_success = !e->Cancelled && safe_cast<bool>(e->Result);
    Finish();
  }

protected:
  virtual void OnShown(EventArgs^ e) override
  {
    Form::OnShown(e);
    m_stopwatch->Start();
    m_timer->Start();
    try
    {
      m_worker->RunWorkerAsync();
    }
    catch (Exception^ error)
    {
      SetError(error->Message);
      Finish();
    }
  }

  virtual void OnFormClosing(FormClosingEventArgs^ e) override
  {
    Form::OnFormClosing(e);
    if (!m_done) e->Cancel = true;
  }

public:
  BoneRbfProgressDialog(ModeMdlFitMuscleModel* mode, ModeMdlFitMuscleModel::BoneRbfRunResult* result,
    int registration_percentage, const BoneRbfOptions& options, std::size_t volume_revision)
  {
    m_mode = mode;
    m_result = result;
    m_registration_percentage = registration_percentage;
    m_sample_count = options.sample_count;
    m_use_attachments = options.use_attachments;
    m_volume_revision = volume_revision;
    m_done = false;
    m_success = false;
    Text = L"Bone-based RBF";
    FormBorderStyle = System::Windows::Forms::FormBorderStyle::FixedDialog;
    StartPosition = FormStartPosition::CenterParent;
    ShowInTaskbar = false;
    ControlBox = false;
    AutoScaleMode = System::Windows::Forms::AutoScaleMode::Font;
    ClientSize = System::Drawing::Size(330, 103);

    Label^ status = gcnew Label();
    status->AutoSize = true;
    status->Location = System::Drawing::Point(14, 14);
    status->Text = String::Format(L"骨登録（{0}%）と筋RBFを実行中", registration_percentage);
    Controls->Add(status);

    ProgressBar^ progress = gcnew ProgressBar();
    progress->Location = System::Drawing::Point(14, 37);
    progress->Size = System::Drawing::Size(300, 17);
    progress->Style = ProgressBarStyle::Marquee;
    Controls->Add(progress);

    m_elapsed = gcnew Label();
    m_elapsed->AutoSize = true;
    m_elapsed->Location = System::Drawing::Point(14, 68);
    m_elapsed->Text = L"経過時間  0 秒";
    Controls->Add(m_elapsed);

    m_worker = gcnew BackgroundWorker();
    m_worker->DoWork += gcnew DoWorkEventHandler(this, &BoneRbfProgressDialog::Calculate);
    m_worker->RunWorkerCompleted += gcnew RunWorkerCompletedEventHandler(this, &BoneRbfProgressDialog::Complete);
    m_stopwatch = gcnew System::Diagnostics::Stopwatch();
    m_timer = gcnew System::Windows::Forms::Timer();
    m_timer->Interval = 500;
    m_timer->Tick += gcnew EventHandler(this, &BoneRbfProgressDialog::UpdateElapsed);
  }

  ~BoneRbfProgressDialog()
  {
    delete m_timer;
    delete m_worker;
  }

  bool Succeeded() { return m_success; }
  double ElapsedSeconds() { return m_stopwatch->Elapsed.TotalSeconds; }
};

System::Void FormMdlFitMuscleModel::m_btn_cartilage_thresholds_Click(System::Object^ sender, System::EventArgs^ e)
{
  Form dialog;
  dialog.Text = L"CT軟骨の登録設定";
  dialog.StartPosition = FormStartPosition::CenterParent;
  dialog.FormBorderStyle = System::Windows::Forms::FormBorderStyle::FixedDialog;
  dialog.ClientSize = System::Drawing::Size(390, 157);
  dialog.AutoScaleMode = System::Windows::Forms::AutoScaleMode::Font;
  dialog.MaximizeBox = false;
  dialog.MinimizeBox = false;
  Label^ explanation = gcnew Label();
  explanation->AutoSize = true;
  explanation->Location = System::Drawing::Point(12, 10);
  explanation->Text = L"登録する軟骨を選びます。生成済み等値面と同じ\n閾値ならその面を使い、別の値なら局所抽出します。";
  dialog.Controls->Add(explanation);
  array<CheckBox^>^ enabled = gcnew array<CheckBox^>(2);
  array<NumericUpDown^>^ values = gcnew array<NumericUpDown^>(2);
  for (int i = 0; i < 2; ++i)
  {
    const int saved = i == 0 ? m_thyroid_threshold : m_cricoid_threshold;
    enabled[i] = gcnew CheckBox();
    enabled[i]->Text = i == 0 ? L"甲状軟骨" : L"輪状軟骨";
    enabled[i]->Location = System::Drawing::Point(12, 51 + i * 31);
    enabled[i]->Checked = saved != 32768;
    dialog.Controls->Add(enabled[i]);
    values[i] = gcnew NumericUpDown();
    values[i]->AccessibleName = enabled[i]->Text + L"の閾値";
    values[i]->Location = System::Drawing::Point(131, 53 + i * 31);
    values[i]->Minimum = Decimal(-32768);
    values[i]->Maximum = Decimal(32767);
    int current_iso;
    if (!Int32::TryParse(m_textBox_isovalue->Text, current_iso)) current_iso = 260;
    values[i]->Value = Decimal(saved == 32768 ? std::min(32767, std::max(-32768, current_iso)) : saved);
    dialog.Controls->Add(values[i]);
  }
  Button^ ok = gcnew Button();
  ok->Text = L"適用";
  ok->Location = System::Drawing::Point(194, 115);
  ok->DialogResult = System::Windows::Forms::DialogResult::OK;
  dialog.Controls->Add(ok);
  dialog.AcceptButton = ok;
  Button^ cancel = gcnew Button();
  cancel->Text = L"キャンセル";
  cancel->Location = System::Drawing::Point(275, 115);
  cancel->DialogResult = System::Windows::Forms::DialogResult::Cancel;
  dialog.Controls->Add(cancel);
  dialog.CancelButton = cancel;
  if (dialog.ShowDialog(this) != System::Windows::Forms::DialogResult::OK) return;
  m_thyroid_threshold = enabled[0]->Checked ? Decimal::ToInt32(values[0]->Value) : 32768;
  m_cricoid_threshold = enabled[1]->Checked ? Decimal::ToInt32(values[1]->Value) : 32768;
  ModeMdlFitMuscleModel::GetInst()->SetCartilageThresholds(m_thyroid_threshold, m_cricoid_threshold);
}

System::Void FormMdlFitMuscleModel::m_btn_bone_rbf_Click(System::Object^ sender, System::EventArgs^ e)
{
  ModeMdlFitMuscleModel* mode = ModeMdlFitMuscleModel::GetInst();
  const int registration_percentage = Decimal::ToInt32(m_numeric_bone_registration_percentage->Value);
  const BoneRbfOptions options{Decimal::ToInt32(m_numeric_bone_samples->Value),
    m_check_use_attachment_json->Checked};
  const size_t volume = ImageCore::GetInst()->GetVolumeRevision();
  ModeMdlFitMuscleModel::BoneRbfRunResult result;
  BoneRbfProgressDialog progress(mode, &result, registration_percentage, options, volume);
  progress.ShowDialog(this);
  String^ total = String::Format(L"総実行時間  {0:F2} 秒", progress.ElapsedSeconds());
  bool succeeded = progress.Succeeded();
  if (succeeded)
  {
    try
    {
      succeeded = mode->ApplyRegisteredBoneRbf(result);
    }
    catch (const std::bad_alloc&)
    {
      result.error = L"変形結果の表示に必要なメモリを確保できませんでした。";
      succeeded = false;
    }
  }
  if (!succeeded)
  {
    System::Console::WriteLine(L"[Bone RBF] Failed. {0}", total);
    ShowAttachmentWorkflowError(this, result.error, L"骨に基づくRBF変形を実行できませんでした。", total);
    return;
  }

  const auto& timing = result.timing;
  CreateDeformModelTreeView();
  String^ sampling = timing.reused_samples ? L"再利用" :
    String::Format(L"{0:F2} 秒", timing.sampling_ms / 1000.0);
  String^ registration = timing.reused_registration ? L"再利用" :
    String::Format(L"{0:F2} 秒", timing.registration_ms / 1000.0);
  String^ results = options.use_attachments ? L"骨サンプル＋起始停止JSON" : L"骨サンプルのみ";
  results += String::Format(L"\r\n使用した骨  {0} 部位　分散サンプル  {1:N0} 点　付着点  {2:N0} 点",
    static_cast<int>(timing.bone_count), static_cast<int>(timing.sample_count), static_cast<int>(timing.attachment_control_count));
  results += L"\r\n" + total +
    String::Format(L"\r\n骨登録（{0}%）  {1}\r\n骨サンプル生成  {2}", registration_percentage, registration, sampling) +
    String::Format(L"\r\n筋RBF  {0:F2} 秒（うち係数計算 {1:F2} 秒）\r\n維持した接続  {2} 組　最大誤差 {3:F4} mm",
      timing.rbf_ms / 1000.0, timing.rbf_solve_ms / 1000.0,
      static_cast<int>(timing.connection_count), timing.max_connection_error_mm);
  if (timing.missing_connection_count != 0)
    results += String::Format(L"\r\n対応するOBJがない接続  {0} 組", static_cast<int>(timing.missing_connection_count));
  if (!timing.cartilage_status.empty())
    results += L"\r\n" + gcnew String(timing.cartilage_status.c_str());
  if (!timing.skipped_optional_parts.empty())
    results += L"\r\n登録できなかった追加部位  " + gcnew String(timing.skipped_optional_parts.c_str());
  System::Console::WriteLine(L"[Bone RBF] {0}", results);
  MessageBox::Show(this, results, L"Bone-based RBF", MessageBoxButtons::OK, MessageBoxIcon::Information);
}

System::Void FormMdlFitMuscleModel::m_check_show_attachment_points_CheckedChanged(System::Object^ sender, System::EventArgs^ e)
{
  ModeMdlFitMuscleModel::GetInst()->SetShowImportedAttachments(m_check_show_attachment_points->Checked);
}

void FormMdlFitMuscleModel::ExportModelTree(int rootIndex, String^ folderName, String^ emptyMessage)
{
  if (rootIndex >= m_treeView_models->Nodes->Count || m_treeView_models->Nodes[rootIndex]->Nodes->Count == 0)
  {
    MessageBox::Show(emptyMessage);
    return;
  }

  FolderBrowserDialog^ fbd = gcnew FolderBrowserDialog();
  if (fbd->ShowDialog() != System::Windows::Forms::DialogResult::OK) return;

  String^ export_root = String::IsNullOrEmpty(folderName) ? fbd->SelectedPath : Path::Combine(fbd->SelectedPath, folderName);
  Directory::CreateDirectory(export_root);

  for each(TreeNode^ child in m_treeView_models->Nodes[rootIndex]->Nodes)
    ExportTreeNode(child, export_root);
}

System::Void FormMdlFitMuscleModel::m_btn_export_model_Click(System::Object^ sender, System::EventArgs^ e)
{
  ExportModelTree(1, nullptr, "変形モデルがありません ");
}


System::Void FormMdlFitMuscleModel::m_btn_iso_reset_Click(System::Object^ sender, System::EventArgs^ e)
{
  ModeMdlFitMuscleModel::GetInst()->SetIsoDrawFlg(false);
}

System::Void FormMdlFitMuscleModel::m_btn_export_original_Click(System::Object^ sender, System::EventArgs^ e)
{
  ExportModelTree(0, "GT", "モデルがありません ");
}


System::Void FormMdlFitMuscleModel::m_btn_gt_pca_Click(System::Object^ sender, System::EventArgs^ e)
{
  ModeMdlFitMuscleModel::GetInst()->AlignGroundTruthByPca();
}


System::Void FormMdlFitMuscleModel::m_btn_icp_Click(System::Object^ sender, System::EventArgs^ e)
{
  ModeMdlFitMuscleModel::GetInst()->AlignGroundTruthByIcp();
}
