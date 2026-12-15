#pragma managed
#include "FormMain.h"
#include "FormSubView.h"
#include "FormVisParam.h"
#include "FormVisNorm.h"
#include "FormVisMask.h"
#include "FormSegRGrow.h"
#include "FormSegGCut.h"
#include "FormSegVoxelPaint.h"
#include "FormSegLocalRGrow.h"
#include "FormSegParallelWires.h"
#include "FormRefStrokeTrim.h"
#include "FormRefSplitByPlane.h"
#include "formMaskIdSelection.h"
#include "FormIntegerSelection.h"
#include "FormStackOrder.h"
#include "formutil.h"
#include "FormMdlPlaceLMKs.h"

#pragma unmanaged
#include "ImageCore.h"
#include "ModeCore.h"
#include "./Mode/ModeSegGCut.h"
#include "CrssecCore.h"
#include "OglForCLI.h"
#include "OglImage.h"
#include <iostream>

#pragma managed

using namespace System;
using namespace System::IO;
using namespace System::Runtime::InteropServices;
using namespace RoiPainter3D;

#pragma comment( lib, "opengl32.lib" )
#pragma comment( lib, "glu32.lib"    )
#pragma comment( lib, "gdi32.lib"    )
#pragma comment( lib, "User32.lib"   )



FormMain::FormMain(void)
{
  std::cout << "FormMain constructor\n";

  m_prevKeyID = -1;
  m_ogl = 0;
  m_view_indicator = new ViewIndicator("./shader/boxTex.bmp");

  InitializeComponent();

  m_ogl = new OglForCLI(GetDC((HWND)FormMainPanel->Handle.ToPointer()));
  initCameraPosition();
  m_ogl->SetBgColor(0.3f, 0.3f, 0.3f, 0.5f);

  std::cout << "FormMain constructor .. DONE\n";
}



FormMain::~FormMain()
{
  delete m_ogl;
  delete m_view_indicator;

  if (components)
  {
    delete components;
  }
}



void FormMain::setBkColor(float r, float g, float b)
{
  m_ogl->SetBgColor(r, g, b, 0);
}



System::Void FormMain::FormMainPanel_MouseDown(System::Object^  sender, System::Windows::Forms::MouseEventArgs^  e)
{
  if (e->Button == System::Windows::Forms::MouseButtons::Left  ) ModeCore::GetInst()->LBtnDown(EVec2i(e->X, e->Y), m_ogl);
  if (e->Button == System::Windows::Forms::MouseButtons::Middle) ModeCore::GetInst()->MBtnDown(EVec2i(e->X, e->Y), m_ogl);
  if (e->Button == System::Windows::Forms::MouseButtons::Right ) ModeCore::GetInst()->RBtnDown(EVec2i(e->X, e->Y), m_ogl);
}



System::Void FormMain::FormMainPanel_MouseMove(System::Object^  sender, System::Windows::Forms::MouseEventArgs^  e)
{
  ModeCore::GetInst()->MouseMove(EVec2i(e->X, e->Y), m_ogl);
}



System::Void FormMain::FormMainPanel_MouseUp  (System::Object^  sender, System::Windows::Forms::MouseEventArgs^  e)
{
  if (e->Button == System::Windows::Forms::MouseButtons::Left  ) ModeCore::GetInst()->LBtnUp(EVec2i(e->X, e->Y), m_ogl);
  if (e->Button == System::Windows::Forms::MouseButtons::Middle) ModeCore::GetInst()->MBtnUp(EVec2i(e->X, e->Y), m_ogl);
  if (e->Button == System::Windows::Forms::MouseButtons::Right ) ModeCore::GetInst()->RBtnUp(EVec2i(e->X, e->Y), m_ogl);
}



System::Void FormMain::FormMainPanel_MouseDoubleClick(System::Object^  sender, System::Windows::Forms::MouseEventArgs^  e)
{
  if (e->Button == System::Windows::Forms::MouseButtons::Left)
  {
    if (!pickViewAngleIndicator(e->X, e->Y) ) ModeCore::GetInst()->LBtnDblClk(EVec2i(e->X, e->Y), m_ogl);
  }
  if (e->Button == System::Windows::Forms::MouseButtons::Middle) ModeCore::GetInst()->MBtnDblClk(EVec2i(e->X, e->Y), m_ogl);
  if (e->Button == System::Windows::Forms::MouseButtons::Right) ModeCore::GetInst()->RBtnDblClk(EVec2i(e->X, e->Y), m_ogl);
}



