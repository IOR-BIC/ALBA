/*=========================================================================
Program:   AlbaViewer
Module:    appLogic.cpp
Language:  C++
Date:      $Date: 2019-01-01 12:00:00 $
Version:   $Revision: 1.0.0.0 $
Authors:   Nicola Vanella
==========================================================================
Copyright (c) BIC-IOR 2019 (https://github.com/IOR-BIC)

This software is distributed WITHOUT ANY WARRANTY; without even
the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR
PURPOSE. See the above copyright notice for more information.
=========================================================================*/

#include "albaDefines.h" 
#include "albaGUIDecl.h"
//----------------------------------------------------------------------------
// NOTE: Every CPP file in the APP must include "albaDefines.h" as first.
// This force to include Window, wxWidgets and VTK exactly in this order.
//----------------------------------------------------------------------------

#include "appDecl.h"
#include "appUtils.h"
#include "appLogic.h"
#include "appSideBar.h"

#include "albaGUIAboutDialog.h"
#include "albaGUIApplicationSettings.h"
#include "albaLogicWithManagers.h"
#include "albaOpImporterDicom.h"
#include "albaOpManager.h"
#include "albaSnapshotManager.h"
#include "albaVME.h"
#include "albaVMEGroup.h"
#include "albaVMEIterator.h"
#include "albaVMEVolumeGray.h"
#include "albaView.h"
#include "albaViewManager.h"
#include "albaVTKLog.h"

#ifdef USE_WIZARD
#include "albaWizardManager.h"
#endif

#include "vtkObject.h"
#include "vtkPointData.h"
#include "vtkPoints.h"
#include "albaGUIViewFrame.h"
#include "albaGUIViewPage.h"
#include "vtkTimerLog.h"
#include "albaTagArray.h"

//----------------------------------------------------------------------------
appLogic::appLogic() : albaLogicWithManagers()
{
	// Init Operations to plug in Toolbar 
	m_OpImporterDicom = new albaOpImporterDicom("DICOM", true);

	m_Win->Maximize();

	// Set project file extension
	m_Extension = "alba";
}
//----------------------------------------------------------------------------
appLogic::~appLogic()
{
	albaDEL(m_OpImporterDicom);

	delete m_SideBar;
}

//----------------------------------------------------------------------------
void appLogic::Init(int argc, char **argv)
{
	albaLogicWithManagers::Init(argc, argv);
	m_Win->ShowDockPane("logbar", false);

	if (!wxDirExists(albaGetAppDataDirectory().GetCStr()))
		wxMkDir(albaGetAppDataDirectory().GetCStr());

	InitAboutDialog();

	SetApplicationStamp((albaString)"AlbaMaster");
	m_VMEManager->IgnoreAppStamp(true);

	// Create and Open View
	ViewCreate("Orthoslice");
}

//----------------------------------------------------------------------------
void appLogic::InitAboutDialog()
{
	// Init About Dialog
	m_AboutDialog->SetTitle(m_AppTitle.GetCStr());
	m_AboutDialog->SetAppBuildNum(m_AppBuildNum.GetCStr());
	m_AboutDialog->SetAlbaBuildNum(m_AlbaBuildNum.GetCStr());
	m_AboutDialog->SetWebSite("https://github.com/IOR-BIC");
	//m_AboutDialog->SetLicenseURL("https://github.com/IOR-BIC");
	//m_AboutDialog->SetExtraMessage("");

	// About Image
	wxString imageName = "AlbaViewerAbout";
	wxString imagesPath = appUtils::GetConfigDirectory().ToAscii();
	m_AboutDialog->SetImagePath(imagesPath + "/" + imageName + ".bmp");
}

