#pragma managed
#include "FormSegLocalRGrow.h"
#include "formutil.h"
#include "FormMain.h"
#include "FormVisParam.h"

#pragma unmanaged
#include "./Mode/ModeSegLocalRGrow.h"

#pragma managed

using namespace RoiPainter4D;
using namespace System::Runtime::InteropServices;



static float SPIN_VALUE_RATE = 10.0f;

void FormSegLocalRGrow::UpdateSliders()
{
  const ModeSegLocalRGrow* mode = ModeSegLocalRGrow::GetInst();
  const std::vector<LocalRGrowSeed>& seeds = mode->GetSeeds();
  const int active_id = mode->GetActiveSeedIdx();

  //items
  if (active_id < 0 || (int)seeds.size() <= active_id)
  {
    trackBar_minV  ->Hide();
    trackBar_maxV  ->Hide();
    trackBar_radius->Hide();
    textBox_minV   ->Hide();
    textBox_maxV   ->Hide();
    textBox_radius ->Hide();
    return;
  }

  const LocalRGrowSeed& s = seeds[active_id];

  trackBar_minV  ->Show();
  trackBar_maxV  ->Show();
  trackBar_radius->Show();
  textBox_minV   ->Show();
  textBox_maxV   ->Show();
  textBox_radius ->Show();

  trackBar_minV  ->Value = s.GetMinV();
  textBox_minV   ->Text  = (s.GetMinV()).ToString();
  trackBar_maxV  ->Value = s.GetMaxV();
  textBox_maxV   ->Text  = (s.GetMaxV()).ToString();
  trackBar_radius->Value = (int)(s.GetRadius() * SPIN_VALUE_RATE);
  textBox_radius ->Text  = (s.GetRadius()).ToString();
}



void FormSegLocalRGrow::UpdateList()
{
  m_bListUpdating = true;

  const ModeSegLocalRGrow* mode = ModeSegLocalRGrow::GetInst();
  const std::vector<LocalRGrowSeed>& seeds = mode->GetSeeds();
  const int active_id = mode->GetActiveSeedIdx();

  //初期化
  maskList->Rows->Clear();
  for (int i = 0; i < (int)seeds.size(); ++i) maskList->Rows->Add();

  //このタイミングでhighlightをoffに
  maskList->CurrentCell = nullptr;

  // set all cells
  for (int i = 0; i < (int)seeds.size(); ++i)
  {
    std::string seed_name = std::string("sd_") + std::to_string(i);
    maskList[0, i]->Value = gcnew String(seed_name.c_str());
    maskList[0, i]->Style->BackColor = Color::FromArgb(255, 255, 255);
  }

  this->Update();
  this->Invalidate();

  //set selection
  if (0 <= active_id && active_id < (int)seeds.size())
  {
    maskList->CurrentCell = maskList[0, active_id];
  }
  this->Update();
  this->Invalidate();
  m_bListUpdating = false;
}



void FormSegLocalRGrow::UpdateAllItems()
{
  UpdateList();
  UpdateSliders();
}



System::Void FormSegLocalRGrow::maskList_CellContentClick(
    System::Object^  sender,
    System::Windows::Forms::DataGridViewCellEventArgs^ e)
{
}



System::Void FormSegLocalRGrow::maskList_SelectionChanged(
    System::Object^  sender,
    System::EventArgs^  e)
{
  //maskList->Rows->Clear(); のタイミングで呼ばれてしまうので、その際は何もしない
  if (m_bListUpdating) return;
  if (maskList->CurrentCell == nullptr) return;

  ModeSegLocalRGrow::GetInst()->SetActiveSeedIdx(maskList->CurrentCell->RowIndex);
  UpdateSliders();
  FormMain_RedrawMainPanel();
}



void FormSegLocalRGrow::SetSliderRange(float maxRadius, short minV, short maxV)
{
  trackBar_radius->SetRange( (int)( 0.01 * SPIN_VALUE_RATE), (int)( maxRadius * SPIN_VALUE_RATE ));
  trackBar_radius->Value   = (int)( 0.1f * maxRadius * SPIN_VALUE_RATE );
  trackBar_minV->SetRange(minV, maxV);
  trackBar_minV->Value = minV;
  trackBar_maxV->SetRange(minV, maxV);
  trackBar_maxV->Value = maxV;

  UpdateAllItems();
}



