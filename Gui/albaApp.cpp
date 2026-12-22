/*=========================================================================

 Program: ALBA (Agile Library for Biomedical Applications)
 Module: albaApp
 Authors: Gianluigi Crimi

 Copyright (c) BIC
 All rights reserved. See Copyright.txt or


 This software is distributed WITHOUT ANY WARRANTY; without even
 the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR
 PURPOSE.  See the above copyright notice for more information.

=========================================================================*/

#include "albaDefines.h"
#include "albaGUIWXDecl.h"
#include "albaApp.h"
#include "albaGUIDecl.h"
#include <wx/app.h>

/** Application object of wxWidgets: it forwards its calls to the albaApp */
class albaWXApp : public wxApp
{
public:
	albaWXApp(albaApp *app) { m_AlbaApp = app; }

	bool OnInit() override
	{
		m_AlbaApp->m_Argc = argc;
		m_AlbaApp->m_Argv = argv;
		if (!m_AlbaApp->OnInit())
			return false;
		if (albaGetFrame())
			SetTopWindow(albaGetFrame());
		wxHandleFatalExceptions();
		return true;
	}

	int OnExit() override { return m_AlbaApp->OnExit(); }

	void OnFatalException() override { m_AlbaApp->OnFatalException(); }

	int FilterEvent(wxEvent& event) override
	{
		wxEventType type = event.GetEventType();
		if ((type == wxEVT_KEY_DOWN || type == wxEVT_KEY_UP) && m_AlbaApp->OnKey(((wxKeyEvent &)event).GetKeyCode(), type == wxEVT_KEY_DOWN))
			return Event_Processed;
		return Event_Skip;
	}

protected:
	albaApp *m_AlbaApp;
};

//----------------------------------------------------------------------------
albaApp::albaApp()
{
	m_App = NULL;
	m_Argc = 0;
	m_Argv = NULL;
}
//----------------------------------------------------------------------------
albaApp::~albaApp()
{
}
//----------------------------------------------------------------------------
int albaApp::Run(albaApp *app)
{
	// wxWidgets deletes its application object at the end of wxEntry
	app->m_App = new albaWXApp(app);
	wxApp::SetInstance(app->m_App);
	int result = wxEntry(GetModuleHandle(NULL), NULL, NULL, SW_SHOWNORMAL);
	app->m_App = NULL;
	return result;
}
