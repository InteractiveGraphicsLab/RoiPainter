#pragma unmanaged
#include "ModeCore.h"
#include "Mode/ModeVisNormal.h"
#include "Mode/ModeVisMask.h"
#include "Mode/ModeSegRGrow.h"
#include "Mode/ModeSegGCut.h"
#include "Mode/ModeSegVoxelPaint.h"
#include "Mode/ModeRefStrokeTrim.h"
#include "Mode/ModeRefSplitByPlane.h"
#include "Mode/ModeSegLocalRGrow.h"
#include "Mode/ModeSegParallelWires.h"
#include "Mode/ModeMdlPlaceLandmarks.h"
#include <iostream>

#pragma managed
#include "FormVisNorm.h"
#include "FormVisMask.h"
#include "FormSegRGrow.h"
#include "FormSegGCut.h"
#include "FormSegVoxelPaint.h"
#include "FormSegLocalRGrow.h"
#include "FormSegParallelWires.h"
#include "FormRefStrokeTrim.h"
#include "FormRefSplitByPlane.h"
#include "FormMdlPlaceLMKs.h"

#pragma unmanaged

using namespace RoiPainter3D;


ModeCore::ModeCore()
{
  std::cout << "ModeCore Constructor\n";
  m_mode    = ModeVisNormal::getInst();
  m_mode_id = MODE_VIS_NORMAL;
  std::cout << "ModeCore Constructor Done \n";
}

ModeCore::~ModeCore()
{

}

void ModeCore::ModeSwitch(MODE_ID m)
{
  std::cout << "\n\nModeSwitch id = " <<  m << "\n\n";

  if (!m_mode->CanLeaveMode()) return;

  if      (m == MODE_VIS_MASK      ) { m_mode = ModeVisMask         ::getInst(); m_mode_id = m; }
  else if (m == MODE_SEG_REGGROW   ) { m_mode = ModeSegRGrow        ::GetInst(); m_mode_id = m; }
  else if (m == MODE_SEG_GCUT      ) { m_mode = ModeSegGCut         ::getInst(); m_mode_id = m; }
  else if (m == MODE_SEG_VOXPAINT  ) { m_mode = ModeSegVoxelPaint   ::GetInst(); m_mode_id = m; }
  else if (m == MODE_SEG_PARAWIRE  ) { m_mode = ModeSegParallelWires::GetInst(); m_mode_id = m; }
  else if (m == MODE_REF_STRKTRIM  ) { m_mode = ModeRefStrokeTrim   ::GetInst(); m_mode_id = m; }
  else if (m == MODE_REF_VOXPAINT  ) { m_mode = ModeSegVoxelPaint   ::GetInst(); m_mode_id = m; }
  else if (m == MODE_SEG_LCLRGROW  ) { m_mode = ModeSegLocalRGrow   ::GetInst(); m_mode_id = m; }
  else if (m == MODE_REF_SPLITPLANE) { m_mode = ModeRefSplitByPlane ::GetInst(); m_mode_id = m; }
  else if (m == MODE_MDL_PLACELMK  ) { m_mode = ModeMdlPlaceLandmarks    ::GetInst(); m_mode_id = m; }
  else	                             { m_mode = ModeVisNormal::getInst(); m_mode_id = MODE_VIS_NORMAL; }

  //// Hide all Forms
  formVisNorm_Hide();
  formVisMask_Hide();
  formSegRGrow_Hide();
  formSegGCut_Hide();
  formSegVoxelPaint_Hide();
  formRefStrokeTrim_Hide();
  FormSegParallelWires_Hide();
  formSegLocalRGrow_Hide();
  formRefSplitByPlane_Hide();
  formMdlPlaceLMKs_Hide();
 
  // start new mode
  m_mode->StartMode();
}
