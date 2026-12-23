/*=========================================================================

 Program: ALBA (Agile Library for Biomedical Applications)
 Module: albaGUIComboBox
 Authors: Gianluigi Crimi

 Copyright (c) BIC
 All rights reserved. See Copyright.txt or


 This software is distributed WITHOUT ANY WARRANTY; without even
 the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR
 PURPOSE.  See the above copyright notice for more information.

=========================================================================*/
#include "albaDefines.h"
#include "albaIncludeWX.h"

#include "albaGUIComboBox.h"
#include "albaGUIWXDecl.h"
#include "albaGUI.h"

#include <wx/combobox.h>

//----------------------------------------------------------------------------
// The wx combo of the gui with the given widget id
static wxComboBox *albaGUIGetComboBox(albaGUI *gui, int widgetId)
{
	return (wxComboBox *)wxWindow::FindWindowById(widgetId, albaGUIWindow(gui));
}

//----------------------------------------------------------------------------
albaGUIComboBox::albaGUIComboBox(albaGUI *gui, int widgetId)
{
	m_Gui = gui;
	m_WidgetId = widgetId;
}

//----------------------------------------------------------------------------
int albaGUIComboBox::GetCount()
{
	return albaGUIGetComboBox(m_Gui, m_WidgetId)->GetCount();
}

//----------------------------------------------------------------------------
albaString albaGUIComboBox::GetString(int n)
{
	return albaGUIGetComboBox(m_Gui, m_WidgetId)->GetString(n).ToAscii();
}

//----------------------------------------------------------------------------
void albaGUIComboBox::Append(const char *text)
{
	albaGUIGetComboBox(m_Gui, m_WidgetId)->Append(text);
}

//----------------------------------------------------------------------------
void albaGUIComboBox::Insert(const char *text, int pos)
{
	albaGUIGetComboBox(m_Gui, m_WidgetId)->Insert(text, pos);
}

//----------------------------------------------------------------------------
void albaGUIComboBox::Clear()
{
	albaGUIGetComboBox(m_Gui, m_WidgetId)->Clear();
}

//----------------------------------------------------------------------------
int albaGUIComboBox::GetSelection()
{
	int n = albaGUIGetComboBox(m_Gui, m_WidgetId)->GetSelection();
	return n == wxNOT_FOUND ? NOT_FOUND : n;
}

//----------------------------------------------------------------------------
void albaGUIComboBox::Select(int n)
{
	albaGUIGetComboBox(m_Gui, m_WidgetId)->Select(n);
}

//----------------------------------------------------------------------------
albaString albaGUIComboBox::GetStringSelection()
{
	return albaGUIGetComboBox(m_Gui, m_WidgetId)->GetStringSelection().ToAscii();
}

//----------------------------------------------------------------------------
void albaGUIComboBox::SetToolTip(const albaString &text)
{
	albaGUIGetComboBox(m_Gui, m_WidgetId)->SetToolTip(text.GetCStr());
}

//----------------------------------------------------------------------------
void albaGUIComboBox::Enable(bool enable)
{
	albaGUIGetComboBox(m_Gui, m_WidgetId)->Enable(enable);
}
