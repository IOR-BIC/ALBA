/*=========================================================================

 Program: ALBA (Agile Library for Biomedical Applications)
 Module: albaOpShowHistory
 Authors: Nicola Vanella
 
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

#include "albaOpShowHistory.h"
#include "albaDecl.h"
#include "albaGUIDecl.h"
#include "albaAttributeTraceability.h"
#include "albaVMEIterator.h"
#include "albaGUIDialog.h"
#include "albaPics.h"
#include "albaGUI.h"
#include "albaGUITable.h"

//----------------------------------------------------------------------------
albaCxxTypeMacro(albaOpShowHistory);

enum HISTORY_ID
{
	ID_RECURSIVE = MINID,
	ID_TABLE,
};


//----------------------------------------------------------------------------
albaOpShowHistory::albaOpShowHistory(const albaString &label) :
albaOp(label)
{
  m_OpType	= OPTYPE_EDIT;
  m_Canundo = true;

  m_Dialog = NULL;
  m_DialogIsOpened = false;
	m_Table = NULL;
	m_Recursive = false;
}
//----------------------------------------------------------------------------
albaOpShowHistory::~albaOpShowHistory()
{
	if (m_Dialog)
	{
		m_Dialog->Hide();

		delete (m_Dialog);
		m_Dialog = NULL;
	}
}
//----------------------------------------------------------------------------
albaOp* albaOpShowHistory::Copy()   
{
	return new albaOpShowHistory(m_Label);
}
//----------------------------------------------------------------------------
bool albaOpShowHistory::InternalAccept(albaVME*node)
{
  return (node && node->IsALBAType(albaVME));
}

//----------------------------------------------------------------------------
void albaOpShowHistory::InsertItem(const albaString& date, const albaString& vme, const albaString& type, const albaString& op, const albaString& app)
{
	
	 
	
	m_Table->AddRow({ date, vme, type, op, app });
}

//----------------------------------------------------------------------------
albaString albaOpShowHistory::ReformatDateTime(const albaString& input)
{
	// Split into date and time
	std::vector<albaString> parts = input.Tokenize(" ");
	if (parts.size() != 2)
		return input;

	albaString date = parts[0];
	albaString time = parts[1];

	// Split date into day/month/year
	std::vector<albaString> dateParts = date.Tokenize("/");
	if (dateParts.size() != 3)
		return input;

	albaString day = dateParts[0];
	albaString month = dateParts[1];
	albaString year = dateParts[2];

	// Return reformatted string
	return albaString::Format("%s/%s/%s %s", year.GetCStr(), month.GetCStr(), day.GetCStr(), time.GetCStr());
}

//----------------------------------------------------------------------------
void albaOpShowHistory::OpRun()
{
	// Create Dialog
	if (m_Dialog == NULL)
	{
		albaString title = albaString::Format("%s History", m_Input->GetName());

		m_Dialog = new albaGUIDialog(title.GetCStr(), albaRESIZABLE | albaCLOSEWINDOW);
		
		#include "pic/menu/SHOW_HISTORY.xpm"
		m_Dialog->SetIcon(SHOW_HISTORY_xpm);

		albaString columns[] = { "Date:", "VME:", "Type:", "Operation:", "Application:" };
		albaGUI *gui = new albaGUI(this);
		m_Table = gui->Table(ID_TABLE, 5, columns, 275, true);
		m_Table->SetColumnProportions({ 9, 9, 4, 9, 9 }); // the type column is narrower
		gui->Bool(ID_RECURSIVE, "Show Children history", &m_Recursive, true);
		m_Dialog->Add(gui, 1);
	}

	AddToList(m_Input);

	m_Dialog->SetDialogSize(700, 300);
	m_Dialog->ShowModal();

	m_DialogIsOpened = true;

  NotifyOpEnd(OP_RUN_OK);
}

//----------------------------------------------------------------------------
void albaOpShowHistory::AddToList(albaVME * vme, bool recursive)
{
	albaAttributesMap::iterator att_it;

	std::vector<albaVME *> vmeList;

	
	if (recursive)
	{
		albaVMEIterator *iter = vme->NewIterator();
		for (albaVME *node = iter->GetFirstNode(); node; node = iter->GetNextNode())
			vmeList.push_back(node);
	}
	else
	{
		vmeList.push_back(vme);
	}
	
	m_Table->Clear();

	for (int vmeNum = 0; vmeNum < vmeList.size(); vmeNum++)
		for (att_it = vmeList[vmeNum]->GetAttributes()->begin(); att_it != vmeList[vmeNum]->GetAttributes()->end(); att_it++)
		{
			albaAttribute *attr = att_it->second;

			if (attr->IsA("albaAttributeTraceability"))
			{
				albaAttributeTraceability *at = (albaAttributeTraceability*)attr;

				for (int i = 0; i < at->m_TraceabilityVector.size(); i++)
				{
					albaString date = at->m_TraceabilityVector[i].m_Date;
					albaString type = at->m_TraceabilityVector[i].m_TrialEvent;
					albaString vmeName = vmeList[vmeNum]->GetName();
					albaString operation = at->m_TraceabilityVector[i].m_OperationName;
					albaString textParam = at->m_TraceabilityVector[i].m_Parameters;
					if (!textParam.IsEmpty())
						operation += "(" + textParam + ")";

					albaString app = at->m_TraceabilityVector[i].m_AppStamp;
					app += " " + at->m_TraceabilityVector[i].m_BuildNum;

					InsertItem(ReformatDateTime(date), vmeName, type, operation, app);
				}
			}
		}
}

//----------------------------------------------------------------------------
void albaOpShowHistory::OpDo()
{

}

//----------------------------------------------------------------------------
void albaOpShowHistory::OnEvent(albaEventBase *alba_event)
{
	switch (alba_event->GetId())
	{
		case ID_RECURSIVE:
		{
			AddToList(m_Input, m_Recursive);
		}
		break;
		case ID_TABLE: // selecting a row does nothing
		break;
		default:
			Superclass::OnEvent(alba_event);
		break;
	}
}
