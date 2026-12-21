#pragma managed
#include "FormSegStrokeFfd.h"
#include "formutil.h"
#include "FormMain.h"
//#include "CliMessageBox.h"

#pragma unmanaged
#include "ImageCore.h"
#include "mode/ModeSegStrokeFfd.h"
#pragma managed

using namespace System::Runtime::InteropServices;
using namespace RoiPainter4D;



void FormSegStrokeFfd::InitAllItems()
{
  m_textbox_alpha->Text = "1.0";
  m_textbox_beta->Text  = "1.0";
  m_textbox_gamma->Text = "5.0";
  m_radiobtn_stroke->Checked = true;
  m_radiobtn_movement->Checked = true;
  m_numbox_cpsize->Value = 10;
  m_checkbox_showonlyselectedstroke->Checked = false;
}



System::Void FormSegStrokeFfd::m_btn_loadmeshandcage_Click(System::Object^ sender, System::EventArgs^ e)
{
  std::string fpath_mesh;
  std::string fpath_cage;

  if (!ShowOpenFileDlg("mesh obj (*.obj;)|*.obj;", fpath_mesh, "select mesh (メッシュモデルを選択してください)")) return;

  if (!ShowOpenFileDlg("cage obj (*.obj;)|*.obj;", fpath_cage, "select cage (ケージモデルを選択してください)")) return;

  ModeSegStrokeFfd::GetInst()->LoadMeshAndCage(fpath_mesh, fpath_cage);
  FormMain_RedrawMainPanel();
  FormMain::GetInst()->ActivateMainForm();
}



System::Void FormSegStrokeFfd::m_btn_savemeshandcage_Click(System::Object^ sender, System::EventArgs^ e)
{
  std::string fpath_mesh;
  if (!ShowSaveFileDlg("mesh obj (*.obj;)|*.obj;", fpath_mesh, "select mesh (メッシュモデルを選択してください)")) return;

  std::string fpath_cage;
  if (!ShowSaveFileDlg("cage obj (*.obj;)|*.obj;", fpath_cage, "select cage (ケージモデルを選択してください)")) return;

  ModeSegStrokeFfd::GetInst()->SaveMeshAndCage(fpath_mesh, fpath_cage);
  FormMain::GetInst()->ActivateMainForm();
}



System::Void FormSegStrokeFfd::m_btn_loadstate_Click(System::Object^ sender, System::EventArgs^ e)
{
  std::string fpath;

  if (!ShowOpenFileDlg("state (*.txt;)|*.txt;", fpath, "select state (stateファイルを選択してください)")) return;

  ModeSegStrokeFfd::GetInst()->LoadState(fpath);
  FormMain_RedrawMainPanel();
  FormMain::GetInst()->ActivateMainForm();
}



System::Void FormSegStrokeFfd::m_btn_savestate_Click(System::Object^ sender, System::EventArgs^ e)
{
  std::string fpath;

  if (!ShowSaveFileDlg("state (*.txt;)|*.txt;", fpath, "save state")) return;

  ModeSegStrokeFfd::GetInst()->SaveState(fpath);
  FormMain::GetInst()->ActivateMainForm();
}



System::Void FormSegStrokeFfd::m_btn_deform_Click(System::Object^ sender, System::EventArgs^ e)
{
  ModeSegStrokeFfd::GetInst()->Deform();
  FormMain_RedrawMainPanel();
  FormMain::GetInst()->ActivateMainForm();
}



System::Void FormSegStrokeFfd::m_btn_undo_Click(System::Object^ sender, System::EventArgs^ e)
{
  ModeSegStrokeFfd::GetInst()->Undo_LoadSnapShot();
  FormMain_RedrawMainPanel();
  FormMain::GetInst()->ActivateMainForm();
}



System::Void FormSegStrokeFfd::m_btn_copyfromprevframe_Click(System::Object^ sender, System::EventArgs^ e)
{
  ModeSegStrokeFfd::GetInst()->CopyFromPrevFrame();
  FormMain_RedrawMainPanel();
  FormMain::GetInst()->ActivateMainForm();
}



