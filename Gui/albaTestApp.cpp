/*=========================================================================

 Program: ALBA (Agile Library for Biomedical Applications)
 Module: albaTestApp
 Authors: Gianluigi Crimi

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

#include "albaTestApp.h"

#include <iostream>
#include <wx/app.h>
#include <wx/config.h>
#include <wx/log.h>
#include <wx/module.h>

//----------------------------------------------------------------------------
albaTestApp::albaTestApp(const char *appName)
{
	m_GuiInitialized = false;

	m_App = new wxApp(); // it becomes the current application
	m_App->argc = 0;
	m_App->argv = NULL;
	m_App->SetAppName(appName);

	// Direct wx logging to stdout
	static wxLogStream logStream(&std::cout);
	wxLog::SetActiveTarget(&logStream);
	wxLog::EnableLogging(true);
}
//----------------------------------------------------------------------------
albaTestApp::~albaTestApp()
{
	if (m_GuiInitialized)
		m_App->CleanUp(); // it deletes also the windows closed by the test: without event loop nobody else does it

	cppDEL(m_App);
	wxApp::SetInstance(NULL);
}
//----------------------------------------------------------------------------
void albaTestApp::InitializeGui()
{
	if (m_GuiInitialized)
		return;

	// same steps of the start of a wx application
	int argc = 0;
	char *argv[] = { NULL };
	m_App->Initialize(argc, argv);
	m_GuiInitialized = true;

	// The modules are initialized once for all the tests of the process and never cleaned up: the cleanup deletes the generic
	// renderer of wx, but its static native renderers keep using it (a crash when the theme of Windows is not active)
	static bool modulesInitialized = false;
	if (!modulesInitialized)
	{
		wxModule::RegisterModules();
		wxModule::InitializeModules();
		modulesInitialized = true;
	}
}
//----------------------------------------------------------------------------
void albaTestApp::ClearSettings()
{
	wxConfig config(wxEmptyString);
	config.DeleteAll();
}
//----------------------------------------------------------------------------
void albaTestApp::WriteSetting(const char *key, int value)
{
	wxConfig config(wxEmptyString);
	config.Write(key, value);
}
//----------------------------------------------------------------------------
bool albaTestApp::ReadSetting(const char *key, int &value)
{
	wxConfig config(wxEmptyString);
	return config.Read(key, &value);
}
