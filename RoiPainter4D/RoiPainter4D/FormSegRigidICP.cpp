#pragma managed
#include "FormSegRigidICP.h"
#include "FormVisParam.h"
#include "FormMain.h"
#include "FormLoadFrameIdx.h"
#include "formutil.h"

#pragma unmanaged
#include "Mode\ModeSegRigidIcp.h"
#include "ImageCore.h"
#pragma managed

using namespace RoiPainter4D;
using namespace System::Runtime::InteropServices;



void FormSegRigidICP::InitializeParameters()
{
  trackbar_setisoValue_->SetRange(FormVisParam::GetInst()->GetWinLvMin(), FormVisParam::GetInst()->GetWinLvMax());
  trackbar_setisoValue_->Value = trackbar_setisoValue_->Minimum;
  textbox_setisovalue_->Text   = FormVisParam::GetInst()->GetWinLvMin().ToString();

  b_loaded_source_surface_     = false;
  b_generated_all_isosurfaces_ = false;

  button_runicp_range_->Enabled       = false;
  button_runicp_current_->Enabled     = false;
  button_runicp_allPara_->Enabled     = false;
  button_finish_->Enabled             = false;
  button_finish_currentframe->Enabled = false;
  radiobutton_rotate_    ->Enabled    = false;
  radiobutton_translate_ ->Enabled    = false;
  radiobutton_transpivot_->Enabled    = false;
}



void FormSegRigidICP::ReusePrevIsoSurface( const int isovalue )
{
  trackbar_setisoValue_->Value = isovalue;
  textbox_setisovalue_->Text = trackbar_setisoValue_->Value.ToString();
  b_generated_all_isosurfaces_ = true;
}



System::Void FormSegRigidICP::BtnGenIsoSurfClick(System::Object^  sender, System::EventArgs^  e)
{
  b_generated_all_isosurfaces_ = true;

  if (b_loaded_source_surface_)
  {
    button_runicp_range_->Enabled = true;
    button_runicp_current_->Enabled = true;
    button_runicp_allPara_->Enabled = true;
  }

  ModeSegRigidIcp::GetInst()->GenIsoSurface(trackbar_setisoValue_->Value, true);
  FormMain_RedrawMainPanel();
}



System::Void FormSegRigidICP::BtnLoadSurfaceClick(System::Object^  sender, System::EventArgs^  e)
{
  std::string fname;
  if (!ShowOpenFileDlg("obj files(*.obj;)|*.obj;", fname)) return;

  if (b_generated_all_isosurfaces_)
  {
    button_runicp_range_->Enabled = true;
    button_runicp_current_->Enabled = true;
    button_runicp_allPara_->Enabled = true;
  }

  b_loaded_source_surface_ = true;
  button_finish_->Enabled = true;
  button_finish_currentframe->Enabled = true;
  radiobutton_rotate_    ->Enabled = true;
  radiobutton_translate_ ->Enabled = true;
  radiobutton_transpivot_->Enabled = true;

  ModeSegRigidIcp::GetInst()->LoadSrcSurface(fname);

  FormMain_RedrawMainPanel();
}



System::Void FormSegRigidICP::BtnRunICPClick(System::Object^  sender, System::EventArgs^  e)
{
  const int num_frames = ImageCore::GetNumFrames();

  int startI = FormVisParam_getframeI();
  int endI   = num_frames - 1;

  FormLoadFrameIdx ^modal = gcnew FormLoadFrameIdx(num_frames, startI, endI);
  if (modal->ShowDialog() != System::Windows::Forms::DialogResult::OK) return;
  modal->setIndex(startI, endI);
  modal->Close();

  int   numLv    = 6;   // m_spin_ICPnumLv.GetPos32();
  float rejScale = 2.5; // (float)m_spin_ICPrejectScale.GetPos32();
  ModeSegRigidIcp::GetInst()->PerformTracking(rejScale, numLv, startI, endI, false);
  FormMain_RedrawMainPanel();
}



System::Void FormSegRigidICP::BtnRunICPAllParaClick(System::Object^  sender, System::EventArgs^  e)
{
  const int num_frames = ImageCore::GetNumFrames();

  int startI = FormVisParam_getframeI();
  int endI   = num_frames - 1;

  int   numLv    = 6;   // m_spin_ICPnumLv.GetPos32();
  float rejScale = 2.5; // (float)m_spin_ICPrejectScale.GetPos32();
  ModeSegRigidIcp::GetInst()->PerformTracking(rejScale, numLv, startI, endI, true);

  FormMain_RedrawMainPanel();
}



