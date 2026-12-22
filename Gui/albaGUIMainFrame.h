/*=========================================================================

 Program: ALBA (Agile Library for Biomedical Applications)
 Module: albaGUIMainFrame
 Authors: Silvano Imboden
 
 Copyright (c) BIC
 All rights reserved. See Copyright.txt or


 This software is distributed WITHOUT ANY WARRANTY; without even
 the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR
 PURPOSE.  See the above copyright notice for more information.

=========================================================================*/
#ifndef __albaGUIMainFrame_H__
#define __albaGUIMainFrame_H__
//----------------------------------------------------------------------------
// Include:
//----------------------------------------------------------------------------
#include <wx/laywin.h>
#include <vector>
#include "albaGUIDockManager.h"
#include "albaServiceClient.h"
#include "albaString.h"


//----------------------------------------------------------------------------
// forward reference
//----------------------------------------------------------------------------
class albaObserver;
class albaGUI;
class albaGUIViewArea;
class albaGUIFileHistory;
class albaGUITimeBar;
class albaWXLog;
/**
  Class Name: albaGUIMainFrame.
  Represents the main frame of a ALBA Application. On this frame  they'll be plugged  toolbars,  panels, progress bar etc...
  The views are shown in the view area (albaGUIViewArea), the center pane of the docking manager.
  Closing this frame is equal to close the application.
*/
class ALBA_EXPORT albaGUIMainFrame: public wxFrame, public albaServiceClient
{
 public:
  /** constructor. */
  albaGUIMainFrame(const char *title, int width = 800, int height = 600);
  /** destructor. */
 ~albaGUIMainFrame(); 
  
  /** Set the listener object, i.e. the object receiving events sent by this object */
  void SetListener(albaObserver *Listener) {m_Listener = Listener;};

  /** Retrieve the Docking Manager */
  albaGUIDockManager& GetDockManager()  {return m_DockManager;};

  /** Retrieve the area that shows the views */
  albaGUIViewArea *GetViewArea() {return m_ViewArea;};

  /** must be called @ shutdown*/
  void OnQuit();

  /** add a new Dockable Pane containing the given Window.
     pane_info specify the Pane settings */
  void AddDockPane(wxWindow *window, wxPaneInfo& pane_info, const wxString &menu = _("&Window"), const wxString &subMenu = wxEmptyString);
  
  /** remove a Dockable Pane  - the contained window is not destroyed */
  void RemoveDockPane(wxString pane_name);

  /** Show/Hide a Dockable Pane -- the Pane is specified by name */
  void ShowDockPane(wxString pane_name, bool show = true);
  /** Show/Hide a Dockable Pane -- the Pane is specified by content */
  void ShowDockPane(wxWindow *window, bool show = true);

  /** tell if a given Dockable Pane is shown -- the Paneis specified by name */
  bool DockPaneIsShown(wxString pane_name);
  /** tell if a given Dockable Pane is shown -- the Pane is specified by content */
  bool DockPaneIsShown(wxWindow *window);

	/** Show the 'Busy' text on the status bar. */
  void Busy();

	/** End the progress. */
  void Ready();

	/** Show the progress bar. */
  void ProgressBarShow();

	/** Hide the progress bar. */
  void ProgressBarHide();

	/** Set the progress value for the progress bar. */
  void ProgressBarSetVal(int progress);

  /** Get the progress bar status. */
  int ProgressBarGetStatus();

	/** Set the progress text for the progress bar. */
  void ProgressBarSetText(const char *msg);

	/** Start rendering progress. */
  void RenderStart();

  // Menu bar and toolbar ////////////////////////////////////////////////////
  // The menus are given by path: the label of a menu of the menu bar, followed by the labels of its submenus
  // separated by '/' ("File/Import"). The mnemonic '&' is ignored when the labels are compared.

  /** Add a menu at the end of the menu bar (path without '/') or a submenu at the end of the menu at the path ("File/Import") */
  void AddMenu(const char *path);

  /** Add an item at the end of the menu at the given path: the missing submenus are created, nothing is done if the
  first menu of the path is not in the menu bar. The label can contain the shortcut after a tab ("&Open\tCtrl+O") */
  void AddMenuItem(const char *path, int id, const char *label, char **icon = NULL, bool checkItem = false);

  /** Add a separator at the end of the menu at the given path */
  void AddMenuSeparator(const char *path);

  /** Return true if the menu at the given path exists */
  bool HasMenu(const char *path);

