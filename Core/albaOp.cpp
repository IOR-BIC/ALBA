/*=========================================================================
 Program: ALBA (Agile Library for Biomedical Applications)
 Module: albaOp
 Authors: Silvano Imboden
 
 Copyright (c) BIC
 All rights reserved. See Copyright.txt or
 
 This software is distributed WITHOUT ANY WARRANTY; without even
 the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR
 PURPOSE.  See the above copyright notice for more information.
=========================================================================*/


#include "albaDefines.h" 
//----------------------------------------------------------------------------
// NOTE: Every CPP file in the ALBA must include "albaDefines.h" as first.
// This force to include Window,wxWidgets and VTK exactly in this order.
// Failing in doing this will result in a run-time error saying:
// "Failure#0: The value of ESP was not properly saved across a function call"
//----------------------------------------------------------------------------

#include "albaOp.h"
#include "albaAbsOpManager.h"
#include "albaDecl.h"
#include "albaGUIDecl.h"
#include "albaSmartPointer.h"
#include "albaGUI.h"
#include "albaGUIHolder.h"
#include "albaVME.h"

//----------------------------------------------------------------------------
albaCxxTypeMacro(albaOp);

//----------------------------------------------------------------------------
albaOp::albaOp(const albaString &label)
{
	m_Gui       = NULL;
	m_Listener  = NULL;
	m_Next      = NULL;
	m_OpType    = OPTYPE_OP;
  m_OpMenuPath= "";
	m_Canundo   = false;
	m_Label     = label;
  m_Guih      = NULL;
	m_Input     = NULL;
  m_Output    = NULL;
  m_SettingPanel = NULL;
  m_Compatibility     = 0xFFFF;
  m_InputPreserving = true;
  m_TestMode = false;
	m_EnableAccept = true;
}
//----------------------------------------------------------------------------
albaOp::albaOp()
{
	m_Gui       = NULL;
	m_Listener  = NULL;
	m_Next      = NULL;
	m_OpType    = OPTYPE_OP;
	m_Canundo   = false;
	m_Label     = "default op name";
  m_OpMenuPath= "";
  m_Guih      = NULL;
	m_Input     = NULL;
  m_Output    = NULL;
	m_Compatibility     = 0xFFFF;
  m_InputPreserving = true;
  m_SettingPanel = NULL;
}
//----------------------------------------------------------------------------
albaOp::~albaOp()
{
	HideGui();
  m_Output = NULL;
}
//----------------------------------------------------------------------------
void albaOp::OnEvent(albaEventBase *alba_event)
{
	albaEvent *event = albaEvent::SafeDownCast(alba_event);
	if (event && event->GetId() == ID_HELP && GetHelpManager())
		GetHelpManager()->ShowHelpEntry(GetTypeName());
}
//----------------------------------------------------------------------------
bool albaOp::Accept(albaVME*vme)
{
	if (!m_EnableAccept) return false;

  return InternalAccept(vme);
}
//----------------------------------------------------------------------------
bool albaOp::InternalAccept(albaVME*vme)
{
	return false;
}
//----------------------------------------------------------------------------
void albaOp::OpRun()
{
}
//----------------------------------------------------------------------------
void albaOp::OpDo()
{
	albaLogMessage("Op Do :%s", m_Label.GetCStr());

  if (m_Output)
  {
    m_Output->ReparentTo(m_Input);
		GetViewManager()->CameraUpdate();
  }
}
//----------------------------------------------------------------------------
void albaOp::OpUndo()
{
  if (m_Output)
  {
    GetLogicManager()->VmeRemove(m_Output);
		GetViewManager()->CameraUpdate();
  }
}
//----------------------------------------------------------------------------
albaOp* albaOp::Copy()
{
   return NULL;
}
//----------------------------------------------------------------------------
bool albaOp::CanUndo()
{
  return m_Canundo;
}
//----------------------------------------------------------------------------
bool albaOp::IsCompatible(long state)
{
  return (m_Compatibility & state) != 0;
}

//----------------------------------------------------------------------------
int albaOp::GetType()
{
  return m_OpType;
}
//----------------------------------------------------------------------------
void albaOp::ShowGui()
{
  assert(m_Gui); 

  m_Guih = new albaGUIHolder(albaGetFrame(),-1);
	if (GetHelpManager() && GetHelpManager()->HasHelpEntry(GetTypeName()))
		m_Guih->AddHelpButton(this, ID_HELP);

  m_Guih->Put(m_Gui);
	
  albaString title = " ";
  title << albaStripMenuCodes(m_Label) << " parameters:";
  m_Guih->SetTitle(title.GetCStr());
  if (GetLogicManager())
    GetLogicManager()->OpShowGui(m_Guih);
}
//----------------------------------------------------------------------------
void albaOp::HideGui()
{
  if(m_Gui)
	{
		if (GetLogicManager())
			GetLogicManager()->OpHideGui();
		delete m_Guih;
		m_Guih = NULL;
		m_Gui = NULL;
	}
}
//----------------------------------------------------------------------------
bool albaOp::OkEnabled()
{
  return m_Gui && m_Gui->IsOkEnabled();
}
//----------------------------------------------------------------------------
void albaOp::ForceStopWithOk()
{
  NotifyOpEnd(OP_RUN_OK);
}
//----------------------------------------------------------------------------
void albaOp::ForceStopWithCancel()
{
  NotifyOpEnd(OP_RUN_CANCEL);
}
//----------------------------------------------------------------------------
void albaOp::OpStop(int result)
{
	albaLogMessage("Stopping Op :%s\n", m_Label.GetCStr());
	HideGui();
	NotifyOpEnd(result);
}
//----------------------------------------------------------------------------
void albaOp::NotifyOpEnd(int result)
{
	if (GetOpManager() == NULL)
		return;

	if (result == OP_RUN_OK)
		GetOpManager()->OpRunOk(this);
	else
		GetOpManager()->OpRunCancel(this);
}
//----------------------------------------------------------------------------
char ** albaOp::GetIcon()
{
#include "pic/MENU_OP_EMPTY.xpm"
	return MENU_OP_EMPTY_xpm;
}
