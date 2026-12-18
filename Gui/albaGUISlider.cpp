/*=========================================================================

 Program: ALBA (Agile Library for Biomedical Applications)
 Module: albaGUISlider
 Authors: Gianluigi Crimi

 Copyright (c) BIC
 All rights reserved. See Copyright.txt or


 This software is distributed WITHOUT ANY WARRANTY; without even
 the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR
 PURPOSE.  See the above copyright notice for more information.

=========================================================================*/
#include "albaDefines.h"

#include "albaGUISlider.h"
#include "albaGUI.h"

#include <wx/slider.h>

//----------------------------------------------------------------------------
albaGUISlider::albaGUISlider(albaGUI *gui, int widgetId)
{
	m_Gui = gui;
	m_WidgetId = widgetId;
}

//----------------------------------------------------------------------------
void albaGUISlider::SetRange(int min, int max)
{
	((wxSlider *)wxWindow::FindWindowById(m_WidgetId, m_Gui))->SetRange(min, max);
}
