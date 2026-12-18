/*=========================================================================

 Program: ALBA (Agile Library for Biomedical Applications)
 Module: albaGUITable
 Authors: Gianluigi Crimi

 Copyright (c) BIC
 All rights reserved. See Copyright.txt or


 This software is distributed WITHOUT ANY WARRANTY; without even
 the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR
 PURPOSE.  See the above copyright notice for more information.

=========================================================================*/
#ifndef __albaGUITable_h
#define __albaGUITable_h

#include "albaDefines.h"
#include "albaString.h"
#include <vector>

class albaGUI;

/** albaGUITable - read-only rows of text in columns, created by albaGUI::Table, which owns it.
  A click on a column header sorts the rows by that column, a second click reverses the order.
  Its interface exposes no wx type (see albaGUIDecl.h). Indexes start from 0. */
class ALBA_EXPORT albaGUITable
{
public:
  /** Remove all the rows */
  void Clear();

  /** Add a row at the end, one text for each column; returns the index of the row */
  int AddRow(const std::vector<albaString> &cells);

  /** Number of rows */
  int GetRowCount();

  /** Text of a cell, in the order shown */
  albaString GetCell(int row, int column);

  /** Relative widths of the columns, applied whenever the table is resized (e.g. {4,4,1,4,4}).
    By default all the columns have the same width. */
  void SetColumnProportions(const std::vector<int> &proportions);

protected:
  friend class albaGUI;

  /** Created only by albaGUI::Table: creates the table as the widget of the gui with the given id */
  albaGUITable(albaGUI *gui, int widgetId, int numColumns, const albaString columns[], int height);

  albaGUI *m_Gui;
  int m_WidgetId;
};
#endif