//----------------------------------------------------------------------------
void appLogic::OnEvent(albaEventBase *alba_event)
{
	if (albaEvent *e = albaEvent::SafeDownCast(alba_event))
	{
		switch (e->GetId())
		{
		// View Events
		case ID_SHOW_VIEW_VTK_SURFACE:
		{
			ViewCreate("Surface");
		}
		break;
		case ID_SHOW_ORTHOSLICE_VIEW:
		{
			ViewCreate("Orthoslice");
		}
		break;

		// WX Events
		case wxID_FILE1:
		case wxID_FILE2:
		case wxID_FILE3:
		case wxID_FILE4:
		case wxID_FILE5:
		case wxID_FILE6:
		case wxID_FILE7:
		case wxID_FILE8:
		case wxID_FILE9:
		{
			OnFileHistory(e->GetId());
			ShowVMEOnView();
		}
		break;
		case MENU_FILE_OPEN:
		{
			m_OpeningMSF = true;
			albaString *filename = e->GetString();
			if (filename)
			{
				FileOpen((*filename).GetCStr());
			}
			else
			{
				FileOpen();
			}

			UpdateFrameTitle();
			m_OpeningMSF = false;

			ShowVMEOnView();
		}
		break;

		default:
			albaLogicWithManagers::OnEvent(alba_event);
			break;
		} // end switch case
	} // end if SafeDowncast
	else
		albaLogicWithManagers::OnEvent(alba_event);
}

//----------------------------------------------------------------------------
void appLogic::RunOp(albaOp *op)
{
	m_OpManager->OpRun(op);
}

// Quit
//----------------------------------------------------------------------------
void appLogic::OnQuit()
{
	if (!m_FatalExptionOccurred && m_WizardManager && m_WizardRunning)
	{
		wxMessageBox(_("Please exit wizard before quit."), _("Wizard running"), wxOK | wxCENTER | wxICON_STOP);
		return;
	}
	if (!m_FatalExptionOccurred &&  m_OpManager && m_OpManager->Running())
	{
		wxMessageBox(_("Please exit operation before quit."), _("Operation running"), wxOK | wxCENTER | wxICON_STOP);
		return;
	}

	if (!m_FatalExptionOccurred && m_OpManager && m_OpManager->Running())
	{
		return;
	}
	
	m_Win->SaveLayout();

	albaGUIViewFrame::OnQuit();
	albaGUIViewPage::OnQuit();
	m_Win->OnQuit();

	if (m_SnapshotManager)
		cppDEL(m_SnapshotManager);

	cppDEL(m_VMEManager);
	cppDEL(m_HelpManager);
	cppDEL(m_ViewManager);
	cppDEL(m_InteractionManager);
	cppDEL(m_OpManager);

	// must be deleted after m_VMEManager
	cppDEL(m_SideBar);

	albaYield();
	if (m_PlugLogPanel)
	{
		delete wxLog::SetActiveTarget(NULL);
	}

	vtkTimerLog::CleanupLog();
	vtkDEL(m_VtkLog);

	m_Win->Destroy();
}

// FILE //////////////////////////////////////////////////////////////////////
//----------------------------------------------------------------------------
int appLogic::FileNew()
{
	if (m_OpManager)
		m_OpManager->VmeSelected(NULL);

	if (m_VMEManager)
	{
			m_VMEManager->MSFNew();
	}

	m_Win->SetTitle(m_AppTitle.GetCStr());
	return m_VMEManager ? ALBA_OK : ALBA_ERROR;
}
//----------------------------------------------------------------------------
int appLogic::FileOpen(const char *file_to_open)
{
	if (m_VMEManager)
	{
		wxString file;

		albaString wildc;
		const	char *ext = m_Extension;
		wildc = albaString::Format("All Supported File (*.%s;*.z%s;msf;zmsf)|*.%s;*.%s;*.msf;*.zmsf", ext, ext, ext, ext);
		wildc += albaString::Format("|Alba Project File (*.%s)|*.%s", ext, ext);
		wildc += albaString::Format("|Alba Compressed File (*.z%s)|*.z%s", ext, ext);
		wildc += albaString::Format("|MAF Project File (*.msf)|*.msf");
		wildc += albaString::Format("|MAF Compressed File (*.zmsf)|*.zmsf", ext, ext);

		if (file_to_open != NULL)
		{
			file = file_to_open;
		}
		else
		{
			wxString lastFolder = albaGetLastUserFolder().ToAscii();
			file = albaGetOpenFile(lastFolder, wildc).ToAscii();
		}

		if (file.IsEmpty())
			return ALBA_ERROR;

		return m_VMEManager->MSFOpen(file);
	}
	return ALBA_ERROR;
}

