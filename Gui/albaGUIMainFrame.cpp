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
//----------------------------------------------------------------------------
// NOTE: Every CPP file in the ALBA must include "albaDefines.h" as first.
// This force to include Window,wxWidgets and VTK exactly in this order.
// Failing in doing this will result in a run-time error saying:
// "Failure#0: The value of ESP was not properly saved across a function call"
//----------------------------------------------------------------------------


#include "albaGUIMainFrame.h"
#include <wx/config.h>
#include "albaGUIViewArea.h"
#include <wx/icon.h>
#include "albaDecl.h"
#include "albaGUIDecl.h"
#include "albaEvent.h"
#include "albaPics.h"
#include "albaAbsLogicManager.h"
#include "albaGUI.h"
#include "albaGUIViewPage.h"
#include "albaGUIFileHistory.h"
#include "albaString.h"
#include <wx/toolbar.h>
#include "albaWXLog.h"
#include "albaGUITimeBar.h"

#ifdef __WIN32__
#include <malloc.h>
#endif
#include "wx/filename.h"


//----------------------------------------------------------------------------
// albaGUIMainFrame
//----------------------------------------------------------------------------
BEGIN_EVENT_TABLE(albaGUIMainFrame, wxFrame)
    EVT_CLOSE(albaGUIMainFrame::OnCloseWindow)
    EVT_DROP_FILES(albaGUIMainFrame::OnDropFile)
	  EVT_MENU_RANGE(WIZARD_START,WIZARD_END,albaGUIMainFrame::OnMenuWizard)
    EVT_MENU_RANGE(MENU_START,MENU_END,albaGUIMainFrame::OnMenu)
		EVT_MENU_RANGE(OP_START,OP_END,albaGUIMainFrame::OnMenuOp)
    EVT_MENU_RANGE(VIEW_START,VIEW_END,albaGUIMainFrame::OnMenuView)
		EVT_MENU_RANGE(wxID_FILE1, wxID_FILE9, albaGUIMainFrame::OnMenu)
    EVT_SIZE(albaGUIMainFrame::OnSize)
END_EVENT_TABLE()



//----------------------------------------------------------------------------
albaGUIMainFrame::albaGUIMainFrame(const char *title, int width, int height)
//----------------------------------------------------------------------------
: wxFrame((wxFrame *)NULL, -1, title, wxDefaultPosition, wxSize(width, height), wxDEFAULT_FRAME_STYLE)
{
  m_Logger = NULL;
  albaSetFrame( this );

  this->SetMinSize(wxSize(600,500)); // m_DockManager cant handle correctly the frame MinSize (yet)
  m_DockManager.SetFrame(this);
	wxDockArt* artProvider = m_DockManager.GetArtProvider();
  artProvider->SetMetric(wxAUI_ART_PANE_BORDER_SIZE,0 );
	
  artProvider->SetColor(wxAUI_ART_INACTIVE_CAPTION_COLOUR, artProvider->GetColor(wxAUI_ART_ACTIVE_CAPTION_GRADIENT_COLOUR));
  artProvider->SetColor(wxAUI_ART_INACTIVE_CAPTION_GRADIENT_COLOUR, artProvider->GetColor(wxAUI_ART_ACTIVE_CAPTION_COLOUR));
  artProvider->SetColor(wxAUI_ART_INACTIVE_CAPTION_TEXT_COLOUR, artProvider->GetColor(wxAUI_ART_ACTIVE_CAPTION_TEXT_COLOUR));
	artProvider->SetMetric(wxAUI_ART_GRADIENT_TYPE, wxAUI_GRADIENT_HORIZONTAL);

  m_ViewArea = new albaGUIViewArea(this);
  m_DockManager.AddPane(m_ViewArea, wxPaneInfo().Name("views").CenterPane().PaneBorder(false));
  m_DockManager.Update();
  
  m_ID_PBCall = 0;
  m_PBCalls.clear();
  m_MemoryLimitAlert = 50; // 50 MB is the default low limit to alert the user.
  m_UserAlerted = false;

  m_Listener = NULL;
  m_ToolBar = NULL;
  m_ViewListSeparator = NULL;
  CreateStatusbar();
  Centre();

#ifdef __WIN32__
  ((wxWindow *)this)->DragAcceptFiles(true);
#endif

  wxIconBundle ib;
  ib.AddIcon( albaPictureFactory::GetPictureFactory()->GetIcon("FRAME_ICON16x16") );
  ib.AddIcon( albaPictureFactory::GetPictureFactory()->GetIcon("FRAME_ICON32x32") );
	ib.AddIcon(albaPictureFactory::GetPictureFactory()->GetIcon("FRAME_ICON64x64"));
	ib.AddIcon(albaPictureFactory::GetPictureFactory()->GetIcon("FRAME_ICON128x128"));
	ib.AddIcon(albaPictureFactory::GetPictureFactory()->GetIcon("FRAME_ICON256x256"));
  SetIcons(ib);

}

