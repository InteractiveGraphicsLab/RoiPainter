#pragma managed
#include "FormVisMask.h"
#include "FormMain.h"
#include "FormVisParam.h"
#include "FormSelectMskId.h"
#include "formutil.h"

#pragma unmanaged
#include "ImageCore.h"
#include <iostream>
#include <string>
#include <vector>
#pragma managed

using namespace RoiPainter4D;
using namespace System::Runtime::InteropServices;



void FormVisMask::updateList()
{
  m_bListUpdating = true;

  const auto &maskData       = ImageCore::GetInst()->GetMaskData();
  const int  &maskSelectedId = ImageCore::GetInst()->GetSelectMaskIdx();

  //初期化
  maskList->Rows->Clear();
  for (int i = 0; i < maskData.size(); ++i) maskList->Rows->Add();

  //このタイミングでhighlightをoffに
  maskList->CurrentCell = nullptr;

  //cell colors
  for (int i = 0; i < maskData.size(); ++i)
  {
    std::string regionName = std::to_string(i);
    regionName.append(" : " + maskData[i].m_name);

    maskList[0, i]->Value = gcnew String(regionName.c_str());
    maskList[0, i]->Style->BackColor = Color::FromArgb(255, 255, 255);
    maskList[1, i]->Style->BackColor = Color::FromArgb(maskData[i].m_color[0], maskData[i].m_color[1], maskData[i].m_color[2]);

    if (i == maskSelectedId)
    {
      checkbox_lock->CheckState = maskData[i].m_b_locked ? CheckState::Checked : CheckState::Unchecked;
      trackbar_alpha->Value = (int)(100 * maskData[i].m_alpha);
    }
  }

  this->Update();
  this->Invalidate();

  if (0 <= maskSelectedId) maskList->CurrentCell = maskList[0, maskSelectedId];
  this->Update();
  this->Invalidate();

  m_bListUpdating = false;
}



System::Void FormVisMask::maskList_SelectionChanged(System::Object^  sender, System::EventArgs^  e)
{
  //FormVisMask::updateList の maskList->Rows->Clear(); のタイミングで呼ばれてしまうので、その際は何もしない
  if (m_bListUpdating) return;

  std::cout << "selection changed " << maskList->CurrentCell->RowIndex << " " << maskList->CurrentCell->ColumnIndex << "\n";
  ImageCore::GetInst()->SetSelectMaskId( maskList->CurrentCell->RowIndex );
  updateList();
}



System::Void FormVisMask::btnColorPallet_Click(System::Object^  sender, System::EventArgs^  e)
{
  if (colorDialog1->ShowDialog() != System::Windows::Forms::DialogResult::OK) return;
  ImageCore::GetInst()->SelectedMsk_SetColor( EVec3i(colorDialog1->Color.R, colorDialog1->Color.G, colorDialog1->Color.B) );
  updateList();
  FormMain_RedrawMainPanel();
}



System::Void FormVisMask::checkbox_lock_CheckedChanged(System::Object^  sender, System::EventArgs^  e)
{
  ImageCore::GetInst()->SelectedMsk_SetLocked( checkbox_lock->CheckState == CheckState::Checked ? true : false );
  FormMain_RedrawMainPanel();
}



System::Void FormVisMask::trackbar_alpha_Scroll(System::Object^  sender, System::EventArgs^  e)
{
  ImageCore::GetInst()->SelectedMsk_SetAlpha( trackbar_alpha->Value / (float)100.0 );
  FormMain_RedrawMainPanel();
}



static void updateImageCoreVisVolumes()
{
  //4D volume (cpu) --> vis volume (gpu)
  const int fi = FormVisParam_getframeI();
  const int winLvMin = FormVisParam_getWinLvMin();
  const int winLvMax = FormVisParam_getWinLvMax();
  ImageCore::GetInst()->UpdateVisVolume(winLvMin, winLvMax, fi);
}



// 背景（mask0）が選ばれていたら、処理してよいか確認する
static bool ConfirmIfMask0Selected()
{
  if (ImageCore::GetInst()->GetSelectMaskIdx() != 0) return true;
  return ShowMsgDlg_YesNo("mask0番にこの処理を行ないますか？", "message");
}



System::Void FormVisMask::btnDelete_Click(System::Object^  sender, System::EventArgs^  e)
{
  if (ShowMsgDlg_YesNo("Do you want to DELETE the selected mask?", "caution") == false) return;
  ImageCore::GetInst()->SelectedMsk_delete();
  updateList();

  updateImageCoreVisVolumes();
  FormMain_RedrawMainPanel();
}



