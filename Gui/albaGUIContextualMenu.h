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
#ifndef __albaGUIContextualMenu_h
#define __albaGUIContextualMenu_h

#include "albaDefines.h"
#include "albaString.h"
#include <vector>

class albaView;
class albaGUIVMETree;
class wxMenu;
class wxWindow;

/** Contextual menu shown with the right click of the mouse.
The items are added to the menu, or to the submenu opened with BeginSubMenu; Popup shows the menu
under the mouse and returns the id of the chosen item, -1 if the menu was closed without a choice. */
class ALBA_EXPORT albaGUIContextualMenu
{
public:
	albaGUIContextualMenu();
	~albaGUIContextualMenu();

	/** Add an item with an optional icon (xpm) */
	void AddItem(int id, const char *label, char **icon = NULL);

	/** Add an item with a check mark */
	void AddCheckItem(int id, const char *label, bool checked);

	/** Add a separator */
	void AddSeparator();

	/** The next items are added to a new submenu with the given label, until EndSubMenu */
	void BeginSubMenu(const char *label);

	/** Close the submenu opened by BeginSubMenu */
	void EndSubMenu();

	/** Enable the item with the given id, also inside the submenus: an id that is not present is ignored */
	void Enable(int id, bool enable);

	/** Return true if the menu, or one of its submenus, contains the item with the given id */
	bool HasItem(int id);

	/** Show the menu over the window of the view and return the chosen id, -1 if none */
	int Popup(albaView *view);

	/** Show the menu over the tree and return the chosen id, -1 if none */
	int Popup(albaGUIVMETree *tree);

protected:
	/** Show the menu over the window and return the chosen id, -1 if none */
	int Popup(wxWindow *window);

	wxMenu *m_Menu;
	std::vector<wxMenu *> m_SubMenus; ///< submenus opened by BeginSubMenu and not yet closed
	std::vector<albaString> m_SubMenuLabels;
};
#endif
