#pragma managed
#include "FormSegBronchi.h"
#include "formutil.h"
#include "FormVisParam.h"
#include "FormMain.h"

#pragma unmanaged
#include "./Mode/ModeSegBronchi.h"
#pragma managed

#include <msclr/marshal_cppstd.h>

using namespace System::Runtime::InteropServices;
using namespace RoiPainter4D;



void RoiPainter4D::FormSegBronchi::InitAllItems(int vol_min, int vol_max)
{
  minThreshold_trackBar      ->SetRange(vol_min, vol_max);
  maxThresholdFormer_trackBar->SetRange(vol_min, vol_max);
  maxThresholdLatter_trackBar->SetRange(vol_min, vol_max);

  minThreshold_trackBar->Value       = vol_min;
  maxThresholdFormer_trackBar->Value = vol_max;
  maxThresholdLatter_trackBar->Value = vol_max;

  minThreshold_textBox->Text = minThreshold_trackBar->Value.ToString();
  maxThresholdFormer_textBox->Text = maxThresholdFormer_trackBar->Value.ToString();
  maxThresholdLatter_textBox->Text = maxThresholdLatter_trackBar->Value.ToString();
}



System::Void RoiPainter4D::FormSegBronchi::file_loadCp_Click(System::Object^ sender, System::EventArgs^ e)
{
  std::string fname;
  if (!ShowOpenFileDlg("load cp file (*.txt;)|*.txt;", fname)) return;
  ModeSegBronchi::GetInst()->LoadCp(fname);
  FormMain_RedrawMainPanel();

  return System::Void();
}



System::Void RoiPainter4D::FormSegBronchi::file_saveCp_Click(System::Object^ sender, System::EventArgs^ e)
{
  std::string fname;
  if (!ShowSaveFileDlg("save path file (*.txt;)|*.txt;", fname)) return;
  ModeSegBronchi::GetInst()->SaveCp(fname);

  return System::Void();
}



System::Void RoiPainter4D::FormSegBronchi::copyPrevFrameButton_Click(System::Object^ sender, System::EventArgs^ e)
{
  std::cout << "Push copy prev frame\n";
  ModeSegBronchi::GetInst()->CopyPrevFrameCp();
  FormMain_RedrawMainPanel();
  return System::Void();
}



System::Void RoiPainter4D::FormSegBronchi::upControlPointSize_buttonClick(System::Object^ sender, System::EventArgs^ e)
{
  ModeSegBronchi::GetInst()->UpControlPointSize();
  FormMain_RedrawMainPanel();

  return System::Void();
}



System::Void RoiPainter4D::FormSegBronchi::downControlPointSize_buttonClick(System::Object^ sender, System::EventArgs^ e)
{
  ModeSegBronchi::GetInst()->DownControlPointSize();
  FormMain_RedrawMainPanel();

  return System::Void();
}



System::Void RoiPainter4D::FormSegBronchi::upPathWidth_buttonClick(System::Object^ sender, System::EventArgs^ e)
{
  ModeSegBronchi::GetInst()->UpPathWidth();
  FormMain_RedrawMainPanel();

  return System::Void();
}



System::Void RoiPainter4D::FormSegBronchi::downPathWidth_buttonClick(System::Object^ sender, System::EventArgs^ e)
{
  ModeSegBronchi::GetInst()->DownPathWidth();
  FormMain_RedrawMainPanel();

  return System::Void();
}



System::Void RoiPainter4D::FormSegBronchi::runCurrentFrameRGrow_buttonClick(System::Object^ sender, System::EventArgs^ e)
{
  EVec3i thresh_minmax_fl;
  int::TryParse(minThreshold_textBox->Text, thresh_minmax_fl[0]);
  int::TryParse(maxThresholdFormer_textBox->Text, thresh_minmax_fl[1]);
  int::TryParse(maxThresholdLatter_textBox->Text, thresh_minmax_fl[2]);
  std::cout << "thresh_minmax_fl " << thresh_minmax_fl[0] << " " << thresh_minmax_fl[1] << " " << thresh_minmax_fl[2] << "\n";;

  int former_age, latter_age, RGrow_layer, Growth_width_layer;
  int::TryParse(this->formerAge_textBox->Text, former_age);
  int::TryParse(this->latterAge_textBox->Text, latter_age);
  int::TryParse(this->latterLayerRGrow_textBox->Text, RGrow_layer);
  int::TryParse(this->latterLayerB_textBox->Text, Growth_width_layer);

  std::cout << "former_age " << former_age << " latter_age " << latter_age
            << " 成長幅の後半レイヤー " << RGrow_layer << " 閾値の後半レイヤー " << Growth_width_layer <<"\n";
  if (RGrow_layer < 2 || Growth_width_layer < 1)
  {
    std::cout << "成長幅の後半レイヤーは2以上、閾値の後半レイヤーは1以上を設定してください\n";
    return;
  }

  ModeSegBronchi::GetInst()->RunOneFrameRegionGrow(thresh_minmax_fl, FormVisParam_getframeI(), former_age, latter_age, Growth_width_layer, RGrow_layer);
  FormMain_RedrawMainPanel();
}