System::Void FormMain::FormMainPanel_Resize   (System::Object^  sender, System::EventArgs^  e)
{
  if (m_ogl == 0) return;
  redrawMainPanel();
}



System::Void FormMain::FormMainPanel_Paint    (System::Object^  sender, System::Windows::Forms::PaintEventArgs^  e)
{
  if (m_ogl == 0) return;
  redrawMainPanel();
}



System::Void FormMain::FormMain_Resize(System::Object^  sender, System::EventArgs^  e)
{
  if (m_ogl == 0) return;
  replaceOtherForms();
}



System::Void FormMain::FormMain_Move  (System::Object^  sender, System::EventArgs^  e)
{
  if (m_ogl == 0) return;
  replaceOtherForms();
}



System::Void FormMain::FormMain_MouseWheel(System::Object^  sender, System::Windows::Forms::MouseEventArgs^  e)
{
  int x = e->X - this->FormMainPanel->Location.X;
  int y = e->Y - this->FormMainPanel->Location.Y;

  ModeCore::GetInst()->MouseWheel(EVec2i(x, y), e->Delta, m_ogl);
}



bool FormMain::pickViewAngleIndicator(int x, int y)
{
  if (!FormVisParam::GetInst()->bRendIndi()) return false;

  int curViewW = FormMainPanel->Width;
  int curViewH = FormMainPanel->Height;
  EVec3f  camP = m_ogl->GetCamPos();
  EVec3f  camC = m_ogl->GetCamCenter();
  EVec3f  camY = m_ogl->GetCamUp();

  int flg = m_view_indicator->Pick(*m_ogl, curViewW, curViewH, camP, camC, camY, EVec2i(x,y));

  bool tf = false;
  if      (flg == 1) { camP << 0,-1, 0;  camY << 0, 0, 1; tf = true; }
  else if (flg == 2) { camP << 1, 0, 0;  camY << 0, 0, 1; tf = true; }
  else if (flg == 3) { camP << 0, 1, 0;  camY << 0, 0, 1; tf = true; }
  else if (flg == 4) { camP <<-1, 0, 0;  camY << 0, 0, 1; tf = true; }
  else if (flg == 5) { camP << 0, 0, 1;  camY << 0,-1, 0; tf = true; }
  else if (flg == 6) { camP << 0, 0,-1;  camY << 0,-1, 0; tf = true; }

  if (!tf) return false;

  EVec3f cuboid = ImageCore::GetInst()->GetCuboid();
  double  D = cuboid.norm() * 1.0;
  camC = 0.5 * cuboid;
  camP = camC + ((float)D) * camP;
  m_ogl->SetCam(camP, camC, camY);
  redrawMainPanel();
  return true;
}



void FormMain::replaceOtherForms()
{
  const int thisX = this->Location.X;
  const int thisY = this->Location.Y;
  const int thisW = this->Width;
  const int dlgH = FormVisParam::GetInst()->Height;

  FormVisParam::GetInst()->Location = Point(thisX + thisW, thisY);
  FormVisNorm ::GetInst()->Location = Point(thisX + thisW, thisY + dlgH);
  FormVisMask ::GetInst()->Location = Point(thisX + thisW, thisY + dlgH);
  FormSegRGrow::GetInst()->Location = Point(thisX + thisW, thisY + dlgH);
  FormSegGCut ::GetInst()->Location = Point(thisX + thisW, thisY + dlgH);
  FormSegLocalRGrow   ::GetInst()->Location = Point(thisX + thisW, thisY + dlgH);
  FormSegVoxelPaint   ::GetInst()->Location = Point(thisX + thisW, thisY + dlgH);
  FormRefStrokeTrim   ::GetInst()->Location = Point(thisX + thisW, thisY + dlgH);
  FormRefSplitByPlane ::GetInst()->Location = Point(thisX + thisW, thisY + dlgH);
  FormSegParallelWires::GetInst()->Location = Point(thisX + thisW, thisY + dlgH);
  FormMdlPlaceLMKs    ::GetInst()->Location = Point(thisX + thisW, thisY + dlgH);
}