//----------------------------------------------------------------------------
void appLogic::ViewCreate(int viewId)
{
	if (m_ViewManager->ViewCreate(viewId))
		ShowVMEOnView();
}

//----------------------------------------------------------------------------
void appLogic::ViewCreate(const char *label)
{
	if (m_ViewManager->ViewCreate(label))
		ShowVMEOnView();
}

//----------------------------------------------------------------------------
void appLogic::ShowVMEOnView()
{
	albaVMERoot *root = this->m_VMEManager->GetRoot();
	albaVMEIterator *iter = root->NewIterator();
	albaVME *volume = NULL;

	for (albaVME *iNode = iter->GetFirstNode(); iNode; iNode = iter->GetNextNode())
	{
		if (iNode->IsA("albaVMEVolumeGray"))
		{
			volume = iNode;
		}
	}
	
	if (volume)
	{
		VmeShow(volume, true); // Show Last Volume
	}


	for (albaVME *iNode = iter->GetFirstNode(); iNode; iNode = iter->GetNextNode())
	{
		if (!iNode->IsA("albaVMEVolumeGray"))
		{
			bool vme_in_tree = !iNode->GetTagArray()->IsTagPresent("VISIBLE_IN_THE_TREE") ||
				(iNode->GetTagArray()->IsTagPresent("VISIBLE_IN_THE_TREE") &&
					iNode->GetTagArray()->GetTag("VISIBLE_IN_THE_TREE")->GetValueAsDouble() != 0);

			VmeShow(iNode, vme_in_tree); // Show all VMEs
		}
	}

	iter->Delete();
}

//----------------------------------------------------------------------------
void appLogic::VmeAdded(albaVME *vme)
{
	albaLogicWithManagers::VmeAdded(vme);

	//VmeShow(vme, true);
}

