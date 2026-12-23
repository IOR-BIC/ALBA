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


#include "albaDefines.h" 
#include "albaIncludeWX.h"
//----------------------------------------------------------------------------
// NOTE: Every CPP file in the ALBA must include "albaDefines.h" as first.
// This force to include Window,wxWidgets and VTK exactly in this order.
// Failing in doing this will result in a run-time error saying:
// "Failure#0: The value of ESP was not properly saved across a function call"
//----------------------------------------------------------------------------


#include "albaGUIWXDecl.h"
#include "albaGUIMainFrame.h"
#include "albaGUIDockManager.h"
#include <wx/config.h>
#include "albaGUIViewArea.h"
#include <wx/icon.h>
#include "albaDecl.h"
#include "albaGUIDecl.h"
#include "albaEvent.h"
#include "albaPics.h"
#include "albaAbsLogicManager.h"
#include "albaGUI.h"
#include "albaGUIFileHistory.h"
#include "albaString.h"
#include <wx/toolbar.h>
#include "albaWXLog.h"
#include "albaGUITimeBar.h"

#include "wx/filename.h"


//----------------------------------------------------------------------------
/** Window of the main frame: it sends the events of the menus and of the window to the listener of the frame,
  and deletes the frame when it is destroyed */
class albaGUIMainFrameWX : public wxFrame, public albaServiceClient
{
public:
	albaGUIMainFrameWX(const char *title, int width, int height, albaGUIMainFrame *owner);
	virtual ~albaGUIMainFrameWX();

	wxGauge *m_Gauge; ///< progress bar in the status bar

protected:
	/** Send an event to the listener of the frame */
	void SendEvent(int id, long arg = 0);

	/** The menus of files and commands */
	void OnMenu(wxCommandEvent &e) { SendEvent(e.GetId()); }
	void OnMenuOp(wxCommandEvent &e) { SendEvent(MENU_OP, e.GetId()); }
	void OnMenuView(wxCommandEvent &e) { SendEvent(VIEW_CREATE, e.GetId()); }
	void OnMenuWizard(wxCommandEvent &e) { SendEvent(MENU_WIZARD, e.GetId()); }

	/** The logic decides if the application can be closed */
	void OnCloseWindow(wxCloseEvent &event) { SendEvent(MENU_FILE_QUIT); }

	/** The dock manager places the contents of the frame */
	void OnSize(wxSizeEvent &event) {}

	/** Open the dropped msf file or import the dropped files */
	void OnDropFile(wxDropFilesEvent &event);

	/** Called by wx when the frame is resized: the progress bar follows its field of the status bar */
	virtual void PositionStatusBar();

	albaGUIMainFrame *m_Owner;

	DECLARE_EVENT_TABLE()
};

BEGIN_EVENT_TABLE(albaGUIMainFrameWX, wxFrame)
	EVT_CLOSE(albaGUIMainFrameWX::OnCloseWindow)
	EVT_DROP_FILES(albaGUIMainFrameWX::OnDropFile)
	EVT_MENU_RANGE(WIZARD_START, WIZARD_END, albaGUIMainFrameWX::OnMenuWizard)
	EVT_MENU_RANGE(MENU_START, MENU_END, albaGUIMainFrameWX::OnMenu)
	EVT_MENU_RANGE(OP_START, OP_END, albaGUIMainFrameWX::OnMenuOp)
	EVT_MENU_RANGE(VIEW_START, VIEW_END, albaGUIMainFrameWX::OnMenuView)
	EVT_MENU_RANGE(wxID_FILE1, wxID_FILE9, albaGUIMainFrameWX::OnMenu)
	EVT_SIZE(albaGUIMainFrameWX::OnSize)
END_EVENT_TABLE()

