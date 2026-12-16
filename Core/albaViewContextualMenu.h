/*=========================================================================

 Program: ALBA (Agile Library for Biomedical Applications)
 Module: albaViewContextualMenu
 Authors: Paolo Quadrani
 
 Copyright (c) BIC
 All rights reserved. See Copyright.txt or


 This software is distributed WITHOUT ANY WARRANTY; without even
 the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR
 PURPOSE.  See the above copyright notice for more information.

=========================================================================*/

#ifndef __albaViewContextualMenu_H__
#define __albaViewContextualMenu_H__

#include "albaServiceClient.h"
#include "albaAbsLogicManager.h"

//----------------------------------------------------------------------------
// forward references;
//----------------------------------------------------------------------------
class albaView;
class albaGUIViewPage;
class albaEvent;
class albaObserver;

/**
  class name: albaViewContextualMenu
  Class that handle menu' opened with right button click of the mouse over the view.
*/
class ALBA_EXPORT albaViewContextualMenu : public albaServiceClient
{
public:
  /** constructor  */
  albaViewContextualMenu();
  /** destructor  */
  virtual ~albaViewContextualMenu();
  /** function for setting the listener of events coming from another object*/

	/**  Visualize the contextual menu of the selected view and of its page in the view area. */
  void ShowContextualMenu(albaGUIViewPage *page, albaView *view, bool vme_menu);		

protected:
  albaGUIViewPage *m_ChildViewActive;
  albaView     *m_ViewActive;

	/** Execute the command chosen in the contextual menu */
	void OnContextualViewMenu(int id);
};
#endif
