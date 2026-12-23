/*=========================================================================
Program:   AlbaMaster
Module:    exAppUtils.cpp
Language:  C++
Date:      $Date: 2018-01-01 12:00:00 $
Version:   $Revision: 1.0.0.0 $
Authors:   Gianluigi Crimi, Nicola Vanella
==========================================================================
Copyright (c) BIC-IOR 2018 (https://github.com/IOR-BIC)

This software is distributed WITHOUT ANY WARRANTY; without even
the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR
PURPOSE. See the above copyright notice for more information.
=========================================================================*/

#include "albaDecl.h"
#include "exAppUtils.h"

//----------------------------------------------------------------------------
albaString exAppUtils::GetApplicationDirectory()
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
albaString exAppUtils::GetConfigDirectory()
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