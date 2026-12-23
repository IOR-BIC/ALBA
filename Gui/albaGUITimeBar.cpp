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



#include "albaDefines.h" 
#include "albaIncludeWX.h"
//----------------------------------------------------------------------------
// NOTE: Every CPP file in the ALBA must include "albaDefines.h" as first.
// This force to include Window,wxWidgets and VTK exactly in this order.
// Failing in doing this will result in a run-time error saying:
// "Failure#0: The value of ESP was not properly saved across a function call"
//----------------------------------------------------------------------------



#include "albaGUITimeBar.h"  
#include <wx/treectrl.h> // per floor
#include "albaDecl.h"
#include "albaGUIDecl.h"
#include "albaPics.h"  //SIL. 7-4-2005: 
#include "albaGUIPicButton.h"
#include "albaGUIValidator.h"
#include "albaGUIFloatSlider.h"
#include "albaGUIWXDecl.h"
#include "albaGUISettingsTimeBar.h"
#include "albaServiceLocator.h"
#include "albaAbsLogicManager.h"
#include "albaGUIPanel.h"
#include "albaEvent.h"
#include <wx/datetime.h>

//----------------------------------------------------------------------------
// Constants :
//----------------------------------------------------------------------------
# define ID_TITLE  700
# define ID_CLOSE  701
# define ID_TIMER  702

//----------------------------------------------------------------------------
/** Panel of the time bar */
class albaGUITimeBarWX: public albaGUIPanel , public albaObserver
{
public:
  albaGUITimeBarWX(wxWindow* parent, wxWindowID id, albaGUITimeBar *wrapper);
  virtual ~albaGUITimeBarWX();
  void SetListener(albaObserver *Listener) {m_Listener = Listener;};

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
  double m_Time; 
  double m_TimeMin; 
  double m_TimeMax; 
  double m_TimeStep;
  double m_TimeStart; ///< ALBA time when the play button was pressed.

  int m_NumberOfIntervals; ///< Number of subdivision intervals for the time bar.

  albaString m_TimeMinString;
  albaString m_TimeMaxString;

  wxDateTime       m_WorldTimeStart; ///< World time when the play button was pressed.

  wxBoxSizer		  *m_Sizer;
  albaGUIPicButton		*m_TimeBarButtons[5];
  wxTextCtrl		  *m_TimeBarEntry;
  albaGUIFloatSlider	*m_TimeBarSlider; 
  wxTimer          m_Timer;

  albaObserver     *m_Listener;
  albaGUISettingsTimeBar *m_TimeBarSettings; ///< Settings panel for the time bar.
  albaGUITimeBar   *m_Wrapper; ///< wx-free class of the time bar, deleted with this panel

  /** Set the current time to the logic manager, to synchronize all the application */
  void SetLogicTime();

  /** Update the time and set it to the logic manager to synchronize all the application. */
	void OnTimer(wxTimerEvent &event);
  
	/** Update the time bar interface. */
	void Update();

  /** Calculate the Time step according to the number of intervals.*/
  void UpdateTimeStep();

DECLARE_EVENT_TABLE()
};

//----------------------------------------------------------------------------
// constant
//----------------------------------------------------------------------------
enum TIMEBAR_CONSTANTS
{
  ID_ENTRY = MINID,
  ID_SLIDER,
	TIME_BAR_VELOCITY,
	ID_CLOSE_BUTTON,
  ID_REAL_TIME,
};
//----------------------------------------------------------------------------
// albaGUITimeBar
//----------------------------------------------------------------------------
BEGIN_EVENT_TABLE(albaGUITimeBarWX,albaGUIPanel)
  EVT_TIMER(ID_TIMER, albaGUITimeBarWX::OnTimer)
END_EVENT_TABLE()
//----------------------------------------------------------------------------
#define albaGUITimeBarStyle wxNO_BORDER | wxWANTS_CHARS | wxTAB_TRAVERSAL

