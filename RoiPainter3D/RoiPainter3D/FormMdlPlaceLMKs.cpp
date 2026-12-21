#include "FormMdlPlaceLMKs.h"
#include "formutil.h"
#include "FormVisParam.h"
#include "FormMain.h"

#pragma unmanaged
#include "mode/ModeMdlPlaceLandmarks.h"
#pragma managed

using namespace RoiPainter3D;
using namespace System::Runtime::InteropServices;



System::Void FormMdlPlaceLMKs::m_trackbar_setIsoValue__Scroll(System::Object^ sender, System::EventArgs^ e)
{
  m_textbox_setIsoValue->Text = m_trackbar_setIsoValue->Value.ToString();
}



System::Void FormMdlPlaceLMKs::m_btn_genIsosurface_Click(System::Object^ sender, System::EventArgs^ e)
{
  int value = m_trackbar_setIsoValue->Value;
  ModeMdlPlaceLandmarks::GetInst()->GenIsoSurface(value);
}



void FormMdlPlaceLMKs::TextboxIsoValueChangedLeave(bool b_Leave)
{
  int x;
  if (Int32::TryParse(m_textbox_setIsoValue->Text, x))
  {
    x = Crop(m_trackbar_setIsoValue->Minimum, m_trackbar_setIsoValue->Maximum, x);
  }
  else
  {
    x = m_trackbar_setIsoValue->Value;
  }
  m_trackbar_setIsoValue->Value = x;
  if (b_Leave) m_textbox_setIsoValue->Text = x.ToString();
}



System::Void FormMdlPlaceLMKs::m_textbox_setIsoValue_TextChanged(System::Object^  sender, System::EventArgs^  e)
{
  TextboxIsoValueChangedLeave(false);
}



System::Void FormMdlPlaceLMKs::m_textbox_setIsoValue_Leave(System::Object^  sender, System::EventArgs^  e)
{
  TextboxIsoValueChangedLeave(true);
}



// Enter キーで確定する（フォーカスを次のコントロールへ移し Leave を発生させる）
System::Void FormMdlPlaceLMKs::TextBox_KeyDown(System::Object^  sender, System::Windows::Forms::KeyEventArgs^  e)
{
  if (e->KeyCode != System::Windows::Forms::Keys::Enter) return;
  e->SuppressKeyPress = true;
  this->SelectNextControl((System::Windows::Forms::Control^)sender, true, true, true, true);
}



System::Void FormMdlPlaceLMKs::m_btn_import_Click(System::Object^ sender, System::EventArgs^ e)
{
  std::string fname;
  if (!ShowOpenFileDlg("LMK info (*.txt)|*.txt", fname)) return;
  ModeMdlPlaceLandmarks::GetInst()->ImportLandmarks(fname);
  FormMain_RedrawMainPanel();
}



System::Void FormMdlPlaceLMKs::m_btn_export_Click(System::Object^ sender, System::EventArgs^ e)
{
  std::string fname;
  if (!ShowSaveFileDlg("LMK info (*.txt)|*.txt", fname)) return;
  ModeMdlPlaceLandmarks::GetInst()->ExportLandmarks(fname);
}



System::Void FormMdlPlaceLMKs::m_btn_finish_Click(System::Object^ sender, System::EventArgs^ e)
{
  ModeMdlPlaceLandmarks::GetInst()->FinishSegmentation();
  FormMain_RedrawMainPanel();
}

