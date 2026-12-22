/*=========================================================================

 Program: ALBA (Agile Library for Biomedical Applications)
 Module: albaGUIHolder
 Authors: Silvano Imboden
 
 Copyright (c) BIC
 All rights reserved. See Copyright.txt or


 This software is distributed WITHOUT ANY WARRANTY; without even
 the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR
 PURPOSE.  See the above copyright notice for more information.

=========================================================================*/
#ifndef __albaGUIHolder_H__
#define __albaGUIHolder_H__
//----------------------------------------------------------------------------
// Include:
//----------------------------------------------------------------------------
#include "albaDefines.h"

//----------------------------------------------------------------------------
// forward reference
//----------------------------------------------------------------------------
class albaGUI;
class albaGUIHolderWX;
class albaGUIPanel;
class albaObserver;
class wxWindow;

/**
  class name: albaGUIHolder
  Panel with a title in which a developer can put a albaGUI, one at a time.
*/
class ALBA_EXPORT albaGUIHolder
{
public:
  /** Create the holder in the main frame, ready to be shown on the side bar */
  albaGUIHolder(bool closeButton = false, bool hideTitle = false);
  virtual ~albaGUIHolder();

  /** Put the gui inside the holder, removing the previous one. */
  bool Put(albaGUI *gui);

  /** Remove the current gui from the holder. */
  bool RemoveCurrentGui();

  /** Set the title shown on top of the holder */
  void SetTitle(const char *title);

  /** Add a help button on the title bar: it sends an event with id to the listener */
  void AddHelpButton(albaObserver *listener, int id);

protected:
  friend class albaGUIHolderWX;
  friend class albaGUISettingsDialog;
  friend class albaSideBar;

  /** Create the holder as a child of parent */
  albaGUIHolder(wxWindow *parent, bool closeButton, bool hideTitle);

  /** Return the panel of the holder, to place it in the windows of Gui */
  albaGUIPanel *GetPanel();

  albaGUIHolderWX *m_Widget;
};
#endif