//----------------------------------------------------------------------------
albaGUITimeBarWX::albaGUITimeBarWX(wxWindow* parent, wxWindowID id, albaGUITimeBar *wrapper)
:albaGUIPanel(parent,id,wxDefaultPosition,wxDefaultSize,albaGUITimeBarStyle), 
m_Timer(NULL, ID_TIMER)
//----------------------------------------------------------------------------
{
  m_Listener = NULL;
  m_TimeBarSettings = NULL;
  m_Wrapper = wrapper;
  m_Timer.SetOwner(this, ID_TIMER);
  
  m_Sizer =  new wxBoxSizer( wxHORIZONTAL );
  this->SetAutoLayout( true );
  this->SetSizer( m_Sizer );
  m_Sizer->Fit(this);
  m_Sizer->SetSizeHints(this);
  
  m_Time     = 0;
  m_TimeMin  = 0; 
  m_TimeMax  = 1;

  m_TimeMinString = "";
  m_TimeMinString << m_TimeMin;
  m_TimeMaxString = "";
  m_TimeMaxString << m_TimeMax;

  wxStaticText *labTimeMin = new wxStaticText(this, -1, m_TimeMinString.GetCStr());
  labTimeMin->SetValidator( albaGUIValidator(this, -1, labTimeMin, &m_TimeMinString) );
  
  wxStaticText *labTimeMax = new wxStaticText(this, -1, m_TimeMaxString.GetCStr());
  labTimeMax->SetValidator( albaGUIValidator(this, -1, labTimeMax, &m_TimeMaxString) );

  wxStaticText *lab1 = new wxStaticText(this,-1," time ");
  m_TimeBarEntry = new wxTextCtrl  (this, ID_ENTRY, "" , wxDefaultPosition, wxSize(40,17), 0 );
  m_TimeBarEntry->SetValidator(albaGUIValidator(this,ID_ENTRY,m_TimeBarEntry,&m_Time,m_TimeMin,m_TimeMax));

  m_TimeBarSlider = new albaGUIFloatSlider(this,ID_SLIDER,m_Time,m_TimeMin,m_TimeMax);
  albaGUIWindow(m_TimeBarSlider)->SetValidator( albaGUIValidator(this,ID_SLIDER,m_TimeBarSlider,&m_Time,m_TimeBarEntry) );
  m_TimeBarSlider->SetNumberOfSteps(m_NumberOfIntervals);
  
  TransferDataToWindow();
  m_Sizer->Add(labTimeMin,0,wxALIGN_CENTER);
  m_Sizer->Add(albaGUIWindow(m_TimeBarSlider) ,1,wxEXPAND);
  m_Sizer->Add(labTimeMax,0,wxALIGN_CENTER);
  m_Sizer->Add(lab1,0,wxALIGN_CENTER);
  m_Sizer->Add(m_TimeBarEntry,0,wxALIGN_CENTER);

  m_TimeBarButtons[0] = new albaGUIPicButton(this, "TIME_BEGIN", TIME_BEGIN, this);
  m_TimeBarButtons[1] = new albaGUIPicButton(this, "TIME_PREV",  TIME_PREV , this);
  m_TimeBarButtons[2] = new albaGUIPicButton(this, "TIME_PLAY",  TIME_PLAY , this);
  m_TimeBarButtons[3] = new albaGUIPicButton(this, "TIME_NEXT",  TIME_NEXT , this);
  m_TimeBarButtons[4] = new albaGUIPicButton(this, "TIME_END",   TIME_END  , this);

  for(int i = 0; i < 5; i++)
    m_Sizer->Add(m_TimeBarButtons[i],0,0);

  SetNumberOfIntervals(500);
}
//----------------------------------------------------------------------------
albaGUITimeBarWX::~albaGUITimeBarWX()
//----------------------------------------------------------------------------
{
  m_Wrapper->m_Widget = NULL;
  delete m_Wrapper;
}
//----------------------------------------------------------------------------
void albaGUITimeBarWX::SetNumberOfIntervals(int intervals)
//----------------------------------------------------------------------------
{
  m_NumberOfIntervals = intervals < 1 ? 1 : intervals;
  m_TimeBarSlider->SetNumberOfSteps(m_NumberOfIntervals);
  if (m_Timer.IsRunning())
  {
    m_Timer.Stop();
  }
  if (m_TimeBarSettings != NULL && m_TimeBarSettings->GetRealTimeMode() == 0)
  {
    UpdateTimeStep();
  }
}
//----------------------------------------------------------------------------
void albaGUITimeBarWX::UpdateTimeStep()
//----------------------------------------------------------------------------
{
  if (m_NumberOfIntervals == 1)
  {
    m_TimeStep = m_TimeMax - m_TimeMin;
  }
  else
  {
    m_TimeStep = (m_TimeMax - m_TimeMin) / (m_NumberOfIntervals - 1);
  }
  if (m_TimeBarSettings != NULL)
  {
    m_TimeStep *= m_TimeBarSettings->GetTimeMultiplier();
  }
}
//----------------------------------------------------------------------------
void albaGUITimeBarWX::OnEvent(albaEventBase *alba_event)
//----------------------------------------------------------------------------
{
  if (alba_event->GetSender() == m_TimeBarSettings)
  {
    switch(alba_event->GetId())
    {
      case albaGUISettingsTimeBar::ID_TIME_STEP:
      case albaGUISettingsTimeBar::ID_NUMBER_OF_FRAMES:
        SetNumberOfIntervals(m_TimeBarSettings->GetNumberOfFrames());
      break;
      case albaGUISettingsTimeBar::ID_REAL_TIME:
      case albaGUISettingsTimeBar::ID_TIME_SPEED:
        if (m_Timer.IsRunning())
        {
          m_Timer.Stop();
        }
        if (m_TimeBarSettings->GetRealTimeMode() == 0)
        {
          UpdateTimeStep();
        }
        Update();
      break;
    }
  }
  else
  {
    bool play = false;
    // Check for sub-range animation
    double time_max, time_min;
    time_min = (m_TimeBarSettings->GetAnimateSubrange() == 1) ? m_TimeBarSettings->GetSubrange()[0] : m_TimeMin;
    time_max = (m_TimeBarSettings->GetAnimateSubrange() == 1) ? m_TimeBarSettings->GetSubrange()[1] : m_TimeMax;

    if (albaEvent *e = albaEvent::SafeDownCast(alba_event))
    {
      switch(e->GetId())
      {
        case TIME_PLAY:
          play = true;
          if (m_Time >= time_max || m_Time <= time_min)
          {
            m_Time = time_min;
          }
        break; 
        case TIME_STOP:
        case ID_ENTRY:
        case ID_SLIDER:
          // time set is called later on
        break;
        case ID_CLOSE_BUTTON:
        break;
        case TIME_PREV:
          m_Time -= m_TimeStep;
          m_Time = (m_Time <= time_min) ? time_min : m_Time;
        break;
        case TIME_NEXT:
          m_Time += m_TimeStep;
          m_Time = (m_Time >= time_max) ? time_max : m_Time;
        break;
        case TIME_BEGIN:
          m_Time = time_min;
        break;
        case TIME_END:
          m_Time = time_max;
        break;
        default:
          e->Log();
        break;
      }
      if(play)
      {
        m_TimeBarButtons[2]->SetBitmap("TIME_STOP");
        m_TimeBarButtons[2]->SetEventId(TIME_STOP);

        m_TimeStart = m_Time;
        m_WorldTimeStart = wxDateTime::UNow();

        m_Timer.Start(1);
      }
      else
      {
        m_TimeBarButtons[2]->SetBitmap("TIME_PLAY");
        m_TimeBarButtons[2]->SetEventId(TIME_PLAY);
        m_Timer.Stop();
      }

      if(e->GetId() != TIME_STOP )
        SetLogicTime();
      Update();
    }
  }
}
//----------------------------------------------------------------------------
void albaGUITimeBarWX::OnTimer(wxTimerEvent &event)
//----------------------------------------------------------------------------
{
  // Check for sub-range animation
  double time_max, time_min;
  time_min = (m_TimeBarSettings->GetAnimateSubrange() == 1) ? m_TimeBarSettings->GetSubrange()[0] : m_TimeMin;
  time_max = (m_TimeBarSettings->GetAnimateSubrange() == 1) ? m_TimeBarSettings->GetSubrange()[1] : m_TimeMax;

  if (m_TimeBarSettings->GetRealTimeMode() == 0)
  {
    m_Time += m_TimeStep;
  }
  else
  {
    wxDateTime dt = wxDateTime::UNow();
    wxTimeSpan ts = dt.Subtract(m_WorldTimeStart);
    wxLongLong delta = ts.GetMilliseconds();
    m_Time = m_TimeStart + delta.ToDouble() / m_TimeBarSettings->GetTimeScale();
  }
  
  if (m_Time >= time_max)
  {
    if (m_TimeBarSettings->GetLoop() == 1)
    {
      m_Time = time_min;
      m_TimeStart = m_Time;
      m_WorldTimeStart = wxDateTime::UNow();
    }
    else
    {
      m_Time = time_max;
      OnEvent(&albaEvent(this, TIME_STOP));
    }
  }

  SetLogicTime();
  Update();
}
//----------------------------------------------------------------------------
void albaGUITimeBarWX::SetLogicTime()
//----------------------------------------------------------------------------
{
  if (albaServiceLocator::GetLogicManager())
    albaServiceLocator::GetLogicManager()->TimeSet(m_Time);
}
//----------------------------------------------------------------------------
void albaGUITimeBarWX::Update()
//----------------------------------------------------------------------------
{
  TransferDataToWindow();
  albaYield();
}
//----------------------------------------------------------------------------
void albaGUITimeBarWX::SetBounds(double min, double max)
//----------------------------------------------------------------------------
{
  if(max <= min) 
    max = min + 1;

  m_Timer.Stop();

  m_TimeMax = max;
  m_TimeMin = min;
  m_TimeBarSettings->SetTimeBounds(min, max);
  //SetNumberOfIntervals(m_TimeBarSettings->GetNumberOfFrames());
  if (m_TimeBarSettings->GetRealTimeMode() == 0)
  {
    UpdateTimeStep();
  }

  if(m_Time < min) 
  {
    m_Time = min;
    SetLogicTime();
  }
  if(m_Time > max) 
  {
    m_Time = max;
    SetLogicTime();
  }

  m_TimeBarSlider->SetRange(min,max,m_Time);
  m_TimeBarSlider->Update();

  m_TimeBarEntry->SetValidator(albaGUIValidator(this,ID_ENTRY,m_TimeBarEntry,&m_Time,m_TimeMin,m_TimeMax));

  m_TimeMinString = "";
  m_TimeMinString << m_TimeMin;
  m_TimeMaxString = "";
  m_TimeMaxString << m_TimeMax;

  //m_TimeBarSettings->SetSubrange(m_TimeMin,m_TimeMax);
  Update();
}
//----------------------------------------------------------------------------
void albaGUITimeBarWX::SetMultiplier(double mult)
//----------------------------------------------------------------------------
{
  m_TimeBarSettings->SetTimeMultiplier(mult);
}
//----------------------------------------------------------------------------
void albaGUITimeBarWX::SetTimeSettings(albaGUISettingsTimeBar *settings)
//----------------------------------------------------------------------------
{
  m_TimeBarSettings = settings;
  m_TimeBarSettings->SetTimeBounds(m_TimeMin, m_TimeMax);
  m_TimeBarSettings->SetNumberOfFrames(m_NumberOfIntervals);
}

