/*=========================================================================

 Program: ALBA (Agile Library for Biomedical Applications)
 Module: albaTreeContextualMenuTest
 Authors: Paolo Quadrani
 
 Copyright (c) BIC
 All rights reserved. See Copyright.txt or


 This software is distributed WITHOUT ANY WARRANTY; without even
 the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR
 PURPOSE.  See the above copyright notice for more information.

=========================================================================*/


#include "albaDefines.h" 
//----------------------------------------------------------------------------
// NOTE: Every CPP file in the ALBA must include "albaDefines.h" as first.
// This force to include Window,wxWidgets and VTK exactly in this order.
// Failing in doing this will result in a run-time error saying:
// "Failure#0: The value of ESP was not properly saved across a function call"
//----------------------------------------------------------------------------

#include <cppunit/config/SourcePrefix.h>
#include "albaTreeContextualMenuTest.h"
#include "albaTreeContextualMenu.h"
#include "albaGUIContextualMenu.h"

#include "albaViewVTK.h"

#include "albaVMESurface.h"
#include "albaOpManager.h"

#define TEST_RESULT CPPUNIT_ASSERT(result);

//----------------------------------------------------------------------------
void albaTreeContextualMenuTest::TestFixture()
//----------------------------------------------------------------------------
{
}

//----------------------------------------------------------------------------
void albaTreeContextualMenuTest::TestStaticAllocation()
//----------------------------------------------------------------------------
{
  albaTreeContextualMenu menu;
}

//----------------------------------------------------------------------------
void albaTreeContextualMenuTest::TestDynamicAllocation()
//----------------------------------------------------------------------------
{
  albaTreeContextualMenu *menu = new albaTreeContextualMenu();
  delete menu;
}

//----------------------------------------------------------------------------
void albaTreeContextualMenuTest::TestCreateContextualMenu()
//----------------------------------------------------------------------------
{
  albaViewVTK *view = new albaViewVTK();
  albaVMESurface *vme = albaVMESurface::New();

	albaOpManager *opManager = new albaOpManager();

  // create contextual menu for VME with one existing view.
  albaTreeContextualMenu *menu1 = new albaTreeContextualMenu();
	menu1->SetOpManager(opManager);
  menu1->CreateContextualMenu(NULL, view, vme, true);

 
  // The edit commands are present
  CPPUNIT_ASSERT(menu1->m_Menu->HasItem(RMENU_CUT));

  // Contextual menu with view active, but no one VME selected.
  // Should contain only the "Keep tree nodes sorted" menu item.
  albaTreeContextualMenu *menu2 = new albaTreeContextualMenu();
	menu2->SetOpManager(opManager);
  menu2->CreateContextualMenu(NULL, view, vme, false);
  CPPUNIT_ASSERT(!menu2->m_Menu->HasItem(RMENU_CUT));
	

  // Contextual menu for VME with no one view created.
  albaTreeContextualMenu *menu3 = new albaTreeContextualMenu();
	menu3->SetOpManager(opManager);
  menu3->CreateContextualMenu(NULL, NULL, vme, true);
	

  // No view: no display commands
  CPPUNIT_ASSERT(!menu3->m_Menu->HasItem(RMENU_SHOW_VME));
  CPPUNIT_ASSERT(menu3->m_Menu->HasItem(RMENU_CUT));

  delete view;
  albaDEL(vme);

  delete menu1;
  delete menu2;
  delete menu3;

	cppDEL(opManager);
}
