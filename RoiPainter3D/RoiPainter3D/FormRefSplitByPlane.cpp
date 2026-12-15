#pragma managed
#include "FormRefSplitByPlane.h"
#include "formutil.h"

#pragma unmanaged
#include "mode/ModeRefSplitByPlane.h"
#pragma managed

using namespace RoiPainter3D;
using namespace System::Runtime::InteropServices;



System::Void FormRefSplitByPlane::btn_cancel_Click(System::Object^ sender, System::EventArgs^ e)
{
  ModeRefSplitByPlane::GetInst()->cancelSegmentation();
}



System::Void FormRefSplitByPlane::btn_finish_Click(System::Object^ sender, System::EventArgs^ e)
{
  ModeRefSplitByPlane::GetInst()->finishSegmentation();
}



System::Void FormRefSplitByPlane::btn_gen_plane_Click(System::Object^ sender, System::EventArgs^ e)
{
  ModeRefSplitByPlane::GetInst()->GeneratePlaneFromPoints();
}



System::Void FormRefSplitByPlane::btn_split_by_plane_Click(System::Object^ sender, System::EventArgs^ e)
{
  ModeRefSplitByPlane::GetInst()->SplitVolumeByPlane();
}



System::Void FormRefSplitByPlane::btn_perform_analysis_Click(System::Object^ sender, System::EventArgs^ e)
{
  std::string fname;
  if (!ShowSaveFileDlg("image file name (*)|*", fname)) return;

  ModeRefSplitByPlane::GetInst()->AnalysisWithCurrentPlane(fname);
}



System::Void FormRefSplitByPlane::btn_flip_plane_Click(System::Object^ sender, System::EventArgs^ e)
{
  ModeRefSplitByPlane::GetInst()->FlipPlaneNormal();
}




