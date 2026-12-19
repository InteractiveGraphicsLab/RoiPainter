#pragma managed
#include "FormSegLocalRGrow.h"
#include "formutil.h"
#include "FormMain.h"

#pragma unmanaged
#include "./mode/ModeSegLocalRGrow.h"

#pragma managed

using namespace RoiPainter3D;
using namespace System::Runtime::InteropServices;



static float SPIN_VALUE_RATE = 10.0f;

void FormSegLocalRGrow::UpdateSliders()
{
  const int &activeSeedId = ModeSegLocalRGrow::GetInst()->m_activeseed_idx;
  const std::vector<LRGSeed> &seeds = ModeSegLocalRGrow::GetInst()->m_seeds;

  //items
  if( activeSeedId < 0 ||  seeds.size() <= activeSeedId)
  {
    trackBar_minV  ->Hide();
    trackBar_maxV  ->Hide();
    trackBar_radius->Hide();
    textBox_minV   ->Hide();
    textBox_maxV   ->Hide();
    textBox_radius ->Hide();
  }
  else
  {
    const LRGSeed& s = seeds[activeSeedId];

    trackBar_minV  ->Show();
    trackBar_maxV  ->Show();
    trackBar_radius->Show();
    textBox_minV   ->Show();
    textBox_maxV   ->Show();
    textBox_radius ->Show();

    trackBar_minV->Value =  s.m_min_v;
    textBox_minV ->Text  = (s.m_min_v).ToString();
    trackBar_maxV->Value =  s.m_max_v;
    textBox_maxV ->Text  = (s.m_max_v).ToString();
    trackBar_radius->Value = (int) (s.m_radius * SPIN_VALUE_RATE);
    textBox_radius->Text = (s.m_radius).ToString();
  }
}



