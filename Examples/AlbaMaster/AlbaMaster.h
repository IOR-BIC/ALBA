/*=========================================================================
Program:   AlbaMaster
Module:    AlbaMaster.h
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

#ifndef __AlbaApp_H__
#define __AlbaApp_H__

//----------------------------------------------------------------------------
// Include:
//----------------------------------------------------------------------------
#include "albaLogicWithManagers.h" 
#include "albaApp.h"

// ============================================================================
class AlbaMaster : public albaApp
// ============================================================================
{
public:
  bool OnInit();
  int  OnExit();

	/** Send the keys to the logic, for the global hot keys */
	bool OnKey(int keyCode, bool down);

protected:
  albaLogicWithManagers *m_Logic;
	bool m_LogicInitialized;

	void OnFatalException();
};
#endif //__AlbaApp_H__
