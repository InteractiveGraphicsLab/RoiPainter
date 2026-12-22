#pragma managed
#include "FormSegRGrow.h"
#include "FormMain.h"

#pragma unmanaged
#include "mode/ModeSegRGrow.h"
#include "ImageCore.h"

#pragma managed

using namespace RoiPainter3D;



void FormSegRGrow::InitAllItems(short volMin, short volMax)
{
  trackbar_min->SetRange( volMin, volMax);
  trackbar_max->SetRange( volMin, volMax);
  trackbar_min->Value = volMin;
  trackbar_max->Value = volMax;
  textBox_min->Text = trackbar_min->Value.ToString();
  textBox_max->Text = trackbar_max->Value.ToString();

  trackBar_maxiteration->SetRange( 1, ImageCore::GetNumVoxels() / 30 );
  trackBar_maxiteration->Value = 10;
  textBox_maxiteration->Text = trackBar_maxiteration->Value.ToString();
}



void FormSegRGrow::TextboxMaxChangedLeave(bool b_Leave)
{
  int x;
  if (Int32::TryParse(textBox_max->Text, x))
  {
    x = Crop(trackbar_max->Minimum, trackbar_max->Maximum, x);
  }
  else
  {
    x = trackbar_max->Value;
  }
  trackbar_max->Value = x;
  if (b_Leave) textBox_max->Text = x.ToString();
}



System::Void FormSegRGrow::textBox_max_TextChanged(System::Object^  sender, System::EventArgs^  e)
{
  TextboxMaxChangedLeave(false);
}



System::Void FormSegRGrow::textBox_max_Leave(System::Object^  sender, System::EventArgs^  e)
{
  TextboxMaxChangedLeave(true);
}



void FormSegRGrow::TextboxMinChangedLeave(bool b_Leave)
{
  int x;
  if (Int32::TryParse(textBox_min->Text, x))
  {
    x = Crop(trackbar_min->Minimum, trackbar_min->Maximum, x);
  }
  else
  {
    x = trackbar_min->Value;
  }
  trackbar_min->Value = x;
  if (b_Leave) textBox_min->Text = x.ToString();
}



System::Void FormSegRGrow::textBox_min_TextChanged(System::Object^  sender, System::EventArgs^  e)
{
  TextboxMinChangedLeave(false);
}



System::Void FormSegRGrow::textBox_min_Leave(System::Object^  sender, System::EventArgs^  e)
{
  TextboxMinChangedLeave(true);
}



// Enter キーで確定する（フォーカスを次のコントロールへ移し Leave を発生させる）
System::Void FormSegRGrow::TextBox_KeyDown(System::Object^  sender, System::Windows::Forms::KeyEventArgs^  e)
{
  if (e->KeyCode != System::Windows::Forms::Keys::Enter) return;
  e->SuppressKeyPress = true;
  this->SelectNextControl((System::Windows::Forms::Control^)sender, true, true, true, true);
}



System::Void FormSegRGrow::trackbar_min_Scroll(System::Object^  sender, System::EventArgs^     e)
{
  textBox_min->Text = trackbar_min->Value.ToString();
  trackbar_min->Refresh();
}



System::Void FormSegRGrow::trackBar_max_Scroll(System::Object^  sender, System::EventArgs^     e)
{
  textBox_max->Text = trackbar_max->Value.ToString();
  trackbar_max->Refresh();
}



System::Void FormSegRGrow::btn_thresholding_Click(System::Object^  sender, System::EventArgs^  e)
{
  ModeSegRGrow::GetInst()->RunThresholding( (short)trackbar_min->Value, (short)trackbar_max->Value);
  FormMain_RedrawMainPanel();
}
System::Void FormSegRGrow::btn_rgrow6_Click(System::Object^  sender, System::EventArgs^    e)
{
  ModeSegRGrow::GetInst()->RunRegionGrow((short)trackbar_min->Value, (short)trackbar_max->Value, true);
  FormMain_RedrawMainPanel();
}
System::Void FormSegRGrow::btn_rgrow26_Click(System::Object^  sender, System::EventArgs^   e)
{
  ModeSegRGrow::GetInst()->RunRegionGrow((short)trackbar_min->Value, (short)trackbar_max->Value, false);
  FormMain_RedrawMainPanel();
}
System::Void FormSegRGrow::btn_erode_Click(System::Object^  sender, System::EventArgs^     e) {
  ModeSegRGrow::GetInst()->RunErosion();
  FormMain_RedrawMainPanel();
}
System::Void FormSegRGrow::btn_dilate_Click(System::Object^  sender, System::EventArgs^    e) {
  ModeSegRGrow::GetInst()->RunDilation();
  FormMain_RedrawMainPanel();
}
System::Void FormSegRGrow::btn_fillhole_Click(System::Object^  sender, System::EventArgs^  e) {
  ModeSegRGrow::GetInst()->RunFillHole();
  FormMain_RedrawMainPanel();
}
System::Void FormSegRGrow::btn_finish_Click(System::Object^  sender, System::EventArgs^    e) {
  ModeSegRGrow::GetInst()->FinishSegmentation();
  FormMain_RedrawMainPanel();
}



System::Void FormSegRGrow::btn_cancel_Click(System::Object^  sender, System::EventArgs^  e)
{
  ModeSegRGrow::GetInst()->CancelSegmentation();
  FormMain_RedrawMainPanel();
}



System::Void FormSegRGrow::trackBar_maxiteration_Scroll(System::Object^  sender, System::EventArgs^  e)
{
  textBox_maxiteration->Text = trackBar_maxiteration->Value.ToString();
}
