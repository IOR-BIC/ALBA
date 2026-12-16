/*=========================================================================

 Program: ALBA (Agile Library for Biomedical Applications)
 Module: albaWizardSelectionBlock
 Authors: Gianluigi Crimi
 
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

#include "albaDecl.h"
#include "albaGUIDecl.h"
#include "albaWizardBlockInformation.h"
#include "albaGUIDialog.h"
#include "albaGUI.h"
#include "albaWizard.h"
#include "albaWizardManager.h"



//----------------------------------------------------------------------------
albaWizardBlockInformation::albaWizardBlockInformation(const char *name):albaWizardBlock(name)
//----------------------------------------------------------------------------
{
  //setting image on top by default
  m_HorizontalImage=true;
  m_ImagesPath=(albaGetApplicationDirectory() + "\\WizardImages\\").GetCStr();
}

//----------------------------------------------------------------------------
albaWizardBlockInformation::~albaWizardBlockInformation()
//----------------------------------------------------------------------------
{
}

//----------------------------------------------------------------------------
void albaWizardBlockInformation::SetWindowTitle( const char *Title )
//----------------------------------------------------------------------------
{
  //setting the name of the window title
  m_Title=Title;
}


//----------------------------------------------------------------------------
void albaWizardBlockInformation::SetDescription( const char *description )
//----------------------------------------------------------------------------
{
  //set the description showed to the user
  m_Description=description;
}



//----------------------------------------------------------------------------
void albaWizardBlockInformation::ExcutionBegin()
//----------------------------------------------------------------------------
{
  albaWizardBlock::ExcutionBegin();

  //Ask the wizard manager if information box shows is enabled
  albaWizardManager *manager = m_Wizard ? m_Wizard->GetManager() : NULL;
  m_ShowBoxes = manager ? manager->GetShowInformationBoxes() : false;
 
  //Show information box only if is enabled in options
  if (m_ShowBoxes)
  {
    albaGUIDialog *dialog = new albaGUIDialog(m_Title.GetCStr(), albaRESIZABLE | albaOK);
    albaGUI *gui = new albaGUI(this);

    //image on the left of the description, or above it
    if (!m_HorizontalImage)
      gui->BeginRow();
    if (!m_ImageFilename.IsEmpty())
      gui->Image(m_ImagesPath + m_ImageFilename);

    gui->BeginGroup(m_BoxLabel);
    gui->Label(m_Description, false, true);
    gui->EndGroup();
    if (!m_HorizontalImage)
      gui->EndRow();

    gui->Divider(true);
    gui->Bool(WIZARD_INFO_SHOW_ID, "Show information boxes", &m_ShowBoxes, true);

    dialog->Add(gui);
    dialog->ShowModal();
    cppDEL(dialog);
  }
}

//----------------------------------------------------------------------------
void albaWizardBlockInformation::SetImage( const char *imageFilename )
//----------------------------------------------------------------------------
{
  //
  m_ImageFilename=imageFilename;
}


//----------------------------------------------------------------------------
void albaWizardBlockInformation::SetBoxLabel( const char *label )
//----------------------------------------------------------------------------
{
  //Set the label of the box
  m_BoxLabel=label;
}

//----------------------------------------------------------------------------
void albaWizardBlockInformation::SetImagePositionToTop()
//----------------------------------------------------------------------------
{
  m_HorizontalImage=true;
}

//----------------------------------------------------------------------------
void albaWizardBlockInformation::SetImagePositionToLeft()
//----------------------------------------------------------------------------
{
  m_HorizontalImage=false;
}


//----------------------------------------------------------------------------
void albaWizardBlockInformation::OnEvent( albaEventBase *alba_event )
//----------------------------------------------------------------------------
{
  if (albaEvent *e = albaEvent::SafeDownCast(alba_event))
  {
    switch(e->GetId())
    {
    case WIZARD_INFO_SHOW_ID:
      {
        //update persistent settings
        if (m_Wizard && m_Wizard->GetManager())
          m_Wizard->GetManager()->SetShowInformationBoxes(m_ShowBoxes);
      }
      break;
    } // end switch case
  }
}


