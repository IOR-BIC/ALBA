/*=========================================================================
Program:   AlbaViewer
Module:    appUtils.cpp
Language:  C++
Date:      $Date: 2019-01-01 12:00:00 $
Version:   $Revision: 1.0.0.0 $
Authors:   Nicola Vanella
==========================================================================
Copyright (c) BIC-IOR 2019 (https://github.com/IOR-BIC)

This software is distributed WITHOUT ANY WARRANTY; without even
the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR
PURPOSE. See the above copyright notice for more information.
=========================================================================*/

#include "albaDecl.h"
#include "appUtils.h"

/*#include "albaDefines.h" */
//----------------------------------------------------------------------------
// NOTE: Every CPP file in the APP must include "appDefines.h" as first.
// This force to include Window, wxWidgets and VTK exactly in this order.
//----------------------------------------------------------------------------

// #include "appUtils.h"
// 
// #include "albaDecl.h"

//----------------------------------------------------------------------------
albaString appUtils::GetApplicationDirectory()
{
#ifndef _DEBUG
	// RELEASE 
	albaString applicationDirectory = albaGetApplicationDirectory();
	return applicationDirectory;

#else
	// DEBUG
	albaString sourceDir = ALBA_SOURCE_DIR;

	sourceDir.Replace('/', '\\');

	return sourceDir;

#endif
}

//----------------------------------------------------------------------------
albaString appUtils::GetConfigDirectory()
{
	//getting the Config directory
	albaString config_dir = albaGetApplicationDirectory();

#ifdef _DEBUG
	config_dir = ALBA_SOURCE_DIR;
	config_dir += "\\Installer";
#endif
	config_dir += "\\Config";

	config_dir.Replace('/', '\\');

	return config_dir;
}