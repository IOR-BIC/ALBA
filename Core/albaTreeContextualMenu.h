#include "albaOpManager.h"
/*=========================================================================

 Program: ALBA (Agile Library for Biomedical Applications)
 Module: albaTreeContextualMenu
 Authors: Paolo Quadrani
 
 Copyright (c) BIC
 All rights reserved. See Copyright.txt or


 This software is distributed WITHOUT ANY WARRANTY; without even
 the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR
 PURPOSE.  See the above copyright notice for more information.

=========================================================================*/
#ifndef __albaTreeContextualMenu_H__
#define __albaTreeContextualMenu_H__

#include "albaServiceClient.h"
#include "albaAbsLogicManager.h"

//----------------------------------------------------------------------------
// forward references;
//----------------------------------------------------------------------------
class albaView;
class albaEvent;
class albaObserver;
class albaGUIVMETree;
class albaVME;
class albaSceneGraph;
class albaVME;
class albaOpManager;
class albaGUIContextualMenu;

//----------------------------------------------------------------------------
// const
//----------------------------------------------------------------------------
enum TREE_CONTEXTUAL_MENU_ID
{
	CONTEXTUAL_TREE_MENU_START = MINID,
	RMENU_DISPLAY_SUBMENU,
	RMENU_CRYPT_SUBMENU,
	RMENU_SHOW_VME,
	RMENU_SHOW_SUBTREE,
	RMENU_SHOW_SAMETYPE,
	RMENU_HIDE_SUBTREE,
	RMENU_HIDE_SAMETYPE,
	RMENU_EXPAND_SUBTREE,
	RMENU_COLLAPSE_SUBTREE,
	RMENU_ADD_GROUP,
	RMENU_CUT,
	RMENU_COPY,
	RMENU_PASTE,
	RMENU_DELETE,
	RMENU_RENAME,
	RMENU_REPARENT,
	RMENU_SHOW_HISTORY,
	RMENU_SORT_TREE,
	RMENU_AUTO_SORT,
	RMENU_CRYPT_VME,
	RMENU_ENABLE_CRYPT_SUBTREE,
	RMENU_DISABLE_CRYPT_SUBTREE,
	CONTEXTUAL_TREE_MENU_STOP
};

//----------------------------------------------------------------------------
// albaTreeContextualMenu :
//----------------------------------------------------------------------------
/** Used to create and manage contextual menu' for tree widget used in side bar
@sa albaViewContextualMenu
*/
class ALBA_EXPORT albaTreeContextualMenu : public albaServiceClient
{

public:
  albaTreeContextualMenu();
  virtual ~albaTreeContextualMenu();
  void SetListener(albaObserver *Listener) {m_Listener = Listener;};

  /** Create a contextual menu; nodeExpanded and autoSort are the state of the tree for vme */
  virtual void CreateContextualMenu(albaGUIVMETree *tree, albaView *view, albaVME *vme, bool vme_menu, bool nodeExpanded = false, bool autoSort = false);

  /** Visualize the contextual menu of the tree; return the albaAbsSideBar::TREE_MENU_COMMANDS item that the tree must execute. */
  int ShowContextualMenu();

	void SetOpManager(albaOpManager *opManager);

protected:
  albaView       *m_ViewActive;
  albaVME        *m_VmeActive;
  albaVME       *m_NodeActive;
  albaGUIVMETree  *m_NodeTree;
  albaObserver   *m_Listener;

	albaOpManager	*m_OpManager;

  albaSceneGraph *m_SceneGraph;

	albaGUIContextualMenu *m_Menu;

  bool m_NodeExpanded;
  bool m_Autosort;
  bool m_CryptoCheck;

  /** Enable/disable crypto for a subtree. */
  void CryptSubTree(bool crypt);

	/** Execute the command chosen in the contextual menu; return the albaAbsSideBar::TREE_MENU_COMMANDS item if the tree must execute it */
	virtual int OnContextualMenu(int id);

	friend class albaTreeContextualMenuTest;
};
#endif
