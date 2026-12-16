/*=========================================================================

 Program: ALBA (Agile Library for Biomedical Applications)
 Module: albaViewContextualMenu
 Authors: Paolo Quadrani
 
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


#include "albaViewContextualMenu.h"
#include "albaGUIContextualMenu.h"
#include "albaDecl.h"
#include "albaGUIDecl.h"
#include "albaEvent.h"
#include "albaSceneNode.h"
#include "albaSceneGraph.h"
#include "albaView.h"
#include "albaViewVTK.h"
#include "albaViewCompound.h"
#include "albaGUIViewPage.h"
#include "albaGUIViewArea.h"
#include "albaGUIDialog.h"
#include "albaGUI.h"
#include "albaPipe.h"

#include "albaPipe.h"

#include "albaVME.h"
#include "albaVMELandmark.h"

#include "vtkALBASmartPointer.h"
#include "vtkVRMLExporter.h"
#include "vtkRenderWindow.h"
#include "vtkRenderer.h"
#include "albaViewSlice.h"
#include "albaViewArbitraryOrthoSlice.h"
#include "albaViewArbitrarySlice.h"
#include "albaVMEImage.h"
//----------------------------------------------------------------------------
// const
//----------------------------------------------------------------------------
enum VIEW_CONTEXTUAL_MENU_ID
{
  CONTEXTUAL_VIEW_MENU_START = MINID,	
		CONTEXTUAL_MENU_RENAME_VIEW,				
		CONTEXTUAL_MENU_HIDE_VME,				
    CONTEXTUAL_MENU_VME_PIPE,
		CONTEXTUAL_MENU_QUIT_CHILD_VIEW,
		CONTEXTUAL_MENU_MAXIMIZE_CHILD_VIEW,
    CONTEXTUAL_MENU_MAXIMIZE_CHILD_SUB_VIEW,
		CONTEXTUAL_MENU_NORMAL_SIZE_CHILD_VIEW,
    CONTEXTUAL_MENU_NORMAL_SIZE_CHILD_SUB_VIEW,
    CONTEXTUAL_MENU_EXTRACT_SLICE,
		CONTEXTUAL_MENU_SAVE_AS_IMAGE,
    CONTEXTUAL_MENU_SAVE_ALL_AS_IMAGE,
    CONTEXTUAL_MENU_EXPORT_AS_VRML,
	CONTEXTUAL_VIEW_MENU_STOP
};

//----------------------------------------------------------------------------
albaViewContextualMenu::albaViewContextualMenu()
//----------------------------------------------------------------------------
{
	m_ChildViewActive = NULL;
	m_ViewActive      = NULL;
}
//----------------------------------------------------------------------------
albaViewContextualMenu::~albaViewContextualMenu()
//----------------------------------------------------------------------------
{
}
//----------------------------------------------------------------------------
void albaViewContextualMenu::ShowContextualMenu(albaGUIViewPage *child, albaView *view, bool vme_menu)
//----------------------------------------------------------------------------
{
	m_ChildViewActive = child;
	m_ViewActive      = view;

	albaViewCompound *viewCopound = albaViewCompound::SafeDownCast(m_ViewActive);
  albaViewSlice *viewSlice = albaViewSlice::SafeDownCast(viewCopound ? viewCopound->GetSubView() : m_ViewActive);

  bool opRunning = GetLogicManager()->IsOperationRunning();

	m_ChildViewActive->SetFocus();

	albaGUIContextualMenu menu;
	if (vme_menu)
	{
		menu.AddItem(CONTEXTUAL_MENU_HIDE_VME, "Hide");
		menu.AddSeparator();
		menu.AddItem(CONTEXTUAL_MENU_VME_PIPE, "Visual Props");
		menu.AddSeparator();
	}
	menu.AddItem(CONTEXTUAL_MENU_RENAME_VIEW, "Rename View");
	menu.AddSeparator();
	if (m_ChildViewActive->GetViewArea()->IsMaximized())
		menu.AddItem(CONTEXTUAL_MENU_NORMAL_SIZE_CHILD_VIEW, "Show all views");
	else
		menu.AddItem(CONTEXTUAL_MENU_MAXIMIZE_CHILD_VIEW, "Maximize");
	if (viewCopound)
	{
		if (viewCopound->IsSubViewMaximized())
			menu.AddItem(CONTEXTUAL_MENU_NORMAL_SIZE_CHILD_SUB_VIEW, "Show all subviews");
		else
			menu.AddItem(CONTEXTUAL_MENU_MAXIMIZE_CHILD_SUB_VIEW, "Maximize SubView");
	}

	if (viewSlice && !opRunning && viewSlice->IsSliceExtractionEnabled() && viewSlice->IsVolumeVisible())
	{
		menu.AddSeparator();
		menu.AddItem(CONTEXTUAL_MENU_EXTRACT_SLICE, "Extract Slice");
	}

	menu.AddSeparator();
	menu.AddItem(CONTEXTUAL_MENU_SAVE_AS_IMAGE, "Save as Image");
	if (viewCopound)
		menu.AddItem(CONTEXTUAL_MENU_SAVE_ALL_AS_IMAGE, "Save All as Image");
	menu.AddItem(CONTEXTUAL_MENU_EXPORT_AS_VRML, "Export as VRML");

	int id = menu.Popup(m_ViewActive);
	if (id >= 0)
		OnContextualViewMenu(id);

	m_ChildViewActive->Refresh();
}
//----------------------------------------------------------------------------
void albaViewContextualMenu::OnContextualViewMenu(int id)
{
	switch(id)
	{
		case CONTEXTUAL_MENU_HIDE_VME:
		{
      if (albaViewVTK::SafeDownCast(m_ViewActive))
      {
        bool pipe_created = false;
        bool mutex = false;
			  albaVME *vme = ((albaViewVTK *)m_ViewActive)->GetSceneGraph()->GetSelectedVme();
			  if(vme->IsALBAType(albaVMELandmark))
				  vme = vme->GetParent();

        albaSceneGraph *sg = ((albaViewVTK *)m_ViewActive)->GetSceneGraph();
        if(sg)
        {
          albaSceneNode *sn = sg->Vme2Node(vme);
          if(sn)
          {
            pipe_created = (sn->IsVisible());
            mutex = sn->GetMutex();
          }
        } 
        if(pipe_created && mutex) 
          m_ViewActive->VmeDeletePipe(vme);
        GetLogicManager()->VmeShow(vme, false);
			}
		}
		break;
    case CONTEXTUAL_MENU_VME_PIPE:
    {
      albaSceneGraph *sg = m_ViewActive->GetSceneGraph();
      albaVME *vme = NULL;
      if(sg)
      {
        vme = sg->GetSelectedVme();
        albaSceneNode *sn = sg->Vme2Node(vme);
        if (sn)
        {
          albaPipe *p = sn->GetPipe();
          if (p)
          {
            wxString t = vme->GetName();
            t += " pipe gui";
            albaGUIDialog dlg(t,albaCLOSEWINDOW);
            albaGUI *gui = p->GetGui();
            wxWindow *old_parent = gui->GetParent();
            dlg.Add(gui,1,wxEXPAND);
            dlg.ShowModal();
            gui->Reparent(old_parent);
            if (old_parent == albaGetFrame())
            {
              gui->Show(false);
            }
          }
          else
          {
            wxMessageBox("Visual pipe has no gui!!", "Warning");
          }
        }
      }
    }
    break;
		case CONTEXTUAL_MENU_MAXIMIZE_CHILD_VIEW:
			m_ChildViewActive->GetViewArea()->ActivateView(m_ChildViewActive);
			m_ChildViewActive->GetViewArea()->SetMaximized(true);
		break;
    case CONTEXTUAL_MENU_MAXIMIZE_CHILD_SUB_VIEW:
    {
      albaViewCompound *vc = albaViewCompound::SafeDownCast(m_ViewActive);
      if (vc)
      {
        int subview_idx = vc->GetSubViewIndex();
        vc->MaximizeSubView(subview_idx);
      }
    }
    break;
		case CONTEXTUAL_MENU_NORMAL_SIZE_CHILD_VIEW:
			m_ChildViewActive->GetViewArea()->SetMaximized(false);
		break;
    case CONTEXTUAL_MENU_NORMAL_SIZE_CHILD_SUB_VIEW:
    {
      albaViewCompound *vc = albaViewCompound::SafeDownCast(m_ViewActive);
      if (vc)
      {
        vc->MaximizeSubView(0,false);
      }
    }
    break;
    case CONTEXTUAL_MENU_EXTRACT_SLICE:
    {
      albaViewCompound *viewCopound = albaViewCompound::SafeDownCast(m_ViewActive);
			albaViewSlice *viewSlice = albaViewSlice::SafeDownCast(viewCopound ? viewCopound->GetSubView() : m_ViewActive);
			albaVMEImage *image = viewSlice->ExtractSliceImage();

			if (viewCopound->IsA("albaViewArbitrarySlice"))
			{
				((albaViewArbitrarySlice *)viewCopound)->StoreViewParamsToVMETags(image);
			}
			else if (viewCopound->IsA("albaViewArbitraryOrthoSlice"))
			{
				((albaViewArbitraryOrthoSlice *)viewCopound)->StoreViewParamsToVMETags(image);
			}
		}
    break;
    case CONTEXTUAL_MENU_SAVE_AS_IMAGE:
    {
      albaView *view = m_ViewActive->IsA("albaViewCompound") ? ((albaViewCompound *)m_ViewActive)->GetSubView() : m_ViewActive;
      view->GetRWI()->SaveImage(view->GetLabel());
    }
		break;
    case CONTEXTUAL_MENU_SAVE_ALL_AS_IMAGE:
      m_ViewActive->GetRWI()->SaveAllImages(m_ViewActive->GetLabel(), m_ViewActive);
			break;
    case CONTEXTUAL_MENU_EXPORT_AS_VRML:
    {
			albaString file_dir  = albaGetLastUserFolder();
			albaString wildc     = "VRML (*.wrl)|*.wrl";
			albaString file      = albaGetSaveFile(file_dir,wildc);
			if (!file.IsEmpty())
			{
				vtkRenderWindow *renwin = m_ViewActive->GetRWI()->GetRenderWindow();
				albaSceneGraph * sceneGraph = 	m_ViewActive->GetSceneGraph();

				if(sceneGraph->m_RenBack)
				{
					renwin->RemoveRenderer(sceneGraph->m_AlwaysVisibleRenderer);
				}

				renwin->RemoveRenderer(sceneGraph->m_AlwaysVisibleRenderer);
				
				vtkALBASmartPointer<vtkVRMLExporter> vrml_exporter;
				vrml_exporter->SetFileName(file);
				vrml_exporter->SetInput(renwin);
				vrml_exporter->Update();
				vrml_exporter->Write();


				if(sceneGraph->m_RenBack)
				{
					renwin->AddRenderer(sceneGraph->m_RenBack);
				}

				renwin->AddRenderer(sceneGraph->m_AlwaysVisibleRenderer);
			}
    }
    break;
		case CONTEXTUAL_MENU_RENAME_VIEW:
		{
			wxTextEntryDialog *dlg = new wxTextEntryDialog(m_ChildViewActive,"please enter a name", "VIEW NAME", m_ViewActive->GetName().GetCStr());
			int result = dlg->ShowModal(); 
			wxString name = dlg->GetValue();
			cppDEL(dlg);
			if(result != wxID_OK) return;
			m_ViewActive->SetName(name);
			if(name == "")
        m_ChildViewActive->GetViewArea()->SetViewCaption(m_ChildViewActive, wxStripMenuCodes(m_ViewActive->GetLabel().GetCStr()));
			else
				m_ChildViewActive->GetViewArea()->SetViewCaption(m_ChildViewActive, name);
		}
		break;
	}
	GetViewManager()->CameraUpdate();
}
