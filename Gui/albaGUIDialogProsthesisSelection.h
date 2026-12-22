/*=========================================================================
Program:   AssemblerPro
Module:    albaGUIDialogProsthesisSelection.h
Language:  C++
Date:      $Date: 2021-01-01 12:00:00 $
Version:   $Revision: 1.0.0.0 $
Authors:   Nicola Vanella
==========================================================================
Copyright (c) BIC-IOR 2021 (https://github.com/IOR-BIC)

This software is distributed WITHOUT ANY WARRANTY; without even
the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR
PURPOSE. See the above copyright notice for more information.
=========================================================================*/

#ifndef __albaGUIDialogProsthesisSelection_H__
#define __albaGUIDialogProsthesisSelection_H__

#include "albaDefines.h"
#include "albaString.h"

//----------------------------------------------------------------------------
// forward references :
//----------------------------------------------------------------------------
class albaProDBProducer;
class albaProDBProsthesis;
class albaGUIDialogProsthesisSelectionWX;

/** Dialog to choose a prosthesis of the prostheses database */
class ALBA_EXPORT albaGUIDialogProsthesisSelection
{
public:
	albaGUIDialogProsthesisSelection(const char *title);
	~albaGUIDialogProsthesisSelection();

	void SetProducer(albaProDBProducer *producer);
	void SetProducer(albaString producerName);

	void SetProsthesis(albaProDBProsthesis *prosthesis);
	albaProDBProsthesis *GetProsthesis();

	/** Return true if the dialog was closed with Ok */
	bool OkClosed();

	/** Show the dialog and wait until it is closed */
	void Show();

protected:
	albaGUIDialogProsthesisSelectionWX *m_Dialog;
};
#endif