System::Void FormSegLocalRGrow::btn_run_currframe_Click(
    System::Object^  sender,
    System::EventArgs^  e)
{
  ModeSegLocalRGrow::GetInst()->RunLocalRegionGrow_OneFrame(FormVisParam_getframeI());
  FormMain_RedrawMainPanel();
}



System::Void FormSegLocalRGrow::btn_run_allframe_Click(
    System::Object^  sender,
    System::EventArgs^  e)
{
  ModeSegLocalRGrow::GetInst()->RunLocalRegionGrow_AllFrame();
  FormMain_RedrawMainPanel();
}



System::Void FormSegLocalRGrow::btn_cancel_Click(
    System::Object^  sender,
    System::EventArgs^  e)
{
  ModeSegLocalRGrow::GetInst()->CancelSegmentation();
  FormMain_RedrawMainPanel();
}



System::Void FormSegLocalRGrow::btn_finish_Click(
    System::Object^  sender,
    System::EventArgs^  e)
{
  ModeSegLocalRGrow::GetInst()->FinishSegmentation();
  FormMain_RedrawMainPanel();
}



System::Void FormSegLocalRGrow::trackBar_minV_Scroll(
    System::Object^  sender,
    System::EventArgs^  e)
{
  m_item_updating = true;
  const int val = trackBar_minV->Value;
  textBox_minV->Text = val.ToString();
  ModeSegLocalRGrow::GetInst()->SetActiveSeedMinV((short)val);
  m_item_updating = false;
}



System::Void FormSegLocalRGrow::trackBar_maxV_Scroll(
    System::Object^  sender,
    System::EventArgs^  e)
{
  m_item_updating = true;
  const int val = trackBar_maxV->Value;
  textBox_maxV->Text = val.ToString();
  ModeSegLocalRGrow::GetInst()->SetActiveSeedMaxV((short)val);
  m_item_updating = false;
}



System::Void FormSegLocalRGrow::trackBar_radius_Scroll(
    System::Object^  sender,
    System::EventArgs^  e)
{
  m_item_updating = true;
  const float val = trackBar_radius->Value / SPIN_VALUE_RATE;
  textBox_radius->Text = val.ToString();
  ModeSegLocalRGrow::GetInst()->SetActiveSeedRadius(val);
  FormMain_RedrawMainPanel();
  m_item_updating = false;
}



void FormSegLocalRGrow::TextboxMinVChangedLeave(bool b_Leave)
{
  if (m_item_updating) return;
  m_item_updating = true;

  int x;
  if (Int32::TryParse(textBox_minV->Text, x))
  {
    x = Crop(trackBar_minV->Minimum, trackBar_minV->Maximum, x);
  }
  else
  {
    x = trackBar_minV->Value;
  }
  trackBar_minV->Value = x;
  if (b_Leave) textBox_minV->Text = x.ToString();

  ModeSegLocalRGrow::GetInst()->SetActiveSeedMinV((short)x);
  m_item_updating = false;
}



System::Void FormSegLocalRGrow::textBox_minV_TextChanged(System::Object^  sender, System::EventArgs^  e)
{
  TextboxMinVChangedLeave(false);
}



System::Void FormSegLocalRGrow::textBox_minV_Leave(System::Object^  sender, System::EventArgs^  e)
{
  TextboxMinVChangedLeave(true);
}



void FormSegLocalRGrow::TextboxMaxVChangedLeave(bool b_Leave)
{
  if (m_item_updating) return;
  m_item_updating = true;

  int x;
  if (Int32::TryParse(textBox_maxV->Text, x))
  {
    x = Crop(trackBar_maxV->Minimum, trackBar_maxV->Maximum, x);
  }
  else
  {
    x = trackBar_maxV->Value;
  }
  trackBar_maxV->Value = x;
  if (b_Leave) textBox_maxV->Text = x.ToString();

  ModeSegLocalRGrow::GetInst()->SetActiveSeedMaxV((short)x);
  m_item_updating = false;
}



