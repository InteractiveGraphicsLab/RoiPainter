#pragma managed
#include "FormRefStrokeTrim.h"
#include "FormMain.h"

#pragma unmanaged
#include "./Mode/ModeRefStrokeTrim.h"
#pragma managed

using namespace RoiPainter4D;



System::Void FormRefStrokeTrim::btn_ok_Click(System::Object^  sender, System::EventArgs^  e)
{
  ModeRefStrokeTrim::GetInst()->FinishSegmentation();
  FormMain_RedrawMainPanel();
}



System::Void FormRefStrokeTrim::btn_cancel_Click(System::Object^  sender, System::EventArgs^  e)
{
  ModeRefStrokeTrim::GetInst()->CancelSegmentation();
  FormMain_RedrawMainPanel();
}