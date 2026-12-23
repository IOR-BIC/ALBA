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
#include "albaIncludeWX.h"
#include "albaGUIWXDecl.h"
#include "albaApp.h"
#include "albaDecl.h"
#include "albaGUIDecl.h"
#include "albaGUISplashScreen.h"
#include <wx/app.h>

/** Convert a key code of wxWidgets: the characters are unchanged, the other keys are ALBA_KEY_CODES */
static int albaKeyCode(int wxKeyCode)
{
	switch (wxKeyCode)
	{
		case WXK_SHIFT:    return ALBA_KEY_SHIFT;
		case WXK_CONTROL:  return ALBA_KEY_CTRL;
		case WXK_ALT:      return ALBA_KEY_ALT;
		case WXK_PAGEUP:   return ALBA_KEY_PAGEUP;
		case WXK_PAGEDOWN: return ALBA_KEY_PAGEDOWN;
		case WXK_HOME:     return ALBA_KEY_HOME;
		case WXK_END:      return ALBA_KEY_END;
		case WXK_LEFT:     return ALBA_KEY_LEFT;
		case WXK_UP:       return ALBA_KEY_UP;
		case WXK_RIGHT:    return ALBA_KEY_RIGHT;
		case WXK_DOWN:     return ALBA_KEY_DOWN;
		default:           return wxKeyCode < WXK_START ? wxKeyCode : ALBA_KEY_UNKNOWN;
	}
}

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
		if ((type == wxEVT_KEY_DOWN || type == wxEVT_KEY_UP) && m_AlbaApp->OnKey(albaKeyCode(((wxKeyEvent &)event).GetKeyCode()), type == wxEVT_KEY_DOWN))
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
bool albaApp::ShowSplashScreen(const char *imageFile, albaString message, SPLASH_POSITIONS position, albaColor color)
{
	wxBitmap image;
	if (!wxFileExists(imageFile) || !image.LoadFile(imageFile, wxBITMAP_TYPE_BMP))
		return false;

	if (message.IsEmpty() && albaGetFrame())
		message << albaFromWxString(albaGetFrame()->GetLabel()) << " is not a medical device\nand it is not approved for medical usage.";

	// the splash screen deletes itself at the timeout
	albaGUISplashScreen *splash = new albaGUISplashScreen(image, wxSPLASH_CENTRE_ON_SCREEN | wxSPLASH_TIMEOUT, 2000, NULL);
	splash->SetText(message.GetCStr(), position, albaToWxColour(color));
	wxMilliSleep(1500);
	albaYield();
	return true;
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