//初期化のタイミングは重要
//managedクラスはここで初期化する
void FormMain::initializeOtherForms()
{
  std::cout << "--------initialize form(dialogs)...\n";
  FormVisParam::GetInst()->initAllItemsForNewImg();
  FormVisParam::GetInst()->Show();
  FormVisParam::GetInst()->Location = Point(this->Location.X + this->Width, this->Location.Y);

  //一度Showし Hideする(そうしないと移動が効かない)
  FormVisNorm ::GetInst()->Show();
  FormVisMask ::GetInst()->Show();
  FormSegRGrow::GetInst()->Show();
  FormSegGCut ::GetInst()->Show();
  FormSegLocalRGrow  ::GetInst()->Show();
  FormSegVoxelPaint  ::GetInst()->Show();
  FormRefStrokeTrim  ::GetInst()->Show();
  FormRefSplitByPlane::GetInst()->Show();
  FormSegParallelWires::GetInst()->Show();

  replaceOtherForms();

  FormVisNorm ::GetInst()->Hide();
  FormVisMask ::GetInst()->Hide();
  FormSegRGrow::GetInst()->Hide();
  FormSegGCut ::GetInst()->Hide();
  FormSegLocalRGrow   ::GetInst()->Hide();
  FormSegVoxelPaint   ::GetInst()->Hide();
  FormRefStrokeTrim   ::GetInst()->Hide();
  FormRefSplitByPlane ::GetInst()->Hide();
  FormSegParallelWires::GetInst()->Hide();

  FormVisParam::GetInst()->Owner = this;
  FormVisNorm::GetInst()->Owner = this;
  FormVisMask::GetInst()->Owner = this;
  FormSegRGrow::GetInst()->Owner = this;
  FormSegGCut::GetInst()->Owner = this;
  FormSegLocalRGrow::GetInst()->Owner = this;
  FormSegVoxelPaint::GetInst()->Owner = this;
  FormRefStrokeTrim::GetInst()->Owner = this;
  FormRefSplitByPlane::GetInst()->Owner = this;
  FormSegParallelWires::GetInst()->Owner = this;
  FormMdlPlaceLMKs::GetInst()->Owner = this;

  std::cout << "--------initialize form(dialogs)...DONE\n";
}



static float lambi[3][4] = {{0.3f, 0.3f, 0.3f, 1},{0, 0, 0, 0},{0, 0, 0, 0}};
static float ldiff[3][4] = {{1.0f, 1.0f, 1.0f, 1},{0.5f,0.5f,0.5f,1}, {0.5f,0.5f,0.5f,1}};

