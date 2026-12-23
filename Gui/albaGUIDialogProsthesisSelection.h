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
#include "albaGUIDialog.h"
#include <vector>

//----------------------------------------------------------------------------
// forward references :
//----------------------------------------------------------------------------
class albaProDBProducer;
class albaProDBProsthesis;
class albaProsthesesDBManager;
class albaGUIComboBox;
class albaGUIImage;

/** Dialog to choose a prosthesis of the prostheses database: ShowModal returns albaDIALOG_OK
  when it is closed with ok, then GetProsthesis returns the chosen prosthesis */
class ALBA_EXPORT albaGUIDialogProsthesisSelection : public albaGUIDialog
{
public:
	albaGUIDialogProsthesisSelection(const char *title);
	~albaGUIDialogProsthesisSelection();

	virtual void OnEvent(albaEventBase *alba_event);

	/** Select the producer and list its prostheses, the first one selected */
	void SetProducer(albaProDBProducer *producer);
	void SetProducer(albaString producerName);

	void SetProsthesis(albaProDBProsthesis *prosthesis);
	albaProDBProsthesis *GetProsthesis() { return m_CurrentProsthesis; };

protected:
	/** Show the producer image and enable ok only when a prosthesis is chosen */
	void UpdateDialog();

	albaProsthesesDBManager *m_DBManager;
	albaProDBProducer *m_CurrentProducer;
	albaProDBProsthesis *m_CurrentProsthesis;
	std::vector<albaProDBProsthesis *> m_ProducerProstheses; ///< prostheses of the current producer, as listed in the combo

	int m_SelectedProducer;
	int m_SelectedProsthesis;

	albaGUI *m_Gui;
	albaGUIImage *m_ProducerImage;
	albaGUIComboBox *m_ProducerCombo;
	albaGUIComboBox *m_ProsthesisCombo;
};
#endif
