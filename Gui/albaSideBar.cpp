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


#include "albaDefines.h" 
#include "albaIncludeWX.h"
//----------------------------------------------------------------------------
// NOTE: Every CPP file in the ALBA must include "albaDefines.h" as first.
// This force to include Window,wxWidgets and VTK exactly in this order.
// Failing in doing this will result in a run-time error saying:
// "Failure#0: The value of ESP was not properly saved across a function call"
//----------------------------------------------------------------------------

#include "albaSideBar.h"
#include <wx/notebook.h>
#include <wx/splitter.h>
#include "albaView.h"
#include "albaViewVTK.h"
#include "albaPipe.h"
#include "albaGUI.h"
#include "albaGUIHolder.h"
#include "albaGUIPanelStack.h"
#include "albaGUIPanel.h"
#include "albaGUINamedPanel.h"
#include "albaGUIVMETree.h"
#include "albaGUIDecl.h"

#include "albaVME.h"
#include "albaVMEOutput.h"
#include "albaVMERoot.h"
#include "albaGUIVMEChooser.h"
#include "albaGUIDialogFindVme.h"
#include "albaGUIDockManager.h"
#include "albaGUIWXDecl.h"


//----------------------------------------------------------------------------
albaSideBar::albaSideBar(albaGUIMainFrame* parent, int id, albaObserver *Listener, long flags, const char *viewSettingsTitle)
{
  m_SelectedVme  = NULL;
  m_SelectedView = NULL;
  m_CurrentVmeGui = NULL;
	m_CurrentVmeOutputGui = NULL;
  m_CurrentPipeGui = NULL;
	m_AppendingGUI = NULL;
  m_Listener = Listener;
  m_Frame = parent;
  m_Flags = flags;
	m_LeftNotebook = NULL;
	m_VmeNotebook = NULL;
	m_SideSplittedPanel = NULL;
	m_VmePipePanel = NULL;
	m_VmePanel = NULL;

	bool noTree = (flags & SIDEBAR_NO_TREE) != 0;
	bool doubleNotebook = (flags & SIDEBAR_DOUBLE_NOTEBOOK) && !noTree;

  m_Notebook = new wxNotebook(albaGUIWindow(parent),id);
  m_Notebook->SetFont(wxFont(wxSystemSettings::GetFont(wxSYS_DEFAULT_GUI_FONT)));

	// tree
	if(doubleNotebook)
	{
		m_SideSplittedPanel = new wxSplitterWindow(m_Notebook, -1, wxDefaultPosition, wxSize(-1,-1), wxSP_3D | wxSP_LIVE_UPDATE);
		m_Tree = new albaGUIVMETree(m_SideSplittedPanel,-1,false,true);
	}
	else
		m_Tree = new albaGUIVMETree(m_Notebook,-1,false,true);

	m_Tree->SetListener(Listener);
  m_Tree->SetSize(-1,300);
	m_Tree->SetTitle(" vme hierarchy: ");
	if(noTree)
		m_Tree->Hide(); // not in a page: it still gives the nodes to VmeChoose and FindVME
	else if(doubleNotebook)
		m_Notebook->AddPage(m_SideSplittedPanel,"Data tree",true);
	else 
		m_Notebook->AddPage(m_Tree,"Data tree",true);

  // view settings, in a page or in a pane on the left
	if (flags & SIDEBAR_VIEW_SETTINGS_LEFT_PANE)
	{
		CreateLeftPane(viewSettingsTitle);
		m_ViewPropertyPanel = new albaGUIHolder(m_LeftNotebook, false, true);
		m_LeftNotebook->AddPage(m_ViewPropertyPanel->GetPanel(), viewSettingsTitle);
	}
	else
	{
		m_ViewPropertyPanel = new albaGUIHolder(m_Notebook, false, true);
		m_Notebook->AddPage(m_ViewPropertyPanel->GetPanel(), viewSettingsTitle);
	}
  m_ViewPropertyPanel->SetTitle("No view selected:");

  // operations
  m_OpPanel  = new albaGUIPanelStack(m_Notebook ,-1);
  albaGUINamedPanel *empty_op = new albaGUINamedPanel(m_OpPanel ,-1,false,true);
  empty_op->SetTitle(" No operation running:");
  m_OpPanel->Push(empty_op);
  m_Notebook->AddPage(m_OpPanel ,"Operation");

	// VME and visual pipe
  if (doubleNotebook)
  {
    m_VmeNotebook = new wxNotebook(m_SideSplittedPanel,-1);
    m_VmeNotebook->SetFont(wxFont(wxSystemSettings::GetFont(wxSYS_DEFAULT_GUI_FONT)));

    m_VmePipePanel = new albaGUIHolder(m_VmeNotebook,false,true);
    m_VmeNotebook->AddPage(m_VmePipePanel->GetPanel()," Visual props ");
   
		m_VmePanel = new albaGUIHolder(m_VmeNotebook,false,true);
    m_VmeNotebook->AddPage(m_VmePanel->GetPanel(),"VME");

    m_SideSplittedPanel->SetMinimumPaneSize(50);
    m_SideSplittedPanel->SplitHorizontally(m_Tree,m_VmeNotebook);
  }
  else if (!noTree)
  {
    m_VmePanel = new albaGUIHolder(m_Notebook,false,true);
    m_Notebook->AddPage(m_VmePanel->GetPanel() ,"VME");
  }

	albaGUIAddDockPane(parent, m_Notebook, wxPaneInfo()
		.Name("sidebar")
		.Caption(wxT("Control Panel"))
		.Right()
		.Layer(2)
		.MinSize(240, 450)
		.TopDockable(false)
		.BottomDockable(false)
	);
}
//----------------------------------------------------------------------------
void albaSideBar::CreateLeftPane(const char *caption)
{
	m_LeftNotebook = new wxNotebook(albaGUIWindow(m_Frame), -1);
	m_LeftNotebook->SetFont(wxFont(wxSystemSettings::GetFont(wxSYS_DEFAULT_GUI_FONT)));

	albaGUIAddDockPane(m_Frame, m_LeftNotebook, wxPaneInfo()
		.Name("sidebarLeft")
		.Caption(caption)
		.Left()
		.Layer(2)
		.MinSize(240, 450)
		.TopDockable(false)
		.BottomDockable(false)
	);
}
//----------------------------------------------------------------------------
albaGUIHolder *albaSideBar::AddGuiPage(const char *title, bool leftPane, int position)
{
	if (leftPane && m_LeftNotebook == NULL)
		CreateLeftPane(title);

	wxNotebook *notebook = leftPane ? m_LeftNotebook : m_Notebook;
	int pageCount = notebook->GetPageCount();
	if (position < 0 || position > pageCount)
		position = pageCount;

	albaGUIHolder *page = new albaGUIHolder(notebook, false, true);
	page->SetTitle("");
	notebook->InsertPage(position, page->GetPanel(), title, position == 0);
	return page;
}
//----------------------------------------------------------------------------
void albaSideBar::SelectGuiPage(albaGUIHolder *page)
{
	int position = m_Notebook->FindPage(page->GetPanel());
	if (position != wxNOT_FOUND)
		m_Notebook->SetSelection(position);
	else if (m_LeftNotebook && (position = m_LeftNotebook->FindPage(page->GetPanel())) != wxNOT_FOUND)
		m_LeftNotebook->SetSelection(position);
}
//----------------------------------------------------------------------------
albaSideBar::~albaSideBar() 
{
}
//----------------------------------------------------------------------------
void albaSideBar::OpShowGui(albaGUIHolder *holder)
{
	m_Notebook->Show(true);
	m_Notebook->SetSelection(m_Notebook->FindPage(m_OpPanel));
	m_OpPanel->Push(holder->GetPanel());
}
//----------------------------------------------------------------------------
void albaSideBar::OpHideGui()
{
	m_OpPanel->Pop();
	m_Notebook->SetSelection(0);
}
//----------------------------------------------------------------------------
void albaSideBar::ViewSelect(albaView *view)
//----------------------------------------------------------------------------
{
	m_Tree->ViewSelected(view);
	if(view && ShowViewSettings(view))
	{
		albaString s = " ";
		s << albaStripMenuCodes(view->GetLabel()) << " props:";
		m_ViewPropertyPanel->SetTitle(s.GetCStr());
		albaGUI *gui = view->GetGui();
		if(gui) 
			m_ViewPropertyPanel->Put(gui);
		else
			m_ViewPropertyPanel->RemoveCurrentGui();
	}
	else
	{
    m_ViewPropertyPanel->SetTitle("No view selected:");
		m_ViewPropertyPanel->RemoveCurrentGui();
	}
  m_SelectedView = view;
  UpdateVmePanel();
}
//----------------------------------------------------------------------------
void albaSideBar::ViewDeleted(albaView *view)
//----------------------------------------------------------------------------
{
		m_Tree->ViewDeleted(view);
  ViewSelect(NULL);
}
//----------------------------------------------------------------------------
void albaSideBar::EnableSelect(bool enable)
//----------------------------------------------------------------------------
{
		m_Tree->EnableSelect(enable);
}
//----------------------------------------------------------------------------
void albaSideBar::VmeAdd(albaVME *vme)
//----------------------------------------------------------------------------
{
		m_Tree->VmeAdd(vme);
}
//----------------------------------------------------------------------------
void albaSideBar::VmeRemove(albaVME *vme)
//----------------------------------------------------------------------------
{
	m_Tree->VmeRemove(vme);
  if (vme == m_SelectedVme)
  {
    m_SelectedVme = NULL;
    UpdateVmePanel();
  }  
}
//----------------------------------------------------------------------------
void albaSideBar::VmeModified(albaVME *vme)
//----------------------------------------------------------------------------
{
	m_Tree->VmeModified(vme);
	if (vme == m_SelectedVme)
		UpdateVmePanel();
}
//----------------------------------------------------------------------------
void albaSideBar::VmeShow(albaVME *vme, bool visibility)
//----------------------------------------------------------------------------
{
	m_Tree->VmeShow(vme,visibility);
	if(vme==m_SelectedVme)
		UpdateVmePanel();
}
//----------------------------------------------------------------------------
void albaSideBar::VmeSelected(albaVME *vme)
//----------------------------------------------------------------------------
{
  m_SelectedVme = vme;
  UpdateVmePanel();
	m_Tree->VmeSelected(vme);

	if (m_Tree->IsShown())
		m_Tree->SetFocus();
}

