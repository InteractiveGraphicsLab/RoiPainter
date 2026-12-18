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



MODE_ID        ModeCore::m_mode_id = MODE_VIS_NORMAL;
ModeInterface* ModeCore::m_mode    = nullptr;



void ModeCore::Initialize()
{
  std::cout << "ModeCore Initialize\n";
  m_mode    = ModeVisNormal::GetInst();
  m_mode_id = MODE_VIS_NORMAL;
  std::cout << "ModeCore Initialize Done \n";
}



void ModeCore::ModeSwitch(MODE_ID m)
{
  std::cout << "\n\nModeSwitch id = " << m << "\n\n";

  if (!m_mode->CanEndMode()) return;

  if      (m == MODE_VIS_MASK      ) { m_mode = ModeVisMask          ::GetInst(); m_mode_id = m; }
  else if (m == MODE_SEG_RGROW     ) { m_mode = ModeSegRGrow         ::GetInst(); m_mode_id = m; }
  else if (m == MODE_SEG_GCUT      ) { m_mode = ModeSegGCut          ::GetInst(); m_mode_id = m; }
  else if (m == MODE_SEG_VOXPAINT  ) { m_mode = ModeSegVoxelPaint    ::GetInst(); m_mode_id = m; }
  else if (m == MODE_SEG_PARAWIRE  ) { m_mode = ModeSegParallelWires ::GetInst(); m_mode_id = m; }
  else if (m == MODE_REF_STRKTRIM  ) { m_mode = ModeRefStrokeTrim    ::GetInst(); m_mode_id = m; }
  else if (m == MODE_REF_VOXPAINT  ) { m_mode = ModeSegVoxelPaint    ::GetInst(); m_mode_id = m; }
  else if (m == MODE_SEG_LCLRGROW  ) { m_mode = ModeSegLocalRGrow    ::GetInst(); m_mode_id = m; }
  else if (m == MODE_REF_SPLITPLANE) { m_mode = ModeRefSplitByPlane  ::GetInst(); m_mode_id = m; }
  else if (m == MODE_MDL_PLACELMK  ) { m_mode = ModeMdlPlaceLandmarks::GetInst(); m_mode_id = m; }
  else                               { m_mode = ModeVisNormal        ::GetInst(); m_mode_id = MODE_VIS_NORMAL; }

  // Hide all Forms
  FormVisNorm_Hide();
  FormVisMask_Hide();
  FormSegRGrow_Hide();
  FormSegGCut_Hide();
  FormSegVoxelPaint_Hide();
  FormRefStrokeTrim_Hide();
  FormSegParallelWires_Hide();
  FormSegLocalRGrow_Hide();
  FormRefSplitByPlane_Hide();
  FormMdlPlaceLMKs_Hide();

  // start new mode
  m_mode->StartMode();
}