void FormMain::redrawMainPanel()
{
  static bool isFirst = true;
  if (isFirst)
  {
    //このタイミングで 他のformを生成し, Show()も読んでOK
    isFirst = false;
    initializeOtherForms();
    ModeCore::GetInst()->ModeSwitch(MODE_VIS_NORMAL);
  }

  const EVec3f cuboid   = ImageCore::GetInst()->GetCuboid();
  const float  nearDist = (cuboid[0] + cuboid[1] + cuboid[2]) / 3.0f * 0.01f;
  const float  farDist  = (cuboid[0] + cuboid[1] + cuboid[2]) / 3.0f * 8;
  const int    viewW    = FormMainPanel->Width;
  const int    viewH    = FormMainPanel->Height;

  m_ogl->OnDrawBegin(viewW, viewH, 45.0, nearDist, farDist);
  //initialize lights
  glEnable(GL_LIGHTING);
  glEnable(GL_LIGHT0);
  glEnable(GL_LIGHT1);
  glEnable(GL_LIGHT2);
  float p0[4] = {  1000,  1000, -1000, 1 };
  float p1[4] = { -1000,  1000, -1000, 1 };
  float p2[4] = {  1000, -1000, -1000, 1 };
  glLightfv(GL_LIGHT0, GL_POSITION, p0);
  glLightfv(GL_LIGHT0, GL_AMBIENT, lambi[0]);
  glLightfv(GL_LIGHT0, GL_DIFFUSE, ldiff[0]);
  glLightfv(GL_LIGHT1, GL_POSITION, p1);
  glLightfv(GL_LIGHT1, GL_AMBIENT, lambi[1]);
  glLightfv(GL_LIGHT1, GL_DIFFUSE, ldiff[1]);
  glLightfv(GL_LIGHT2, GL_POSITION, p2);
  glLightfv(GL_LIGHT2, GL_AMBIENT, lambi[2]);
  glLightfv(GL_LIGHT2, GL_DIFFUSE, ldiff[2]);

  if (FormVisParam::GetInst()->bRendFrame()) DrawCuboidFrame(cuboid);

  ModeCore::GetInst()->DrawScene(m_ogl->GetCamPos(), m_ogl->GetCamCenter());

  if (FormVisParam::GetInst()->bRendIndi())
  {
    m_view_indicator->Draw(viewW, viewH, m_ogl->GetCamPos(), m_ogl->GetCamCenter(), m_ogl->GetCamUp());
  }
  m_ogl->OnDrawEnd();
}



void FormMain::initCameraPosition()
{
  EVec3f& cuboid = ImageCore::GetInst()->GetCuboid();
  EVec3f camC = cuboid * 0.5;
  EVec3f camY(0, -1, 0);
  EVec3f camP = camC - cuboid[2] * 1.5f * EVec3f(0, 0, 1);
  m_ogl->SetCam(camP, camC, camY);
}



// ボリュームを読み込み、スタック方向が決まっていなければユーザに選んでもらう
static void LoadVolumeAndSetStackOrder(const std::vector<std::string>& fnames, const std::string& fext)
{
  bool b_stack_order_known = false;
  if (!ImageCore::GetInst()->LoadVolume(fnames, fext, b_stack_order_known)) return;
  if (b_stack_order_known) return;

  if (FormStackOrder_showModalDialog() == 1) ImageCore::GetInst()->FlipOrigVolumeInZ();
}



// bmp/tif slices
System::Void FormMain::open2DSlicesToolStripMenuItem_Click      (System::Object^  sender, System::EventArgs^  e)
{
  std::vector<std::string> fNames;
  if (!ShowOpenFileDlgMulti("2D slice files(*.bmp;*.tif)|*.bmp;*.tif", fNames)) return;

  if( fNames.size() == 0 || fNames.front().length() < 3) return;

  std::string fext = fNames.front().substr(fNames.front().length()-3, 3);
  std::cout << fext.c_str() << "\n";

  //load volume / update visParam / init camera / redraw
  LoadVolumeAndSetStackOrder(fNames, fext);
  ModeSegGCut ::GetInst()->NewVolLoaded();
  FormVisParam::GetInst()->initAllItemsForNewImg();
  initCameraPosition();
  redrawMainPanel();
}



//2d dcm slices
System::Void FormMain::open2DSlicesdcmToolStripMenuItem_Click   (System::Object^  sender, System::EventArgs^  e)
{
  std::vector<std::string> fNames;
  if (!ShowOpenFileDlgMulti("2d dcm slices(*.dcm;*.DCM;*)|*.dcm;*.DCM;*", fNames)) return;

  if( fNames.size() == 0 || fNames.front().length() < 3) return;

  //load volume / update visParam / init camera / redraw
  LoadVolumeAndSetStackOrder(fNames, "dcm");
  ModeSegGCut ::GetInst()->NewVolLoaded();
  FormVisParam::GetInst()->initAllItemsForNewImg();
  initCameraPosition();
  redrawMainPanel();
}



