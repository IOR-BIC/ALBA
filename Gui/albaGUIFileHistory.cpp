/*=========================================================================

 Program: ALBA (Agile Library for Biomedical Applications)
 Module: albaGUIFileHistory
 Authors: Silvano Imboden, Gianluigi Crimi
 
 Copyright (c) BIC
 All rights reserved. See Copyright.txt or


 This software is distributed WITHOUT ANY WARRANTY; without even
 the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR
 PURPOSE.  See the above copyright notice for more information.

=========================================================================*/


#include "albaDefines.h" 
#include "albaIncludeWX.h"
//----------------------------------------------------------------------------
// NOTE: Every CPP file in the ALBA must include "albaDefines.h" as first.
// This force to include Window,wxWidgets and VTK exactly in this order.
// Failing in doing this will result in a run-time error saying:
// "Failure#0: The value of ESP was not properly saved across a function call"
//----------------------------------------------------------------------------


#include "albaGUIFileHistory.h"
#include "albaDecl.h"

#include <wx/docview.h>
#include <wx/config.h>
#include <wx/menu.h>
//----------------------------------------------------------------------------
// local const
//----------------------------------------------------------------------------
static const wxChar *s_MRUEntryFormat = wxT("&%d %s");
#define NUMBER_OF_RECENT_FILE 9

/** The wx history of the files, shown in the menu */
class albaFileHistoryList : public wxFileHistory
{
public:
	albaFileHistoryList();
	virtual void AddFileToHistory(const wxString& file) override;
	virtual void RemoveFileFromHistory(size_t i) override;
	void UpdateMenuLabels(wxMenu* menu);
};

//----------------------------------------------------------------------------
albaFileHistoryList::albaFileHistoryList() :wxFileHistory(NUMBER_OF_RECENT_FILE)
//----------------------------------------------------------------------------
{
}
//----------------------------------------------------------------------------
void albaFileHistoryList::AddFileToHistory(const wxString& file)
//----------------------------------------------------------------------------
{
	int i;
	// if we have already have this file we will remove it and reinsert in first position
	for (i = 0; i < m_fileHistory.size(); i++)
	{
		if (m_fileHistory[i] == file)
		{
			RemoveFileFromHistory(i);
			break;
		}
	}

	// Add to the project file history:
	// Move existing files (if any) down so we can insert file at beginning.

	// First delete filename that has popped off the end of the array (if any)
	if (m_fileHistory.size() == m_fileMaxFiles)
	{
		RemoveFileFromHistory(m_fileMaxFiles-1);
	}

	// Shuffle filenames down
	m_fileHistory.Insert(file, 0);

	wxNode* node = m_fileMenus.GetFirst();
	if (node)
	{
		wxMenu* menu = (wxMenu*)node->GetData();

		menu->Append(wxID_FILE1 + m_fileHistory.size()-1, "[EMPTY]");

		UpdateMenuLabels(menu);
	}
}
//----------------------------------------------------------------------------
void albaFileHistoryList::RemoveFileFromHistory(size_t i)
//----------------------------------------------------------------------------
{
  wxCHECK_RET( i < m_fileHistory.size(), "invalid index in albaGUIFileHistory::RemoveFileFromHistory" );

  wxNode* node = m_fileMenus.GetFirst();
  if ( node )
  {
    wxMenu* menu = (wxMenu*) node->GetData();

    // delete the element from the array (could use memmove() too...)
    m_fileHistory.RemoveAt(i);

		// delete the last menu item which is unused now
		menu->Delete(wxID_FILE1 + m_fileHistory.size());
    
		//Update the menu labels
		UpdateMenuLabels(menu);   
  }
}

//----------------------------------------------------------------------------
void albaFileHistoryList::UpdateMenuLabels(wxMenu* menu)
{
	// shuffle filenames up
	wxString buf;
	for (int j = 0; j < m_fileHistory.size(); j++)
	{
		buf.Printf(s_MRUEntryFormat, j + 1, m_fileHistory[j]);
		menu->SetLabel(wxID_FILE1 + j, buf);
	}
}

//----------------------------------------------------------------------------
albaGUIFileHistory::albaGUIFileHistory()
{
	m_History = new albaFileHistoryList;
}
//----------------------------------------------------------------------------
albaGUIFileHistory::~albaGUIFileHistory()
{
	delete m_History;
}
//----------------------------------------------------------------------------
void albaGUIFileHistory::AddFileToHistory(const char *file)
{
	m_History->AddFileToHistory(file);
}
//----------------------------------------------------------------------------
void albaGUIFileHistory::RemoveFileFromHistory(int i)
{
	m_History->RemoveFileFromHistory(i);
}
//----------------------------------------------------------------------------
albaString albaGUIFileHistory::GetHistoryFile(int i)
{
	return m_History->GetHistoryFile(i).ToAscii();
}
//----------------------------------------------------------------------------
int albaGUIFileHistory::GetCount()
{
	return m_History->GetCount();
}
//----------------------------------------------------------------------------
void albaGUIFileHistory::Load()
{
	wxConfig config(wxEmptyString);
	m_History->Load(config);
}
//----------------------------------------------------------------------------
void albaGUIFileHistory::Save()
{
	wxConfig config(wxEmptyString);
	m_History->Save(config);
}
//----------------------------------------------------------------------------
int albaGUIFileHistory::GetIndexFromMenuId(int id)
{
	return id - wxID_FILE1;
}
//----------------------------------------------------------------------------
int albaGUIFileHistory::GetMenuId(int index)
{
	return wxID_FILE1 + index;
}
//----------------------------------------------------------------------------
bool albaGUIFileHistory::IsMenuId(int id)
{
	return id >= wxID_FILE1 && id < wxID_FILE1 + NUMBER_OF_RECENT_FILE;
}
//----------------------------------------------------------------------------
int albaGUIFileHistory::GetMaxFiles()
{
	return NUMBER_OF_RECENT_FILE;
}
//----------------------------------------------------------------------------
void albaGUIFileHistory::UseMenu(wxMenu *menu)
{
	m_History->UseMenu(menu);
}
