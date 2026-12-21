#pragma managed
#include "FormSegPixPaint.h"
#include "FormMain.h"
#pragma unmanaged
#include "./Mode/ModeSegPixPaint.h"
#pragma managed

using namespace RoiPainter4D;



System::Void FormSegPixPaint::okButton_Click(System::Object^  sender, System::EventArgs^  e)
{
  ModeSegPixPaint::GetInst()->FinishSegmentation();
  FormMain_RedrawMainPanel();
}



System::Void FormSegPixPaint::cancelButton_Click(System::Object^  sender, System::EventArgs^  e)
{
  ModeSegPixPaint::GetInst()->CancelSegmentation();
  FormMain_RedrawMainPanel();
}

