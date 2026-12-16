/*=========================================================================

 Program: ALBA (Agile Library for Biomedical Applications)
 Module: albaGUISettings
 Authors: Paolo Quadrani
 
 Copyright (c) BIC
 All rights reserved. See Copyright.txt or


 This software is distributed WITHOUT ANY WARRANTY; without even
 the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR
 PURPOSE.  See the above copyright notice for more information.

=========================================================================*/

#ifndef __albaGUISettings_H__
#define __albaGUISettings_H__

#include "albaObserver.h"

//----------------------------------------------------------------------------
// forward reference
//----------------------------------------------------------------------------
class albaGUI;
class wxConfigBase;

/**
 class name: albaGUISettings
  base class for more complex specified classes regarding the setting of application.
  It returns a gui and generally can access to registry keys.
*/
class ALBA_EXPORT albaGUISettings : public albaObserver
{
public:
  /** constructor */
	albaGUISettings(const albaString &label = "Settings");
  /** destructor */
	~albaGUISettings(); 

  /** Answer to the messages coming from interface. */
  virtual void OnEvent(albaEventBase *alba_event);

  /** Return the GUI of the setting panel.*/
  albaGUI* GetGui();

  /** Return the settings' label*/
  const char *GetLabel() {return m_Label.GetCStr();};

protected:
  /** Create the GUI for the setting panel.*/
  virtual void CreateGui();

  /** Initialize the settings.*/
  virtual void InitializeSettings();

  /** Read the setting with the given key into value; if the key is missing, value is written
    as its default. Return true if the key was found. */
  bool ReadSetting(const char *key, int &value);

  /** Write the setting with the given key and save the settings */
  void WriteSetting(const char *key, int value);

  albaGUI *m_Gui;
  albaString m_Label;

  wxConfigBase *m_Config; ///< User settings (in the Gui classes only)

};
#endif
