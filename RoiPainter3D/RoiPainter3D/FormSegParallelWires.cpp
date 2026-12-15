#pragma managed
#include "FormSegParallelWires.h"
#include "formutil.h"
#include "FormMain.h"
#include "FormVisParam.h"

#pragma unmanaged
#include "Mode/ModeSegParallelWires.h"

#pragma managed

using namespace RoiPainter3D;
using namespace System::Runtime::InteropServices;



FormSegParallelWires::FormSegParallelWires(void)
{
  InitializeComponent();
  this->ControlBox = false;
  m_trackbar_cpsize->SetRange(0,100);
  m_trackbar_cpsize->Value = 50;
}



System::Void FormSegParallelWires::m_btn_exportwires_Click(
    System::Object^  sender,
    System::EventArgs^  e)
{
  std::string fname;
  if (!ShowSaveFileDlg("wire data (*.txt)|*.txt", fname)) return;

  ModeSegParallelWires::GetInst()->ExportWireInfo(fname);
  FormMain::GetInst()->redrawMainPanel();
}



System::Void FormSegParallelWires::m_btn_importwires_Click(
    System::Object^  sender,
    System::EventArgs^  e)
{
  std::string fname;
  if (!ShowOpenFileDlg("wire data (*.txt)|*.txt", fname)) return;

  ModeSegParallelWires::GetInst()->ImportWireInfo(fname);
  FormVisParam::GetInst()->PitchUpdated();
  FormMain::GetInst()->redrawMainPanel();
}



System::Void FormSegParallelWires::m_btn_cancel_Click(
    System::Object^  sender,
    System::EventArgs^  e)
{
  ModeSegParallelWires::GetInst()->CancelSegmentation();
  FormMain::GetInst()->redrawMainPanel();
}



System::Void FormSegParallelWires::m_btn_finish_Click(
    System::Object^  sender,
    System::EventArgs^  e)
{
  ModeSegParallelWires::GetInst()->FinishSegmentation();
  FormMain::GetInst()->redrawMainPanel();
}



System::Void FormSegParallelWires::m_radiobtn_planexy_CheckedChanged(
    System::Object^  sender,
    System::EventArgs^  e)
{
  FormMain::GetInst()->redrawMainPanel();
}



System::Void FormSegParallelWires::m_radiobtn_planeyz_CheckedChanged(
    System::Object^  sender,
    System::EventArgs^  e)
{
  FormMain::GetInst()->redrawMainPanel();
}



System::Void FormSegParallelWires::m_radiobtn_planezx_CheckedChanged(
    System::Object^  sender,
    System::EventArgs^  e)
{
  FormMain::GetInst()->redrawMainPanel();
}



System::Void FormSegParallelWires::m_checkbox_showwires_CheckedChanged(
    System::Object^  sender,
    System::EventArgs^  e)
{
  FormMain::GetInst()->redrawMainPanel();
}



System::Void FormSegParallelWires::m_trackbar_cpsize_Scroll(
    System::Object^  sender,
    System::EventArgs^  e)
{
  float rate = m_trackbar_cpsize->Value / 100.0f;
  ModeSegParallelWires::GetInst()->SetControlPointSize(rate);
  FormMain::GetInst()->redrawMainPanel();
}






