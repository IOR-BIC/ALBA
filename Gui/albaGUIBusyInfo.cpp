/*=========================================================================

 Program: ALBA (Agile Library for Biomedical Applications)
 Module: albaGUIButton
 Authors: Silvano Imboden
 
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

#include "albaGUIBusyInfo.h"
#include "albaGUIWXDecl.h"
#include "albaGUIDecl.h"

std::vector<albaGUIBusyInfo*> albaGUIBusyInfo::glo_BusyList;

//----------------------------------------------------------------------------
albaGUIBusyInfo::albaGUIBusyInfo(const albaString &message, bool textMode)
{
	glo_BusyList.push_back(this); 
	m_Message = message;
	m_TextMode = textMode;
	m_Frame = NULL;
	Show();
}

//----------------------------------------------------------------------------
albaGUIBusyInfo::~albaGUIBusyInfo()
{
	//Remove the pointer to this object in the Busy List
	std::vector<albaGUIBusyInfo*>::iterator it = std::find(glo_BusyList.begin(), glo_BusyList.end(), this);
	if (it != glo_BusyList.end()) {
		glo_BusyList.erase(it);
	}

	Hide();
}

//----------------------------------------------------------------------------
void albaGUIBusyInfo::Show()
{
	if (m_TextMode)
	{
		int size=m_Message.Length();
		printf("\n%c", 218);
		for (int i = 0; i < size + 2; i++)
			printf("%c", 196);
		printf("%c\n", 191);
		printf("%c %s %c\n",179, m_Message.GetCStr(), 179);
		printf("%c",192);
		for (int i = 0; i < size + 2; i++)
			printf("%c", 196);
		printf("%c\n",217);
	}
	else if (m_Frame == NULL)
	{
		// as wxBusyInfo, but floating on the main frame instead of staying on top of every application
		wxWindow *parent = albaGetFrame();
		m_Frame = new wxFrame(parent, wxID_ANY, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSIMPLE_BORDER | wxFRAME_TOOL_WINDOW | (parent ? wxFRAME_FLOAT_ON_PARENT : 0));
		wxPanel *panel = new wxPanel(m_Frame);
		wxStaticText *text = new wxStaticText(panel, wxID_ANY, wxEmptyString);
		text->SetLabelText(m_Message.GetCStr());

		wxBoxSizer *sizer = new wxBoxSizer(wxVERTICAL);
		sizer->AddStretchSpacer();
		sizer->Add(text, wxSizerFlags().DoubleBorder().Centre());
		sizer->AddStretchSpacer();
		panel->SetSizer(sizer);

		wxSize size = panel->GetBestSize();
		size.IncTo(wxSize(400, 80));
		m_Frame->SetClientSize(size);
		m_Frame->Layout();
		m_Frame->SetCursor(*wxHOURGLASS_CURSOR);
		m_Frame->CentreOnParent(wxBOTH);
		m_Frame->Show(true);
		m_Frame->Refresh();
		m_Frame->Update();
	}
}

//----------------------------------------------------------------------------
void albaGUIBusyInfo::Hide()
{
	if (m_Frame)
	{
		m_Frame->Show(false);
		m_Frame->Destroy();
		m_Frame = NULL;
	}
}

//----------------------------------------------------------------------------
void albaGUIBusyInfo::UpdateText(const albaString &message)
{
	m_Message = message;

	Hide();
	Show();
}

//----------------------------------------------------------------------------
void albaGUIBusyInfo::ShowAll()
{
	for (int i = 0; i < glo_BusyList.size(); i++)
		glo_BusyList[i]->Show();
}

//----------------------------------------------------------------------------
void albaGUIBusyInfo::HideAll()
{
	for (int i = 0; i < glo_BusyList.size(); i++)
		glo_BusyList[i]->Hide();
}
