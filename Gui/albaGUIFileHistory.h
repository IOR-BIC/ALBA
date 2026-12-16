/*=========================================================================

 Program: ALBA (Agile Library for Biomedical Applications)
 Module: albaGUIFileHistory
 Authors: Silvano Imboden
 
 Copyright (c) BIC
 All rights reserved. See Copyright.txt or


 This software is distributed WITHOUT ANY WARRANTY; without even
 the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR
 PURPOSE.  See the above copyright notice for more information.

=========================================================================*/
#ifndef __albaGUIFileHistory_H__
#define __albaGUIFileHistory_H__

#include "albaDefines.h"
#include "albaString.h"

class albaFileHistoryList;
class wxMenu;

/**
  class name: albaGUIFileHistory
  List of the recently opened files, kept in the user settings and shown in a menu
  (the items have the ids from GetFirstMenuId()).
*/
class ALBA_EXPORT albaGUIFileHistory
{
public:
	albaGUIFileHistory();
	~albaGUIFileHistory();

	/** Add the file at the top of the history (it is moved there if already present) */
	void AddFileToHistory(const char *file);

	/** Remove the file with the given index from the history */
	void RemoveFileFromHistory(int i);

	/** Return the file with the given index */
	albaString GetHistoryFile(int i);

	/** Return the number of files in the history */
	int GetCount();

	/** Read the history from the user settings */
	void Load();

	/** Write the history to the user settings */
	void Save();

	/** Return the index of the file of the menu item with the given id */
	static int GetIndexFromMenuId(int id);

	/** Return the id of the menu item of the file with the given index */
	static int GetMenuId(int index);

	/** Return true if the id is the one of a menu item of the history */
	static bool IsMenuId(int id);

	/** Return the maximum number of files in the history */
	static int GetMaxFiles();

protected:
	friend class albaGUIMainFrame;

	/** Show the files in the menu */
	void UseMenu(wxMenu *menu);

	albaFileHistoryList *m_History;
};
#endif