//----------------------------------------------------------------------------
albaGUIMainFrame::~albaGUIMainFrame()
//----------------------------------------------------------------------------
{
  m_PBCalls.clear();

  albaSetFrame(NULL);
}
//----------------------------------------------------------------------------
void albaGUIMainFrame::OnMenuWizard(wxCommandEvent& e)
	//----------------------------------------------------------------------------
{ 
	//Tell logic about click on wizard menu
	albaEventMacro(albaEvent(this,MENU_WIZARD,(long)e.GetId()));
}
//----------------------------------------------------------------------------
void albaGUIMainFrame::OnMenu(wxCommandEvent& e)
//----------------------------------------------------------------------------
{ 
	//if(e.GetId() > SASH_START && e.GetId() < SASH_END )
	//  ShowDockPane(e.GetId(), !DockPaneIsShown( (wxWindow*)(e.GetEventObject())) );
	// else
  albaEventMacro(albaEvent(this,e.GetId()));
}
//----------------------------------------------------------------------------
void albaGUIMainFrame::OnMenuOp(wxCommandEvent& e)
//----------------------------------------------------------------------------
{ 
  albaEventMacro(albaEvent(this,MENU_OP,(long)e.GetId()));
}
//----------------------------------------------------------------------------
void albaGUIMainFrame::OnMenuView(wxCommandEvent& e)
//----------------------------------------------------------------------------
{ 
  albaEventMacro(albaEvent(this,VIEW_CREATE,(long)e.GetId()));
}
//----------------------------------------------------------------------------
void albaGUIMainFrame::OnCloseWindow(wxCloseEvent& event)
//----------------------------------------------------------------------------
{ 
  albaEventMacro(albaEvent(this,MENU_FILE_QUIT));
}
//----------------------------------------------------------------------------
void albaGUIMainFrame::OnSize(wxSizeEvent& event)
//----------------------------------------------------------------------------
{ 
  if(m_frameStatusBar) 
  {
    wxRect r;
    m_frameStatusBar->GetFieldRect(4,r);
    m_Gauge->SetPosition(r.GetPosition());
  }
  //event.Skip();
}
//-----------------------------------------------------------
void albaGUIMainFrame::OnDropFile(wxDropFilesEvent &event)
//-----------------------------------------------------------
{
  wxString path, name, ext, *file_list;
  albaString file_to_open;

  int num_files = event.GetNumberOfFiles();
  file_list = event.GetFiles();
  for (int i=0; i< num_files; i++)
  {
    file_to_open = file_list[i];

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
      albaEventMacro(albaEvent(this,IMPORT_FILE,&file_to_open));
    }
  }
}
//----------------------------------------------------------------------------
void albaGUIMainFrame::CreateStatusbar()
//----------------------------------------------------------------------------
{
  static const int widths[]={-1,60,60,60,210,100}; // enlarged the last tab for the "free mem watch" information
	CreateStatusBar(6); 
  m_frameStatusBar->SetStatusWidths(6,widths);
	SetStatusText( _("Welcome"),0);
	SetStatusText( " ",1);
	SetStatusText( " ",2);
	SetStatusText( " ",3);

  // Paolo 10 Jul 2006: due to position correctly the progress bar.
	wxRect pr;
  m_frameStatusBar->GetFieldRect(4,pr);
  m_Busy=false;
	m_Gauge = new wxGauge(m_frameStatusBar, -1, 100,pr.GetPosition(),pr.GetSize(),wxGA_SMOOTH);
	m_Gauge->SetForegroundColour( *wxRED );
  m_Gauge->Show(false);
}