System::Void FormMain::open3DVolumetraw3DToolStripMenuItem_Click(System::Object^  sender, System::EventArgs^  e)
{
  std::string fname;
  if (!ShowOpenFileDlg("3d volume (*.traw3D_ss)|*.traw3D_ss", fname)) return;
  if( fname.length() < 9) return;

  std::string fext = fname.substr(fname.length()-9, 9);
  std::cout << fext.c_str() << "!!!!!!!!!!!!!!!!\n";

  //load volume / update visParam / init camera / redraw
  LoadVolumeAndSetStackOrder({fname}, fext);
  ModeSegGCut ::GetInst()->NewVolLoaded();
  FormVisParam::GetInst()->initAllItemsForNewImg();
  initCameraPosition();
  redrawMainPanel();
}



System::Void FormMain::open3DVolumedcmToolStripMenuItem_Click   (System::Object^  sender, System::EventArgs^  e)
{
  std::string fname;
  if (!ShowOpenFileDlg("3d volume (*.dcm;*.DCM;*)|*.dcm;*.DCM;*", fname)) return;
  if( fname.length() < 3) return;

  //load volume / update visParam / init camera / redraw
  LoadVolumeAndSetStackOrder({fname}, "dcm");
  ModeSegGCut ::GetInst()->NewVolLoaded();
  FormVisParam::GetInst()->initAllItemsForNewImg();
  initCameraPosition();
  redrawMainPanel();
}



System::Void FormMain::open3DVolumefavToolStripMenuItem_Click   (System::Object^  sender, System::EventArgs^  e)
{
  std::string fname;
  if (!ShowOpenFileDlg("3d volume (*.traw3D_ss)|*.traw3D_ss", fname)) return;
  if( fname.length() < 3) return;

  std::string fext = fname.substr(fname.length()-3, 3);
  std::cout << fext.c_str() << "!!!!!!!!!!!!!!!!\n";

  //load volume / update visParam / init camera / redraw
  LoadVolumeAndSetStackOrder({fname}, fext);
  ModeSegGCut ::GetInst()->NewVolLoaded();
  FormVisParam::GetInst()->initAllItemsForNewImg();
  initCameraPosition();
  redrawMainPanel();
}



System::Void FormMain::open3DVolumepvmSphToolStripMenuItem_Click(System::Object^  sender, System::EventArgs^  e)
{
  std::string fname;
  if (!ShowOpenFileDlg("3d volume (*.pvm; sph)|*.pvm; *.sph", fname)) return;
  if( fname.length() < 3) return;

  std::string fext = fname.substr(fname.length()-3, 3);
  std::cout << fext.c_str() << "!!!!!!!!!!!!!!!!\n";

  //load volume / update visParam / init camera / redraw
  LoadVolumeAndSetStackOrder({fname}, fext);
  ModeSegGCut ::GetInst()->NewVolLoaded();
  FormVisParam::GetInst()->initAllItemsForNewImg();
  initCameraPosition();
  redrawMainPanel();
}



System::Void FormMain::saveMaskmskToolStripMenuItem_Click(System::Object^  sender, System::EventArgs^  e)
{
  std::string fname;
  if (!ShowSaveFileDlg("RoiPainter Mask data (*.msk)|*.msk", fname)) return;
  ImageCore::GetInst()->SaveMask(fname.c_str());
  redrawMainPanel();
}



System::Void FormMain::loadMaskmskToolStripMenuItem_Click(System::Object^  sender, System::EventArgs^  e)
{
  std::string fname;
  if (!ShowOpenFileDlg("RoiPainter Mask data (*.msk)|*.msk", fname)) return;
  if (ImageCore::GetInst()->LoadMask( fname.c_str() ))
  {
    if (FormStackOrder_showModalDialog() == 1) ImageCore::GetInst()->FlipMaskInZ();
  }
  ModeCore::GetInst()->ModeSwitch( MODE_VIS_MASK);
  redrawMainPanel();
}



// Export functions fav
System::Void FormMain::saveMaskfavbToolStripMenuItem_Click(
    System::Object^  sender,
    System::EventArgs^  e
    )
{
  ShowMsgDlg_OK( "This function is under construction", "message" );
}