System::Void FormVisMask::btnMergeTo_Click(System::Object^  sender, System::EventArgs^  e)
{
  FormSelectMskId ^modal = gcnew FormSelectMskId();
  if (modal->ShowDialog() == System::Windows::Forms::DialogResult::Cancel) return;

  int trgtId = modal->getTrgtID();
  modal->Close();

  ImageCore::GetInst()->SelectedMsk_marge(trgtId);
  updateList();

  updateImageCoreVisVolumes();
  FormMain_RedrawMainPanel();
}



System::Void FormVisMask::btnThisErode_Click(System::Object^  sender, System::EventArgs^  e) {
  if (!ConfirmIfMask0Selected()) return;
  ImageCore::GetInst()->SelectedMsk_erodeOne(FormVisParam_getframeI());

  updateImageCoreVisVolumes();
  FormMain_RedrawMainPanel();
}



System::Void FormVisMask::btnThisDilate_Click(System::Object^  sender, System::EventArgs^  e) {
  if (!ConfirmIfMask0Selected()) return;
  ImageCore::GetInst()->SelectedMsk_dilateOne(FormVisParam_getframeI());

  updateImageCoreVisVolumes();
  FormMain_RedrawMainPanel();
}



System::Void FormVisMask::btnThisFill_Click(System::Object^  sender, System::EventArgs^  e) {
  if (!ConfirmIfMask0Selected()) return;
  ImageCore::GetInst()->SelectedMsk_fillHoleOne(FormVisParam_getframeI());

  updateImageCoreVisVolumes();
  FormMain_RedrawMainPanel();
}



System::Void FormVisMask::btnThisExpObj_Click(System::Object^  sender, System::EventArgs^  e) {
  std::string fname;
  if (!ShowSaveFileDlg("surface data (*.obj)|*.obj||", fname)) return;

  ImageCore::GetInst()->SelectedMsk_expObjOne(fname, FormVisParam_getframeI());
}



System::Void FormVisMask::btnThisImpObj_Click(System::Object^ sender, System::EventArgs^ e) {
  std::string fname;

  if (!ShowOpenFileDlg("mesh obj (*.obj;)|*.obj;", fname, "select mesh (メッシュモデルを選択してください)")) return;

  const int frame_idx = FormVisParam_getframeI();
  ImageCore::GetInst()->importObjOne(fname, frame_idx);
  updateImageCoreVisVolumes();
  FormVisMask_updateList();
  FormMain_RedrawMainPanel();
}



System::Void FormVisMask::btnAllErode_Click(System::Object^  sender, System::EventArgs^  e) {
  if (!ConfirmIfMask0Selected()) return;
  ImageCore::GetInst()->SelectedMsk_erodeAll();

  updateImageCoreVisVolumes();
  FormMain_RedrawMainPanel();
}



System::Void FormVisMask::btnAllDilate_Click(System::Object^  sender, System::EventArgs^  e) {
  if (!ConfirmIfMask0Selected()) return;
  ImageCore::GetInst()->SelectedMsk_dilateAll();

  updateImageCoreVisVolumes();
  FormMain_RedrawMainPanel();
}



System::Void FormVisMask::btnAllFill_Click(System::Object^  sender, System::EventArgs^  e) {
  if (!ConfirmIfMask0Selected()) return;
  ImageCore::GetInst()->SelectedMsk_fillHoleAll();

  updateImageCoreVisVolumes();
  FormMain_RedrawMainPanel();
}



System::Void FormVisMask::btnAllExpObj_Click(System::Object^  sender, System::EventArgs^  e) {
  std::string fname;
  if (!ShowSaveFileDlg("surface data (*.obj)|*.obj||", fname)) return;

  ImageCore::GetInst()->SelectedMsk_expObjAll(fname);
}



System::Void FormVisMask::btnAllImpObj_Click(System::Object^ sender, System::EventArgs^ e) {
  std::vector<std::string> fNames;
  if (!ShowOpenFileDlgMulti("mesh obj (*.obj;)|*.obj;", fNames, "select mesh (メッシュモデルを選択してください)")) return;

  ImageCore::GetInst()->importObjAll(fNames);
  updateImageCoreVisVolumes();
  FormVisMask_updateList();
  FormMain_RedrawMainPanel();
}