#ifdef __WIN32__
/** 
Determines the total amount of free memory available for the current
application and the size of the largest free block (in bytes) */
size_t GetFreeMemorySize(size_t* pLargest)
{
  MEMORY_BASIC_INFORMATION ssMemInfo;
  memset(&ssMemInfo, 0, sizeof(ssMemInfo));
  ssMemInfo.BaseAddress = (LPVOID)0x10000;    //First 64 KB is reserved

  size_t nTotalMem = 0;
  size_t nLargestFree = 0;
  while (VirtualQuery(ssMemInfo.BaseAddress, &ssMemInfo, sizeof(ssMemInfo)) != 0)
  {    
    if (ssMemInfo.State == MEM_FREE)
    {
      nTotalMem += ssMemInfo.RegionSize;
      if (ssMemInfo.RegionSize > nLargestFree)
        nLargestFree = ssMemInfo.RegionSize;
    }

    ssMemInfo.BaseAddress = ((BYTE*)ssMemInfo.BaseAddress) + ssMemInfo.RegionSize;
    //VirtualQuery returns 0 if the passed address goes into the kernel region
    //which is on top addresses
  }

  //we may have also some free memory in the CRT heap
  _HEAPINFO hinfo;
  int heapstatus;  
  hinfo._pentry = NULL;

  while((heapstatus = _heapwalk(&hinfo)) == _HEAPOK)
  {
    if (hinfo._useflag != _USEDENTRY)
    {
      nTotalMem += hinfo._size;    
      if (hinfo._size > nLargestFree)
        nLargestFree = hinfo._size;      
    }
  }

  if (pLargest != NULL)
    *pLargest = nLargestFree;
  return nTotalMem;
}
#endif

