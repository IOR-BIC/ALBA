/*=========================================================================

 Program: ALBA (Agile Library for Biomedical Applications)
 Module: albaGUITimeBar
 Authors: Silvano Imboden - Paolo Quadrani
 
 Copyright (c) BIC
 All rights reserved. See Copyright.txt or


 This software is distributed WITHOUT ANY WARRANTY; without even
 the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR
 PURPOSE.  See the above copyright notice for more information.

=========================================================================*/

#ifndef __albaGUITimeBar_H__
#define __albaGUITimeBar_H__

//----------------------------------------------------------------------------
// Include:
//----------------------------------------------------------------------------
#include "albaDefines.h"
#include "albaObserver.h"

//----------------------------------------------------------------------------
// forward references :
//----------------------------------------------------------------------------
class albaGUISettingsTimeBar;
class albaGUITimeBarWX;
class wxWindow;

//----------------------------------------------------------------------------
// albaGUITimeBar :
/** albaGUITimeBar: a set of widgets to handle time. albaGUIMainFrame::CreateTimeBar creates it and docks it in the frame;
it is deleted with its window. */
//----------------------------------------------------------------------------
class ALBA_EXPORT albaGUITimeBar : public albaObserver
{
public:
  void SetListener(albaObserver *Listener);

  /** Events of the time settings, forwarded to the time bar */
  void OnEvent(albaEventBase *alba_event);

  /** Set the time bounds for the time bar.
  Time bar manage time expressed in milliseconds.*/
  void SetBounds(double min, double max);

  /** Set the multiplier for timer. Default value is to show time data represented in seconds.*/
  void SetMultiplier(double mult = 1000.0);

  /** Set the reference to the time setting panel.*/
  void SetTimeSettings(albaGUISettingsTimeBar *settings);

  /** Set the number of subdivisions for the slider.*/
  void SetNumberOfIntervals(int intervals);

protected:
  friend class albaGUIMainFrame;
  friend class albaGUITimeBarWX;

  albaGUITimeBar(wxWindow *parent, int id);
  virtual ~albaGUITimeBar();

  /** Window of the time bar, for the frame docking it */
  wxWindow *GetWindow();

  albaGUITimeBarWX *m_Widget;
};
#endif
