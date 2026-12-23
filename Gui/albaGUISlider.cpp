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
#include "albaIncludeWX.h"

#include "albaGUISlider.h"
#include "albaGUIWXDecl.h"
#include "albaGUI.h"

#include "albaGUIValidator.h"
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
	wxSlider *slider = (wxSlider *)wxWindow::FindWindowById(m_WidgetId, albaGUIWindow(m_Gui));
	slider->SetRange(min, max);

	// the text beside the slider accepts the same range
	albaGUIValidator *sliderValidator = dynamic_cast<albaGUIValidator *>(slider->GetValidator());
	if (sliderValidator && sliderValidator->GetTextCtrl())
	{
		albaGUIValidator *textValidator = dynamic_cast<albaGUIValidator *>(sliderValidator->GetTextCtrl()->GetValidator());
		if (textValidator)
			textValidator->SetIntRange(min, max);
	}
}
