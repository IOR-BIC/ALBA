/*=========================================================================

 Program: ALBA (Agile Library for Biomedical Applications)
 Module: albaGUICheckListBox
 Authors: Silvano Imboden

 Copyright (c) BIC
 All rights reserved. See Copyright.txt or


 This software is distributed WITHOUT ANY WARRANTY; without even
 the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR
 PURPOSE.  See the above copyright notice for more information.

=========================================================================*/
#ifndef __albaGUICheckListBox_H__
#define __albaGUICheckListBox_H__

#include "albaDefines.h"
#include "albaString.h"

class albaGUI;
class albaGUICheckListBoxWX;
class wxWindow;

enum CHECKLIST_MODE_ID
{
	MODE_CHECK,
	MODE_RADIO
};

/** albaGUICheckListBox - list of items with a check box, created by albaGUI::CheckList, which owns it.
  It sends albaEvent(sender, widget_id, item_id, checked) when an item is checked and
  albaEvent(sender, widget_id, item_id) when an item is selected.
  Its interface exposes no wx type (see albaGUIDecl.h). */
class ALBA_EXPORT albaGUICheckListBox
{
public:
  /** Clear the checked listbox. */
  void Clear();

  /** Add the item to the checked listbox. */
  void AddItem(int id, albaString label);

  /** Add the item to the checked listbox and allow to check it. */
  void AddItem(int id, albaString label, bool checked);

  /** Remove the item from the checked listbox. */
  void RemoveItem(int id);

  /** Check/Uncheck the item into the checked listbox. */
  void CheckItem(int id, bool check);

  /** Set the item label. */
  void SetItemLabel(int id, albaString label);

  /** Get the item label. */
  albaString GetItemLabel(int id);

  /** Select the item. */
  void Select(int id);

  /** Get the selected item. */
  int GetSelection();

  /** Return true if the item is checked. */
  bool IsItemChecked(int id);

  /** Set the check mode of the checked listbox to be MODE_RADIO or MODE_CHECK. */
  void SetCheckMode(int mode);

  /** Return the index of the item into the checked listbox, otherwise -1 if the item is not present. */
  int FindItem(const char *label);

  /** Return the index of the item into the array, otherwise -1 if the item is not present. */
  int FindItemIndex(int id);

  /** Return true if the event raised is coming from a check/uncheck item.*/
  bool IsCheckEvent();

  /** Return the number of inserted items.*/
  int GetNumberOfItems();

  /** Highlight Item*/
  void HighlightItem(int index, int rgbText[3], int rgbBack[3]);

  /** Enable or disable the list */
  void Enable(bool enable);

  /** Redraw the list */
  void Update();

protected:
  friend class albaGUI;

  /** Created only by albaGUI::CheckList: the list is a widget of gui with the given widget id */
  albaGUICheckListBox(albaGUI *gui, int widgetId, int width, int height);

  /** The window of the list, for albaGUI */
  wxWindow *GetWindow();

  albaGUICheckListBoxWX *m_Widget;
};
#endif
