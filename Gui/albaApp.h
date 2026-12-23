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

#ifndef __albaApp_H__
#define __albaApp_H__

#include "albaDefines.h"
#include "albaColor.h"
#include "albaString.h"

class albaWXApp;

/**
  Class Name: albaApp.
  Base class of an ALBA application: derive it, override OnInit (create the logic and the frame) and OnExit,
  and add ALBA_IMPLEMENT_APP(<derived class>) in one source file of the application.
  The application object of the GUI library is created by Run and forwards its calls to this class.
*/
class ALBA_EXPORT albaApp
{
public:
	/** Position of the message on the splash screen */
	enum SPLASH_POSITIONS
	{
		SPLASH_TOP_LEFT,
		SPLASH_TOP_CENTER,
		SPLASH_TOP_RIGHT,
		SPLASH_BOTTOM_LEFT,
		SPLASH_BOTTOM_CENTER,
		SPLASH_BOTTOM_RIGHT,
		SPLASH_CENTER
	};

	albaApp();
	virtual ~albaApp();

	/** Called at the start of the application: return false to exit */
	virtual bool OnInit() { return true; }

	/** Called at the end of the application: the returned value is the exit code */
	virtual int OnExit() { return 0; }

	/** Called after a fatal exception (a crash), before the application is closed */
	virtual void OnFatalException() {}

	/** Called for every key pressed (down true) or released: return true if the key is used and must not be processed further.
	keyCode is a character or one of ALBA_KEY_CODES */
	virtual bool OnKey(int keyCode, bool down) { return false; }

	/** Number of the command line arguments, valid from OnInit */
	int GetArgc() { return m_Argc; }

	/** Command line arguments, valid from OnInit */
	char **GetArgv() { return m_Argv; }

	/** Show the bmp image file as splash screen, centered on the screen for two seconds, with the message at the given position
	(by default: the application is not a medical device). To be called after the creation of the frame, whose title is the
	name written in the default message. Return false if the image cannot be loaded */
	bool ShowSplashScreen(const char *imageFile, albaString message = "", SPLASH_POSITIONS position = SPLASH_TOP_RIGHT, albaColor color = albaColor(0, 0, 0));

	/** Run the application: called by ALBA_IMPLEMENT_APP */
	static int Run(albaApp *app);

protected:
	friend class albaWXApp;

	albaWXApp *m_App;
	int m_Argc;
	char **m_Argv;
};

/** Define the entry point of the application, that runs an object of the given class derived from albaApp */
#define ALBA_IMPLEMENT_APP(appClass) \
	int __stdcall WinMain(struct HINSTANCE__ *, struct HINSTANCE__ *, char *, int) \
	{ \
		appClass app; \
		return albaApp::Run(&app); \
	}

#endif
