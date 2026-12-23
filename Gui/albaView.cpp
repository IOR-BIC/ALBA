/*=========================================================================

 Program: ALBA (Agile Library for Biomedical Applications)
 Module: albaView
 Authors: Silvano Imboden - Paolo Quadrani
 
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

#include "albaView.h"
#include "albaIndent.h"
#include "albaMatrix.h"
#include "albaVME.h"
#include "albaGUI.h"
#include "albaGUIWXDecl.h"
#include "albaGUIViewWin.h"
#include "albaGUIViewPage.h"
#include "albaGUIViewArea.h"
#include "albaColor.h"

#include "vtkALBAAssembly.h"
#include "vtkCellPicker.h"
#include "vtkRendererCollection.h"
#include "vtkAssemblyPath.h"
#include "vtkAssemblyNode.h"

#define DEFAULT_BG_COLOR 0.28


//----------------------------------------------------------------------------
albaCxxAbstractTypeMacro(albaView);
//----------------------------------------------------------------------------

//----------------------------------------------------------------------------
albaView::albaView(const albaString &label)
{
	m_Label					= label;
  m_Name					= "";
	m_Win						= NULL;
  m_Frame					= NULL;
	m_Next					= NULL;
	m_Gui					 	= NULL;
	m_Plugged				= false;
  m_Id            = 0;
  m_Mult          = 0;

  m_NumberOfVisibleVme = 0;

  m_PrintData = (wxPrintData*) NULL ;

  m_Picker2D          = NULL;
  m_PickedVME         = NULL;
  m_PickedPosition[0] = m_PickedPosition[1] = m_PickedPosition[2] = 0.0;

	m_BackgroundColor = albaColor(DEFAULT_BG_COLOR * 255, DEFAULT_BG_COLOR * 255, DEFAULT_BG_COLOR * 255);

	m_CanSpin = true;
  m_HTMLText = "";
  m_LightCopyEnabled = false;
}
//----------------------------------------------------------------------------
albaView::~albaView()
{
  cppDEL(m_Gui);
}

//----------------------------------------------------------------------------
void albaView::OnEvent(albaEventBase *alba_event)
{
  if (albaEvent *e = albaEvent::SafeDownCast(alba_event))
  {
    switch(e->GetId()) 
    {
      case ID_PRINT_INFO:
      {
        std::stringstream ss1;
        Print(ss1);
        ss1 << std::ends;  
        albaLogMessage("[VIEW PRINTOUT:]\n%s\n", ss1.str()); 
      }
      break;
		
	  case ID_HELP:
	  {
			if (GetHelpManager())
				GetHelpManager()->ShowHelpEntry(GetTypeName());
	  }
	  break;

    }
  }
}

//----------------------------------------------------------------------------
void albaView::SetSize(int width, int height, int x, int y)
{
  if (m_Win == NULL)
    return;
  if (x == -1 || y == -1)
    m_Win->SetSize(width, height);
  else
    m_Win->SetSize(x, y, width, height);
}
//----------------------------------------------------------------------------
void albaView::SetMinSize(int width, int height)
{
  if (m_Win)
    m_Win->SetMinSize(wxSize(width, height));
}
//----------------------------------------------------------------------------
void albaView::ShowInsideView(albaView *container)
{
  if (m_Win == NULL || container->m_Win == NULL)
    return;
  m_Win->Reparent(container->m_Win);
  m_Win->Show(true);
}
//----------------------------------------------------------------------------
bool albaView::ClosePage(bool force)
{
  albaGUIViewPage *page = dynamic_cast<albaGUIViewPage *>(m_Frame);
  if (page == NULL)
    return false;
  page->Close(force);
  return true;
}
//----------------------------------------------------------------------------
void albaView::ActivatePage()
{
  albaGUIViewPage *page = dynamic_cast<albaGUIViewPage *>(m_Frame);
  if (page)
    page->GetViewArea()->ActivateView(this);
}
//----------------------------------------------------------------------------
void albaView::CloseFrame()
{
  if (m_Frame == NULL)
    return;
  m_Frame->Show(false);
  m_Frame->Close();
}
//----------------------------------------------------------------------------
void albaView::DestroyFrame()
{
  if (m_Frame)
    m_Frame->Destroy();
}
//----------------------------------------------------------------------------
void albaView::CreateContainerWindow(const albaColor &background)
{
  albaGUIViewWin *w = new albaGUIViewWin(albaGetFrame(), -1);
  w->SetBackgroundColour(wxColour(background.GetRed(), background.GetGreen(), background.GetBlue()));
  w->m_Owner = this;
  w->Show(false);
  m_Win = w;
}

//----------------------------------------------------------------------------
void albaView::GetSize(int &width, int &height)
{
  width = height = 0;
  if (m_Win)
    m_Win->GetSize(&width, &height);
}

//----------------------------------------------------------------------------
void albaView::GetPosition(int &x, int &y)
{
  x = y = 0;
  if (m_Win)
    m_Win->GetPosition(&x, &y);
}

//-------------------------------------------------------------------------
void albaView::DeleteGui()
{
  cppDEL(m_Gui);
}
//-------------------------------------------------------------------------
albaGUI* albaView::CreateGui()
{
  assert(m_Gui == NULL);
  m_Gui = new albaGUI(this);
	m_Gui->SetListener(this);

	if (GetHelpManager() && GetHelpManager()->HasHelpEntry(GetTypeName()))
		m_Gui->ButtonAndHelp(ID_PRINT_INFO, ID_HELP, m_Label, "Print view debug information");
	else
		m_Gui->Button(ID_PRINT_INFO, m_Label, "", "Print view debug information");

	m_Gui->Divider(1);

  return m_Gui;
}

//-------------------------------------------------------------------------
bool albaView::Pick(int x, int y)
{
  return false;
}
//----------------------------------------------------------------------------
void albaView::GetPickedPosition(double pos[3])
{
  pos[0] = m_PickedPosition[0];
  pos[1] = m_PickedPosition[1];
  pos[2] = m_PickedPosition[2];
}
//----------------------------------------------------------------------------
bool albaView::FindPickedVme(vtkAssemblyPath *ap)
{
  vtkALBAAssembly *as = NULL;

  if(ap)
  {
    //scan the path from the leaf finding an assembly
    //which know the related vme.
    int pathlen = ap->GetNumberOfItems();
    for (int i=pathlen-1; i>=0; i--)
    {
      vtkAssemblyNode *an = (vtkAssemblyNode*)ap->GetItemAsObject(i);
      if (an)
      {
        vtkProp *p = an->GetViewProp();
        if(p && p->IsA("vtkALBAAssembly"))
        {
          as = (vtkALBAAssembly*)p;
          m_PickedVME = as->GetVme();
          return true;
          break;
        }
      }
    }
  }
  return false;
}

//-------------------------------------------------------------------------
void albaView::Print(std::ostream& os, const int tabs)// const
{
  albaIndent indent(tabs);
  os << indent << "albaView" << '\t' << this << "\n";
}

//----------------------------------------------------------------------------
char ** albaView::GetIcon()
{
#include "pic/VIEW.xpm"
		return VIEW_xpm;
}
//----------------------------------------------------------------------------
void albaView::PlaceGuiOnWindow(albaGUI *gui)
{
	albaGUIReparent(gui, m_Win);
}
//----------------------------------------------------------------------------
void albaView::SetWindow(albaRWIBase *rwi)
{
	m_Win = albaGUIWindow(rwi);
}