//----------------------------------------------------------------------------
bool albaSideBar::IsVMEExpanded(albaVME *vme)
{
	return m_Tree->IsVMEExpanded(vme);
}

//----------------------------------------------------------------------------
void albaSideBar::CollapseVME(albaVME *vme)
{
	m_Tree->CollapseVME(vme);
}

//----------------------------------------------------------------------------
void albaSideBar::ExpandVME(albaVME *vme)
{
	m_Tree->ExpandVME(vme);
}

//----------------------------------------------------------------------------
void albaSideBar::Show()
//----------------------------------------------------------------------------
{
	m_Notebook->Show(!m_Notebook->IsShown());
}

//----------------------------------------------------------------------------
void albaSideBar::Show(bool show)
{
	m_Notebook->Show(show);
}

//----------------------------------------------------------------------------
bool albaSideBar::IsShown()
{
	return m_Notebook->IsShown();
}

//----------------------------------------------------------------------------
void albaSideBar::UpdateVmePanel()
//----------------------------------------------------------------------------
{
	if (m_VmePanel == NULL) // SIDEBAR_NO_TREE
		return;

  albaVMEOutput *vme_out = NULL;
  albaPipe      *vme_pipe = NULL;
  albaGUI       *vme_gui = NULL;
  albaGUI       *vme_out_gui = NULL;
  albaGUI       *vme_pipe_gui = NULL;
	if(m_AppendingGUI && m_CurrentVmeGui)
		m_AppendingGUI->Remove(m_CurrentVmeGui);
	
	if(m_AppendingGUI && m_CurrentVmeOutputGui)
		m_AppendingGUI->Remove(m_CurrentVmeOutputGui);
	
	m_AppendingGUI = NULL;

  
	if(m_SelectedVme)
	{
	  vme_gui = m_SelectedVme->GetGui();
		  
	  albaVME *v = m_SelectedVme;
	  vme_out = v->GetOutput();
	  if(!vme_out->IsA("albaVMEOutputNULL")) // Paolo 2005-05-05
	  {
	    vme_out_gui = vme_out->GetGui();
	    if (!v->IsDataAvailable())
	      vme_out->Update();
	  }
	  else
	    vme_out = NULL;
		
	  if(m_SelectedView)
	  {
	    vme_pipe = m_SelectedView->GetNodePipe(m_SelectedVme);
	
	    if(vme_pipe)
	      vme_pipe_gui = vme_pipe->GetGui();
	  }
	
	  m_CurrentPipeGui = vme_pipe_gui;
	  m_CurrentVmeGui = vme_gui;
		m_CurrentVmeOutputGui = vme_out_gui;
	
	  
	  m_AppendingGUI = new albaGUI(NULL);
	
	  if (vme_gui)
	  {
	    m_AppendingGUI->AddGui(vme_gui);
	  }

	  if (!(m_Flags & SIDEBAR_DOUBLE_NOTEBOOK) && vme_pipe_gui)
	  {
	    m_AppendingGUI->Label("GUI Visual Pipes",true);
	    m_AppendingGUI->AddGui(vme_pipe_gui);
	  }

		if (vme_out_gui)
		{
			m_AppendingGUI->Divider(1);
			m_AppendingGUI->Label("Output",true);
			m_AppendingGUI->AddGui(vme_out_gui);
		}

		m_AppendingGUI->FitGui();
		m_AppendingGUI->Update();
  }

	if (m_Flags & SIDEBAR_DOUBLE_NOTEBOOK)
	{
		m_VmePipePanel->Put(vme_pipe_gui);
	}
	if (m_AppendingGUI)
		m_VmePanel->Put(m_AppendingGUI);
	else
		m_VmePanel->Put(new albaGUI(NULL));
}

//----------------------------------------------------------------------------
std::vector<albaVME*> albaSideBar::VmeChoose(albaVMEAcceptFunction vme_accept_function, long style, albaString title, bool multiSelect, albaVME *vme)
{
	albaGUIVMEChooser vc(m_Tree, title.GetCStr(), vme_accept_function, style, multiSelect, vme);
	return vc.ShowChooserDialog();
}

//----------------------------------------------------------------------------
void albaSideBar::FindVME()
{
	albaGUIVMETree *tree = m_Tree;
	albaGUIDialogFindVme fd("Find VME");
	fd.SetTree(tree);
	fd.ShowModal();
}
//----------------------------------------------------------------------------
void albaSideBar::SetFocus()
{
	m_Notebook->SetFocus();
}
