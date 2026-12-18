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

#ifndef __albaWizardManager_H__
#define __albaWizardManager_H__

//----------------------------------------------------------------------------
// includes :
//----------------------------------------------------------------------------
#include "albaDefines.h"
#include "albaVect3d.h"
#include "albaOpManager.h"
#include "albaWizard.h"

//----------------------------------------------------------------------------
// forward reference
//----------------------------------------------------------------------------
class albaWizardWaitOp;
class albaGUISettingsDialog;
class albaWizardSettings;
class albaGUIProgressBar;
class albaGUIMainFrame;

#ifdef ALBA_EXPORTS
#include "albaDllMacros.h"
EXPORT_STL_VECTOR(ALBA_EXPORT,albaWizard *);
#endif

/**
  Class Name: albaWizardManager.
  Manager of the application wizards (albaWizard): it creates their menu, runs them block by block,
  runs the operations of their blocks through the logic and shows their progress.
*/
class ALBA_EXPORT albaWizardManager
{
public:

  /** Default constructor */
  albaWizardManager();

  /** Default destructor */
  ~albaWizardManager();

  /** Stops the execution of the wizard: called by the running wizard when it ends */
  virtual void WizzardStop();

  /** Run the wizard with the given name in place of the running one (the running one stops if there is none):
  called by the running wizard */
  void WizardSwitch(albaString wizardName);

  /** Run an operation required by a block of the running wizard, managing the special ones (PAUSE, SAVE, OPEN, ...) */
  void RunOp(const char *op);

  /** Return true if the information boxes of the wizards are shown (settings) */
  bool GetShowInformationBoxes();

  /** Set if the information boxes of the wizards are shown (settings) */
  void SetShowInformationBoxes(bool show);

  /** Set the progress bar of the wizards: the logic sets it when it creates it.
  Without it (e.g. in the tests) the progress is not shown */
  void SetProgressBar(albaGUIProgressBar *progressBar) { m_ProgressBar = progressBar; }

  /** Enable the progress gauge of the wizards, or disable and reset it */
  void ShowProgress(bool show);

  /** Set the value of the progress gauge of the wizards */
  void SetProgress(int progress);


private:

  /** Add the Wizard 'op' to the list of available operations. */
  virtual void WizardAdd(albaWizard *wizard, albaString menuPath = "");

  std::vector<albaWizard *> GetWizardList(){return m_WizardList;};

  /** Add the wizards to the menu of the frame at the given path */
  virtual void FillMenu(albaGUIMainFrame *frame, const char *path);

  /** Call this to exec an operation with user interaction and undo/redo services. */
  virtual void WizardRun(albaWizard *wizard, void *wizard_param = NULL);

  /** Run the operation by id. */
  virtual void WizardRun(int wizardId);

  /** Called on operation termination to continue the work flow*/
  virtual void WizardContinue(int opSuccess);

  /** Record the selected vme and enable the menu_entries relative to the compatible wizard. */
  virtual void VmeSelected(albaVME* node);

	/** Record the modified vme and enable the menu_entries relative to the compatible wizard. */
	virtual void VmeModified(albaVME* node);
	
  /** Enable/Disable the men items operation. */
  virtual void EnableWizardMenus(bool CanEnable = true);



  /** returns a description about current step in wizard */
  albaString GetDescription();

  /** Fill the setting dialog with the settings associated to the plugged operations.*/
  void FillSettingDialog(albaGUISettingsDialog *settingDialog);


  int m_NumWizard;
  std::vector<albaWizard *> m_WizardList; ///< List of pointer of plugged wizzard.
  albaWizard *m_RunningWizard;
  albaWizardSettings *m_Settings;
  albaGUIProgressBar *m_ProgressBar; ///< Progress bar of the wizards (owned by the logic)
  albaGUIMainFrame  *m_Frame; ///< main frame with the wizard menu
  albaVME						*m_Selected; ///< Pointer to the current selected node.
  albaWizardWaitOp   *m_WaitOp;

  friend class albaLogicWithManagers; // class albaWizardManager can now access data directly
  friend class albaWizardManagerTest; // for testing 
};
#endif
