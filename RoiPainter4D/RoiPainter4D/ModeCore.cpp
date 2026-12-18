#pragma unmanaged
#include "ModeCore.h"
#include <iostream>

#include "Mode/ModeVisNormal.h"
#include "Mode/ModeVisMask.h"
#include "Mode/ModeSegRGrow.h"
#include "Mode/ModeSegPixPaint.h"
#include "Mode/ModeSegRigidIcp.h"
#include "Mode/ModeSegLocalRGrow.h"
#include "Mode/ModeSegBolus.h"
#include "Mode/ModeSegSwallowOrgans.h"
#include "Mode/ModeRefStrokeTrim.h"
#include "Mode/ModeSegJointTracker.h"
#include "Mode/ModeSegBronchi.h"
#include "Mode/ModeSegStrokeFfd.h"
#include "Mode/ModePlaceCps.h"
#include "Mode/ModeRefCurveDeform.h"

#pragma managed
#include "FormVisMask.h"
#include "FormVisNorm.h"
#include "FormSegPixPaint.h"
#include "FormSegRGrow.h"
#include "FormSegRigidICP.h"
#include "FormSegLocalRGrow.h"
#include "FormSegJointTracker.h"
#include "FormSegBolus.h"
#include "FormSegSwallowOrgans.h"
#include "FormSegSwallowOrganTimeline.h"
#include "FormSegBronchi.h"
#include "FormRefStrokeTrim.h"
#include "FormSegStrokeFfd.h"
#include "FormPlaceCPs.h"
#include "FormRefCurveDeform.h"
#pragma unmanaged

using namespace RoiPainter4D;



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

  if      (m == MODE_VIS_MASK     ) { m_mode = ModeVisMask         ::GetInst(); m_mode_id = m; }
  else if (m == MODE_SEG_RGROW    ) { m_mode = ModeSegRGrow        ::GetInst(); m_mode_id = m; }
  else if (m == MODE_SEG_PIXPAINT ) { m_mode = ModeSegPixPaint     ::GetInst(); m_mode_id = m; }
  else if (m == MODE_SEG_RIGIDICP ) { m_mode = ModeSegRigidIcp     ::GetInst(); m_mode_id = m; }
  else if (m == MODE_SEG_LCLRGROW ) { m_mode = ModeSegLocalRGrow   ::GetInst(); m_mode_id = m; }
  else if (m == MODE_SEG_BOLUS    ) { m_mode = ModeSegBolus        ::GetInst(); m_mode_id = m; }
  else if (m == MODE_SEG_SWALLOW  ) { m_mode = ModeSegSwallowOrgans::GetInst(); m_mode_id = m; }
  else if (m == MODE_SEG_JTRACKER ) { m_mode = ModeSegJointTracker ::GetInst(); m_mode_id = m; }
  else if (m == MODE_SEG_STROKEFFD) { m_mode = ModeSegStrokeFfd    ::GetInst(); m_mode_id = m; }
  else if (m == MODE_SEG_BRONCHI  ) { m_mode = ModeSegBronchi      ::GetInst(); m_mode_id = m; }
  else if (m == MODE_PLC_CPS      ) { m_mode = ModePlaceCps        ::GetInst(); m_mode_id = m; }
  else if (m == MODE_REF_STRKTRIM   ) { m_mode = ModeRefStrokeTrim ::GetInst(); m_mode_id = m; }
  else if (m == MODE_REF_CURVEDEFORM) { m_mode = ModeRefCurveDeform::GetInst(); m_mode_id = m; }
  else                                { m_mode = ModeVisNormal     ::GetInst(); m_mode_id = MODE_VIS_NORMAL; }

  // Hide all Forms
  FormVisMask_Hide();
  FormVisNorm_Hide();
  FormSegRGrow_Hide();
  FormSegBolus_Hide();
  FormPlaceCPs_Hide();
  FormSegRigidICPHide();
  FormSegBronchi_Hide();
  FormSegPixPaint_Hide();
  FormSegStrokeFfd_Hide();
  FormRefStrokeTrim_Hide();
  FormSegLocalRGrow_Hide();
  FormRefCurveDeform_Hide();
  FormSegJointTracker_Hide();
  FormSegSwallowOrgans_Hide();
  FormSegSwallowTimeline_Hide();

  // start new mode
  m_mode->StartMode();
}