//----------------------------------------------------------------------------
void appLogic::CreateMenu()
{
	// Include Icons
#include "pic/menu/EDIT_REDO.xpm"
#include "pic/menu/EDIT_SETTINGS.xpm"
#include "pic/menu/EDIT_UNDO.xpm"
#include "pic/menu/FILE_EXIT.xpm"
#include "pic/menu/FILE_NEW.xpm"
#include "pic/menu/FILE_OPEN.xpm"
#include "pic/menu/FILE_PRINT.xpm"
#include "pic/menu/FILE_PRINT_PREVIEW.xpm"
#include "pic/menu/FILE_SAVE.xpm"
#include "pic/menu/HELP_ABOUT.xpm"
#include "pic/menu/HELP_HELP.xpm"
#include "pic/menu/HELP_LICENCE.xpm"

	m_Win->AddMenu("&File");
	m_Win->AddMenuItem("File", MENU_FILE_NEW, "&New  \tCtrl+N", FILE_NEW_xpm);
	m_Win->AddMenuItem("File", MENU_FILE_OPEN, "&Open   \tCtrl+O", FILE_OPEN_xpm);
	m_Win->AddMenuSeparator("File");

	// Print menu item
	m_Win->AddMenuItem("File", MENU_FILE_PRINT, "&Print  \tCtrl+P", FILE_PRINT_xpm);
	m_Win->AddMenuItem("File", MENU_FILE_PRINT_PREVIEW, "Print Preview", FILE_PRINT_PREVIEW_xpm);
	m_Win->AddMenuItem("File", MENU_FILE_PRINT_SETUP, "Printer Setup");
	m_Win->AddMenuItem("File", MENU_FILE_PRINT_PAGE_SETUP, "Page Setup");

	// Recent file item
	m_Win->AddMenuSeparator("File");
	m_Win->AddMenu("File/Recent Files");
	m_Win->AddMenuSeparator("File");
	m_Win->AddMenuItem("File", MENU_FILE_QUIT, "&Quit  \tCtrl+Q", FILE_EXIT_xpm);

	m_Win->AddMenu("&Edit");
	m_Win->AddMenuItem("Edit", OP_UNDO, "Undo  \tCtrl+Z", EDIT_UNDO_xpm);
	m_Win->AddMenuItem("Edit", OP_REDO, "Redo  \tCtrl+Shift+Z", EDIT_REDO_xpm);
	m_Win->AddMenuSeparator("Edit");
	m_Win->AddMenuItem("Edit", ID_APP_SETTINGS, "Settings...", EDIT_SETTINGS_xpm);

	m_Win->AddMenu("&Views");
	m_Win->AddMenu("&Operations");
	m_Win->AddMenu("&Window");
	if (m_UseWizardManager)
		m_Win->AddMenu("&Wizard");

	m_Win->AddMenu("&Help");
	m_Win->AddMenuItem("Help", ABOUT_APPLICATION, "About", HELP_ABOUT_xpm);
	m_Win->AddMenuItem("Help", HELP_HOME, "Help", HELP_HELP_xpm);

	EnableItem(MENU_FILE_PRINT, false);
	EnableItem(MENU_FILE_PRINT_PREVIEW, false);
	EnableItem(MENU_FILE_PRINT_SETUP, false);
	EnableItem(MENU_FILE_PRINT_PAGE_SETUP, false);
}
//----------------------------------------------------------------------------
void appLogic::CreateToolbar()
{
	// File
	m_Win->AddToolbarItem(MENU_FILE_NEW, "New project", "FILE_NEW");
	m_Win->AddToolbarItem(MENU_FILE_OPEN, "Open project", "FILE_OPEN");
	m_Win->AddToolbarSeparator();

	// Views
	m_Win->AddToolbarItem(ID_SHOW_VIEW_VTK_SURFACE, "View Surface", "VIEW_SURFACE_ICON");
	m_Win->AddToolbarItem(ID_SHOW_ORTHOSLICE_VIEW, "View OrthoSlice", "VIEW_ORTHO");
	m_Win->AddToolbarSeparator();

	// Camera
	m_Win->AddToolbarItem(CAMERA_RESET, "Reset camera to fit all", "ZOOM_ALL");
	m_Win->AddToolbarItem(CAMERA_FIT, "Reset camera to fit selected object", "ZOOM_SEL");
	m_Win->AddToolbarItem(CAMERA_FLYTO, "Fly to object under mouse", "FLYTO");

	if (m_UseSnapshotManager)
	{
		// Snapshot tool
		m_Win->AddToolbarSeparator();
		m_Win->AddToolbarItem(MENU_FILE_SNAPSHOT, "Create Snapshot", "CAMERA");
		m_Win->AddToolbarItem(MENU_FILE_MANAGE_SNAPSHOT, "Manage Snapshots", "IMAGE_PREVIEW");
	}
}
//----------------------------------------------------------------------------
void appLogic::EnableMenuAndToolbar()
{
	bool enable = !(m_RunningOperation || m_WizardRunning);

	albaLogicWithManagers::EnableMenuAndToolbar();

	albaVME *node = m_OpManager->GetSelectedVme();

	if (m_UseSnapshotManager && m_SnapshotManager)
	{
		EnableItem(MENU_FILE_MANAGE_SNAPSHOT, enable && m_SnapshotManager->HasSnapshots(m_VMEManager->GetRoot()));
		EnableItem(MENU_FILE_SNAPSHOT, enable && m_ViewManager->GetSelectedView() != NULL);
	}
}

