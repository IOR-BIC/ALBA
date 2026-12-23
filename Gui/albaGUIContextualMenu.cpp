/*=========================================================================

 Program: ALBA (Agile Library for Biomedical Applications)
 Module: albaGUIContextualMenu
 Authors: Gianluigi Crimi

 Copyright (c) BIC
 All rights reserved. See Copyright.txt or


 This software is distributed WITHOUT ANY WARRANTY; without even
 the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR
 PURPOSE.  See the above copyright notice for more information.

=========================================================================*/

#include "albaDefines.h"
#include "albaIncludeWX.h"

#include "albaGUIContextualMenu.h"
#include "albaGUIWXDecl.h"
#include "albaGUI.h"
#include "albaGUIVMETree.h"
#include "albaView.h"

#include <wx/menu.h>

//----------------------------------------------------------------------------
albaGUIContextualMenu::albaGUIContextualMenu()
{
	m_Menu = new wxMenu;
}
//----------------------------------------------------------------------------
albaGUIContextualMenu::~albaGUIContextualMenu()
{
	// the submenus not closed are not yet owned by m_Menu
	for (int i = 0; i < m_SubMenus.size(); i++)
		delete m_SubMenus[i];
	delete m_Menu;
}
//----------------------------------------------------------------------------
void albaGUIContextualMenu::AddItem(int id, const char *label, char **icon)
{
	albaAddMenuItem(m_SubMenus.empty() ? m_Menu : m_SubMenus.back(), id, label, icon);
}
//----------------------------------------------------------------------------
void albaGUIContextualMenu::AddCheckItem(int id, const char *label, bool checked)
{
	wxMenu *menu = m_SubMenus.empty() ? m_Menu : m_SubMenus.back();
	menu->AppendCheckItem(id, label)->Check(checked);
}
//----------------------------------------------------------------------------
void albaGUIContextualMenu::AddSeparator()
{
	(m_SubMenus.empty() ? m_Menu : m_SubMenus.back())->AppendSeparator();
}
//----------------------------------------------------------------------------
void albaGUIContextualMenu::BeginSubMenu(const char *label)
{
	m_SubMenus.push_back(new wxMenu);
	m_SubMenuLabels.push_back(label);
}
//----------------------------------------------------------------------------
void albaGUIContextualMenu::EndSubMenu()
{
	if (m_SubMenus.empty())
		return;
	wxMenu *subMenu = m_SubMenus.back();
	albaString label = m_SubMenuLabels.back();
	m_SubMenus.pop_back();
	m_SubMenuLabels.pop_back();
	(m_SubMenus.empty() ? m_Menu : m_SubMenus.back())->AppendSubMenu(subMenu, label.GetCStr());
}
//----------------------------------------------------------------------------
void albaGUIContextualMenu::Enable(int id, bool enable)
{
	// FindItem also searches inside the submenus
	wxMenuItem *item = m_Menu->FindItem(id);
	if (item)
		item->Enable(enable);
}
//----------------------------------------------------------------------------
bool albaGUIContextualMenu::HasItem(int id)
{
	return m_Menu->FindItem(id) != NULL;
}
//----------------------------------------------------------------------------
int albaGUIContextualMenu::Popup(albaView *view)
{
	return view ? Popup(albaGUIWindow(view)) : -1;
}
//----------------------------------------------------------------------------
int albaGUIContextualMenu::Popup(albaGUIVMETree *tree)
{
	return Popup((wxWindow *)tree);
}
//----------------------------------------------------------------------------
int albaGUIContextualMenu::Popup(wxWindow *window)
{
	while (!m_SubMenus.empty())
		EndSubMenu();
	if (window == NULL)
		return -1;

	// the menu is shown under the mouse
	int id = window->GetPopupMenuSelectionFromUser(*m_Menu);
	return id == wxID_NONE ? -1 : id;
}