//----------------------------------------------------------------------------
void albaGUIMainFrame::FreeMemorySizeOnIdle(wxIdleEvent& event)
//----------------------------------------------------------------------------
{
#ifdef __WIN32__

  //BES: 30.5.2008 - do not refresh the memory status all the time
  static DWORD dwLastTime = 0;
  DWORD dwCurTime = GetTickCount();
  if (dwCurTime - dwLastTime < 1000)
    return; //1 second is the minimal time

  //BES: 30.5.2008 - GlobalMemoryStatus actually measures available free physical 
  //memory in the whole system, it only tells you that your next memory operations
  //may be slow as some data will have to be swapped on disk and vice versa.
  //it is NOT related to the memory consumption of the running application
  //	MEMORYSTATUS ms;
  //	GlobalMemoryStatus( &ms );         

  size_t nLargest;
  int current_free_memory = (int)(GetFreeMemorySize(&nLargest) / (1024*1024));
  //ms.dwAvailPhys/1000000;

  static bool bShowTotal = false;
  if (bShowTotal)
  {
    //6 seconds for total free
    if ((dwCurTime - dwLastTime) >= 6000)
    {
      dwLastTime = dwCurTime;
      bShowTotal = false;
    }
  }
  else
  {
    //3 seconds for total free
    if ((dwCurTime - dwLastTime) >= 3000)
    {
      dwLastTime = dwCurTime;
      bShowTotal = true;
    }
  }

  wxString s;
  if (bShowTotal)
    s << "free mem: " << current_free_memory << " mb";
  else
    s << "largest: " << (int)(nLargest / (1024*1024)) << " mb";
  SetStatusText(s,5);  
  //GetStatusBar()->SetToolTip(s);
  if (current_free_memory < m_MemoryLimitAlert && !m_UserAlerted)
  {
    m_UserAlerted = true;
    int answere = wxMessageBox(_("Program is running with few free memory!! \nFree memory used by UnDo stack?."), _("Warning"), wxYES_NO);
    if (answere == wxYES)
    {
      // Clear UnDo stack to gain memory.
      if (GetOpManager())
        GetOpManager()->ClearUndoStack();
    }
  }
#endif
}
//-----------------------------------------------------------
void albaGUIMainFrame::Busy()
//-----------------------------------------------------------
{
  SetStatusText("Busy",2);
  SetStatusText("",3);
  m_Gauge->Show(true);
  m_Gauge->SetValue(0);
  Refresh(false);
}
//-----------------------------------------------------------
void albaGUIMainFrame::Ready()
//-----------------------------------------------------------
{
  SetStatusText("",2);
  SetStatusText("",3);
  m_Gauge->Show(false);
  Refresh(false);
}
//-----------------------------------------------------------
void albaGUIMainFrame::ProgressBarShow()
//-----------------------------------------------------------
{
  if (m_PBCalls.size()==0)
  {
    SetStatusText("",0);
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
    SetStatusText("",0);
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
  return m_Gauge->GetValue();
}
//-----------------------------------------------------------
void albaGUIMainFrame::ProgressBarSetVal(int progress)
//-----------------------------------------------------------
{
  if (m_PBCalls.size()>0 && (m_PBCalls.at((m_PBCalls.size()-1)) == m_ID_PBCall) )
  {
    m_Gauge->SetValue(progress);
    SetStatusText(albaString::Format(" %d%% ",progress),3);
    ::wxSafeYield(NULL,true); //fix on bug #2082
  }
}
//-----------------------------------------------------------
void albaGUIMainFrame::ProgressBarSetText(const char *msg)
//-----------------------------------------------------------
{
  if(msg) SetStatusText(msg,0);
}
//-----------------------------------------------------------
void albaGUIMainFrame::RenderStart()
//-----------------------------------------------------------
{
  SetStatusText( "Rendering",1);
}
//-----------------------------------------------------------
void albaGUIMainFrame::RenderEnd()
//-----------------------------------------------------------
{
  SetStatusText( " ",1);
}
//:::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::
#ifdef ALBA_USE_VTK
//:::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::
//-----------------------------------------------------------
void albaGUIMainFrame::OnQuit()
//-----------------------------------------------------------
{
  m_DockManager.UnInit();
}

//:::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::
#endif //ALBA_USE_VTK
//:::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::

/*
//-----------------------------------------------------------
void albaGUIMainFrame::ShowDockSettings()
//-----------------------------------------------------------
{
  m_DockSettings->ShowModal();
}
*/
//-----------------------------------------------------------
void albaGUIMainFrame::AddDockPane(wxWindow *window, wxPaneInfo& pane_info, const wxString &menu, const wxString &subMenu)
//-----------------------------------------------------------
{
  m_DockManager.AddPane(window,pane_info, menu, subMenu);
  m_DockManager.Update();
}
//-----------------------------------------------------------
void albaGUIMainFrame::RemoveDockPane(wxString pane_name)
//-----------------------------------------------------------
{
  wxPaneInfo& pi = m_DockManager.GetPane(pane_name);
  if(pi.IsOk())
  {
    m_DockManager.DetachPane(pi.m_Window);
    m_DockManager.Update();
  }
}
//-----------------------------------------------------------
void albaGUIMainFrame::ShowDockPane(wxString pane_name, bool show)
//-----------------------------------------------------------
{
  wxPaneInfo& pi = m_DockManager.GetPane(pane_name);
  if(pi.IsOk())
  {
    pi.Show( show );
    m_DockManager.Update();
  }
}
//-----------------------------------------------------------
void albaGUIMainFrame::ShowDockPane(wxWindow *window, bool show)
//-----------------------------------------------------------
{
  wxPaneInfo& pi = m_DockManager.GetPane(window);
  if(pi.IsOk())
  {
    pi.Show( show );
    m_DockManager.Update(); // sync the MenuItems check 
  }
}
//-----------------------------------------------------------
bool albaGUIMainFrame::DockPaneIsShown(wxString pane_name)
//-----------------------------------------------------------
{
  wxPaneInfo& pi = m_DockManager.GetPane(pane_name);
  if(pi.IsOk())
    return pi.IsShown();
  return false;
}
//-----------------------------------------------------------
bool albaGUIMainFrame::DockPaneIsShown(wxWindow *window)
//-----------------------------------------------------------
{
  wxPaneInfo& pi = m_DockManager.GetPane(window);
  if(pi.IsOk())
    return pi.IsShown();
  return false;
}

//----------------------------------------------------------------------------
wxMenu *albaGUIMainFrame::FindMenu(const char *path, bool create)
{
	wxMenuBar *menuBar = GetMenuBar();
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
		if (GetMenuBar() == NULL)
			SetMenuBar(new wxMenuBar);
		GetMenuBar()->Append(new wxMenu, path);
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
		albaGUI::AddMenuItem(menu, id, label, icon);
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
	if (GetMenuBar() && GetMenuBar()->FindItem(id))
		GetMenuBar()->Enable(id, enable);
	if (m_ToolBar)
		m_ToolBar->EnableTool(id, enable);
}
//----------------------------------------------------------------------------
void albaGUIMainFrame::CheckCommand(int id, bool check)
{
	wxMenuItem *item = GetMenuBar() ? GetMenuBar()->FindItem(id) : NULL;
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
		m_ToolBar = new wxToolBar(this, MENU_VIEW_TOOLBAR, wxPoint(0, 0), wxSize(-1, -1), wxTB_FLAT | wxTB_NODIVIDER);
		m_ToolBar->SetMargins(0, 0);
		m_ToolBar->SetToolSeparation(2);
		m_ToolBar->SetToolBitmapSize(wxSize(20, 20));
	}
	wxBitmap bitmap = albaPictureFactory::GetPictureFactory()->GetBmp(pictureName);
	if (toggle)
	{
		m_ToolBar->AddCheckTool(id, tooltip, bitmap, wxNullBitmap, tooltip);
		m_ToolBar->ToggleTool(id, pressed);
	}
	else
		m_ToolBar->AddTool(id, tooltip, bitmap);
}
//----------------------------------------------------------------------------
void albaGUIMainFrame::AddToolbarSeparator()
{
	if (m_ToolBar)
		m_ToolBar->AddSeparator();
}
//----------------------------------------------------------------------------
void albaGUIMainFrame::PlugToolbar()
{
	if (m_ToolBar == NULL)
		return;

	m_ToolBar->Realize();
	AddDockPane(m_ToolBar, wxPaneInfo()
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
	albaGUIViewPage *active = m_ViewArea->GetActivePage();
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
	std::vector<albaGUIViewPage *> pages = m_ViewArea->GetPages();
	if (pages.empty() || !windowMenu->FindChildItem(MENU_VIEW_AREA_CLOSE, &pos))
		return;
	m_ViewListSeparator = windowMenu->InsertSeparator(++pos);
	int count = wxMin((int)pages.size(), MENU_VIEW_AREA_LIST_LAST - MENU_VIEW_AREA_LIST_FIRST + 1);
	for (int i = 0; i < count; i++)
	{
		wxString caption = m_ViewArea->GetViewCaption(pages[i]);
		wxString label = i < 9 ? wxString::Format("&%d %s", i + 1, caption) : caption;
		windowMenu->InsertCheckItem(pos + 1 + i, MENU_VIEW_AREA_LIST_FIRST + i, label)->Check(pages[i] == active);
	}
}
//----------------------------------------------------------------------------
void albaGUIMainFrame::SaveLayout()
{
	wxConfig config(wxEmptyString);
	wxRect rect = IsMaximized() ? wxRect(GetPosition(), GetSize()) : GetRect();
	config.Write("Layout_Maximized", IsMaximized());
	config.Write("Layout_X", rect.x);
	config.Write("Layout_Y", rect.y);
	config.Write("Layout_Width", rect.width);
	config.Write("Layout_Height", rect.height);
	config.Write("Layout_Panes", m_DockManager.SavePerspective());
	config.Flush();
}
//----------------------------------------------------------------------------
void albaGUIMainFrame::RestoreLayout()
{
	wxConfig config(wxEmptyString);
	SetMinSize(wxSize(800, 580));

	int x, y, width, height;
	if (config.Read("Layout_X", &x) && config.Read("Layout_Y", &y) && config.Read("Layout_Width", &width) && config.Read("Layout_Height", &height))
		SetSize(wxMax(0, x), wxMax(0, y), width, height);

	wxString perspective;
	if (config.Read("Layout_Panes", &perspective))
	{
		// the panes missing in the saved layout (added in a newer version) keep their visibility
		wxPaneInfoArray &panes = m_DockManager.GetAllPanes();
		std::vector<bool> shown;
		for (int i = 0; i < panes.GetCount(); i++)
			shown.push_back(panes[i].IsShown());

		m_DockManager.LoadPerspective(perspective, false);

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
		wxPaneInfo &timeBar = m_DockManager.GetPane("timebar");
		if (timeBar.IsOk())
			timeBar.Hide();
		m_DockManager.Update();
	}

	bool maximized;
	if (config.Read("Layout_Maximized", &maximized) && maximized)
		Maximize();
}
//----------------------------------------------------------------------------
albaString albaGUIMainFrame::GetFrameTitle()
{
	return albaString(GetTitle().ToAscii());
}
//----------------------------------------------------------------------------
void albaGUIMainFrame::CreateLogPanel()
{
	wxTextCtrl *log = new wxTextCtrl(this, MENU_VIEW_LOGBAR, "", wxPoint(0, 0), wxSize(100, 300), wxTE_MULTILINE);
	m_Logger = new albaWXLog(log);
	delete wxLog::SetActiveTarget(m_Logger);

	AddDockPane(log, wxPaneInfo()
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
	wxTextCtrl *log = new wxTextCtrl(this, -1, "", wxPoint(0, 0), wxSize(100, 300), wxNO_BORDER | wxTE_MULTILINE);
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
	albaGUITimeBar *timeBar = new albaGUITimeBar(this, id);
	AddDockPane(timeBar->GetWindow(), wxPaneInfo()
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
	wxToolBar *separatorBar = new wxToolBar(this, -1, wxPoint(0, 0), wxSize(-1, -1), wxTB_FLAT | wxTB_NODIVIDER);
	separatorBar->SetMargins(0, 0);
	separatorBar->SetToolSeparation(2);
	separatorBar->SetToolBitmapSize(wxSize(20, 20));
	separatorBar->AddSeparator();
	separatorBar->Realize();

	AddDockPane(separatorBar, wxPaneInfo()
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
