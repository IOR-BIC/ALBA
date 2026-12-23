/*=========================================================================

 Program: ALBA (Agile Library for Biomedical Applications)
 Module: albaGUIVMEChooser
 Authors: Paolo Quadrani
 
 Copyright (c) BIC
 All rights reserved. See Copyright.txt or


 This software is distributed WITHOUT ANY WARRANTY; without even
 the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR
 PURPOSE.  See the above copyright notice for more information.

=========================================================================*/



#include "albaDefines.h" 
#include "albaIncludeWX.h"
//----------------------------------------------------------------------------
// NOTE: Every CPP file in the ALBA must include "albaDefines.h" as first.
// This force to include Window,wxWidgets and VTK exactly in this order.
// Failing in doing this will result in a run-time error saying:
// "Failure#0: The value of ESP was not properly saved across a function call"
//----------------------------------------------------------------------------



//----------------------------------------------------------------------------
// Include:
//----------------------------------------------------------------------------
#include "albaGUIVMEChooser.h"
#include "albaGUIWXDecl.h"
#include "albaDecl.h"

#include "albaVME.h"
#include <wx/config.h>

//----------------------------------------------------------------------------
albaGUIVMEChooser::albaGUIVMEChooser(albaGUIVMETree *tree, albaString dialog_title, albaVMEAcceptFunction vme_accept_function, long style, bool multiSelect, albaVME *subTree)
: albaGUIDialog(dialog_title,albaCLOSEWINDOW | albaRESIZABLE | albaCLOSE | albaOK )
//----------------------------------------------------------------------------
{
  m_ChooserTree = new albaGUIVMEChooserTree(albaGUIWindow(this),tree,vme_accept_function,-1,false,true,style, multiSelect,subTree);
  m_ChooserTree->SetListener(this);
  m_ChooserTree->SetTitle("");
	m_ChooserTree->SetMinSize(wxSize(100, 200));


  albaGUIAddWindow(this, m_ChooserTree, 1, wxEXPAND);
  EnableOk(false);

	LoadLayout();
}

//----------------------------------------------------------------------------
albaGUIVMEChooser::~albaGUIVMEChooser()
//----------------------------------------------------------------------------
{
	SaveLayout();

  delete m_ChooserTree;
}
//----------------------------------------------------------------------------
std::vector<albaVME*> albaGUIVMEChooser::ShowChooserDialog()
//----------------------------------------------------------------------------
{
  if(ShowModal() == albaDIALOG_OK)
  {
		return m_ChooserTree->GetChoosedNode();
  }
	else
  {
     std::vector<albaVME*> nodeVector;
     nodeVector.clear();
     return nodeVector;
  }
}
//----------------------------------------------------------------------------
void albaGUIVMEChooser::OnEvent(albaEventBase *alba_event)
//----------------------------------------------------------------------------
{
  if (albaEvent *e = albaEvent::SafeDownCast(alba_event))
  {
    switch(e->GetId())
    {
      case VME_SELECTED:
				EnableOk(e->GetBool());
      break;
      default:
        e->Log();
      break;
    }
  }
}

//----------------------------------------------------------------------------
void albaGUIVMEChooser::LoadLayout()
{
	// the size of the last chooser is a user setting
	wxConfig config(wxEmptyString);
	int width = MAX(150, config.ReadLong("VMEChooserWidth", 550));
	int height = MAX(250, config.ReadLong("VMEChooserHeight", 450));

	m_ChooserTree->SetSize(wxSize(width, height));
	SetSize(width, height);
	SetMinSize(150, 250);
}
//----------------------------------------------------------------------------
void albaGUIVMEChooser::SaveLayout()
{
	int width, height;
	m_ChooserTree->GetSize(&width, &height);

	wxConfig config(wxEmptyString);
	config.Write("VMEChooserWidth", width);
	config.Write("VMEChooserHeight", height);
}