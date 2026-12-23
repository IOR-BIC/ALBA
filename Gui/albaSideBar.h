/*=========================================================================

 Program: ALBA (Agile Library for Biomedical Applications)
 Module: albaSideBar
 Authors: Silvano Imboden, Gianluigi Crimi
 
 Copyright (c) BIC
 All rights reserved. See Copyright.txt or


 This software is distributed WITHOUT ANY WARRANTY; without even
 the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR
 PURPOSE.  See the above copyright notice for more information.

=========================================================================*/
#ifndef __albaSideBar_H__
#define __albaSideBar_H__
//----------------------------------------------------------------------------
// Include:
//----------------------------------------------------------------------------
#include "albaAbsSideBar.h"
//----------------------------------------------------------------------------
// forward reference
//----------------------------------------------------------------------------
class albaGUI;
class albaGUIHolder;
class albaGUIMainFrame;
class albaGUIPanelStack;
class albaGUIVMETree;
class albaObserver;
class albaVME;
class albaView;
class wxNotebook;
class wxSplitterWindow;
//----------------------------------------------------------------------------
// albaSideBar :
//----------------------------------------------------------------------------
/**
*/
class ALBA_EXPORT albaSideBar: public albaAbsSideBar
{
public:
  /** Flags of the side bar, to be combined */
  enum SIDEBAR_FLAGS
  {
    SIDEBAR_SINGLE_NOTEBOOK = 0,          ///< the VME and visual pipe guis are in one page of the notebook
    SIDEBAR_DOUBLE_NOTEBOOK = 1,          ///< the tree page is split with a notebook of the VME and visual pipe guis
    SIDEBAR_VIEW_SETTINGS_LEFT_PANE = 2,  ///< the view settings are in a pane docked on the left instead of a page of the notebook
    SIDEBAR_NO_TREE = 4,                  ///< no data tree page and no VME and visual pipe pages: the application adds its pages with AddGuiPage
  };

  /** Create the side bar in parent; viewSettingsTitle is the name of the view settings page (or pane) */
	albaSideBar(albaGUIMainFrame* parent, int id, albaObserver *Listener, long flags = SIDEBAR_DOUBLE_NOTEBOOK, const char *viewSettingsTitle = "View settings");
	virtual ~albaSideBar(); 

	/** Add a page holding an application gui to the main notebook, or to the left pane ("sidebarLeft", created if needed);
	position -1 adds it at the end, 0 makes it the first page and selects it. The holder is owned by the side bar:
	the application puts its gui in it with Put(), and changes it on VmeSelected, ViewSelect, ... */
	albaGUIHolder *AddGuiPage(const char *title, bool leftPane = false, int position = -1);

	/** Show the page of the given holder */
	void SelectGuiPage(albaGUIHolder *page);

	/** Add a new vme into the tree. */
	virtual void VmeAdd(albaVME *vme);

	/** Remove a vme from the tree. */
	virtual void VmeRemove(albaVME *vme);

	/** Notify to the tree that a vme is modified. */
	virtual void VmeModified(albaVME *vme);

	/** Notify to the tree the visibility of the vme. */
	virtual void VmeShow(albaVME *vme, bool visibility);

	/** Notify to the tree that the vme has been selected. */
	virtual void VmeSelected(albaVME *vme);

	/** Return True if the VME is Expanded on Tree */
	virtual bool IsVMEExpanded(albaVME *vme);

	/** Collapse the VME on the Tree */
	virtual void CollapseVME(albaVME *vme);

	/** Expand the VME on the Tree  */
	virtual void ExpandVME(albaVME *vme);

	/** Show the operation's parameters gui on the tabbed panel. */
	virtual void OpShowGui(albaGUIHolder *holder);

	/** Hide the operation's gui from the tabbed panel. */
	virtual void OpHideGui();

	/** Plug the view settings on the tabbed panel. */
	virtual void ViewSelect(albaView *view);

	/** Notify to the tree that a view has been deleted. */
	virtual void ViewDeleted(albaView *view);

	/** Enable/Disable the vme selection when an operation ends/start. */
	virtual void EnableSelect(bool enable);

	/** Switch the visibility of the panel. */
	virtual void Show();

	/** Return true if the panel is showed. */
	virtual bool IsShown();

	/** Sets the visibility of the panel. */
	virtual void Show(bool show);

	/** Build a dialog containing the vme tree and return the vmes chosen by the user (used by the logic ChooseVME/ChooseVMEs). */
	virtual 	std::vector<albaVME*> VmeChoose(albaVMEAcceptFunction vme_accept_function = NULL, long style = REPRESENTATION_AS_TREE, albaString title = "Choose Node", bool multiSelect = false, albaVME *vme = NULL);

	/** Open a Find VME dialog. */
	virtual void FindVME();

	/** Give the keyboard focus to the side bar */
	virtual void SetFocus();

protected:
	/** Return true if the settings of view are shown in the view settings page; redefine it to show only some views */
	virtual bool ShowViewSettings(albaView *view) { return true; };

  void UpdateVmePanel();  

	/** Create the notebook of the pane docked on the left */
	void CreateLeftPane(const char *caption);

	albaGUIMainFrame  *m_Frame;

	wxNotebook        *m_Notebook;
	wxNotebook        *m_LeftNotebook;
	wxNotebook        *m_VmeNotebook;
	wxSplitterWindow *m_SideSplittedPanel;

  albaGUIPanelStack	*m_OpPanel;
	albaGUIHolder	*m_ViewPropertyPanel;
  albaGUIVMETree  *m_Tree;

  albaGUIHolder  *m_VmePanel;
  albaGUIHolder  *m_VmePipePanel;

  albaVME     *m_SelectedVme;
  albaView     *m_SelectedView;
  albaObserver *m_Listener;

  albaGUI *m_AppendingGUI;
  
	albaGUI *m_CurrentVmeGui;
	albaGUI *m_CurrentVmeOutputGui;
  albaGUI *m_CurrentPipeGui;

  long m_Flags;
};
#endif