System::Void FormSegStrokeFfd::m_btn_sharestroke_Click(System::Object^ sender, System::EventArgs^ e)
{
  ModeSegStrokeFfd::GetInst()->MakeSelectedStroke_Shared();
  FormMain_RedrawMainPanel();
  FormMain::GetInst()->ActivateMainForm();
}



System::Void FormSegStrokeFfd::m_btn_flipnormal_Click(System::Object^ sender, System::EventArgs^ e)
{
  ModeSegStrokeFfd::GetInst()->FlipSelectedStrokeNormalSide();
  FormMain_RedrawMainPanel();
  FormMain::GetInst()->ActivateMainForm();
}



System::Void FormSegStrokeFfd::m_btn_copycagetoallframes_Click(System::Object^ sender, System::EventArgs^ e)
{
  ModeSegStrokeFfd::GetInst()->CopyCageToAllFrames();
  FormMain_RedrawMainPanel();
  FormMain::GetInst()->ActivateMainForm();
}



System::Void FormSegStrokeFfd::m_btn_finish_segmentation_Click(System::Object^ sender, System::EventArgs^ e)
{
  ModeSegStrokeFfd::GetInst()->FinishSegmentation();
  FormMain_RedrawMainPanel();
}



std::string FormSegStrokeFfd::GetAlpha()
{
  return ToStdString(m_textbox_alpha->Text);
}



std::string FormSegStrokeFfd::GetBeta()
{
  return ToStdString(m_textbox_beta->Text);
}



std::string FormSegStrokeFfd::GetGamma()
{
  return ToStdString(m_textbox_gamma->Text);
}



int FormSegStrokeFfd::GetDeformMode()
{
  if (m_radiobtn_stroke->Checked) return 0;
  if (m_radiobtn_cage->Checked) return 1;
  return -1;
}



int FormSegStrokeFfd::GetMode_TransRotScale()
{
  if (m_radiobtn_movement->Checked) return 0;
  if (m_radiobtn_rotation->Checked) return 1;
  return 2; //m_radiobtn_scaling->Checked;
}



bool FormSegStrokeFfd::GetShowOnlySelectedStroke()
{
  return static_cast<bool>(m_checkbox_showonlyselectedstroke->Checked);
}



void FormSegStrokeFfd::SwitchDeformMode()
{
  if (m_radiobtn_stroke->Checked)
  {
    m_radiobtn_cage->Checked = true;
  }
  else
  {
    m_radiobtn_stroke->Checked = true;
  }
}



void FormSegStrokeFfd::SwitchUiModeNext()
{
  int trs = (GetMode_TransRotScale() + 1) % 3;

  if (trs == 0)
    m_radiobtn_movement->Checked = true;
  else if (trs == 1)
    m_radiobtn_rotation->Checked = true;
  else if (trs == 2)
    m_radiobtn_scaling->Checked = true;
}



void FormSegStrokeFfd::FrameChanged()
{
  ModeSegStrokeFfd::GetInst()->ClearSelectionInfo();
}



System::Void FormSegStrokeFfd::m_radiobtn_stroke_CheckedChanged(System::Object^ sender, System::EventArgs^ e){}
System::Void FormSegStrokeFfd::m_radiobtn_cage_CheckedChanged(System::Object^ sender, System::EventArgs^ e){}
System::Void FormSegStrokeFfd::m_radiobtn_movement_CheckedChanged(System::Object^ sender, System::EventArgs^ e){}
System::Void FormSegStrokeFfd::m_radiobtn_rotation_CheckedChanged(System::Object^ sender, System::EventArgs^ e){}
System::Void FormSegStrokeFfd::m_radiobtn_scaling_CheckedChanged(System::Object^ sender, System::EventArgs^ e){}

System::Void FormSegStrokeFfd::m_checkbox_showonlyselectedstroke_CheckedChanged(System::Object^ sender, System::EventArgs^ e)
{
  FormMain_RedrawMainPanel();
}



System::Void FormSegStrokeFfd::m_numbox_cpsize_ValueChanged(System::Object^ sender, System::EventArgs^ e)
{
  FormMain_RedrawMainPanel();
}