void FormSegLocalRGrow::UpdateList()
{
  m_bListUpdating = true;

  const int &activeSeedId = ModeSegLocalRGrow::GetInst()->m_activeseed_idx;
  const std::vector<LRGSeed> &seeds = ModeSegLocalRGrow::GetInst()->m_seeds;

  //初期化
  maskList->Rows->Clear();
  for (int i = 0; i < seeds.size(); ++i) maskList->Rows->Add();

  //このタイミングでhighlightをoffに
  maskList->CurrentCell = nullptr;

  // set all cells
  for (int i = 0; i < seeds.size(); ++i)
  {
    std::string seedName = std::string("sd_") + std::to_string(i);
    maskList[0, i]->Value = gcnew String(seedName.c_str());
    maskList[0, i]->Style->BackColor = Color::FromArgb(255, 255, 255);

    if( seeds[i].m_flg_fore ){
      maskList[1, i]->Value = gcnew String("Fore");
      maskList[1, i]->Style->BackColor = Color::FromArgb( 255,0,0 );
    }
    else {
      maskList[1, i]->Value = gcnew String("Back");
      maskList[1, i]->Style->BackColor = Color::FromArgb( 0,0,255 );
    }

    //if (i == activeSeedId) checkbox_lock->CheckState = maskData[i].lock ? CheckState::Checked : CheckState::Unchecked;
  }

  this->Update();
  this->Invalidate();

  //set selection
  if (0 <= activeSeedId && activeSeedId < seeds.size()){
    maskList->CurrentCell = maskList[0, activeSeedId];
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

  std::cout << "selection changed "
            << maskList->CurrentCell->RowIndex << " "
            << maskList->CurrentCell->ColumnIndex << "\n";
  ModeSegLocalRGrow::GetInst()->m_activeseed_idx = maskList->CurrentCell->RowIndex;

  UpdateSliders();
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



System::Void FormSegLocalRGrow::btn_runLocalRGrow_Click(
    System::Object^  sender,
    System::EventArgs^  e)
{
  ModeSegLocalRGrow::GetInst()->RunLocalRegionGrow();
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



System::Void FormSegLocalRGrow::button_addforeseed_Click(
    System::Object^  sender,
    System::EventArgs^  e)
{
  ModeSegLocalRGrow::GetInst()->AddNewSeed(true);
  FormSegLocalRGrow_updateAllItems();
  FormMain_RedrawMainPanel();
}



System::Void FormSegLocalRGrow::button_addbackseed_Click(
    System::Object^  sender,
    System::EventArgs^  e)
{
  ModeSegLocalRGrow::GetInst()->AddNewSeed(false);
  FormSegLocalRGrow_updateAllItems();
  FormMain_RedrawMainPanel();
}



System::Void FormSegLocalRGrow::trackBar_minV_Scroll(
    System::Object^  sender,
    System::EventArgs^  e)
{
  m_item_updating = true;

  int val = trackBar_minV->Value;
  textBox_minV->Text = val.ToString();

  int  activeSeedId      = ModeSegLocalRGrow::GetInst()->m_activeseed_idx;
  std::vector<LRGSeed> &seeds = ModeSegLocalRGrow::GetInst()->m_seeds;

  if( 0 <= activeSeedId && activeSeedId < seeds.size())
    seeds[activeSeedId].m_min_v = val;

  m_item_updating = false;
}



System::Void FormSegLocalRGrow::trackBar_maxV_Scroll(
    System::Object^  sender,
    System::EventArgs^  e)
{
  m_item_updating = true;
  int val = trackBar_maxV->Value;
  textBox_maxV->Text = val.ToString();

  int &activeSeedId      = ModeSegLocalRGrow::GetInst()->m_activeseed_idx;
  std::vector<LRGSeed> &seeds = ModeSegLocalRGrow::GetInst()->m_seeds;

  if( 0 <= activeSeedId && activeSeedId < seeds.size())
    seeds[activeSeedId].m_max_v = val;
  m_item_updating = false;
}



System::Void FormSegLocalRGrow::trackBar_radius_Scroll(
    System::Object^  sender,
    System::EventArgs^  e)
{
  m_item_updating = true;
  float val = trackBar_radius->Value / SPIN_VALUE_RATE;
  textBox_radius->Text = val.ToString();

  int &activeSeedId      = ModeSegLocalRGrow::GetInst()->m_activeseed_idx;
  std::vector<LRGSeed> &seeds = ModeSegLocalRGrow::GetInst()->m_seeds;

  if( 0 <= activeSeedId && activeSeedId < seeds.size())
    seeds[activeSeedId].m_radius = val;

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

  int  active_id         = ModeSegLocalRGrow::GetInst()->m_activeseed_idx;
  std::vector<LRGSeed> &seeds = ModeSegLocalRGrow::GetInst()->m_seeds;
  if( 0 <= active_id && active_id < seeds.size()) seeds[active_id].m_min_v = x;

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

  int  active_id         = ModeSegLocalRGrow::GetInst()->m_activeseed_idx;
  std::vector<LRGSeed> &seeds = ModeSegLocalRGrow::GetInst()->m_seeds;
  if( 0 <= active_id && active_id < seeds.size()) seeds[active_id].m_max_v = x;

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

  int  active_id         = ModeSegLocalRGrow::GetInst()->m_activeseed_idx;
  std::vector<LRGSeed> &seeds = ModeSegLocalRGrow::GetInst()->m_seeds;
  if( 0 <= active_id && active_id < seeds.size()) seeds[active_id].m_radius = x;
  FormMain_RedrawMainPanel(true);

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

  ModeSegLocalRGrow::GetInst()->ImportSeedInfo(fname);
}



System::Void FormSegLocalRGrow::m_btn_saveseeds_Click(
    System::Object^  sender,
    System::EventArgs^  e)
{
  std::string fname;
  if (!ShowSaveFileDlg("seed data (*.txt)|*.txt", fname)) return;

  ModeSegLocalRGrow::GetInst()->ExportSeedInfo(fname);
}