System::Void FormMain::exportROIsAsMesh_Click(
    System::Object^  sender,
    System::EventArgs^  e
)
{
  std::set<int> mask_ids = FormMaskIdSelection_DoMultiSelection(
                             ImageCore::GetInst()->GetMaskData(),
                             ImageCore::GetInst()->GetActiveMaskID());
  if( mask_ids.empty() ) return;

  std::string fname;
  if (!ShowSaveFileDlg("export obj mesh name (*.obj)|*.obj", fname)) return;

  int smoothing_n;
  if (!FormIntegerSelection_doModal(2, 0, 100, "Smoothing Time? (平滑化回数を指定)", smoothing_n)) return;

  ImageCore::GetInst()->ExportMaskIDsAsOneMesh( mask_ids, fname.c_str(), smoothing_n );
}



System::Void FormMain::exportROIsAsBmpImage_Click(
    System::Object^  sender,
    System::EventArgs^  e
    )
{
  std::string fname;
  if (!ShowSaveFileDlg("Export bmp file name (*)|*", fname)) return;

  ImageCore::GetInst()->ExportAllMaskIdAsBmpSlice( fname.c_str() );
}



System::Void FormMain::exportAROIAsBmpImage_Click(
    System::Object^  sender,
    System::EventArgs^  e)
{
  int mask_id = FormMaskIdSelection_DoSingleSelection(
    ImageCore::GetInst()->GetMaskData(),
    ImageCore::GetInst()->GetActiveMaskID());

  if ( mask_id == -1 ) return;

  std::string fname;
  if (!ShowSaveFileDlg("Export bmp file name (*)|*", fname)) return;

  ImageCore::GetInst()->ExportOneMaskIdAsBmpSlice(mask_id, fname.c_str());
}



System::Void FormMain::exportVolumeXyToolStripMenuItem_Click(
    System::Object^  sender,
    System::EventArgs^  e)
{
  std::string fname;
  if (!ShowSaveFileDlg("Export bmp file name (*)|*", fname)) return;

  ImageCore::GetInst()->ExportVolumeAsBmpSlice( fname.c_str(), 0 );
}



System::Void FormMain::exportVolumeYzToolStripMenuItem_Click(
    System::Object^  sender,
    System::EventArgs^  e)
{
  std::string fname;
  if (!ShowSaveFileDlg("Export bmp file name (*)|*", fname)) return;

  ImageCore::GetInst()->ExportVolumeAsBmpSlice( fname.c_str(), 1 );
}



System::Void FormMain::exportVolumeZxToolStripMenuItem_Click(
    System::Object^  sender,
    System::EventArgs^  e)
{
  std::string fname;
  if (!ShowSaveFileDlg("Export bmp file name (*)|*", fname)) return;

  ImageCore::GetInst()->ExportVolumeAsBmpSlice( fname.c_str(), 2 );
}



//
System::Void FormMain::exportVolumeAsTraw3dssToolStripMenuItem_Click(
    System::Object^  sender,
    System::EventArgs^  e
    )
{
  std::string fname;
  if (!ShowSaveFileDlg("traw3d signed short file (*.traw3D_ss)|*.traw3D_ss", fname)) return;
  ImageCore::GetInst()->SaveVolumeAsTraw3dss(fname.c_str());
}



System::Void FormMain::FormMain_KeyDown(System::Object^  sender, System::Windows::Forms::KeyEventArgs^  e)
{
  if (m_prevKeyID == (int)e->KeyCode) return;
  ModeCore::GetInst()->KeyDown((int)e->KeyCode);
  m_prevKeyID = (int)e->KeyCode;
  redrawMainPanel();
}



System::Void FormMain::FormMain_KeyUp(System::Object^  sender, System::Windows::Forms::KeyEventArgs^  e)
{
  ModeCore::GetInst()->KeyUp((int)e->KeyCode);
  m_prevKeyID = -1;
  redrawMainPanel();
}



// mode switch items
System::Void FormMain::visualizationStandardToolStripMenuItem_Click(System::Object^  sender, System::EventArgs^  e){
  ModeCore::GetInst()->ModeSwitch(MODE_VIS_NORMAL);
  redrawMainPanel();
}
System::Void FormMain::visualizationMaskToolStripMenuItem_Click(System::Object^  sender, System::EventArgs^  e){
  ModeCore::GetInst()->ModeSwitch(MODE_VIS_MASK);
  redrawMainPanel();
}