System::Void RoiPainter4D::FormSegBronchi::finishSegmentation_buttonClick(System::Object^ sender, System::EventArgs^ e)
{
  ModeSegBronchi::GetInst()->FinishSegmentation();
  FormMain_RedrawMainPanel();

  return System::Void();
}



void RoiPainter4D::FormSegBronchi::TextboxMinThresholdChangedLeave(bool b_Leave)
{
  int x;
  if (Int32::TryParse(minThreshold_textBox->Text, x))
  {
    x = Crop(minThreshold_trackBar->Minimum, minThreshold_trackBar->Maximum, x);
  }
  else
  {
    x = minThreshold_trackBar->Value;
  }
  minThreshold_trackBar->Value = x;
  if (b_Leave) minThreshold_textBox->Text = x.ToString();
}



System::Void RoiPainter4D::FormSegBronchi::minThresholdTextBox_TextChanged(System::Object^  sender, System::EventArgs^  e)
{
  TextboxMinThresholdChangedLeave(false);
}



System::Void RoiPainter4D::FormSegBronchi::minThresholdTextBox_Leave(System::Object^  sender, System::EventArgs^  e)
{
  TextboxMinThresholdChangedLeave(true);
}



void RoiPainter4D::FormSegBronchi::TextboxMaxThresholdFormerChangedLeave(bool b_Leave)
{
  int x;
  if (Int32::TryParse(maxThresholdFormer_textBox->Text, x))
  {
    x = Crop(maxThresholdFormer_trackBar->Minimum, maxThresholdFormer_trackBar->Maximum, x);
  }
  else
  {
    x = maxThresholdFormer_trackBar->Value;
  }
  maxThresholdFormer_trackBar->Value = x;
  if (b_Leave) maxThresholdFormer_textBox->Text = x.ToString();
}



System::Void RoiPainter4D::FormSegBronchi::maxThresholdFormerTextBox_textChanged(System::Object^  sender, System::EventArgs^  e)
{
  TextboxMaxThresholdFormerChangedLeave(false);
}



System::Void RoiPainter4D::FormSegBronchi::maxThresholdFormerTextBox_Leave(System::Object^  sender, System::EventArgs^  e)
{
  TextboxMaxThresholdFormerChangedLeave(true);
}



void RoiPainter4D::FormSegBronchi::TextboxMaxThresholdLatterChangedLeave(bool b_Leave)
{
  int x;
  if (Int32::TryParse(maxThresholdLatter_textBox->Text, x))
  {
    x = Crop(maxThresholdLatter_trackBar->Minimum, maxThresholdLatter_trackBar->Maximum, x);
  }
  else
  {
    x = maxThresholdLatter_trackBar->Value;
  }
  maxThresholdLatter_trackBar->Value = x;
  if (b_Leave) maxThresholdLatter_textBox->Text = x.ToString();
}



System::Void RoiPainter4D::FormSegBronchi::maxThresholdLatterTextBox_textChanged(System::Object^  sender, System::EventArgs^  e)
{
  TextboxMaxThresholdLatterChangedLeave(false);
}



System::Void RoiPainter4D::FormSegBronchi::maxThresholdLatterTextBox_Leave(System::Object^  sender, System::EventArgs^  e)
{
  TextboxMaxThresholdLatterChangedLeave(true);
}



// Enter キーで確定する（フォーカスを次のコントロールへ移し Leave を発生させる）
System::Void RoiPainter4D::FormSegBronchi::TextBox_KeyDown(System::Object^  sender, System::Windows::Forms::KeyEventArgs^  e)
{
  if (e->KeyCode != System::Windows::Forms::Keys::Enter) return;
  e->SuppressKeyPress = true;
  this->SelectNextControl((System::Windows::Forms::Control^)sender, true, true, true, true);
}



System::Void RoiPainter4D::FormSegBronchi::minThreshold_Scroll(System::Object^ sender, System::EventArgs^ e)
{
  minThreshold_textBox->Text = minThreshold_trackBar->Value.ToString();
  minThreshold_textBox->Refresh();
}



System::Void RoiPainter4D::FormSegBronchi::maxThresholdFormer_Scroll(System::Object^ sender, System::EventArgs^ e)
{
  maxThresholdFormer_textBox->Text = maxThresholdFormer_trackBar->Value.ToString();
  maxThresholdFormer_textBox->Refresh();
}



System::Void RoiPainter4D::FormSegBronchi::maxThresholdLatter_Scroll(System::Object^ sender, System::EventArgs^ e)
{
  maxThresholdLatter_textBox->Text = maxThresholdLatter_trackBar->Value.ToString();
  maxThresholdLatter_textBox->Refresh();
}



System::Void RoiPainter4D::FormSegBronchi::isRendTreeStructure_CheckedChange(System::Object^ sender, System::EventArgs^ e)
{
  FormMain_RedrawMainPanel();
}



System::Void RoiPainter4D::FormSegBronchi::isRendPath_CheckedChange(System::Object^ sender, System::EventArgs^ e)
{
  FormMain_RedrawMainPanel();
}



System::Void RoiPainter4D::FormSegBronchi::MoveCpMode_CheckedChanged(System::Object^ sender, System::EventArgs^ e)
{
  if (moveCpButton->Checked)
  {
    ModeSegBronchi::GetInst()->ClearSelectedCp();
  }
  FormMain_RedrawMainPanel();
}
