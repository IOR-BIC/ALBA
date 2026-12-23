/*=========================================================================

 Program: ALBA (Agile Library for Biomedical Applications)
 Module: albaGUILutSlider
 Authors: Silvano Imboden
 
 Copyright (c) BIC
 All rights reserved. See Copyright.txt or


 This software is distributed WITHOUT ANY WARRANTY; without even
 the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR
 PURPOSE.  See the above copyright notice for more information.

=========================================================================*/

#ifndef __albaGUILutSlider_H__
#define __albaGUILutSlider_H__

//----------------------------------------------------------------------------
// Include:
//----------------------------------------------------------------------------
#include "albaObserver.h"
#include "albaString.h"
#include "albaColor.h"

//----------------------------------------------------------------------------
// forward reference :
//----------------------------------------------------------------------------
class albaGUI;
class albaGUILutSliderWX;
class wxWindow;

//----------------------------------------------------------------------------
// albaGUILutSlider :
/**
albaGUILutSlider is a double slider: two cursors select a sub range (e.g. the windowing of a lookup table)
inside a range. Moving the cursors sends ID_RANGE_MODIFIED to the listener, with ID_MOUSE_MOVE or ID_MOUSE_RELEASE as argument;
right click on a cursor edits the range, double click edits the sub range.
Its interface exposes no wx type: the wx panel is private, it is destroyed with its parent window and deletes this object.
*/
class ALBA_EXPORT albaGUILutSlider
{
public:
  /** Creates a slider of the given size on a gui, with or without border; add it to the gui with albaGUI::Add. */
  albaGUILutSlider(albaGUI *parent, int id, int width, int height, bool border, const char* middleButtonTitle = "windowing");

  /** Destroy the slider */
  virtual ~albaGUILutSlider();

 enum ID_ARG_MOUSE_MOVE
 {
   ID_MOUSE_RELEASE = 0,
   ID_MOUSE_MOVE,
   ID_MOUSE_D_CLICK_LEFT,
 };

 enum ID_BUTTON
 {
   MIN_BUTTON = 1,
   MAX_BUTTON,
   MIDDLE_BUTTON,
 };

  void SetListener(albaObserver *listener);

  /** Set the range of the double slider. */
	void SetRange(double  rmin, double  rmax);

	/** Set the range of the double slider. */
	void SetRange(double *range) { SetRange(range[0], range[1]); };

	/** Get the range of the double slider. */
	void GetRange(double *rmin, double *rmax);

	/** Get the range of the double slider. */
	void GetRange(double *range) { GetRange(&range[0], &range[1]); };

  /** Set the values of the slider's cursors. */
  void SetSubRange(double  low, double  hi ); 

	/** Set the values of the slider's cursors. */
	void SetSubRange(const double *range) { SetSubRange(range[0], range[1]); };

	/** Get the values of the slider's cursors. */
	void GetSubRange(double *low, double *hi);

	/** Get the values of the slider's cursors. */
	void GetSubRange(double *range) { GetSubRange(&range[0], &range[1]); };

  /** Set the label text: 0 the left label, 1 the middle button, 2 the right label. */
	void SetText(long i, albaString text);

  /** Set the label background colour: 0 the left label, 1 the middle button, 2 the right label. */
	void SetColour(long i, albaColor colour);

  /** Turn On/Off the decimals in the labels of the cursors, default: off */
  void SetFloatingPointTextOn();
  void SetFloatingPointTextOff();

  /** Turn On the fixed text for labels */
  void SetFixedTextOn();

  /** Turn Off the fixed text for labels */
  void SetFixedTextOff();

  /** Set the fixed text for min button.*/
  void SetFixedTextMinButton(const char* label);

  /** Set the fixed text for max button.*/
  void SetFixedTextMaxButton(const char* label);

  /** Enable/Disable middle button */
  void EnableMiddleButton(bool enable);

  /** Enable/Disable max button */
  void EnableMaxButton(bool enable);

  /** Enable/Disable min button */
  void EnableMinButton(bool enable);

  /** Enable/Disable the slider */
  void Enable(bool enable);

  /** Set the size of the slider */
  void SetSize(int width, int height);

  /** Repaint the slider at once */
  void Update();

protected:
  friend class albaGUILutSliderWX;
  friend class albaGUIHistogramWidget;
  friend ALBA_EXPORT wxWindow *albaGUIWindow(albaGUILutSlider *slider);

  /** Creates a slider of the given size on a window of albaGui */
  albaGUILutSlider(wxWindow *parent, int id, int width, int height, bool border, const char* middleButtonTitle);


  albaGUILutSliderWX *m_Widget;
};
#endif
