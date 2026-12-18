/*=========================================================================

 Program: ALBA (Agile Library for Biomedical Applications)
 Module: albaWizardManager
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
#include "albaWizardManager.h"
#include "albaWizardSettings.h"
#include "albaWizard.h"
#include "albaWizardWaitOp.h"
#include "albaGUIProgressBar.h"
#include "albaGUISettingsDialog.h"
#include "albaServiceLocator.h"
#include "albaAbsLogicManager.h"
#include "albaGUIMainFrame.h"

//----------------------------------------------------------------------------
albaWizardManager::albaWizardManager()
//----------------------------------------------------------------------------
{
  //Setting default values
  m_Frame = NULL;
  m_Selected = NULL;
  m_RunningWizard =NULL;
  m_ProgressBar = NULL;
  m_Settings=new albaWizardSettings();
  m_NumWizard = 0;
  m_WizardList.clear();
  m_WaitOp = new albaWizardWaitOp;
}

//----------------------------------------------------------------------------
albaWizardManager::~albaWizardManager()
//----------------------------------------------------------------------------
{
  //deleting all plugged wizards
  for (int i=0;i<m_WizardList.size();i++)
    delete m_WizardList[i];

  //Clearing wizard list
  m_WizardList.clear();

  delete m_WaitOp;
  delete m_Settings;
}


//----------------------------------------------------------------------------
void albaWizardManager::FillSettingDialog(albaGUISettingsDialog *settingDialog)
//----------------------------------------------------------------------------
{
  //Fill the settings menu with wizard specific settings
  if (m_Settings != NULL)
    settingDialog->AddPage(m_Settings->GetGui(), m_Settings->GetLabel());
}

//----------------------------------------------------------------------------
void albaWizardManager::WizardAdd( albaWizard *wizard, albaString menuPath /*= ""*/ )
//----------------------------------------------------------------------------
{
  //Add a new wizard
  m_WizardList.push_back(wizard);
  wizard->SetMenuPath(menuPath);
  //Setting id starting on WIZARD_START
  wizard->SetId(m_NumWizard+WIZARD_START);
  wizard->m_Manager=this;
  m_NumWizard++;
}

//----------------------------------------------------------------------------
void albaWizardManager::FillMenu(albaGUIMainFrame *frame, const char *path)
{
	m_Frame = frame;
	if (m_Frame == NULL)
		return;
	for (int i = 0; i < m_NumWizard; i++)
	{
		albaWizard *wizard = m_WizardList[i];
		albaString wizardPath = path;
		if (wizard->GetMenuPath() != "")
			wizardPath << "/" << wizard->GetMenuPath();
		m_Frame->AddMenuItem(wizardPath, wizard->GetId(), wizard->GetLabel());
	}
}

//----------------------------------------------------------------------------
void albaWizardManager::WizardRun( int wizardId )
//----------------------------------------------------------------------------
{
  //Run a wizard starting from is menuid
  int index = wizardId - WIZARD_START;
  if(index >=0 && index <m_NumWizard) 
    WizardRun(m_WizardList[index]);
}

//----------------------------------------------------------------------------
void albaWizardManager::WizardRun( albaWizard *wizard, void *wizard_param /*= NULL*/ )
//----------------------------------------------------------------------------
{
  
  //Disabling wizard menu on wizard start
  EnableWizardMenus(false);

  m_RunningWizard=wizard;
  if (wizard_param != NULL)
  {
    m_RunningWizard->SetParameters(wizard_param);
  }
  
  //tell the logic about wizard start: menus, toolbar and operations are locked
  if (albaServiceLocator::GetLogicManager())
    albaServiceLocator::GetLogicManager()->WizardRunStarting(); 

  //set selected VME and execute the wizard
  m_RunningWizard->SetSelectedVME(m_Selected);
  m_RunningWizard->Execute();
}

//----------------------------------------------------------------------------
void albaWizardManager::VmeSelected( albaVME* node )
//----------------------------------------------------------------------------
{
  //update selected vme
  m_Selected=node;
  if (m_RunningWizard)
  {
    //if there is a running wizard we select the vme on it
    m_RunningWizard->SetSelectedVME(node);
  }
  else
  {
    //else we enable/disable menu depending on wizard accept function
    EnableWizardMenus();
  }
}