//----------------------------------------------------------------------------
// albaGUITimeBar
//----------------------------------------------------------------------------
albaGUITimeBar::albaGUITimeBar(wxWindow *parent, int id)
{
  m_Widget = new albaGUITimeBarWX(parent, id, this);
}
//----------------------------------------------------------------------------
albaGUITimeBar::~albaGUITimeBar()
{
}
//----------------------------------------------------------------------------
wxWindow *albaGUITimeBar::GetWindow()
{
  return m_Widget;
}
//----------------------------------------------------------------------------
void albaGUITimeBar::SetListener(albaObserver *Listener)
{
  m_Widget->SetListener(Listener);
}
//----------------------------------------------------------------------------
void albaGUITimeBar::OnEvent(albaEventBase *alba_event)
{
  m_Widget->OnEvent(alba_event);
}
//----------------------------------------------------------------------------
void albaGUITimeBar::SetBounds(double min, double max)
{
  m_Widget->SetBounds(min, max);
}
//----------------------------------------------------------------------------
void albaGUITimeBar::SetMultiplier(double mult)
{
  m_Widget->SetMultiplier(mult);
}
//----------------------------------------------------------------------------
void albaGUITimeBar::SetTimeSettings(albaGUISettingsTimeBar *settings)
{
  m_Widget->SetTimeSettings(settings);
}
//----------------------------------------------------------------------------
void albaGUITimeBar::SetNumberOfIntervals(int intervals)
{
  m_Widget->SetNumberOfIntervals(intervals);
}
