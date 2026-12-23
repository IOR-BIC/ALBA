/*=========================================================================

 Program: ALBA (Agile Library for Biomedical Applications)
 Module: albaGUIWizardPage
 Authors: Matteo Giacomoni, Gianluigi Crimi
 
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
#include <wx/wizard.h>

#include "albaDecl.h"
#include "albaGUIDecl.h"
#include "albaGUIWizardPage.h"
#include "albaGUIWXDecl.h"
#include "albaGUIWizard.h"
#include "albaGUI.h"
#include "albaRWI.h"
#include "albaGUILutSlider.h"
#include "albaViewVTK.h"
#include "albaSceneGraph.h"
#include "albaVME.h"
#include "albaVMEOutputVolume.h"

#include "vtkLookupTable.h"
#include "vtkRenderer.h"
#include "vtkMapper.h"
#include "vtkTexture.h"
#include "vtkImageData.h"
#include "mmaVolumeMaterial.h"

//----------------------------------------------------------------------------
// albaGUIWizardPageWX: the wx page of albaGUIWizardPage
//----------------------------------------------------------------------------
class albaGUIWizardPageWX : public wxWizardPageSimple
{
public:
	albaGUIWizardPageWX(wxWizard *parent, albaGUIWizardPage *wrapper) : wxWizardPageSimple(parent) { m_Wrapper = wrapper; }
	~albaGUIWizardPageWX()
	{
		// destroyed with the wizard before the wrapper: the wrapper no longer has a page
		if (m_Wrapper)
			m_Wrapper->m_Widget = NULL;
	}

	albaGUIWizardPage *m_Wrapper;
};

//----------------------------------------------------------------------------
albaGUIWizardPage::albaGUIWizardPage(albaGUIWizard *wizardParent, long style, bool ZCrop, const char *label)
//----------------------------------------------------------------------------
{
	m_Widget = new albaGUIWizardPageWX(wizardParent->GetWizard(), this);
	wxWindow *page = m_Widget;
	m_Listener = NULL;
  m_ColorLUT = NULL;
  m_ZCropSlider = NULL;
  m_ZCropOn = false;

  wxBoxSizer *guiSizer = new wxBoxSizer( wxHORIZONTAL );
  wxBoxSizer *guiUnderSizer = new wxBoxSizer( wxHORIZONTAL );
  wxBoxSizer *lutSizer = new wxBoxSizer( wxHORIZONTAL );
	wxBoxSizer *rwiSizer = new wxBoxSizer( wxHORIZONTAL );
  wxBoxSizer *sizerAll = new wxBoxSizer( wxVERTICAL );
  m_GuiView = new albaGUI(this);

	m_Rwi = NULL;
	m_View = NULL;
  m_GuiLowerLeft = NULL;
  m_GuiLowerCenter = NULL;
  m_GuiLowerUnderLeft = NULL;
  m_GuiLowerUnderCenter = NULL;

	if(style & albaWIZARDUSERWI)
  {
    // the page has a real view: an operation can select it, so the mouse and the interaction work on it
    wxWindow *oldFrame = albaGetFrame();
    albaSetFrame(page);
    m_View = new albaViewVTK(label, CAMERA_CT, false);
    m_View->Create();
    albaSetFrame(oldFrame);

    m_Rwi = m_View->m_Rwi;
    m_Rwi->SetSize(0,0,512,384);
    m_Rwi->Show(true);
    m_Rwi->CameraSet(CAMERA_CT);
    m_Rwi->CameraUpdate();

    
    m_LutSlider = new albaGUILutSlider(m_GuiView, -1, 300, 24, true);
    m_LutSlider->SetListener(this);

    m_GuiView->Add(m_LutSlider);
    if (ZCrop)
    {
      m_ZCropSlider = new albaGUILutSlider(m_GuiView, -1, 300, 24, false, "Z crop");
      m_ZCropSlider->SetListener(this);
      m_GuiView->Add(m_ZCropSlider);
      m_ZCropOn = true;
    }
    albaGUIReparent(m_GuiView, page);
   
    rwiSizer->Add(albaGUIWindow(m_Rwi->m_RwiBase),1,wxEXPAND);
    sizerAll->Add(rwiSizer,0,wxEXPAND);

    lutSizer->Add(albaGUIWindow(m_GuiView),1, wxEXPAND);
    sizerAll->Add(lutSizer,0,wxEXPAND|wxALL);
	}
	if(style & albaWIZARDUSEGUI)
	{
		m_GuiLowerLeft = new albaGUI(this);
    m_GuiLowerLeft->FitGui();
		albaGUIReparent(m_GuiLowerLeft, page);

    m_GuiLowerCenter = new albaGUI(this);
    m_GuiLowerCenter->FitGui();
    albaGUIReparent(m_GuiLowerCenter, page);

    m_GuiLowerUnderLeft = new albaGUI(this);
    m_GuiLowerUnderLeft->FitGui();
    albaGUIReparent(m_GuiLowerUnderLeft, page);

    m_GuiLowerUnderCenter = new albaGUI(this);
    m_GuiLowerUnderCenter->FitGui();
    albaGUIReparent(m_GuiLowerUnderCenter, page);

		guiSizer->Add(albaGUIWindow(m_GuiLowerLeft),0,wxEXPAND);
		guiSizer->AddSpacer(82);
		guiSizer->Add(albaGUIWindow(m_GuiLowerCenter), 0, wxEXPAND);

    guiUnderSizer->Add(albaGUIWindow(m_GuiLowerUnderLeft),1,wxALL);
    guiUnderSizer->Add(albaGUIWindow(m_GuiLowerUnderCenter),1,wxALL);
  
    sizerAll->Add(guiSizer,0,wxEXPAND|wxALL);
    sizerAll->Add(guiUnderSizer,0,wxEXPAND|wxALL);
	}
	
	page->SetSizer(sizerAll,true);
	sizerAll->Fit(page);
}

//----------------------------------------------------------------------------
albaGUIWizardPage::~albaGUIWizardPage()
//----------------------------------------------------------------------------
{
	albaDEL(m_View);
	m_Rwi = NULL;
	if (m_Widget)
	{
		m_Widget->m_Wrapper = NULL;
		delete m_Widget;
	}
}
//--------------------------------------------------------------------------------
void albaGUIWizardPage::OnEvent(albaEventBase *alba_event)
//--------------------------------------------------------------------------------
{
  switch(alba_event->GetId()) 
  {
  case ID_RANGE_MODIFIED:
    {
      if(alba_event->GetSender() == this->m_LutSlider)
        UpdateActor();  //Windowing
      else if(alba_event->GetSender() == this->m_ZCropSlider)
        albaEventMacro(*alba_event);
    }
    break;
  }
}
//----------------------------------------------------------------------------
void albaGUIWizardPage::UpdateWindowing()
//----------------------------------------------------------------------------
{
  double *tableRange;
  double scalarRange[2];

  if(m_Rwi == NULL) return;

  vtkActorCollection *actorCollection = m_Rwi->m_RenFront->GetActors();
  actorCollection->InitTraversal();
  actorCollection->GetNextItem();
  tableRange=actorCollection->GetNextItem()->GetTexture()->GetLookupTable()->GetRange();

  actorCollection->InitTraversal();
  actorCollection->GetNextItem();
  actorCollection->GetNextItem()->GetTexture()->GetInput()->GetScalarRange(scalarRange);

  m_LutSlider->SetRange(scalarRange[0],scalarRange[1]);
  m_LutSlider->SetSubRange(tableRange[0], tableRange[1]);
}

//--------------------------------------------------------------------------------
void albaGUIWizardPage::UpdateWindowing( double *scalarRange, double *scalarSubRange )
//--------------------------------------------------------------------------------
{
  
  if(m_Rwi == NULL) return;

  m_LutSlider->SetRange(scalarRange[0],scalarRange[1]);
  m_LutSlider->SetSubRange(scalarSubRange[0], scalarSubRange[1]);

  UpdateActor();
}

//--------------------------------------------------------------------------------
void albaGUIWizardPage::GetWindowing( double *scalarRange, double *scalarSubRange )
//--------------------------------------------------------------------------------
{
  m_LutSlider->GetRange(&scalarRange[0],&scalarRange[1]);
  m_LutSlider->GetSubRange(&scalarSubRange[0],&scalarSubRange[1]);
}




//----------------------------------------------------------------------------
void albaGUIWizardPage::UpdateActor()
//----------------------------------------------------------------------------
{

  if(m_Rwi == NULL) return;

  double low, hi;
  m_LutSlider->GetSubRange(&low,&hi);
  vtkActorCollection *actorCollection = m_Rwi->m_RenFront->GetActors();
  actorCollection->InitTraversal();
  actorCollection->GetNextItem();
  actorCollection->GetNextItem()->GetTexture()->GetLookupTable()->SetRange(low,hi);
  m_Rwi->CameraUpdate();
}
//--------------------------------------------------------------------------------
void albaGUIWizardPage::AddGuiLowerLeft(albaGUI *gui)
//--------------------------------------------------------------------------------
{
	m_GuiLowerLeft->AddGui(gui);
	m_GuiLowerLeft->Update();
}
//--------------------------------------------------------------------------------
void albaGUIWizardPage::RemoveGuiLowerLeft(albaGUI *gui)
//--------------------------------------------------------------------------------
{
  m_GuiLowerLeft->Remove(gui);
  m_GuiLowerLeft->Update();
}

//--------------------------------------------------------------------------------
void albaGUIWizardPage::AddGuiLowerCenter(albaGUI *gui)
//--------------------------------------------------------------------------------
{
  m_GuiLowerCenter->AddGui(gui);
  m_GuiLowerCenter->Update();
}

//--------------------------------------------------------------------------------
void albaGUIWizardPage::AddGuiLowerUnderCenter(albaGUI *gui)
//--------------------------------------------------------------------------------
{
  m_GuiLowerUnderCenter->AddGui(gui);
  m_GuiLowerUnderCenter->Update();
}

//--------------------------------------------------------------------------------
void albaGUIWizardPage::AddGuiLowerUnderLeft(albaGUI *gui)
//--------------------------------------------------------------------------------
{
  m_GuiLowerUnderLeft->AddGui(gui);
  m_GuiLowerUnderLeft->Update();
}

//--------------------------------------------------------------------------------
void albaGUIWizardPage::RemoveGuiLowerUnderLeft(albaGUI *gui)
//--------------------------------------------------------------------------------
{
  m_GuiLowerUnderLeft->Remove(gui);
  m_GuiLowerUnderLeft->Update();
}

//----------------------------------------------------------------------------
void albaGUIWizardPage::RemoveGuiLowerCenter(albaGUI *gui)
{
	m_GuiLowerCenter->Remove(gui);
	m_GuiLowerCenter->Update();
}

//--------------------------------------------------------------------------------
void albaGUIWizardPage::SetNextPage(albaGUIWizardPage *nextPage)
//--------------------------------------------------------------------------------
{
	m_Widget->SetNext(nextPage->m_Widget);
  nextPage->m_Widget->SetPrev(m_Widget);
}
//--------------------------------------------------------------------------------
albaGUIWizardPage *albaGUIWizardPage::GetPrevPage()
{
	return FromPage(m_Widget->GetPrev());
}
//--------------------------------------------------------------------------------
albaGUIWizardPage *albaGUIWizardPage::GetNextPage()
{
	return FromPage(m_Widget->GetNext());
}
//--------------------------------------------------------------------------------
void albaGUIWizardPage::SetZCropBounds(double ZMin, double ZMax)
//--------------------------------------------------------------------------------
{ 
  if(m_ZCropSlider == NULL) return;
  if (ZMax <= ZMin && m_ZCropOn)
  {
    m_GuiView->Remove(m_ZCropSlider);
    m_ZCropOn = false;
  } 
  if(ZMin >= 0 && ZMax > ZMin)
  {
    if (!m_ZCropOn)
    {
      m_GuiView->Add(m_ZCropSlider);
      m_ZCropOn = true;
    }
    m_ZCropSlider->SetRange(ZMin,ZMax);
    m_ZCropSlider->SetSubRange(ZMin, ZMax);
    
  }
}
//--------------------------------------------------------------------------------
void albaGUIWizardPage::GetZCropBounds(double ZCropBounds[2])
//--------------------------------------------------------------------------------
{ 
  if(m_ZCropSlider == NULL) return;
  m_ZCropSlider->GetSubRange(&ZCropBounds[0],&ZCropBounds[1]);

}
//--------------------------------------------------------------------------------
void albaGUIWizardPage::Update()
{
	m_Widget->Update();
}
//--------------------------------------------------------------------------------
wxWizardPageSimple *albaGUIWizardPage::GetPage()
{
	return m_Widget;
}
//--------------------------------------------------------------------------------
albaGUIWizardPage *albaGUIWizardPage::FromPage(wxWizardPage *page)
{
	albaGUIWizardPageWX *widget = dynamic_cast<albaGUIWizardPageWX *>(page);
	return widget ? widget->m_Wrapper : NULL;
}
