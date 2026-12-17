/*=========================================================================

 Program: ALBA (Agile Library for Biomedical Applications)
 Module: albaGUIComboBox
 Authors: Gianluigi Crimi

 Copyright (c) BIC
 All rights reserved. See Copyright.txt or


 This software is distributed WITHOUT ANY WARRANTY; without even
 the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR
 PURPOSE.  See the above copyright notice for more information.

=========================================================================*/
#ifndef __albaGUIComboBox_h
#define __albaGUIComboBox_h

#include "albaDefines.h"
#include "albaString.h"

class albaGUI;

/** albaGUIComboBox - combo of strings created by albaGUI::Combo, which owns it.
  Its interface exposes no wx type (see albaGUIDecl.h). Indexes start from 0. */
class ALBA_EXPORT albaGUIComboBox
{
public:
  /** Value returned by the selection methods when there is no such item */
  enum { NOT_FOUND = -1 };

  /** Number of items */
  int GetCount();

  /** Text of an item */
  albaString GetString(int n);

  /** Add an item at the end, or before position pos */
  void Append(const char *text);
  void Insert(const char *text, int pos);

  /** Remove all the items */
  void Clear();

  /** Index of the selected item, NOT_FOUND if none is selected */
  int GetSelection();
  void Select(int n);

  /** Text of the selected item, "" if none is selected */
  albaString GetStringSelection();

  /** Tooltip shown on the combo */
  void SetToolTip(const albaString &text);

  /** Enable or disable the combo */
  void Enable(bool enable);

protected:
  friend class albaGUI;

  /** Created only by albaGUI::Combo: the combo is the widget of the gui with the given id */
  albaGUIComboBox(albaGUI *gui, int widgetId);

  albaGUI *m_Gui;
  int m_WidgetId;
};

#endif
