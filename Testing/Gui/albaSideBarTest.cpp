/*=========================================================================

 Program: ALBA (Agile Library for Biomedical Applications)
 Module: albaSideBarTest
 Authors: Gianluigi Crimi
 
 Copyright (c) BIC
 All rights reserved. See Copyright.txt or


 This software is distributed WITHOUT ANY WARRANTY; without even
 the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR
 PURPOSE.  See the above copyright notice for more information.

=========================================================================*/

#include "albaDefines.h"
#include "albaSideBarTest.h"
#include "albaSideBar.h"
#include "albaGUI.h"
#include "albaGUIHolder.h"
#include "albaGUIMainFrame.h"
#include "albaPics.h"
#include "albaTestApp.h"
#include "albaVMEGroup.h"
#include "albaVMERoot.h"

#include "albaVMEGroup.xpm"
#include "albaVMERoot.xpm"

/** Side bar of an application, with a status page instead of the tree */
class albaStatusSideBar : public albaSideBar
{
public:
	albaStatusSideBar(albaGUIMainFrame *parent) : albaSideBar(parent, -1, NULL, SIDEBAR_SINGLE_NOTEBOOK | SIDEBAR_NO_TREE)
	{
		m_StatusPage = AddGuiPage("Status", false, 0);
		m_StatusGui = new albaGUI(NULL);
		m_StatusGui->Label("[OK]", albaColor(50, 250, 100));
		m_StatusPage->Put(m_StatusGui);
	}

	void OpShowGui(albaGUIHolder *holder) override
	{
		m_StatusGui->Enable(false);
		albaSideBar::OpShowGui(holder);
	}

	void OpHideGui() override
	{
		m_StatusGui->Enable(true);
		albaSideBar::OpHideGui();
	}

	albaGUIHolder *m_StatusPage;
	albaGUI *m_StatusGui;
};

//----------------------------------------------------------------------------
void albaSideBarTest::BeforeTest()
{
	m_App->InitializeGui();

	// the application registers the pictures and the icons of the vmes, used by the tree
	albaPictureFactory::GetPictureFactory()->Initialize();
	albaADDVMEPIC(albaVMEGroup);
	albaADDVMEPIC(albaVMERoot);

	m_Win = new albaGUIMainFrame("testGui");

	albaNEW(m_Root);
	albaNEW(m_Group);
	m_Group->ReparentTo(m_Root);
}
//----------------------------------------------------------------------------
void albaSideBarTest::AfterTest()
{
	albaDEL(m_Group);
	albaDEL(m_Root);

	m_Win->OnQuit();
	m_Win->Destroy();
}
//----------------------------------------------------------------------------
void albaSideBarTest::TestNoTree()
{
	albaStatusSideBar *sideBar = new albaStatusSideBar(m_Win);
	CPPUNIT_ASSERT(sideBar->IsShown());

	albaGUIHolder *holder = new albaGUIHolder();
	sideBar->OpShowGui(holder);
	sideBar->OpHideGui();

	delete sideBar;
}
//----------------------------------------------------------------------------
void albaSideBarTest::TestVmeEventsNoTree()
{
	albaStatusSideBar *sideBar = new albaStatusSideBar(m_Win);

	sideBar->VmeAdd(m_Root);
	sideBar->VmeAdd(m_Group);
	sideBar->VmeSelected(m_Group);
	sideBar->VmeModified(m_Group);
	sideBar->VmeShow(m_Group, true);
	sideBar->ExpandVME(m_Root);
	CPPUNIT_ASSERT(sideBar->IsVMEExpanded(m_Root));
	sideBar->CollapseVME(m_Root);
	CPPUNIT_ASSERT(!sideBar->IsVMEExpanded(m_Root));
	sideBar->EnableSelect(false);
	sideBar->EnableSelect(true);
	sideBar->ViewSelect(NULL);
	sideBar->SetFocus();
	sideBar->VmeRemove(m_Group);
	sideBar->VmeRemove(m_Root);

	delete sideBar;
}
//----------------------------------------------------------------------------
void albaSideBarTest::TestGuiPages()
{
	albaSideBar *sideBar = new albaSideBar(m_Win, -1, NULL);

	albaGUIHolder *first = sideBar->AddGuiPage("First", false, 0);
	albaGUIHolder *last = sideBar->AddGuiPage("Last");
	CPPUNIT_ASSERT(first != NULL && last != NULL && first != last);
	sideBar->SelectGuiPage(last);
	sideBar->SelectGuiPage(first);

	// the operation page is found also after the insertion of a page before it
	albaGUIHolder *holder = new albaGUIHolder();
	sideBar->OpShowGui(holder);
	sideBar->OpHideGui();

	delete sideBar;
}
//----------------------------------------------------------------------------
void albaSideBarTest::TestLeftPane()
{
	albaSideBar *sideBar = new albaSideBar(m_Win, -1, NULL);
	CPPUNIT_ASSERT(!m_Win->DockPaneIsShown("sidebarLeft"));

	albaGUIHolder *info = sideBar->AddGuiPage("Info", true);
	CPPUNIT_ASSERT(m_Win->DockPaneIsShown("sidebarLeft"));
	sideBar->SelectGuiPage(info);

	m_Win->ShowDockPane("sidebarLeft", false);
	CPPUNIT_ASSERT(!m_Win->DockPaneIsShown("sidebarLeft"));

	delete sideBar;
}
//----------------------------------------------------------------------------
void albaSideBarTest::TestToolbarItem()
{
	int id = MINID;
	m_Win->SetToolbarItem(id, "No toolbar", "FILE_OPEN"); // ignored
	m_Win->AddToolbarItem(id, "Open", "FILE_OPEN");
	m_Win->AddToolbarItem(id + 1, "Toggle", "FILE_NEW", true, true);
	m_Win->PlugToolbar();
	m_Win->SetToolbarItem(id, "Save", "FILE_SAVE");
	m_Win->SetToolbarItem(id + 1, "Toggle save", "FILE_SAVE");
	m_Win->SetToolbarItem(id + 2, "Missing", "FILE_SAVE"); // ignored
}
