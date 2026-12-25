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

  trackBar_minV  ->Show();
  trackBar_maxV  ->Show();
  trackBar_radius->Show();
  textBox_minV   ->Show();
  textBox_maxV   ->Show();
  textBox_radius ->Show();

  const LocalRGrowSeed& s = seeds[active_id];
  const int min_v = s.GetMinV();
  const int max_v = s.GetMaxV();
  const int radius = (int)(s.GetRadius() * SPIN_VALUE_RATE);
  trackBar_minV  ->Value = Crop(trackBar_minV->Minimum, trackBar_minV->Maximum, min_v);
  trackBar_maxV  ->Value = Crop(trackBar_maxV->Minimum, trackBar_maxV->Maximum, max_v);
  trackBar_radius->Value = Crop(trackBar_radius->Minimum, trackBar_radius->Maximum, radius);

  textBox_minV  ->Text = trackBar_minV->Value.ToString();
  textBox_maxV  ->Text = trackBar_maxV->Value.ToString();
  textBox_radius->Text = (trackBar_radius->Value / SPIN_VALUE_RATE).ToString();
}



void FormSegLocalRGrow::UpdateList()
{
  m_b_list_updating = true;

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
  m_b_list_updating = false;
}



void FormSegLocalRGrow::UpdateAllItems()
{
  UpdateList();
  UpdateSliders();
}



System::Void FormSegLocalRGrow::maskList_SelectionChanged( System::Object^  sender, System::EventArgs^  e)
{
  //maskList->Rows->Clear(); のタイミングで呼ばれてしまうので、その際は何もしない
  if (m_b_list_updating) return;
  if (maskList->CurrentCell == nullptr) return;

  ModeSegLocalRGrow::GetInst()->SetActiveSeedIdx(maskList->CurrentCell->RowIndex);
  UpdateSliders();
  FormMain_RedrawMainPanel();
}



void FormSegLocalRGrow::InitAllItems(float maxRadius, short minV, short maxV)
{
  trackBar_radius->SetRange( (int)( 0.1 * SPIN_VALUE_RATE), (int)( maxRadius * SPIN_VALUE_RATE ));
  trackBar_radius->Value   = (int)( 0.1f * maxRadius * SPIN_VALUE_RATE );
  trackBar_minV->SetRange(minV, maxV);
  trackBar_minV->Value = minV;
  trackBar_maxV->SetRange(minV, maxV);
  trackBar_maxV->Value = maxV;
  trackBar_guard->Value = 0;
  textBox_guard->Text = "0";
  UpdateAllItems();
}



System::Void FormSegLocalRGrow::btn_run_currframe_Click(System::Object^  sender, System::EventArgs^  e)
{
  ModeSegLocalRGrow::GetInst()->RunLocalRegionGrow_OneFrame(FormVisParam_getframeI());
  FormMain_RedrawMainPanel();
}



System::Void FormSegLocalRGrow::btn_run_allframe_Click( System::Object^  sender, System::EventArgs^  e)
{
  ModeSegLocalRGrow::GetInst()->RunLocalRegionGrow_AllFrame();
  FormMain_RedrawMainPanel();
}



System::Void FormSegLocalRGrow::btn_cancel_Click(System::Object^  sender, System::EventArgs^  e)
{
  ModeSegLocalRGrow::GetInst()->CancelSegmentation();
  FormMain_RedrawMainPanel();
}



System::Void FormSegLocalRGrow::btn_finish_Click( System::Object^  sender, System::EventArgs^  e)
{
  ModeSegLocalRGrow::GetInst()->FinishSegmentation();
  FormMain_RedrawMainPanel();
}



System::Void FormSegLocalRGrow::trackBar_minV_Scroll( System::Object^  sender, System::EventArgs^  e)
{
  const int val = trackBar_minV->Value;
  textBox_minV->Text = val.ToString();
  ModeSegLocalRGrow::GetInst()->SetActiveSeedMinV((short)val);
}

System::Void FormSegLocalRGrow::textBox_minV_TextChanged(System::Object^ sender, System::EventArgs^ e)
{
  const int x = SyncTrackbarToTextbox(textBox_minV, trackBar_minV, false);
  ModeSegLocalRGrow::GetInst()->SetActiveSeedMinV((short)x);
}

System::Void FormSegLocalRGrow::textBox_minV_Leave(System::Object^ sender, System::EventArgs^ e)
{
  const int x = SyncTrackbarToTextbox(textBox_minV, trackBar_minV, true);
  ModeSegLocalRGrow::GetInst()->SetActiveSeedMinV((short)x);
}



System::Void FormSegLocalRGrow::trackBar_maxV_Scroll(System::Object^  sender, System::EventArgs^  e)
{
  const int val = trackBar_maxV->Value;
  textBox_maxV->Text = val.ToString();
  ModeSegLocalRGrow::GetInst()->SetActiveSeedMaxV((short)val);
}

System::Void FormSegLocalRGrow::textBox_maxV_TextChanged(System::Object^ sender, System::EventArgs^ e)
{
  const int x = SyncTrackbarToTextbox(textBox_maxV, trackBar_maxV, false);
  ModeSegLocalRGrow::GetInst()->SetActiveSeedMaxV((short)x);
}

System::Void FormSegLocalRGrow::textBox_maxV_Leave(System::Object^ sender, System::EventArgs^ e)
{
  const int x = SyncTrackbarToTextbox(textBox_maxV, trackBar_maxV, true);
  ModeSegLocalRGrow::GetInst()->SetActiveSeedMaxV((short)x);
}



System::Void FormSegLocalRGrow::trackBar_radius_Scroll(System::Object^  sender, System::EventArgs^  e)
{
  const float val = trackBar_radius->Value / SPIN_VALUE_RATE;
  textBox_radius->Text = val.ToString();
  ModeSegLocalRGrow::GetInst()->SetActiveSeedRadius(val);
  FormMain_RedrawMainPanel();
}

System::Void FormSegLocalRGrow::textBox_radius_TextChanged(System::Object^  sender, System::EventArgs^  e)
{
  const float x = SyncTrackbarToTextbox(textBox_radius, trackBar_radius, SPIN_VALUE_RATE, false);
  ModeSegLocalRGrow::GetInst()->SetActiveSeedRadius(x);
  FormMain_RedrawMainPanel();
}

System::Void FormSegLocalRGrow::textBox_radius_Leave(System::Object^  sender, System::EventArgs^  e)
{
  const float x = SyncTrackbarToTextbox(textBox_radius, trackBar_radius, SPIN_VALUE_RATE, true);
  ModeSegLocalRGrow::GetInst()->SetActiveSeedRadius(x);
  FormMain_RedrawMainPanel();
}



System::Void FormSegLocalRGrow::trackBar_guard_Scroll(System::Object^  sender, System::EventArgs^  e)
{
  textBox_guard->Text = trackBar_guard->Value.ToString();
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
