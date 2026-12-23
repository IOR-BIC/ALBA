/*=========================================================================

 Program: ALBA (Agile Library for Biomedical Applications)
 Module: albaGUIWizard
 Authors: Matteo Giacomoni, Gianluigi Crimi
 
 Copyright (c) BIC
 All rights reserved. See Copyright.txt or


 This software is distributed WITHOUT ANY WARRANTY; without even
 the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR
 PURPOSE.  See the above copyright notice for more information.

=========================================================================*/
#ifndef __albaGUIWizard_H__
#define __albaGUIWizard_H__
//----------------------------------------------------------------------------
// Include:
//----------------------------------------------------------------------------
#include "albaDefines.h"
#include "albaDecl.h"
#include <functional>

//----------------------------------------------------------------------------
// forward references :
//----------------------------------------------------------------------------
class albaGUIWizardWX;
class albaGUIWizardPage;
class albaObserver;
class wxWizard;

/**
  Class Name: albaGUIWizard.
  Multi page dialog of a single operation (e.g. the DICOM importer): it holds the pages (albaGUIWizardPage),
  sets the first one and enables changing page. The listener receives ALBA_WIZARD_CHANGE_PAGE before the page
  changes and ALBA_WIZARD_CHANGED_PAGE after it, with the direction (true = forward) as argument.
  Not to be confused with albaWizard, the application wizard that runs a sequence of operations.
*/
class ALBA_EXPORT albaGUIWizard
{
public:
  /** constructor. In test mode no window is created. */
	albaGUIWizard(const char *title, bool testMode = false);
  /** destructor. */
	virtual ~albaGUIWizard();

  /** Set the Listener that will receive event-notification. */
	void SetListener(albaObserver *listener) {m_Listener = listener;};

  /** Show the wizard from the first page; return true if it was closed with Finish. */
	bool Run();

  /** Set the first page of the wizard. */
	void SetFirstPage(albaGUIWizardPage *firstPage);

  /** Return the first page of the wizard. */
  albaGUIWizardPage *GetFirstPage() {return m_FirstPage;};

  /** Return the page shown, NULL if none */
  albaGUIWizardPage *GetCurrentPage();

  /** Show the current page, give it the focus and redraw it. */
  void ShowCurrentPage();

  /** Set the label of the button that goes to the next page. */
  void SetNextButtonLabel(const char *label);

  /** Run the function once the events being processed are handled (e.g. when the wizard is shown). */
  void CallAfter(std::function<void()> function);

  /** Enable the changing of the page. */
	void EnableChangePageOn() {m_EnableChangePage = true;};
  /** Disable the changing of the page. */
	void EnableChangePageOff() {m_EnableChangePage = false;};

  /** Return the enable changing of the page. */
  bool GetEnableChangePage() {return m_EnableChangePage;};

  /** Message Ids */
	enum ID_MESSAGES
	{
		ALBA_WIZARD_CHANGE_PAGE = MINID,
    ALBA_WIZARD_CHANGED_PAGE,
		ID_LAST,
	};

protected:
	friend class albaGUIWizardWX;
	friend class albaGUIWizardPage;

	/** Return the wx dialog, parent of the pages */
	wxWizard *GetWizard();

	albaGUIWizardWX *m_Widget;
	albaObserver *m_Listener;
	albaGUIWizardPage *m_FirstPage;
	bool m_EnableChangePage;
  bool m_TestMode;
};
#endif
