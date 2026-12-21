#pragma managed
#include "FormSegRGrow.h"
#include "FormMain.h"
#include "FormVisParam.h"

#pragma unmanaged
#include "./Mode/ModeSegRGrow.h"
#pragma managed

using namespace RoiPainter4D;



System::Void FormSegRGrow::InitAllItems(int volmin, int volmax)
{
  m_item_updating = true;
  minThresholdBar->SetRange(volmin, volmax);
  maxThresholdBar->SetRange(volmin, volmax);

  minThresholdBar->Value = volmin;
  maxThresholdBar->Value = volmax;

  minThreshTextBox->Text = minThresholdBar->Value.ToString();
  maxThreshTextBox->Text = maxThresholdBar->Value.ToString();
  m_item_updating = false;

  this->Focus();
  minThreshTextBox->Focus();
}



System::Void FormSegRGrow::btn_runThresholding_Click(System::Object^  sender, System::EventArgs^  e)
{
  short minV = minThresholdBar->Value;
  short maxV = maxThresholdBar->Value;
  ModeSegRGrow::GetInst()->RunThresholding_AllFrame(minV, maxV);
  FormMain_RedrawMainPanel();
}



System::Void FormSegRGrow::btn_runRegionGrow_Click(System::Object^  sender, System::EventArgs^  e)
{
  short minV = minThresholdBar->Value;
  short maxV = maxThresholdBar->Value;
  ModeSegRGrow::GetInst()->RunRegionGrow4D(minV, maxV);
  FormMain_RedrawMainPanel();
}



System::Void FormSegRGrow::btn_runThresholding_1frame_Click(System::Object^  sender, System::EventArgs^  e)
{
  int   frameI = FormVisParam::GetInst()->GetframeI();
  short minV = minThresholdBar->Value;
  short maxV = maxThresholdBar->Value;
  ModeSegRGrow::GetInst()->RunThresholding_OneFrame(minV, maxV, frameI);
  FormMain_RedrawMainPanel();
}



System::Void FormSegRGrow::btn_runRegionGrow_1frame_Click(System::Object^  sender, System::EventArgs^  e)
{
  int   frameI = FormVisParam::GetInst()->GetframeI();
  short minV = minThresholdBar->Value;
  short maxV = maxThresholdBar->Value;
  ModeSegRGrow::GetInst()->RunRegionGrow3D_OneFrame(minV, maxV, frameI);
  FormMain_RedrawMainPanel();
}



System::Void FormSegRGrow::btn_erode_Click(System::Object^  sender, System::EventArgs^  e)
{
  ModeSegRGrow::GetInst()->RunErosion3D_AllFrame();
  FormMain_RedrawMainPanel();
}



System::Void FormSegRGrow::btn_dilate_Click(System::Object^  sender, System::EventArgs^  e)
{
  ModeSegRGrow::GetInst()->RunDilation3D_AllFrame();
  FormMain_RedrawMainPanel();
}



System::Void FormSegRGrow::btn_fillHole_Click(System::Object^  sender, System::EventArgs^  e)
{
  ModeSegRGrow::GetInst()->RunFillHole3D_AllFrame();
  FormMain_RedrawMainPanel();
}



System::Void FormSegRGrow::btn_ok_Click(System::Object^  sender, System::EventArgs^  e)
{
  ModeSegRGrow::GetInst()->FinishSegmentation();
  FormMain_RedrawMainPanel();
}



System::Void FormSegRGrow::btn_cancel_Click(System::Object^  sender, System::EventArgs^  e)
{
  ModeSegRGrow::GetInst()->cancelSegmentation();
  FormMain_RedrawMainPanel();
}



// minV, maxVの値は可能であれば手打ちと、track barを併用してほしい
System::Void FormSegRGrow::minThreshold_Scroll(System::Object^  sender, System::EventArgs^  e) {
  if(m_item_updating) return;
  m_item_updating = true;

  minThreshTextBox->Text = minThresholdBar->Value.ToString();
  minThreshTextBox->Refresh();

  m_item_updating = false;
}



System::Void FormSegRGrow::maxThreshold_Scroll(System::Object^  sender, System::EventArgs^  e) {
  if(m_item_updating) return;
  m_item_updating = true;

  maxThreshTextBox->Text = maxThresholdBar->Value.ToString();
  maxThreshTextBox->Refresh();

  m_item_updating = false;
}



void FormSegRGrow::TextboxMinThreshChangedLeave(bool b_Leave)
{
  if (m_item_updating) return;
  m_item_updating = true;

  int x;
  if (Int32::TryParse(minThreshTextBox->Text, x))
  {
    x = Crop(minThresholdBar->Minimum, minThresholdBar->Maximum, x);
  }
  else
  {
    x = minThresholdBar->Value;
  }
  minThresholdBar->Value = x;
  if (b_Leave) minThreshTextBox->Text = x.ToString();

  m_item_updating = false;
}



System::Void FormSegRGrow::minThreshTextBox_TextChanged(System::Object^  sender, System::EventArgs^  e)
{
  TextboxMinThreshChangedLeave(false);
}



System::Void FormSegRGrow::minThreshTextBox_Leave(System::Object^  sender, System::EventArgs^  e)
{
  TextboxMinThreshChangedLeave(true);
}



void FormSegRGrow::TextboxMaxThreshChangedLeave(bool b_Leave)
{
  if (m_item_updating) return;
  m_item_updating = true;

  int x;
  if (Int32::TryParse(maxThreshTextBox->Text, x))
  {
    x = Crop(maxThresholdBar->Minimum, maxThresholdBar->Maximum, x);
  }
  else
  {
    x = maxThresholdBar->Value;
  }
  maxThresholdBar->Value = x;
  if (b_Leave) maxThreshTextBox->Text = x.ToString();

  m_item_updating = false;
}



System::Void FormSegRGrow::maxThreshTextBox_TextChanged(System::Object^  sender, System::EventArgs^  e)
{
  TextboxMaxThreshChangedLeave(false);
}



System::Void FormSegRGrow::maxThreshTextBox_Leave(System::Object^  sender, System::EventArgs^  e)
{
  TextboxMaxThreshChangedLeave(true);
}



// Enter キーで確定する（フォーカスを次のコントロールへ移し Leave を発生させる）
System::Void FormSegRGrow::TextBox_KeyDown(System::Object^  sender, System::Windows::Forms::KeyEventArgs^  e)
{
  if (e->KeyCode != System::Windows::Forms::Keys::Enter) return;
  e->SuppressKeyPress = true;
  this->SelectNextControl((System::Windows::Forms::Control^)sender, true, true, true, true);
}
