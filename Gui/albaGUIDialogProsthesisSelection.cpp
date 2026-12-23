/*=========================================================================
Program:   AssemblerPro
Module:    albaGUIDialogProsthesisSelection.cpp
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

#include "albaDefines.h" 
//----------------------------------------------------------------------------
// NOTE: Every CPP file in the APP must include "appDefines.h" as first.
// This force to include Window, wxWidgets and VTK exactly in this order.
//----------------------------------------------------------------------------

#include "albaGUIDialogProsthesisSelection.h"
#include "albaDecl.h"
#include "albaGUI.h"
#include "albaGUIComboBox.h"
#include "albaGUIImage.h"
#include "albaGUIDecl.h"
#include "albaProsthesesDBManager.h"

//----------------------------------------------------------------------------
// constants :
//----------------------------------------------------------------------------
enum PRODUCER_DIALOG_ID
{
	ID_PRODUCER_SELECTION = MINID,
	ID_PROSTHESIS_SELECTION,
};

//----------------------------------------------------------------------------
albaGUIDialogProsthesisSelection::albaGUIDialogProsthesisSelection(const char *title)
	: albaGUIDialog(title, albaCLOSEWINDOW)
{
	m_DBManager = GetLogicManager()->GetProsthesesDBManager();
	m_CurrentProducer = NULL;
	m_CurrentProsthesis = NULL;
	m_SelectedProducer = 0;
	m_SelectedProsthesis = 0;

	m_Gui = new albaGUI(this);

	// the image of the producer, the default one until a producer is chosen
	albaString defaultImage = albaGetConfigDirectory() + "/Wizard/Producer.bmp";
	m_ProducerImage = m_Gui->Image(defaultImage);

	m_Gui->BeginGroup("Producer");
	m_ProducerCombo = m_Gui->Combo(ID_PRODUCER_SELECTION, "", &m_SelectedProducer, 0, NULL, "", 1.0, GUI_EXPAND_WIDTH);
	m_Gui->EndGroup();

	m_Gui->BeginGroup("Prosthesis");
	m_ProsthesisCombo = m_Gui->Combo(ID_PROSTHESIS_SELECTION, "", &m_SelectedProsthesis, 0, NULL, "", 1.0, GUI_EXPAND_WIDTH);
	m_Gui->EndGroup();

	m_Gui->Divider(true);
	m_Gui->TwoButtons(ID_GUI_CANCEL, ID_GUI_OK, "Cancel", "OK");

	// all the producers, none selected
	std::vector<albaProDBProducer *> &producers = m_DBManager->GetProducers();
	for (int p = 0; p < producers.size(); p++)
		m_ProducerCombo->Append(producers[p]->GetName());

	Add(m_Gui, 1);
	SetMinSize(430, 355);
	UpdateDialog();
}
//----------------------------------------------------------------------------
albaGUIDialogProsthesisSelection::~albaGUIDialogProsthesisSelection()
{
}
//----------------------------------------------------------------------------
void albaGUIDialogProsthesisSelection::OnEvent(albaEventBase *alba_event)
{
	switch (alba_event->GetId())
	{
		case ID_PRODUCER_SELECTION:
		{
			std::vector<albaProDBProducer *> &producers = m_DBManager->GetProducers();
			if (m_SelectedProducer >= 0 && m_SelectedProducer < producers.size())
				SetProducer(producers[m_SelectedProducer]);
		}
		break;
		case ID_PROSTHESIS_SELECTION:
			if (m_SelectedProsthesis >= 0 && m_SelectedProsthesis < m_ProducerProstheses.size())
				SetProsthesis(m_ProducerProstheses[m_SelectedProsthesis]);
		break;
		default:
			albaGUIDialog::OnEvent(alba_event); // ok and cancel
	}
}
//----------------------------------------------------------------------------
void albaGUIDialogProsthesisSelection::UpdateDialog()
{
	if (m_CurrentProducer)
		m_ProducerImage->SetImage(m_DBManager->GetDBDir() + m_CurrentProducer->GetImgFileName());
	m_Gui->Enable(ID_GUI_OK, m_CurrentProsthesis != NULL);
	m_Gui->Update();
	Fit();
}
//----------------------------------------------------------------------------
void albaGUIDialogProsthesisSelection::SetProducer(albaString producerName)
{
	std::vector<albaProDBProducer *> &producers = m_DBManager->GetProducers();
	for (int p = 0; p < producers.size(); p++)
	{
		if (producers[p]->GetName() == producerName)
		{
			SetProducer(producers[p]);
			break;
		}
	}
}
//----------------------------------------------------------------------------
void albaGUIDialogProsthesisSelection::SetProducer(albaProDBProducer *producer)
{
	if (producer == NULL)
		return;

	m_CurrentProducer = producer;
	m_CurrentProsthesis = NULL;

	std::vector<albaProDBProducer *> &producers = m_DBManager->GetProducers();
	for (int p = 0; p < producers.size(); p++)
		if (producers[p] == producer)
			m_SelectedProducer = p;
	m_ProducerCombo->Select(m_SelectedProducer);

	// the prostheses of the producer, the first one selected
	m_ProducerProstheses.clear();
	m_ProsthesisCombo->Clear();
	std::vector<albaProDBProsthesis *> &prostheses = m_DBManager->GetProstheses();
	for (int p = 0; p < prostheses.size(); p++)
	{
		if (prostheses[p]->GetProducer() == producer->GetName())
		{
			m_ProducerProstheses.push_back(prostheses[p]);
			m_ProsthesisCombo->Append(prostheses[p]->GetName());
		}
	}
	m_SelectedProsthesis = 0;
	if (!m_ProducerProstheses.empty())
	{
		m_CurrentProsthesis = m_ProducerProstheses[0];
		m_ProsthesisCombo->Select(0);
	}
	UpdateDialog();
}
//----------------------------------------------------------------------------
void albaGUIDialogProsthesisSelection::SetProsthesis(albaProDBProsthesis *prosthesis)
{
	m_CurrentProsthesis = prosthesis;
	UpdateDialog();
}
