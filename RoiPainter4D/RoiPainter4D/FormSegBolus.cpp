#pragma managed
#include "FormSegBolus.h"
#include "formutil.h"
#include "FormMain.h"

#pragma unmanaged
#include "./Mode/ModeSegBolus.h"
#include "OglForCLI.h"
#include <string>
#include <vector>
#pragma managed

#include <msclr/marshal.h>
#include <msclr/marshal_cppstd.h>

using namespace System;
using namespace msclr::interop;



namespace RoiPainter4D
{
static const float TRACKBAR_RATIO = 10.0f;

FormSegBolus::FormSegBolus(void)
{
  InitializeComponent();
}



FormSegBolus::~FormSegBolus()
{
  if (components)
  {
    delete components;
  }
}



bool  FormSegBolus::IsDrawOBB()
{
  return m_check_drawobbs->Checked;
}



bool  FormSegBolus::IsNormalVolRend()
{
  return m_check_normalvolrend->Checked;
}



float FormSegBolus::GetCylinderAlpha()
{
  return m_trackbar_cylinder_trans->Value / (float)m_trackbar_cylinder_trans->Maximum;
}



int   FormSegBolus::GetLockAreaBand()
{
  return m_trackbar_lockareaband->Value;
}



void FormSegBolus::InitAllItems(int volmin, int volmax, float radmin, float radmax)
{
  std::cout << "INIT ALL ITEMS!!!";
  this->ControlBox  = false;
  this->MaximizeBox = false;

  //checkboxes
  m_check_drawobbs      ->Checked = true;
  m_check_normalvolrend ->Checked = false;

  //trackbars threshold
  m_trackbar_minthresh->SetRange(volmin,volmax) ;
  m_trackbar_maxthresh->SetRange(volmin,volmax) ;
  m_trackbar_minthresh->Value = volmin;
  m_trackbar_maxthresh->Value = volmax;
  m_textbox_maxthresh->Text   = m_trackbar_maxthresh->Value.ToString();
  m_textbox_minthresh->Text   = m_trackbar_minthresh->Value.ToString();

  //trackbar lock area thickness
  m_trackbar_lockareaband->SetRange(0, 10);
  m_trackbar_lockareaband->Value = 1;
  m_textbox_lockareaband->Text = gcnew String(std::to_string(m_trackbar_lockareaband->Value).c_str());

  //cylinder trackbar
  m_trackbar_cylinder_radius1   ->SetRange( int(radmin*TRACKBAR_RATIO ), (int)(radmax * TRACKBAR_RATIO ) );
  m_trackbar_cylinder_radius2   ->SetRange( int(radmin*TRACKBAR_RATIO ), (int)(radmax * TRACKBAR_RATIO ) );
  m_trackbar_cylinder_twistangle->SetRange( 0, 360 );
  m_trackbar_cylinder_trans     ->SetRange( 0, 10  );
  m_trackbar_cylinder_radius1->Value = int( radmin*TRACKBAR_RATIO);
  m_trackbar_cylinder_radius2->Value = int( radmin*TRACKBAR_RATIO);
  m_trackbar_cylinder_twistangle->Value = 0;
  m_trackbar_cylinder_trans->Value      = 3;
}



void FormSegBolus::SetItemsForCylinderProperty(bool is_active, float radius1, float radius2, float twist_angle)
{
  try { m_trackbar_cylinder_radius1->Value = (int)( (int)(radius1 * TRACKBAR_RATIO) ); }
  catch (const System::ArgumentOutOfRangeException^){}
  try { m_trackbar_cylinder_radius2->Value = (int)( (int)(radius2 * TRACKBAR_RATIO) ); }
  catch (const System::ArgumentOutOfRangeException^) {}
  try { m_trackbar_cylinder_twistangle->Value = (int)(360 * twist_angle / M_PI); }
  catch (const System::ArgumentOutOfRangeException^) {}

  if ( is_active ){
    m_trackbar_cylinder_radius1->Show();
    m_trackbar_cylinder_radius2->Show();
    m_trackbar_cylinder_twistangle->Show();
  } else {
    m_trackbar_cylinder_radius1->Hide();
    m_trackbar_cylinder_radius2->Hide();
    m_trackbar_cylinder_twistangle->Hide();
  }
  m_trackbar_cylinder_trans->Show();
}



//////////////イベントハンドラ/////////////////////
System::Void FormSegBolus::m_btn_thresholding_allframe_Clicked(
    System::Object^  sender,
    System::EventArgs^  e)
{
  ModeSegBolus::GetInst()->RunThresholdingInCylinderAllFrame( m_trackbar_minthresh->Value, m_trackbar_maxthresh->Value);
  FormMain_RedrawMainPanel();
}



System::Void FormSegBolus::m_btn_thresholding_currframe_Clicked(
    System::Object^  sender,
    System::EventArgs^  e)
{
  ModeSegBolus::GetInst()->RunThresholdingInCylinderOneFrame( m_trackbar_minthresh->Value, m_trackbar_maxthresh->Value);
  FormMain_RedrawMainPanel();
}



System::Void FormSegBolus::m_btn_regiongrow_allframe_Clicked(
    System::Object^  sender,
    System::EventArgs^  e)
{
  ModeSegBolus::GetInst()->RunRegionGrowingInCylinderAllFrame( m_trackbar_minthresh->Value, m_trackbar_maxthresh->Value);
  FormMain_RedrawMainPanel();
}



System::Void FormSegBolus::m_btn_regiongrow_currframe_Clicked(
    System::Object^  sender,
    System::EventArgs^  e)
{
  ModeSegBolus::GetInst()->RunRegionGrowingInCylinderOneFrame( m_trackbar_minthresh->Value, m_trackbar_maxthresh->Value);
  FormMain_RedrawMainPanel();
}



System::Void FormSegBolus::m_btn_regiongrow4d_Clicked(
    System::Object^  sender,
    System::EventArgs^  e)
{
  ModeSegBolus::GetInst()->RunRegionGrowingInCylinder4D(m_trackbar_minthresh->Value, m_trackbar_maxthresh->Value);
  FormMain_RedrawMainPanel();
}



System::Void FormSegBolus::m_btn_erode_currframe_Clicked(
    System::Object^  sender,
    System::EventArgs^  e)
{
  ModeSegBolus::GetInst()->RunErosionOneFrame();
  FormMain_RedrawMainPanel();
}



System::Void FormSegBolus::m_btn_dilate_currframe_Clicked(
    System::Object^  sender,
    System::EventArgs^  e)
{
  ModeSegBolus::GetInst()->RunDilationOneFrame();
  FormMain_RedrawMainPanel();
}



System::Void FormSegBolus::m_btn_erode_allframe_Clicked(
    System::Object^  sender,
    System::EventArgs^  e)
{
  ModeSegBolus::GetInst()->RunErosionAllFrame();
  FormMain_RedrawMainPanel();
}



System::Void FormSegBolus::m_btn_dilate_allframe_Clicked(
    System::Object^  sender,
    System::EventArgs^  e)
{
  ModeSegBolus::GetInst()->RunDilationAllFrame();
  FormMain_RedrawMainPanel();
}



System::Void FormSegBolus::m_btn_createnewcylinder_Clicked(
    System::Object^  sender,
    System::EventArgs^  e)
{
  const OglForCLI* ogl = FormMain_GetOgl();
  ModeSegBolus::GetInst()->AddNewCylinder(ogl->GetCamPos(), 
                                          ogl->GetCamCenter(), 
                                          ogl->GetCamUp());
  FormMain_RedrawMainPanel();
}



System::Void FormSegBolus::m_btn_loadcylinder_fit_Clicked(
    System::Object^  sender,
    System::EventArgs^  e)
{
  std::string fname;
  if (!ShowOpenFileDlg("cylinder info files(*.txt;)|*.txt;", fname)) return;
  ModeSegBolus::GetInst()->LoadCylinderInfoFromTextFile(fname, true);
  FormMain_RedrawMainPanel();
}



System::Void FormSegBolus::m_btn_loadcylinder_Clicked(
    System::Object^  sender,
    System::EventArgs^  e)
{
  std::string fname;
  if (!ShowOpenFileDlg("cylinder info files(*.txt;)|*.txt;", fname)) return;
  ModeSegBolus::GetInst()->LoadCylinderInfoFromTextFile(fname, false);
  FormMain_RedrawMainPanel();
}



System::Void FormSegBolus::m_btn_savecylinder_Clicked(
    System::Object^  sender,
    System::EventArgs^  e)
{
  std::string fname;
  if (!ShowSaveFileDlg("cylinder info files(*.txt;)|*.txt;", fname)) return;
  ModeSegBolus::GetInst()->SaveCylinderInfoAsTextFile(fname);
}



System::Void FormSegBolus::m_btn_cancel_Clicked(
    System::Object^  sender,
    System::EventArgs^  e)
{
  ModeSegBolus::GetInst()->CancelSegmentation();
  FormMain_RedrawMainPanel();
}



System::Void FormSegBolus::m_btn_finish_Clicked(
    System::Object^  sender,
    System::EventArgs^  e)
{
  m_btn_savecylinder_Clicked(sender, e);
  ModeSegBolus::GetInst()->FinishSegmentation();
  FormMain_RedrawMainPanel();
}



System::Void FormSegBolus::m_trackbar_cylinder_radius1_Scroll(
    System::Object^  sender,
    System::EventArgs^  e)
{
  ModeSegBolus::GetInst()->SetRadius1( m_trackbar_cylinder_radius1->Value / (float)TRACKBAR_RATIO);
  FormMain_RedrawMainPanel();
}



System::Void FormSegBolus::m_trackbar_cylinder_radius2_Scroll(
    System::Object^  sender,
    System::EventArgs^  e)
{
  ModeSegBolus::GetInst()->SetRadius2( m_trackbar_cylinder_radius2->Value / (float)TRACKBAR_RATIO);
  FormMain_RedrawMainPanel();
}



System::Void FormSegBolus::m_trackbar_cylinder_twistangle_Scroll(
    System::Object^  sender,
    System::EventArgs^  e)
{
  ModeSegBolus::GetInst()->SetTwistAngle( (float)( M_PI * m_trackbar_cylinder_twistangle->Value / 360 ) );
  FormMain_RedrawMainPanel();
}



System::Void FormSegBolus::m_trackbar_cylinder_trans_Scroll(
    System::Object^  sender,
    System::EventArgs^  e)
{
  float transparency = (float)(m_trackbar_cylinder_trans->Value) / m_trackbar_cylinder_trans->Maximum;
  FormMain_RedrawMainPanel();
}



void FormSegBolus::TextboxMinThreshChangedLeave(bool b_Leave)
{
  int x;
  if (Int32::TryParse(m_textbox_minthresh->Text, x))
  {
    x = Crop(m_trackbar_minthresh->Minimum, m_trackbar_minthresh->Maximum, x);
  }
  else
  {
    x = m_trackbar_minthresh->Value;
  }
  m_trackbar_minthresh->Value = x;
  if (b_Leave) m_textbox_minthresh->Text = x.ToString();
}



System::Void FormSegBolus::m_textbox_minthresh_TextChanged(System::Object^  sender, System::EventArgs^  e)
{
  TextboxMinThreshChangedLeave(false);
}



System::Void FormSegBolus::m_textbox_minthresh_Leave(System::Object^  sender, System::EventArgs^  e)
{
  TextboxMinThreshChangedLeave(true);
}



void FormSegBolus::TextboxMaxThreshChangedLeave(bool b_Leave)
{
  int x;
  if (Int32::TryParse(m_textbox_maxthresh->Text, x))
  {
    x = Crop(m_trackbar_maxthresh->Minimum, m_trackbar_maxthresh->Maximum, x);
  }
  else
  {
    x = m_trackbar_maxthresh->Value;
  }
  m_trackbar_maxthresh->Value = x;
  if (b_Leave) m_textbox_maxthresh->Text = x.ToString();
}



System::Void FormSegBolus::m_textbox_maxthresh_TextChanged(System::Object^  sender, System::EventArgs^  e)
{
  TextboxMaxThreshChangedLeave(false);
}



System::Void FormSegBolus::m_textbox_maxthresh_Leave(System::Object^  sender, System::EventArgs^  e)
{
  TextboxMaxThreshChangedLeave(true);
}



void FormSegBolus::TextboxLockAreaBandChangedLeave(bool b_Leave)
{
  int x;
  if (Int32::TryParse(m_textbox_lockareaband->Text, x))
  {
    x = Crop(m_trackbar_lockareaband->Minimum, m_trackbar_lockareaband->Maximum, x);
  }
  else
  {
    x = m_trackbar_lockareaband->Value;
  }
  m_trackbar_lockareaband->Value = x;
  if (b_Leave) m_textbox_lockareaband->Text = x.ToString();
}



System::Void FormSegBolus::m_textbox_lockareaband_TextChanged(System::Object^  sender, System::EventArgs^  e)
{
  TextboxLockAreaBandChangedLeave(false);
}



System::Void FormSegBolus::m_textbox_lockareaband_Leave(System::Object^  sender, System::EventArgs^  e)
{
  TextboxLockAreaBandChangedLeave(true);
}



// Enter キーで確定する（フォーカスを次のコントロールへ移し Leave を発生させる）
System::Void FormSegBolus::TextBox_KeyDown(System::Object^  sender, System::Windows::Forms::KeyEventArgs^  e)
{
  if (e->KeyCode != System::Windows::Forms::Keys::Enter) return;
  e->SuppressKeyPress = true;
  this->SelectNextControl((System::Windows::Forms::Control^)sender, true, true, true, true);
}



System::Void FormSegBolus::m_trackbar_minthresh_Scroll(
    System::Object^  sender,
    System::EventArgs^  e)
{
  m_textbox_minthresh->Text = m_trackbar_minthresh->Value.ToString();
  m_textbox_minthresh->Refresh();
}



System::Void FormSegBolus::m_trackbar_maxthresh_Scroll(
    System::Object^  sender,
    System::EventArgs^  e)
{
  m_textbox_maxthresh->Text = m_trackbar_maxthresh->Value.ToString();
  m_textbox_maxthresh->Refresh();
}



System::Void FormSegBolus::m_trackbar_lockareaband_Scroll(
    System::Object^  sender,
    System::EventArgs^  e)
{
  m_textbox_lockareaband->Text = m_trackbar_lockareaband->Value.ToString();
  m_textbox_lockareaband->Refresh();
}



System::Void FormSegBolus::M_check_drawobbs_CheckedChanged(
    System::Object^  sender,
    System::EventArgs^  e)
{
  FormMain_RedrawMainPanel();
}



System::Void FormSegBolus::M_check_normalvolrend_CheckedChanged(
    System::Object^  sender,
    System::EventArgs^  e)
{
  FormMain_RedrawMainPanel();
}
}
