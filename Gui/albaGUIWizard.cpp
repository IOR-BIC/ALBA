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

#include "albaDefines.h" 
#include "albaIncludeWX.h"
//----------------------------------------------------------------------------
// NOTE: Every CPP file in the ALBA must include "albaDefines.h" as first.
// This force to include Window,wxWidgets and VTK exactly in this order.
// Failing in doing this will result in a run-time error saying:
// "Failure#0: The value of ESP was not properly saved across a function call"
//----------------------------------------------------------------------------
#include "wx/wizard.h"

#include "albaGUIWizard.h"
#include "albaGUIWXDecl.h"
#include "albaGUIWizardPage.h"
#include "albaDecl.h"
#include "albaGUIDecl.h"
#include "albaEvent.h"
#include "albaObserver.h"

//----------------------------------------------------------------------------
// albaGUIWizardWX: the wx dialog of albaGUIWizard
//----------------------------------------------------------------------------
class albaGUIWizardWX : public wxWizard
{
public:
	albaGUIWizardWX(albaGUIWizard *wrapper) : wxWizard() { m_Wrapper = wrapper; }

	albaGUIWizard *m_Wrapper;

protected:
	/** Notify the listener of the wrapper and veto the change if it is disabled */
	void Notify(wxWizardEvent &event, int id)
	{
		if (m_Wrapper->m_Listener)
		{
			albaEvent e(m_Wrapper, id, (long)event.GetDirection());
			m_Wrapper->m_Listener->OnEvent(&e);
		}
		if (!m_Wrapper->m_EnableChangePage)
			event.Veto();
	}
	void OnWizardPageChanging(wxWizardEvent &event) { Notify(event, albaGUIWizard::ALBA_WIZARD_CHANGE_PAGE); }
	void OnWizardPageChange(wxWizardEvent &event) { Notify(event, albaGUIWizard::ALBA_WIZARD_CHANGED_PAGE); }

	DECLARE_EVENT_TABLE()
};

BEGIN_EVENT_TABLE(albaGUIWizardWX, wxWizard)
	EVT_WIZARD_PAGE_CHANGING(wxID_ANY, albaGUIWizardWX::OnWizardPageChanging)
  EVT_WIZARD_PAGE_CHANGED(wxID_ANY, albaGUIWizardWX::OnWizardPageChange)
END_EVENT_TABLE()

//----------------------------------------------------------------------------
albaGUIWizard::albaGUIWizard(const char *title, bool testMode /* = false */)
{
	m_Listener = NULL;
	m_FirstPage = NULL;
	m_EnableChangePage = true;
  m_TestMode = testMode;

	m_Widget = new albaGUIWizardWX(this);
  if (!m_TestMode)
    m_Widget->Create(albaGetFrame(), -1, title, wxNullBitmap, wxDefaultPosition, wxDEFAULT_DIALOG_STYLE | wxRESIZE_BORDER);
}
//----------------------------------------------------------------------------
albaGUIWizard::~albaGUIWizard()
{
	delete m_Widget;
}
//--------------------------------------------------------------------------------
bool albaGUIWizard::Run()
{
	return m_Widget->RunWizard(m_FirstPage ? m_FirstPage->GetPage() : NULL);
}
//--------------------------------------------------------------------------------
void albaGUIWizard::SetFirstPage(albaGUIWizardPage *firstPage)
{
	m_FirstPage = firstPage;

  if (m_Widget->GetPageAreaSizer() != NULL)
    m_Widget->GetPageAreaSizer()->Add(m_FirstPage->GetPage());
}
//----------------------------------------------------------------------------
albaGUIWizardPage *albaGUIWizard::GetCurrentPage()
{
	return albaGUIWizardPage::FromPage(m_Widget->GetCurrentPage());
}
//----------------------------------------------------------------------------
void albaGUIWizard::ShowCurrentPage()
{
	// wx sends the page changed event before showing the page
	wxWizardPage *page = m_Widget->GetCurrentPage();
	if (page == NULL)
		return;
	page->Show();
	page->SetFocus();
	page->Update();
}
//----------------------------------------------------------------------------
void albaGUIWizard::SetNextButtonLabel(const char *label)
{
	wxWindow *nextButton = m_Widget->FindWindowById(wxID_FORWARD);
	if (nextButton)
		nextButton->SetLabel(label);
}
//----------------------------------------------------------------------------
void albaGUIWizard::CallAfter(std::function<void()> function)
{
	m_Widget->CallAfter(function);
}
//----------------------------------------------------------------------------
wxWizard *albaGUIWizard::GetWizard()
{
	return m_Widget;
}