//----------------------------------------------------------------------------
albaGUIMainFrameWX::albaGUIMainFrameWX(const char *title, int width, int height, albaGUIMainFrame *owner)
	: wxFrame((wxFrame *)NULL, -1, title, wxDefaultPosition, wxSize(width, height), wxDEFAULT_FRAME_STYLE)
{
	m_Gauge = NULL;
	m_Owner = owner;
}
//----------------------------------------------------------------------------
albaGUIMainFrameWX::~albaGUIMainFrameWX()
{
	delete m_Owner;
}
//----------------------------------------------------------------------------
void albaGUIMainFrameWX::SendEvent(int id, long arg)
{
	if (m_Owner->m_Listener)
	{
		albaEvent e(m_Owner, id, arg);
		m_Owner->m_Listener->OnEvent(&e);
	}
}
//----------------------------------------------------------------------------
void albaGUIMainFrameWX::PositionStatusBar()
{
	wxFrame::PositionStatusBar();
	wxRect rect;
	if (m_Gauge && m_frameStatusBar && m_frameStatusBar->GetFieldRect(4, rect))
		m_Gauge->SetPosition(rect.GetPosition());
}
//-----------------------------------------------------------
void albaGUIMainFrameWX::OnDropFile(wxDropFilesEvent &event)
//-----------------------------------------------------------
{
  wxString path, name, ext, *file_list;
  albaString file_to_open;

  int num_files = event.GetNumberOfFiles();
  file_list = event.GetFiles();
  for (int i=0; i< num_files; i++)
  {
    file_to_open = albaFromWxString(file_list[i]);

    wxFileName::SplitPath(file_list[i],&path, &name, &ext);

		albaString zippedExt;
		const char *archExt = GetLogicManager()->GetMsfFileExtension();
		zippedExt.Printf("z%s", archExt);

		//Accept msf, zmsf and specific app extensions 
    if (ext == "msf" || ext == "zmsf" || ext == archExt || ext == zippedExt.GetCStr())
    {
      GetLogicManager()->FileOpen(file_to_open.GetCStr());
      return;
    }
    else
    {
      if (m_Owner->m_Listener)
      {
        albaEvent e(m_Owner, IMPORT_FILE, &file_to_open);
        m_Owner->m_Listener->OnEvent(&e);
      }
    }
  }
}
//----------------------------------------------------------------------------
// albaGUIMainFrame
//----------------------------------------------------------------------------
wxFrame *albaGUIWindow(albaGUIMainFrame *frame)
{
	return frame ? frame->m_Window : NULL;
}
//----------------------------------------------------------------------------
albaGUIDockManager *albaGUIGetDockManager(albaGUIMainFrame *frame)
{
	return frame->m_DockManager;
}
//----------------------------------------------------------------------------
void albaGUIAddDockPane(albaGUIMainFrame *frame, wxWindow *window, wxPaneInfo &paneInfo)
{
	albaGUIDockManager *dockManager = albaGUIGetDockManager(frame);
	dockManager->AddPane(window, paneInfo);
	dockManager->Update();
}
//----------------------------------------------------------------------------
albaGUIMainFrame::albaGUIMainFrame(const char *title, int width, int height)
//----------------------------------------------------------------------------
{
  m_Listener = NULL;
  m_Logger = NULL;
  m_Window = new albaGUIMainFrameWX(title, width, height, this);
  albaSetFrame(m_Window);

  m_Window->SetMinSize(wxSize(600,500)); // m_DockManager cant handle correctly the frame MinSize (yet)
  m_DockManager = new albaGUIDockManager;
  m_DockManager->SetFrame(m_Window);
	wxDockArt* artProvider = m_DockManager->GetArtProvider();
  artProvider->SetMetric(wxAUI_ART_PANE_BORDER_SIZE,0 );
	
  artProvider->SetColor(wxAUI_ART_INACTIVE_CAPTION_COLOUR, artProvider->GetColor(wxAUI_ART_ACTIVE_CAPTION_GRADIENT_COLOUR));
  artProvider->SetColor(wxAUI_ART_INACTIVE_CAPTION_GRADIENT_COLOUR, artProvider->GetColor(wxAUI_ART_ACTIVE_CAPTION_COLOUR));
  artProvider->SetColor(wxAUI_ART_INACTIVE_CAPTION_TEXT_COLOUR, artProvider->GetColor(wxAUI_ART_ACTIVE_CAPTION_TEXT_COLOUR));
	artProvider->SetMetric(wxAUI_ART_GRADIENT_TYPE, wxAUI_GRADIENT_HORIZONTAL);

  m_ViewArea = new albaGUIViewArea(m_Window);
  m_DockManager->AddPane(m_ViewArea->GetWindow(), wxPaneInfo().Name("views").CenterPane().PaneBorder(false));
  m_DockManager->Update();
  
  m_ID_PBCall = 0;
  m_PBCalls.clear();
  m_ToolBar = NULL;
  m_ViewListSeparator = NULL;
  CreateStatusbar();
  m_Window->Centre();

#ifdef __WIN32__
  m_Window->DragAcceptFiles(true);
#endif

  // the icons are registered by the application, which can give only some of the sizes
  wxIconBundle ib;
  const char *iconNames[] = { "FRAME_ICON16x16", "FRAME_ICON32x32", "FRAME_ICON64x64", "FRAME_ICON128x128", "FRAME_ICON256x256" };
  for (int i = 0; i < 5; i++)
  {
    wxIcon icon = albaGetIcon(iconNames[i]);
    if (icon.IsOk())
      ib.AddIcon(icon);
  }
  m_Window->SetIcons(ib);
}