//----------------------------------------------------------------------------
void albaWizardManager::VmeModified(albaVME* node)
{
	if (!m_RunningWizard && node == m_Selected)
	{
		//else we enable/disable menu depending on wizard accept function
		EnableWizardMenus();
	}
}

//----------------------------------------------------------------------------
void albaWizardManager::WizzardStop()
//----------------------------------------------------------------------------
{
  //Stopping wizard execution
  m_RunningWizard=NULL;

  EnableWizardMenus();

  //tell the logic about wizard end
  if (albaServiceLocator::GetLogicManager())
    albaServiceLocator::GetLogicManager()->WizardRunTerminated();
}

//----------------------------------------------------------------------------
void albaWizardManager::EnableWizardMenus( bool CanEnable /*= true*/ )
//----------------------------------------------------------------------------
{
	// when CanEnable is false all the wizards are disabled
	if (m_Frame)
		for (int i = 0; i < m_NumWizard; i++)
			m_Frame->EnableCommand(m_WizardList[i]->GetId(), CanEnable && m_WizardList[i]->Accept(m_Selected));
}

//----------------------------------------------------------------------------
void albaWizardManager::WizardSwitch(albaString wizardName)
//----------------------------------------------------------------------------
{
  int i;
  for(i=0;i<m_NumWizard;i++)
    if (wizardName == m_WizardList[i]->GetName())
    {
      WizardRun(WIZARD_START+i);
      break;
    }
  //If we not found the required wizard we stop the execution of the current
  if (i==m_NumWizard)
     WizzardStop();
}

//----------------------------------------------------------------------------
bool albaWizardManager::GetShowInformationBoxes()
//----------------------------------------------------------------------------
{
  return m_Settings->GetShowInformationBoxes() != 0;
}

//----------------------------------------------------------------------------
void albaWizardManager::SetShowInformationBoxes(bool show)
//----------------------------------------------------------------------------
{
  m_Settings->SetShowInformationBoxes(show);
}

//----------------------------------------------------------------------------
void albaWizardManager::ShowProgress(bool show)
//----------------------------------------------------------------------------
{
  if (m_ProgressBar)
    m_ProgressBar->Enable(show);
}

//----------------------------------------------------------------------------
void albaWizardManager::SetProgress(int progress)
//----------------------------------------------------------------------------
{
  if (m_ProgressBar)
    m_ProgressBar->SetValue(progress);
}

//----------------------------------------------------------------------------
void albaWizardManager::WizardContinue(int opSuccess)
//----------------------------------------------------------------------------
{
  //Called from logic on operation done to continue the execution 
  //of the wizard, opSuccess is false if user abort the operation
  if (m_RunningWizard)
    m_RunningWizard->ContinueExecution(opSuccess);
  else 
    albaLogMessage("Error no wizard running");
}



//----------------------------------------------------------------------------
albaString albaWizardManager::GetDescription()
//----------------------------------------------------------------------------
{
  //return the description of the wizard 
  //used in the main window titlebar
  if (m_RunningWizard)
    return m_RunningWizard->GetDescriptionTitle();
  else 
    return albaString("No running wizard");

}

//----------------------------------------------------------------------------
void albaWizardManager::RunOp(const char *op)
//----------------------------------------------------------------------------
{
  albaAbsLogicManager *logic = albaServiceLocator::GetLogicManager();
  if (logic == NULL)
    return;

  //Special operations for the wizard: the file operations end at once and the wizard continues with their result,
  //the others are run by the logic and the wizard continues when they end
  albaString opString=op;
  if (opString=="PAUSE")
    logic->WizardRunOp(m_WaitOp);
  else if (opString=="SAVE")
    WizardContinue(logic->FileSave() != ALBA_ERROR);
  else if (opString=="SAVE_AS")
    WizardContinue(logic->FileSaveAs() != ALBA_ERROR);
  else if (opString=="OPEN")
    WizardContinue(logic->FileOpen() != ALBA_ERROR);
  else if (opString=="DELETE")
    logic->WizardRunOp(OP_DELETE);
  else if (opString=="NEW")
    WizardContinue(logic->FileNew() != ALBA_ERROR);
  else if (opString=="RELOAD")
    WizardContinue(logic->FileReload() != ALBA_ERROR);
  else if (opString=="SNAPSHOT")
    WizardContinue(logic->CreateSnapshot() != ALBA_ERROR);
  else
    logic->WizardRunOp(opString.GetCStr());
}

