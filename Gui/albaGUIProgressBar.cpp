/*=========================================================================

 Program: ALBA (Agile Library for Biomedical Applications)
 Module: albaGUIProgressBar
 Authors: Gianluigi Crimi

 Copyright (c) BIC
 All rights reserved. See Copyright.txt or


 This software is distributed WITHOUT ANY WARRANTY; without even
 the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR
 PURPOSE.  See the above copyright notice for more information.

=========================================================================*/

#include "albaDefines.h"
#include "albaIncludeWX.h"
#include "albaGUIProgressBar.h"
#include "albaGUIWXDecl.h"
#include "albaGUIDockManager.h"
#include "wx/gauge.h"
#include "wx/stattext.h"

//----------------------------------------------------------------------------
albaGUIProgressBar::albaGUIProgressBar(albaGUIMainFrame *frame, const char *name, const char *label)
{
	m_Gauge = new wxGauge(albaGUIWindow(frame), -1, 100, wxDefaultPosition, wxDefaultSize, wxGA_SMOOTH);
	m_Gauge->SetForegroundColour(*wxBLUE);

	m_LabelWindow = new wxWindow(albaGUIWindow(frame), -1, wxDefaultPosition, wxSize(50, 20));
	new wxStaticText(m_LabelWindow, -1, label, wxDefaultPosition, wxDefaultSize, wxALIGN_LEFT);

	Enable(false);

	wxString paneName = name;
	albaGUIAddDockPane(frame, m_Gauge, wxPaneInfo().Name(paneName + "gauge").Top().Layer(2).ToolbarPane().LeftDockable(false).RightDockable(false).Floatable(false).Movable(false).Gripper(false));
	albaGUIAddDockPane(frame, m_LabelWindow, wxPaneInfo().Name(paneName + "label").Top().Layer(2).ToolbarPane().LeftDockable(false).RightDockable(false).Floatable(false).Movable(false).Gripper(false));
}

//----------------------------------------------------------------------------
void albaGUIProgressBar::Enable(bool enable)
{
	if (!enable)
		m_Gauge->SetValue(0);
	m_Gauge->Enable(enable);
	m_LabelWindow->Enable(enable);
}

//----------------------------------------------------------------------------
void albaGUIProgressBar::SetValue(int value)
{
	m_Gauge->SetValue(value);
}