  /** Show the recent files of the history in the menu at the given path */
  void SetFileHistoryMenu(albaGUIFileHistory *history, const char *path);

  /** Enable the menu item and the toolbar button with the given id: an id that is not present is ignored */
  void EnableCommand(int id, bool enable);

  /** Check the menu item and press the toolbar button with the given id: an id that is not present is ignored */
  void CheckCommand(int id, bool check);

  /** Add a button at the end of the toolbar, with the picture of the picture factory with the given name.
  A toggle button stays pressed until it is clicked again; pressed is its initial state */
  void AddToolbarItem(int id, const char *tooltip, const char *pictureName, bool toggle = false, bool pressed = false);

  /** Add a separator at the end of the toolbar */
  void AddToolbarSeparator();

  /** Dock the toolbar at the top of the frame: call it after the buttons are added */
  void PlugToolbar();

  /** Save the position and size of the frame and the layout of the dock panes in the user settings */
  void SaveLayout();

  /** Restore the layout saved by SaveLayout(); call it after all the dock panes are created */
  void RestoreLayout();

  /** Return the title of the frame */
  albaString GetFrameTitle();

  // Dock panes //////////////////////////////////////////////////////////////

  /** Create the log panel docked at the bottom of the frame and send the log messages to it */
  void CreateLogPanel();

  /** Create a hidden log, for the applications without the log panel */
  void CreateHiddenLog();

  /** Write the log messages also in the given file: return false if the file cannot be created */
  bool SetLogFile(const char *fileName);

  /** Stop sending the log messages to the log of the frame and delete it */
  void DeleteLog();

  /** Create the time bar and dock it at the bottom of the frame */
  albaGUITimeBar *CreateTimeBar(int id);

  /** Dock an empty toolbar at the top of the frame, separating the wizard progress from the toolbar */
  void AddWizardSeparator();

  /** Add the view area commands at the end of the Window menu: maximize the view and close the view */
  void CreateViewAreaMenu();

  /** Update the view area commands and the list of the open views in the Window menu */
  void UpdateViewAreaMenu();

	/** End rendering progress. */
  void RenderEnd();

//:::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::
#ifdef ALBA_USE_VTK
//:::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::

  /** Redraw the frame. */
  void OnSize(wxSizeEvent& event);

//:::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::
#endif  //ALBA_USE_VTK
//:::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::
protected:
 
	/** Send the men event. */
  void OnMenu(wxCommandEvent& e);

	/** Send the 'Operations' men event. */
  void OnMenuOp(wxCommandEvent& e);

	/** Send the 'Views' men event. */
  void OnMenuView(wxCommandEvent& e);

	/** Send the MENU_FILE_QUIT event. */
  void OnCloseWindow(wxCloseEvent& event);

	/** Redraw sash panels. */
  void OnSashDrag(wxSashEvent& event);

	/** Call LayoutWindow method. */
  void OnLayout(wxCommandEvent& event);

  /** Update the memory status on the status bas , with information that needs to walk the heap (bad performances)*/
  void FreeMemorySizeOnIdle(wxIdleEvent& event);

  /** Send an event to open the msf or zip file. */
  void OnDropFile(wxDropFilesEvent &event);

  /** Redraw widgets on interface. */
  void LayoutWindow();

  /** Create the status bar on main application frame. */
  void CreateStatusbar();
  
  /** Send the 'Wizard' men event. */
  void OnMenuWizard(wxCommandEvent& e);
  /** Return the menu at the given path, creating the missing submenus if create is true; NULL if not found */
  wxMenu *FindMenu(const char *path, bool create);


  albaObserver *m_Listener;

  // added members to handle the progress bar
  bool         *m_Busy;
  wxPanel      *m_BusyPanel;
  wxStaticText *m_BusyLabel;
  wxGauge      *m_Gauge;
  std::vector<int>    m_PBCalls;
  int  m_ID_PBCall;

  int  m_MemoryLimitAlert; ///< Used to alert the user when memory decrease under this limit value.
  bool m_UserAlerted;

  // AUI Layout Manager -  //SIL. 23-may-2006 : 
  albaGUIDockManager    m_DockManager;
  albaWXLog            *m_Logger;

  albaGUIViewArea *m_ViewArea;
  wxToolBar  *m_ToolBar;
  wxMenuItem *m_ViewListSeparator; ///< separator before the list of the open views in the Window menu

  /** Event Table Declaration*/
  DECLARE_EVENT_TABLE()
};
#endif