System::Void FormSegRigidICP::BtnRunICPCurrentClick(System::Object^  sender, System::EventArgs^  e)
{
  const int cur_frames = FormVisParam_getframeI();

  int   numLv    = 6;   // m_spin_ICPnumLv.GetPos32();
  float rejScale = 2.5; // (float)m_spin_ICPrejectScale.GetPos32();
  ModeSegRigidIcp::GetInst()->PerformTracking(rejScale, numLv, cur_frames, cur_frames, false);

  FormMain_RedrawMainPanel();
}



System::Void FormSegRigidICP::BtnFinishandStoreCurrentFrameClick(
    System::Object^  sender,
    System::EventArgs^  e
)
{
  button_finish_->Enabled = false;
  button_finish_currentframe->Enabled = false;
  ModeSegRigidIcp::GetInst()->FinishSegmentation(false);
  FormMain_RedrawMainPanel();
}



static void ExportICPMatrixSequence()
{
  std::string fname;
  if (!ShowSaveFileDlg("TransformMatrix file (*.txt;)|*.txt;", fname, "Save Transform matrix ")) return;

  ModeSegRigidIcp::GetInst()->ExportMatrixSequence(fname);
}



System::Void FormSegRigidICP::button_export_mats__Click(
    System::Object^  sender,
    System::EventArgs^  e)
{
  ExportICPMatrixSequence();
}



System::Void FormSegRigidICP::button_import_mats__Click(
    System::Object^  sender,
    System::EventArgs^  e)
{
  std::string fname;
  if (!ShowOpenFileDlg("TransformMatrix file (*.txt;)|*.txt;", fname, "Open Transform matrix ")) return;
  ModeSegRigidIcp::GetInst()->ImportMatrixSequence(fname);
}



System::Void FormSegRigidICP::BtnFinishandStoreAllFrameClick(
    System::Object^  sender,
    System::EventArgs^  e)
{
  button_finish_->Enabled = false;
  button_finish_currentframe->Enabled = false;

  if( ShowMsgDlg_YesNo( "Export rigid trans matrix as backup?", "export?") )
  {
    ExportICPMatrixSequence();
  }
  ModeSegRigidIcp::GetInst()->FinishSegmentation(true);
  FormMain_RedrawMainPanel();
}



System::Void FormSegRigidICP::BtnCancelClick(System::Object^  sender, System::EventArgs^  e)
{
  ModeSegRigidIcp::GetInst()->CancelSegmentation();
  FormMain_RedrawMainPanel();
}



void FormSegRigidICP::TextboxIsoValueChangedLeave(bool b_Leave)
{
  int x;
  if (Int32::TryParse(textbox_setisovalue_->Text, x))
  {
    x = Crop(trackbar_setisoValue_->Minimum, trackbar_setisoValue_->Maximum, x);
  }
  else
  {
    x = trackbar_setisoValue_->Value;
  }
  trackbar_setisoValue_->Value = x;
  if (b_Leave) textbox_setisovalue_->Text = x.ToString();
}



System::Void FormSegRigidICP::TextBoxSetIsoValueTextChanged(System::Object^  sender, System::EventArgs^  e)
{
  TextboxIsoValueChangedLeave(false);
}



System::Void FormSegRigidICP::TextBoxSetIsoValueLeave(System::Object^  sender, System::EventArgs^  e)
{
  TextboxIsoValueChangedLeave(true);
}



// Enter キーで確定する（フォーカスを次のコントロールへ移し Leave を発生させる）
System::Void FormSegRigidICP::TextBox_KeyDown(System::Object^  sender, System::Windows::Forms::KeyEventArgs^  e)
{
  if (e->KeyCode != System::Windows::Forms::Keys::Enter) return;
  e->SuppressKeyPress = true;
  this->SelectNextControl((System::Windows::Forms::Control^)sender, true, true, true, true);
}



System::Void FormSegRigidICP::TrackBarSetIsoValueScroll(System::Object^  sender, System::EventArgs^  e)
{
  textbox_setisovalue_->Text = trackbar_setisoValue_->Value.ToString();
}



System::Void FormSegRigidICP::btnGenTest_Click(System::Object^  sender, System::EventArgs^  e)
{
  b_generated_all_isosurfaces_ = false;
  button_runicp_range_->Enabled = false;
  button_runicp_current_->Enabled = false;
  button_runicp_allPara_->Enabled = false;

  ModeSegRigidIcp::GetInst()->GenIsoSurface(trackbar_setisoValue_->Value, false, FormVisParam_getframeI());
  FormMain_RedrawMainPanel();
}