//----------------------------------------------------------------------------
albaGUIMainFrame::~albaGUIMainFrame()
//----------------------------------------------------------------------------
{
  albaSetFrame(NULL);
  delete m_DockManager;
}
//----------------------------------------------------------------------------
void albaGUIMainFrame::CreateStatusbar()
//----------------------------------------------------------------------------
{
  static const int widths[]={-1,60,60,60,210,100}; // enlarged the last tab for the "free mem watch" information
	wxStatusBar *statusBar = m_Window->CreateStatusBar(6);
  statusBar->SetStatusWidths(6,widths);
	m_Window->SetStatusText("Welcome",0);
	m_Window->SetStatusText( " ",1);
	m_Window->SetStatusText( " ",2);
	m_Window->SetStatusText( " ",3);

  // Paolo 10 Jul 2006: due to position correctly the progress bar.
	wxRect pr;
  statusBar->GetFieldRect(4,pr);
	m_Window->m_Gauge = new wxGauge(statusBar, -1, 100,pr.GetPosition(),pr.GetSize(),wxGA_SMOOTH);
	m_Window->m_Gauge->SetForegroundColour( *wxRED );
  m_Window->m_Gauge->Show(false);
}
//-----------------------------------------------------------
void albaGUIMainFrame::Busy()
//-----------------------------------------------------------
{
  m_Window->SetStatusText("Busy",2);
  m_Window->SetStatusText("",3);
  m_Window->m_Gauge->Show(true);
  m_Window->m_Gauge->SetValue(0);
  m_Window->Refresh(false);
}
//-----------------------------------------------------------
void albaGUIMainFrame::Ready()
//-----------------------------------------------------------
{
  m_Window->SetStatusText("",2);
  m_Window->SetStatusText("",3);
  m_Window->m_Gauge->Show(false);
  m_Window->Refresh(false);
}
//-----------------------------------------------------------
void albaGUIMainFrame::ProgressBarShow()
//-----------------------------------------------------------
{
  if (m_PBCalls.size()==0)
  {
    m_Window->SetStatusText("",0);
    Busy();
    m_PBCalls.push_back(m_ID_PBCall);
  }
  else
  {
    m_ID_PBCall++;
  }
}
//-----------------------------------------------------------
void albaGUIMainFrame::ProgressBarHide()
//-----------------------------------------------------------
{
  if (m_PBCalls.size()>0 && (m_PBCalls.at((m_PBCalls.size()-1)) == m_ID_PBCall) )
  {
    m_Window->SetStatusText("",0);
    Ready();
    m_PBCalls.pop_back();
  }
  else
  {
    m_ID_PBCall--;
  }
}
//-----------------------------------------------------------
int albaGUIMainFrame::ProgressBarGetStatus()
//-----------------------------------------------------------
{
  return m_Window->m_Gauge->GetValue();
}
//-----------------------------------------------------------
void albaGUIMainFrame::ProgressBarSetVal(int progress)
//-----------------------------------------------------------
{
  if (m_PBCalls.size()>0 && (m_PBCalls.at((m_PBCalls.size()-1)) == m_ID_PBCall) )
  {
    m_Window->m_Gauge->SetValue(progress);
    m_Window->SetStatusText(albaString::Format(" %d%% ",progress).GetCStr(),3);
    ::wxSafeYield(NULL,true); //fix on bug #2082
  }
}
//-----------------------------------------------------------
void albaGUIMainFrame::ProgressBarSetText(const char *msg)
//-----------------------------------------------------------
{
  if(msg) m_Window->SetStatusText(msg,0);
}
//-----------------------------------------------------------
void albaGUIMainFrame::RenderStart()
//-----------------------------------------------------------
{
  m_Window->SetStatusText( "Rendering",1);
}
//-----------------------------------------------------------
void albaGUIMainFrame::RenderEnd()
//-----------------------------------------------------------
{
  m_Window->SetStatusText( " ",1);
}
//-----------------------------------------------------------
void albaGUIMainFrame::OnQuit()
{
  m_DockManager->UnInit();
}
//-----------------------------------------------------------
void albaGUIMainFrame::Show(bool show)
{
  m_Window->Show(show);
}
//-----------------------------------------------------------
void albaGUIMainFrame::Maximize()
{
  m_Window->Maximize();
}
//-----------------------------------------------------------
void albaGUIMainFrame::Destroy()
{
  m_Window->Destroy();
}
//-----------------------------------------------------------
void albaGUIMainFrame::SetTitle(const char *title)
{
  m_Window->SetTitle(title);
}
//-----------------------------------------------------------
void albaGUIMainFrame::RemoveDockPane(const char *paneName)
{
  wxPaneInfo &pane = m_DockManager->GetPane(paneName);
  if (pane.IsOk())
  {
    m_DockManager->DetachPane(pane.m_Window);
    m_DockManager->Update();
  }
}
//-----------------------------------------------------------
void albaGUIMainFrame::ShowDockPane(const char *paneName, bool show)
{
  wxPaneInfo &pane = m_DockManager->GetPane(paneName);
  if (pane.IsOk())
  {
    pane.Show(show);
    m_DockManager->Update(); // sync the MenuItems check
  }
}
//-----------------------------------------------------------
bool albaGUIMainFrame::DockPaneIsShown(const char *paneName)
{
  wxPaneInfo &pane = m_DockManager->GetPane(paneName);
  return pane.IsOk() && pane.IsShown();
}
//----------------------------------------------------------------------------
wxMenu *albaGUIMainFrame::FindMenu(const char *path, bool create)
{
	wxMenuBar *menuBar = m_Window->GetMenuBar();
	if (menuBar == NULL || path == NULL)
		return NULL;

	std::vector<albaString> labels = albaString(path).Tokenize("/");
	if (labels.empty())
		return NULL;

	int index = menuBar->FindMenu(labels[0].GetCStr());
	if (index == wxNOT_FOUND)
		return NULL;

	// wxMenu::FindItem(label) is not used because it also searches inside the submenus and can return
	// an item with the label of the submenu (e.g. the "Segmentation" operation inside the "Segmentation" menu)
	wxMenu *menu = menuBar->GetMenu(index);
	for (int i = 1; i < labels.size(); i++)
	{
		wxString label = wxMenuItem::GetLabelText(labels[i].GetCStr());
		wxMenu *subMenu = NULL;
		wxMenuItemList &items = menu->GetMenuItems();
		for (wxMenuItemList::iterator it = items.begin(); it != items.end() && subMenu == NULL; ++it)
			if ((*it)->IsSubMenu() && (*it)->GetItemLabelText() == label)
				subMenu = (*it)->GetSubMenu();

		if (subMenu == NULL)
		{
			if (!create)
				return NULL;
			subMenu = new wxMenu;
			menu->AppendSubMenu(subMenu, labels[i].GetCStr());
		}
		menu = subMenu;
	}
	return menu;
}
//----------------------------------------------------------------------------
void albaGUIMainFrame::AddMenu(const char *path)
{
	albaString menuPath = path;
	int pos = menuPath.FindLast("/");
	if (pos < 0)
	{
		if (m_Window->GetMenuBar() == NULL)
			m_Window->SetMenuBar(new wxMenuBar);
		m_Window->GetMenuBar()->Append(new wxMenu, path);
	}
	else
	{
		wxMenu *menu = FindMenu(menuPath.SubString(0, pos - 1).GetCStr(), false);
		if (menu)
			menu->AppendSubMenu(new wxMenu, menuPath.SubString(pos + 1, menuPath.Length() - 1).GetCStr());
	}
}
//----------------------------------------------------------------------------
void albaGUIMainFrame::AddMenuItem(const char *path, int id, const char *label, char **icon, bool checkItem)
{
	wxMenu *menu = FindMenu(path, true);
	if (menu == NULL)
		return;
	if (checkItem)
		menu->AppendCheckItem(id, label);
	else
		albaAddMenuItem(menu, id, label, icon);
}
//----------------------------------------------------------------------------
void albaGUIMainFrame::AddMenuSeparator(const char *path)
{
	wxMenu *menu = FindMenu(path, false);
	if (menu)
		menu->AppendSeparator();
}
//----------------------------------------------------------------------------
bool albaGUIMainFrame::HasMenu(const char *path)
{
	return FindMenu(path, false) != NULL;
}
//----------------------------------------------------------------------------
void albaGUIMainFrame::SetFileHistoryMenu(albaGUIFileHistory *history, const char *path)
{
	wxMenu *menu = FindMenu(path, false);
	if (history && menu)
		history->UseMenu(menu);
}
//----------------------------------------------------------------------------
void albaGUIMainFrame::EnableCommand(int id, bool enable)
{
	// the items are always searched because during the shutdown they may be already destroyed
	if (m_Window->GetMenuBar() && m_Window->GetMenuBar()->FindItem(id))
		m_Window->GetMenuBar()->Enable(id, enable);
	if (m_ToolBar)
		m_ToolBar->EnableTool(id, enable);
}
//----------------------------------------------------------------------------
void albaGUIMainFrame::CheckCommand(int id, bool check)
{
	wxMenuItem *item = m_Window->GetMenuBar() ? m_Window->GetMenuBar()->FindItem(id) : NULL;
	if (item && item->IsCheckable())
		item->Check(check);
	if (m_ToolBar)
		m_ToolBar->ToggleTool(id, check);
}
//----------------------------------------------------------------------------
void albaGUIMainFrame::AddToolbarItem(int id, const char *tooltip, const char *pictureName, bool toggle, bool pressed)
{
	if (m_ToolBar == NULL)
	{
		m_ToolBar = new wxToolBar(m_Window, MENU_VIEW_TOOLBAR, wxPoint(0, 0), wxSize(-1, -1), wxTB_FLAT | wxTB_NODIVIDER);
		m_ToolBar->SetMargins(0, 0);
		m_ToolBar->SetToolSeparation(2);
		m_ToolBar->SetToolBitmapSize(wxSize(20, 20));
	}
	wxBitmap bitmap = albaGetBitmap(pictureName);
	if (toggle)
	{
		m_ToolBar->AddCheckTool(id, tooltip, bitmap, wxNullBitmap, tooltip);
		m_ToolBar->ToggleTool(id, pressed);
	}
	else
		m_ToolBar->AddTool(id, tooltip, bitmap, tooltip);
}
//----------------------------------------------------------------------------
void albaGUIMainFrame::AddToolbarSeparator()
{
	if (m_ToolBar)
		m_ToolBar->AddSeparator();
}
//----------------------------------------------------------------------------
void albaGUIMainFrame::SetToolbarItem(int id, const char *tooltip, const char *pictureName)
{
	wxToolBarToolBase *tool = m_ToolBar ? m_ToolBar->FindById(id) : NULL;
	if (tool == NULL)
		return;

	tool->SetLabel(tooltip);
	m_ToolBar->SetToolShortHelp(id, tooltip);
	m_ToolBar->SetToolNormalBitmap(id, albaGetBitmap(pictureName)); // it redraws the toolbar
}
//----------------------------------------------------------------------------
void albaGUIMainFrame::PlugToolbar()
{
	if (m_ToolBar == NULL)
		return;

	m_ToolBar->Realize();
	albaGUIAddDockPane(this, m_ToolBar, wxPaneInfo()
		.Name("toolbar")
		.Caption(wxT("Toolbar"))
		.Top()
		.Layer(2)
		.ToolbarPane()
		.LeftDockable(false)
		.RightDockable(false)
		.Floatable(false)
		.Movable(false)
		.Gripper(false)
	);
}
//----------------------------------------------------------------------------
void albaGUIMainFrame::CreateViewAreaMenu()
{
	wxMenu *windowMenu = FindMenu("Window", false);
	if (windowMenu == NULL)
		return;
	if (windowMenu->GetMenuItemCount() > 0)
		windowMenu->AppendSeparator();
	windowMenu->AppendCheckItem(MENU_VIEW_AREA_MAXIMIZE, "Maximized view\tCtrl+M");
	windowMenu->Append(MENU_VIEW_AREA_CLOSE, "Close view\tCtrl+F4");
}
//----------------------------------------------------------------------------
void albaGUIMainFrame::UpdateViewAreaMenu()
{
	albaView *active = m_ViewArea->GetActiveView();
	CheckCommand(MENU_VIEW_AREA_MAXIMIZE, m_ViewArea->IsMaximized());
	EnableCommand(MENU_VIEW_AREA_CLOSE, active != NULL);

	wxMenu *windowMenu = FindMenu("Window", false);
	if (windowMenu == NULL)
		return;

	// The list of the open views follows the Close view item, after a separator
	for (int id = MENU_VIEW_AREA_LIST_FIRST; id <= MENU_VIEW_AREA_LIST_LAST; id++)
		if (windowMenu->FindChildItem(id))
			windowMenu->Destroy(id);
	if (m_ViewListSeparator)
		windowMenu->Destroy(m_ViewListSeparator);
	m_ViewListSeparator = NULL;

	size_t pos;
	std::vector<albaView *> views = m_ViewArea->GetViews();
	if (views.empty() || !windowMenu->FindChildItem(MENU_VIEW_AREA_CLOSE, &pos))
		return;
	m_ViewListSeparator = windowMenu->InsertSeparator(++pos);
	int count = wxMin((int)views.size(), MENU_VIEW_AREA_LIST_LAST - MENU_VIEW_AREA_LIST_FIRST + 1);
	for (int i = 0; i < count; i++)
	{
		wxString caption = m_ViewArea->GetViewCaption(views[i]).GetCStr();
		wxString label = i < 9 ? wxString::Format("&%d %s", i + 1, caption) : caption;
		windowMenu->InsertCheckItem(pos + 1 + i, MENU_VIEW_AREA_LIST_FIRST + i, label)->Check(views[i] == active);
	}
}
//----------------------------------------------------------------------------
void albaGUIMainFrame::SaveLayout()
{
	wxConfig config(wxEmptyString);
	wxRect rect = m_Window->IsMaximized() ? wxRect(m_Window->GetPosition(), m_Window->GetSize()) : m_Window->GetRect();
	config.Write("Layout_Maximized", m_Window->IsMaximized());
	config.Write("Layout_X", rect.x);
	config.Write("Layout_Y", rect.y);
	config.Write("Layout_Width", rect.width);
	config.Write("Layout_Height", rect.height);
	config.Write("Layout_Panes", m_DockManager->SavePerspective());
	config.Flush();
}
//----------------------------------------------------------------------------
void albaGUIMainFrame::RestoreLayout()
{
	wxConfig config(wxEmptyString);
	m_Window->SetMinSize(wxSize(800, 580));

	int x, y, width, height;
	if (config.Read("Layout_X", &x) && config.Read("Layout_Y", &y) && config.Read("Layout_Width", &width) && config.Read("Layout_Height", &height))
		m_Window->SetSize(wxMax(0, x), wxMax(0, y), width, height);

	wxString perspective;
	if (config.Read("Layout_Panes", &perspective))
	{
		// the panes missing in the saved layout (added in a newer version) keep their visibility
		wxPaneInfoArray &panes = m_DockManager->GetAllPanes();
		std::vector<bool> shown;
		for (int i = 0; i < panes.GetCount(); i++)
			shown.push_back(panes[i].IsShown());

		m_DockManager->LoadPerspective(perspective, false);

		for (int i = 0; i < panes.GetCount(); i++)
		{
			wxPaneInfo &pane = panes[i];
			if (!perspective.Contains("name=" + pane.m_Name + ";"))
				pane.Show(shown[i]);
			// the toolbars get the size of their current buttons
			if (pane.IsToolbar() && pane.m_Window)
				pane.BestSize(pane.m_Window->GetBestSize());
		}
		// the time bar is shown only when the data change in time
		wxPaneInfo &timeBar = m_DockManager->GetPane("timebar");
		if (timeBar.IsOk())
			timeBar.Hide();
		m_DockManager->Update();
	}

	bool maximized;
	if (config.Read("Layout_Maximized", &maximized) && maximized)
		m_Window->Maximize();
}
//----------------------------------------------------------------------------
albaString albaGUIMainFrame::GetFrameTitle()
{
	return albaString(m_Window->GetTitle().ToAscii());
}
//----------------------------------------------------------------------------
void albaGUIMainFrame::CreateLogPanel()
{
	wxTextCtrl *log = new wxTextCtrl(m_Window, MENU_VIEW_LOGBAR, "", wxPoint(0, 0), wxSize(100, 300), wxTE_MULTILINE);
	m_Logger = new albaWXLog(log);
	delete wxLog::SetActiveTarget(m_Logger);

	albaGUIAddDockPane(this, log, wxPaneInfo()
		.Name("logbar")
		.Caption(wxT("Log Panel"))
		.Bottom()
		.Layer(0)
		.MinSize(100, 10)
		.TopDockable(false) // docked on the top side it could be placed beside the toolbar
	);
}
//----------------------------------------------------------------------------
void albaGUIMainFrame::CreateHiddenLog()
{
	wxTextCtrl *log = new wxTextCtrl(m_Window, -1, "", wxPoint(0, 0), wxSize(100, 300), wxNO_BORDER | wxTE_MULTILINE);
	log->Show(false);
	m_Logger = new albaWXLog(log);
	delete wxLog::SetActiveTarget(m_Logger);
}
//----------------------------------------------------------------------------
bool albaGUIMainFrame::SetLogFile(const char *fileName)
{
	if (m_Logger == NULL)
		return false;
	m_Logger->LogToFile(true);
	return m_Logger->SetFileName(fileName) != ALBA_ERROR;
}
//----------------------------------------------------------------------------
void albaGUIMainFrame::DeleteLog()
{
	delete wxLog::SetActiveTarget(NULL);
	m_Logger = NULL;
}
//----------------------------------------------------------------------------
albaGUITimeBar *albaGUIMainFrame::CreateTimeBar(int id)
{
	albaGUITimeBar *timeBar = new albaGUITimeBar(m_Window, id);
	albaGUIAddDockPane(this, timeBar->GetWindow(), wxPaneInfo()
		.Name("timebar")
		.Caption(wxT("Time Bar"))
		.Bottom()
		.Row(1)
		.Layer(2)
		.ToolbarPane()
		.LeftDockable(false)
		.RightDockable(false)
		.MinSize(100, 22)
		.Floatable(false)
		.Gripper(false)
		.Resizable(false)
		.Movable(false)
	);
	return timeBar;
}
//----------------------------------------------------------------------------
void albaGUIMainFrame::AddWizardSeparator()
{
	wxToolBar *separatorBar = new wxToolBar(m_Window, -1, wxPoint(0, 0), wxSize(-1, -1), wxTB_FLAT | wxTB_NODIVIDER);
	separatorBar->SetMargins(0, 0);
	separatorBar->SetToolSeparation(2);
	separatorBar->SetToolBitmapSize(wxSize(20, 20));
	separatorBar->AddSeparator();
	separatorBar->Realize();

	albaGUIAddDockPane(this, separatorBar, wxPaneInfo()
		.Name("wizardseparator")
		.Top()
		.Layer(2)
		.ToolbarPane()
		.LeftDockable(false)
		.RightDockable(false)
		.Floatable(false)
		.Movable(false)
		.Gripper(false)
	);
}
