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
#include "albaDefines.h"
#include "albaIncludeWX.h"

#include "albaGUITable.h"
#include "albaGUIWXDecl.h"
#include "albaGUI.h"
#include "albaGUIValidator.h"

#include <wx/listctrl.h>

//----------------------------------------------------------------------------
// The wx table: a report list that sorts its rows on a header click and shares its width among the columns
class albaWXTable : public wxListCtrl
{
public:
	albaWXTable(wxWindow *parent, int id, int height) : wxListCtrl(parent, id, wxDefaultPosition, wxSize(-1, height), wxLC_REPORT | wxLC_SINGLE_SEL)
	{
		m_SortColumn = -1;
		m_SortAscending = true;
		m_NextRowId = 0;
		SetBackgroundColour(*wxLIGHT_GREY); // rows in light grey, under the white header
		Bind(wxEVT_LIST_COL_CLICK, &albaWXTable::OnColumnClick, this);
		Bind(wxEVT_SIZE, &albaWXTable::OnSize, this);
	}

	std::vector<int> m_Proportions; ///< relative widths of the columns, empty for equal widths
	long m_NextRowId;               ///< item data of the next row, used to find the rows while sorting

	/** Share the client width among the columns */
	void UpdateColumnWidths()
	{
		int numColumns = GetColumnCount();
		if (numColumns == 0)
			return;
		int total = 0;
		for (int i = 0; i < numColumns; i++)
			total += (i < m_Proportions.size()) ? m_Proportions[i] : 1;
		int width = GetClientSize().GetWidth();
		for (int i = 0; i < numColumns; i++)
			SetColumnWidth(i, width * ((i < m_Proportions.size()) ? m_Proportions[i] : 1) / total);
	}

protected:
	int m_SortColumn;
	bool m_SortAscending;

	static int wxCALLBACK Compare(wxIntPtr item1, wxIntPtr item2, wxIntPtr sortData)
	{
		albaWXTable *table = (albaWXTable *)sortData;
		albaString text1 = table->GetItemText(table->FindItem(-1, item1), table->m_SortColumn).ToAscii();
		albaString text2 = table->GetItemText(table->FindItem(-1, item2), table->m_SortColumn).ToAscii();
		int cmp = text1.Compare(text2);
		return table->m_SortAscending ? cmp : -cmp;
	}

	void OnColumnClick(wxListEvent &event)
	{
		if (m_SortColumn == event.GetColumn())
			m_SortAscending = !m_SortAscending;
		else
		{
			m_SortColumn = event.GetColumn();
			m_SortAscending = true;
		}
		SortItems(Compare, (wxIntPtr)this);
	}

	void OnSize(wxSizeEvent &event)
	{
		UpdateColumnWidths();
		event.Skip();
	}
};

//----------------------------------------------------------------------------
// The wx table of the gui with the given widget id
static albaWXTable *albaGUIGetTable(albaGUI *gui, int widgetId)
{
	return (albaWXTable *)wxWindow::FindWindowById(widgetId, albaGUIWindow(gui));
}

//----------------------------------------------------------------------------
albaGUITable::albaGUITable(albaGUI *gui, int widgetId, int numColumns, const albaString columns[], int height)
{
	m_Gui = gui;
	m_WidgetId = widgetId;

	albaWXTable *table = new albaWXTable(albaGUIWindow(gui), widgetId, height);
	table->SetValidator(albaGUIValidator(gui, widgetId, (wxListCtrl *)table));
	for (int i = 0; i < numColumns; i++)
		table->InsertColumn(i, columns[i].GetCStr());
}

//----------------------------------------------------------------------------
void albaGUITable::Clear()
{
	albaGUIGetTable(m_Gui, m_WidgetId)->DeleteAllItems();
}

//----------------------------------------------------------------------------
int albaGUITable::AddRow(const std::vector<albaString> &cells)
{
	albaWXTable *table = albaGUIGetTable(m_Gui, m_WidgetId);
	long row = table->InsertItem(table->GetItemCount(), cells.empty() ? "" : cells[0].GetCStr());
	for (int i = 1; i < cells.size() && i < table->GetColumnCount(); i++)
		table->SetItem(row, i, cells[i].GetCStr());
	table->SetItemData(row, table->m_NextRowId++);
	return row;
}

//----------------------------------------------------------------------------
int albaGUITable::GetRowCount()
{
	return albaGUIGetTable(m_Gui, m_WidgetId)->GetItemCount();
}

//----------------------------------------------------------------------------
albaString albaGUITable::GetCell(int row, int column)
{
	return albaGUIGetTable(m_Gui, m_WidgetId)->GetItemText(row, column).ToAscii();
}

//----------------------------------------------------------------------------
void albaGUITable::SetColumnProportions(const std::vector<int> &proportions)
{
	albaWXTable *table = albaGUIGetTable(m_Gui, m_WidgetId);
	table->m_Proportions = proportions;
	table->UpdateColumnWidths();
}
