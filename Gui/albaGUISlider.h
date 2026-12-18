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
#ifndef __albaGUISlider_h
#define __albaGUISlider_h

#include "albaDefines.h"

class albaGUI;

/** albaGUISlider - integer slider created by albaGUI::Slider, which owns it.
  Its interface exposes no wx type (see albaGUIDecl.h). */
class ALBA_EXPORT albaGUISlider
{
public:
  /** Set the range of the values of the slider */
  void SetRange(int min, int max);

protected:
  friend class albaGUI;

  /** Created only by albaGUI::Slider: the slider is the widget of the gui with the given id */
  albaGUISlider(albaGUI *gui, int widgetId);

  albaGUI *m_Gui;
  int m_WidgetId;
};

#endif