System::Void FormSegLocalRGrow::textBox_maxV_TextChanged(System::Object^  sender, System::EventArgs^  e)
{
  TextboxMaxVChangedLeave(false);
}



System::Void FormSegLocalRGrow::textBox_maxV_Leave(System::Object^  sender, System::EventArgs^  e)
{
  TextboxMaxVChangedLeave(true);
}



void FormSegLocalRGrow::TextboxRadiusChangedLeave(bool b_Leave)
{
  if (m_item_updating) return;
  m_item_updating = true;

  float x;
  if (float::TryParse(textBox_radius->Text, x))
  {
    x = Crop(trackBar_radius->Minimum / SPIN_VALUE_RATE, trackBar_radius->Maximum / SPIN_VALUE_RATE, x);
  }
  else
  {
    x = trackBar_radius->Value / SPIN_VALUE_RATE;
  }
  trackBar_radius->Value = (int)(x * SPIN_VALUE_RATE);
  if (b_Leave) textBox_radius->Text = x.ToString();

  ModeSegLocalRGrow::GetInst()->SetActiveSeedRadius(x);
  FormMain_RedrawMainPanel();

  m_item_updating = false;
}



System::Void FormSegLocalRGrow::textBox_radius_TextChanged(System::Object^  sender, System::EventArgs^  e)
{
  TextboxRadiusChangedLeave(false);
}



System::Void FormSegLocalRGrow::textBox_radius_Leave(System::Object^  sender, System::EventArgs^  e)
{
  TextboxRadiusChangedLeave(true);
}



// ガードは全シード共通の値なので、モードには渡さず実行時に読んでもらう
System::Void FormSegLocalRGrow::trackBar_guard_Scroll(
    System::Object^  sender,
    System::EventArgs^  e)
{
  m_item_updating = true;
  textBox_guard->Text = trackBar_guard->Value.ToString();
  m_item_updating = false;
}



void FormSegLocalRGrow::TextboxGuardChangedLeave(bool b_Leave)
{
  if (m_item_updating) return;
  m_item_updating = true;

  int x;
  if (Int32::TryParse(textBox_guard->Text, x))
  {
    x = Crop(trackBar_guard->Minimum, trackBar_guard->Maximum, x);
  }
  else
  {
    x = trackBar_guard->Value;
  }
  trackBar_guard->Value = x;
  if (b_Leave) textBox_guard->Text = x.ToString();

  m_item_updating = false;
}



System::Void FormSegLocalRGrow::textBox_guard_TextChanged(System::Object^  sender, System::EventArgs^  e)
{
  TextboxGuardChangedLeave(false);
}



System::Void FormSegLocalRGrow::textBox_guard_Leave(System::Object^  sender, System::EventArgs^  e)
{
  TextboxGuardChangedLeave(true);
}



// Enter キーで確定する（フォーカスを次のコントロールへ移し Leave を発生させる）
System::Void FormSegLocalRGrow::TextBox_KeyDown(System::Object^  sender, System::Windows::Forms::KeyEventArgs^  e)
{
  if (e->KeyCode != System::Windows::Forms::Keys::Enter) return;
  e->SuppressKeyPress = true;
  this->SelectNextControl((System::Windows::Forms::Control^)sender, true, true, true, true);
}



System::Void FormSegLocalRGrow::m_btn_loadseeds_Click(
    System::Object^  sender,
    System::EventArgs^  e)
{
  std::string fname;
  if (!ShowOpenFileDlg("seed data (*.txt)|*.txt", fname)) return;

  ModeSegLocalRGrow::GetInst()->LoadSeeds(fname);
  UpdateAllItems();
  FormMain_RedrawMainPanel();
}



System::Void FormSegLocalRGrow::m_btn_saveseeds_Click(
    System::Object^  sender,
    System::EventArgs^  e)
{
  std::string fname;
  if (!ShowSaveFileDlg("seed data (*.txt)|*.txt", fname)) return;

  ModeSegLocalRGrow::GetInst()->SaveSeeds(fname);
}
