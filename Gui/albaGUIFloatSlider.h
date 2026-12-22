/*=========================================================================

 Program: ALBA (Agile Library for Biomedical Applications)
 Module: albaGUIFloatSlider
 Authors: Silvano Imboden
 
 Copyright (c) BIC
 All rights reserved. See Copyright.txt or


 This software is distributed WITHOUT ANY WARRANTY; without even
 the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR
 PURPOSE.  See the above copyright notice for more information.

=========================================================================*/
#ifndef __albaGUIFloatSlider_H__
#define __albaGUIFloatSlider_H__

#include "albaDefines.h"

class wxWindow;
class albaGUIFloatSliderWX;

//----------------------------------------------------------------------------
// albaGUIFloatSlider
/**
  Slider of double values, moving in discrete steps between min and max.
  albaGUI::FloatSlider creates it and connects it to a variable: use it in combination with an albaGUIValidator
  to receive notification as albaEvents.
  Its interface exposes no wx type: the wx slider is private, it is destroyed with its parent window and deletes this object.
*/
//----------------------------------------------------------------------------
class ALBA_EXPORT albaGUIFloatSlider
{
public:
  /** Set the slider value. */
	void SetValue(double value);

  /** Get the current value. */
  double GetValue();

	/** Get the value at the current position of the slider */
	double GetSliderValue();

	/** Set the slider range and value. */
	void SetRange(double min,double max,double value);

  /** Set the slider range. */
	void SetRange(double min,double max);

  /** Set the number of slider's steps. */
	void SetNumberOfSteps(int num);

  /** Get the number of slider's steps. */
	int GetNumberOfSteps() {return m_Ticks;};

  /** Get the slider's step value. */
  double GetStep() {return m_Step;};

  /** Set the slider's max value. */
	void SetMax(double max);

  /** Get the slider's max value. */
  double GetMax() {return m_Max;};

  /** Set the slider's min value. */
	void SetMin(double min);

  /** Get the slider's min value. */
  double GetMin() {return m_Min;};

  /** Repaint the slider at once */
  void Update();

protected:
  friend class albaGUI;
  friend class albaGUITimeBarWX;
  friend class albaGUIDialogTransferFunction2DWX;
  friend class albaGUIFloatSliderWX;
  friend ALBA_EXPORT wxWindow *albaGUIWindow(albaGUIFloatSlider *slider);

  /** Created by the classes of albaGui on a parent window; width and height of -1 are the default size */
  albaGUIFloatSlider(wxWindow *parent, int id, double value, double minvalue, double maxvalue, int width = -1, int height = -1);

  /** Deleted by its wx slider */
  virtual ~albaGUIFloatSlider();


	double	Round(double val);
  double	Pow10(double exponent);
	void DiscretizeRangeRange(double min,double max,double n, double *ra,double *rb,double *rs);

  albaGUIFloatSliderWX *m_Widget;
	int m_DesiredTicks;
	int m_Ticks;
	double m_Value;
	double m_Step;
	double m_Max;
	double m_Min;
};
#endif
