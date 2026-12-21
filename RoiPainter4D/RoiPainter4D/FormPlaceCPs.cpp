#include "FormPlaceCPs.h"
#include "formutil.h"
#include "FormVisParam.h"
#include "FormMain.h"

#pragma unmanaged
#include "Mode/ModePlaceCps.h"
#pragma managed

using namespace RoiPainter4D;



System::Void FormPlaceCPs::trackbar_setisoValue__Scroll(System::Object^ sender, System::EventArgs^ e)
{
  textbox_setisovalue_->Text = trackbar_setisoValue_->Value.ToString();
}



System::Void FormPlaceCPs::button_generateisosurfaces__Click(System::Object^ sender, System::EventArgs^ e)
{
  int value = trackbar_setisoValue_->Value;
  ModePlaceCps::GetInst()->GenIsoSurface(value, true);
}



System::Void FormPlaceCPs::button_generate_test__Click(System::Object^ sender, System::EventArgs^ e)
{
  int value = trackbar_setisoValue_->Value;
  int fidx  = FormVisParam::GetInst()->GetframeI();
  ModePlaceCps::GetInst()->GenIsoSurface(value, false, fidx);
}



using namespace System::Runtime::InteropServices;



System::Void FormPlaceCPs::button_export_cpinfo__Click(System::Object^ sender, System::EventArgs^ e)
{
  std::string fname;
  if (!ShowSaveFileDlg("CP info (*.txt)|*.txt", fname)) return;
  ModePlaceCps::GetInst()->ExportControlPoints(fname);
}



System::Void FormPlaceCPs::button_import_cpinfo__Click(System::Object^ sender, System::EventArgs^ e)
{
  std::string fname;
  if (!ShowOpenFileDlg("CP info (*.txt)|*.txt", fname)) return;
  ModePlaceCps::GetInst()->ImportControlPoints(fname);
  FormMain_RedrawMainPanel();
}



System::Void FormPlaceCPs::button_finish_placement__Click(System::Object^ sender, System::EventArgs^ e)
{
  ModePlaceCps::GetInst()->FinishSegmentation();
  FormMain_RedrawMainPanel();
}



void FormPlaceCPs::InitParams()
{
  trackbar_setisoValue_->SetRange(FormVisParam::GetInst()->GetWinLvMin(),
                                  FormVisParam::GetInst()->GetWinLvMax());
  trackbar_setisoValue_->Value = trackbar_setisoValue_->Minimum;
  textbox_setisovalue_->Text = FormVisParam::GetInst()->GetWinLvMin().ToString();
}



void FormPlaceCPs::TextboxIsoValueChangedLeave(bool b_Leave)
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



System::Void FormPlaceCPs::textbox_setisovalue__TextChanged(System::Object^  sender, System::EventArgs^  e)
{
  TextboxIsoValueChangedLeave(false);
}



System::Void FormPlaceCPs::textbox_setisovalue__Leave(System::Object^  sender, System::EventArgs^  e)
{
  TextboxIsoValueChangedLeave(true);
}



// Enter キーで確定する（フォーカスを次のコントロールへ移し Leave を発生させる）
System::Void FormPlaceCPs::TextBox_KeyDown(System::Object^  sender, System::Windows::Forms::KeyEventArgs^  e)
{
  if (e->KeyCode != System::Windows::Forms::Keys::Enter) return;
  e->SuppressKeyPress = true;
  this->SelectNextControl((System::Windows::Forms::Control^)sender, true, true, true, true);
}



System::Void FormPlaceCPs::groupBox1_Enter(System::Object^ sender, System::EventArgs^ e)
{
}



System::Void FormPlaceCPs::checkbox_modify_scale__CheckedChanged(System::Object^ sender, System::EventArgs^ e)
{
}



System::Void FormPlaceCPs::checkbox_vis_fittemplate_CheckedChanged(System::Object^ sender, System::EventArgs^ e)
{
  FormMain_RedrawMainPanel();
}



System::Void FormPlaceCPs::button_fit_template__Click(System::Object^ sender, System::EventArgs^ e)
{
  bool tf = this->checkbox_modify_scale_->Checked;
  ModePlaceCps::GetInst()->FitTemplateUsingCPs(tf);
}



System::Void FormPlaceCPs::button_load_mesh__Click(System::Object^ sender, System::EventArgs^ e)
{
  std::string fname;
  if (!ShowOpenFileDlg("polygon mesh (*.obj)|*.obj", fname)) return;

  ModePlaceCps::GetInst()->LoadTemplateMesh(fname);
}



