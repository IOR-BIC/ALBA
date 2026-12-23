/*=========================================================================

 Program: ALBA (Agile Library for Biomedical Applications)
 Module: albaGUIListBox
 Authors: Gianluigi Crimi

 Copyright (c) BIC
 All rights reserved. See Copyright.txt or


 This software is distributed WITHOUT ANY WARRANTY; without even
 the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR
 PURPOSE.  See the above copyright notice for more information.

=========================================================================*/
#include "albaDefines.h"
#include "albaIncludeWX.h"

#include "albaGUIListBox.h"
#include "albaGUIWXDecl.h"
#include "albaGUI.h"
#include "albaGUIValidator.h"

#include <wx/listbox.h>

//----------------------------------------------------------------------------
// The wx list of the gui with the given widget id
static wxListBox *albaGUIGetListBox(albaGUI *gui, int widgetId)
{
	return (wxListBox *)wxWindow::FindWindowById(widgetId, albaGUIWindow(gui));
}

//----------------------------------------------------------------------------
albaGUIListBox::albaGUIListBox(albaGUI *gui, int widgetId)
{
	m_Gui = gui;
	m_WidgetId = widgetId;
}

//----------------------------------------------------------------------------
int albaGUIListBox::GetCount()
{
	return albaGUIGetListBox(m_Gui, m_WidgetId)->GetCount();
}

//----------------------------------------------------------------------------
bool albaGUIListBox::IsEmpty()
{
	return albaGUIGetListBox(m_Gui, m_WidgetId)->IsEmpty();
}

//----------------------------------------------------------------------------
albaString albaGUIListBox::GetString(int n)
{
	return albaGUIGetListBox(m_Gui, m_WidgetId)->GetString(n).ToAscii();
}

//----------------------------------------------------------------------------
void albaGUIListBox::SetString(int n, const char *text)
{
	albaGUIGetListBox(m_Gui, m_WidgetId)->SetString(n, text);
}

//----------------------------------------------------------------------------
int albaGUIListBox::FindString(const char *text)
{
	int n = albaGUIGetListBox(m_Gui, m_WidgetId)->FindString(text);
	return n == wxNOT_FOUND ? NOT_FOUND : n;
}

//----------------------------------------------------------------------------
void albaGUIListBox::Append(const char *text)
{
	albaGUIGetListBox(m_Gui, m_WidgetId)->Append(text);
}

//----------------------------------------------------------------------------
void albaGUIListBox::Insert(const char *text, int pos)
{
	albaGUIGetListBox(m_Gui, m_WidgetId)->Insert(text, pos);
}

//----------------------------------------------------------------------------
void albaGUIListBox::Append(const char *text, void *clientData)
{
	albaGUIGetListBox(m_Gui, m_WidgetId)->Append(text, clientData);
}

//----------------------------------------------------------------------------
void *albaGUIListBox::GetClientData(int n)
{
	return albaGUIGetListBox(m_Gui, m_WidgetId)->GetClientData(n);
}

//----------------------------------------------------------------------------
void albaGUIListBox::Delete(int n)
{
	albaGUIGetListBox(m_Gui, m_WidgetId)->Delete(n);
}

//----------------------------------------------------------------------------
void albaGUIListBox::Clear()
{
	albaGUIGetListBox(m_Gui, m_WidgetId)->Clear();
}

//----------------------------------------------------------------------------
int albaGUIListBox::GetSelection()
{
	int n = albaGUIGetListBox(m_Gui, m_WidgetId)->GetSelection();
	return n == wxNOT_FOUND ? NOT_FOUND : n;
}

//----------------------------------------------------------------------------
void albaGUIListBox::SetSelection(int n, bool select)
{
	albaGUIGetListBox(m_Gui, m_WidgetId)->SetSelection(n, select);
}

//----------------------------------------------------------------------------
void albaGUIListBox::Select(int n)
{
	albaGUIGetListBox(m_Gui, m_WidgetId)->Select(n);
}

//----------------------------------------------------------------------------
albaString albaGUIListBox::GetStringSelection()
{
	return albaGUIGetListBox(m_Gui, m_WidgetId)->GetStringSelection().ToAscii();
}

//----------------------------------------------------------------------------
bool albaGUIListBox::SetStringSelection(const char *text)
{
	return albaGUIGetListBox(m_Gui, m_WidgetId)->SetStringSelection(text);
}

//----------------------------------------------------------------------------
void albaGUIListBox::NotifySelection()
{
	wxListBox *listBox = albaGUIGetListBox(m_Gui, m_WidgetId);
	wxCommandEvent event(wxEVT_COMMAND_LISTBOX_SELECTED, listBox->GetId());
	event.SetEventObject(listBox);
	event.SetInt(listBox->GetSelection());
	listBox->GetEventHandler()->ProcessEvent(event);
}

//----------------------------------------------------------------------------
void albaGUIListBox::TransferFromWindow()
{
	((albaGUIValidator *)albaGUIGetListBox(m_Gui, m_WidgetId)->GetValidator())->TransferFromWindow();
}

//----------------------------------------------------------------------------
void albaGUIListBox::Enable(bool enable)
{
	albaGUIGetListBox(m_Gui, m_WidgetId)->Enable(enable);
}

//----------------------------------------------------------------------------
void albaGUIListBox::Update()
{
	albaGUIGetListBox(m_Gui, m_WidgetId)->Update();
}
