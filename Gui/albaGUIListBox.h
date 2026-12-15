/*=========================================================================

 Program: ALBA (Agile Library for Biomedical Applications)
 Module: albaGUIListBox
 Authors: Gianluigi Crimi

 Copyright (c) BIC
 All rights reserved. See Copyright.txt or


 This software is distributed WITHOUT ANY WARRANTY; without even
 the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR
 PURPOSE.  See the above copyright notice for more information.

=========================================================================*/
#ifndef __albaGUIListBox_h
#define __albaGUIListBox_h

#include "albaDefines.h"
#include "albaString.h"

class albaGUI;

/** albaGUIListBox - list of strings created by albaGUI::ListBox, which owns it.
  Its interface exposes no wx type (see albaGUIDecl.h). Indexes start from 0. */
class ALBA_EXPORT albaGUIListBox
{
public:
  /** Value returned by FindString and by the selection methods when there is no such item */
  enum { NOT_FOUND = -1 };

  /** Number of items */
  int GetCount();
  bool IsEmpty();

  /** Text of an item */
  albaString GetString(int n);
  void SetString(int n, const char *text);

  /** Index of the item with the given text, NOT_FOUND if there is none */
  int FindString(const char *text);

  /** Add an item at the end, or before position pos */
  void Append(const char *text);
  void Insert(const char *text, int pos);

  /** Add an item at the end with a pointer of the caller's data, returned by GetClientData */
  void Append(const char *text, void *clientData);
  void *GetClientData(int n);

  /** Remove an item, or all the items */
  void Delete(int n);
  void Clear();

  /** Index of the selected item, NOT_FOUND if none is selected */
  int GetSelection();
  void SetSelection(int n, bool select = true);
  void Select(int n);

  /** Text of the selected item, "" if none is selected */
  albaString GetStringSelection();
  bool SetStringSelection(const char *text);

  /** Send the selection event of the selected item, as if the user had selected it */
  void NotifySelection();

  /** Copy the selection into the variable bound to the list, without sending events */
  void TransferFromWindow();

  /** Enable or disable the list */
  void Enable(bool enable);

  /** Redraw the list */
  void Update();

protected:
  friend class albaGUI;

  /** Created only by albaGUI::ListBox: the list is the widget of the gui with the given id */
  albaGUIListBox(albaGUI *gui, int widgetId);

  albaGUI *m_Gui;
  int m_WidgetId;
};

#endif