System::Void FormMain::segmentationThresholdToolStripMenuItem_Click(System::Object^  sender, System::EventArgs^  e) {
  ModeCore::GetInst()->ModeSwitch(MODE_SEG_REGGROW);
  redrawMainPanel();
}



System::Void FormMain::segmentationGraphCutToolStripMenuItem_Click(System::Object^  sender, System::EventArgs^  e) {
  ModeCore::GetInst()->ModeSwitch(MODE_SEG_GCUT);
  redrawMainPanel();
}



System::Void FormMain::segmentationToolStripMenuItem_Click(System::Object^  sender, System::EventArgs^  e) {
  ModeCore::GetInst()->ModeSwitch(MODE_SEG_VOXPAINT);
  redrawMainPanel();
}



System::Void FormMain::refinementVoxelPaintToolStripMenuItem_Click(System::Object^  sender, System::EventArgs^  e) {
  ModeCore::GetInst()->ModeSwitch(MODE_REF_VOXPAINT);
  redrawMainPanel();
}



System::Void FormMain::refinementStrokeTrimmingToolStripMenuItem_Click(System::Object^  sender, System::EventArgs^  e) {
  ModeCore::GetInst()->ModeSwitch(MODE_REF_STRKTRIM);
  redrawMainPanel();
}
System::Void FormMain::refinementSplitByPlaneToolStripMenuItem_Click(System::Object^ sender, System::EventArgs^ e) {
  ModeCore::GetInst()->ModeSwitch(MODE_REF_SPLITPLANE);
  redrawMainPanel();
}



System::Void FormMain::segmentationToolStripMenuItem1_Click(System::Object^  sender, System::EventArgs^  e) {
  ModeCore::GetInst()->ModeSwitch(MODE_SEG_LCLRGROW);
  redrawMainPanel();
}



System::Void FormMain::segmentationParallelWiresToolStripMenuItem_Click(System::Object^  sender, System::EventArgs^  e){
  ModeCore::GetInst()->ModeSwitch(MODE_SEG_PARAWIRE);
  redrawMainPanel();
}



System::Void FormMain::modelingPlaceLandMarksToolStripMenuItem_Click(System::Object^ sender, System::EventArgs^ e)
{
  ModeCore::GetInst()->ModeSwitch(MODE_MDL_PLACELMK);
  redrawMainPanel();
}



System::Void FormMain::m_menuitem_subview_x_Click(
    System::Object^  sender,
    System::EventArgs^  e)
{
  m_menuitem_subview_x->Checked = !m_menuitem_subview_x->Checked;

  if ( m_menuitem_subview_x->Checked ) {
    FormSubViewX_Show();
    FormSubViewX_InitCamera();
  }
  else {
    FormSubViewX_Hide();
  }
}



System::Void FormMain::m_menuitem_subview_y_Click(
    System::Object^  sender,
    System::EventArgs^  e)
{
  m_menuitem_subview_y->Checked = !m_menuitem_subview_y->Checked;

  if ( m_menuitem_subview_y->Checked ) {
    FormSubViewY_Show();
    FormSubViewY_InitCamera();
  }
  else {
    FormSubViewY_Hide();
  }
}



System::Void FormMain::m_menuitem_subview_z_Click(
    System::Object^  sender,
    System::EventArgs^  e)
{
  m_menuitem_subview_z->Checked = !m_menuitem_subview_z->Checked;

  if ( m_menuitem_subview_z->Checked ) {
    FormSubViewZ_Show();
    FormSubViewZ_InitCamera();
  }
  else{
    FormSubViewZ_Hide();
  }
}



void RoiPainter3D::FormMain_SetBkColor(float r, float g, float b) {
  FormMain::GetInst()->setBkColor(r, g, b);
}



void RoiPainter3D::RedrawScene(bool redraw_subview)
{
  FormMain::GetInst()->redrawMainPanel();

  if (redraw_subview)
  {
    FormSubView::GetInstX()->RedrawPanel();
    FormSubView::GetInstY()->RedrawPanel();
    FormSubView::GetInstZ()->RedrawPanel();
  }
}


