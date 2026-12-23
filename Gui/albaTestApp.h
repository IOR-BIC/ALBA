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

#ifndef __albaTestApp_H__
#define __albaTestApp_H__

#include "albaDefines.h"

class wxApp;

/**
  Class Name: albaTestApp.
  Fake application used by the unit tests: it has no event loop and it is created and destroyed for every test.
  It gives a name to the application, used to store the settings, and sends the log to the standard output.
  Compiled only if BUILD_TESTING is enabled.
*/
class ALBA_EXPORT albaTestApp
{
public:
	albaTestApp(const char *appName);
	~albaTestApp();

	/** Initialize the GUI library: to be called by the tests that create windows, before creating them */
	void InitializeGui();

	/** Delete all the settings of the test application */
	void ClearSettings();

	/** Write a setting of the test application; the key can start with a group ("group/key") */
	void WriteSetting(const char *key, int value);

	/** Read a setting of the test application: return false if the key is missing, then value is not changed */
	bool ReadSetting(const char *key, int &value);

protected:
	wxApp *m_App;
	bool m_GuiInitialized;
};

#endif
