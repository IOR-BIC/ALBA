/*=========================================================================

 Program: ALBA (Agile Library for Biomedical Applications)
 Module: albaRWIBase
 Authors: Silvano Imboden - Paolo Quadrani
 
 Copyright (c) BIC
 All rights reserved. See Copyright.txt or


 This software is distributed WITHOUT ANY WARRANTY; without even
 the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR
 PURPOSE.  See the above copyright notice for more information.

=========================================================================*/

#ifndef __albaRWIBase_H__
#define __albaRWIBase_H__

//----------------------------------------------------------------------------
// Include :
//----------------------------------------------------------------------------
#include "albaObserver.h"
#include "albaString.h"
#include "albaViewCompound.h"
#include "vtkRenderWindowInteractor.h"

//----------------------------------------------------------------------------
// Forward References :
//----------------------------------------------------------------------------
class wxPaintEvent;
class wxMouseEvent;
class wxTimerEvent;
class wxKeyEvent;
class wxSizeEvent;
class vtkInteractorObserver;
class vtkCamera;
class albaView;
class vtkImageAppend;
class vtkPNGWriter;
class vtkWindowToImageFilter;
class vtkImageData;

//----------------------------------------------------------------------------
// Constant:
//----------------------------------------------------------------------------
#define ID_albaRWIBase_TIMER 1001

//----------------------------------------------------------------------------
// albaRWIBase :
//----------------------------------------------------------------------------
/** albaRWIBase is a vtkRenderWindowInteractor placed on a wxWindow 
\par Attention:
Normally there is no need to destroy any object
derived from wxWindow, they will be automatically 
destroyed as a result of closing the MainFrame.
albaRWIBase behave differently, and you 
must explicitly destroy them by calling "Delete()"
BEFORE wxWindow destroy it (using "delete"). 
*/
class ALBA_EXPORT albaRWIBase : public wxWindow, public vtkRenderWindowInteractor
{
  DECLARE_DYNAMIC_CLASS(albaRWIBase)

protected:
  wxTimer m_Timer;

public:

  vtkTypeMacro(albaRWIBase,vtkRenderWindowInteractor);

  albaRWIBase();
  albaRWIBase(wxWindow *parent, wxWindowID id, const wxPoint &pos = wxDefaultPosition,
	      const wxSize &size = wxDefaultSize, long style = wxWANTS_CHARS , const wxString &name = wxPanelNameStr);
  ~albaRWIBase();
  static albaRWIBase * New();

	/** Notify mouse click on a view. */
  void NotifyClick();

  /** Enable/disable the camera motion with the mouse in this render window (enabled by default).
    Each mouse event calls the method of the router of the mouse events registered in albaServiceLocator with this
    render window, the renderer under the mouse and the position: the router gets the view from the render window. The modifier keys are set first. */
  void EnableCameraInteraction(bool enable) {m_CameraInteractionEnabled = enable;}
  bool IsCameraInteractionEnabled() {return m_CameraInteractionEnabled;}

  /** Set the view this render window belongs to (the compound view for the render windows of its sub views) */
  void SetView(albaView *view) {m_View = view;}
  albaView *GetView() {return m_View;}

  /** Return the render window that got the last mouse move, button down or wheel, NULL if deleted */
  static albaRWIBase *GetLastMouseRWI() {return m_LastMouseRWI;}

  /** Set the directory for the Stereo Movie*/
  void SetStereoMovieDirectory(const char *dir);

  /** 
  Enable/disable stereo movie frames generation.*/
  void EnableStereoMovie(bool enable = true);

  //::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::
  // vtk render window interactor methods
  //::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::

	/** 
  Initialize the render window interactor. */
  void Initialize();
	/** 
  Enable the render window interactor. */
  void Enable();
	/**
  Disable the render window interactor: the buttons still pressed are released first. */
  void Disable();
  /** Send the button up of each button still pressed, at the last position, so that the interaction started by them ends:
  called at the loss of the mouse capture, when the render window is disabled and when it is destroyed. */
  void ReleaseButtons();
	/** 
  Redefined method to take the control on event loop. */
  void Start();
	/** 
  Update the size of the render window. */
  void UpdateSize(int x, int y);
	/** 
  Redefined method to terminate the application. */
  void TerminateApp();
	/** 
  Return an image of the render window. */
  void GetImage(vtkImageData *image, int magnification = 1);
	/** 
  Save an image of the render window. */
  void SaveImage(albaString filename = "");

public:
  void SaveImageFromImageData(albaString &filename, vtkImageData *imageData);

  /**
  Save all images of the compound view. */
  void SaveAllImages(albaString filename, albaViewCompound *v);

	/** 
  Return the current used camera */
	vtkCamera* GetCamera();

  int CreateTimer(int timertype);
  int DestroyTimer();

  //::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::
  // event handlers 
  //::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::
	
	/** Method called whe the render window as to be repainted. */
  void OnPaint(wxPaintEvent &event);
	/**  */
  void OnEraseBackground (wxEraseEvent& event);
  /** The double click is sent as a left button down */
  virtual void OnLeftMouseDoubleClick(wxMouseEvent &event);
	/** Capture mouse and notify the mouse click. */
  virtual void OnLeftMouseButtonDown(wxMouseEvent &event);
  /** Release the mouse and send an event with mouse position. */
  virtual void OnLeftMouseButtonUp(wxMouseEvent &event);
	/** Capture mouse and notify the mouse click. */
  virtual void OnMiddleMouseButtonDown(wxMouseEvent &event);
	/** Release the mouse and send an event with mouse position. */
  virtual void OnMiddleMouseButtonUp(wxMouseEvent &event);
	/** Capture mouse and notify the mouse click. */
  virtual void OnRightMouseButtonDown(wxMouseEvent &event);
	/** Release the mouse and send an event with mouse position. */
  virtual void OnRightMouseButtonUp(wxMouseEvent &event);
	/** Send an event with mouse position. */
	virtual void OnMouseMotion(wxMouseEvent &event);
	/** Send an event with mouse wheel. */
	virtual void OnMouseWheel(wxMouseEvent &event);
	/** Send an event with timer information. */
  virtual void OnTimer(wxTimerEvent &event);
	/** Send an event with key code information. */
  virtual void OnKeyDown(wxKeyEvent &event);
	/** Send an event with key code information. */
  virtual void OnKeyUp(wxKeyEvent &event);
	/** Send an event with key code information. */
  virtual void OnChar(wxKeyEvent &event);
	/** Find the current camera and set UseHorizontalViewAngle depending on the win aspect ratio */
  virtual void OnSize(wxSizeEvent &event);
	/** Do nothing. */
	virtual void OnIdle(wxIdleEvent& event);
	/** Release the buttons still pressed (see ReleaseButtons). */
	virtual void OnMouseCaptureLost(wxMouseCaptureLostEvent& WXUNUSED(evt));

  /** Redefined to set the m_CustomInteractorStyle flag. */
  void SetInteractorStyle(vtkInteractorObserver *o);

  bool m_Hidden;
  int  m_Width;
  int  m_Height;

  /** Generate stereo frames for movie.*/
  void GenerateStereoFrames();

protected:
  albaString m_StereoMovieDir;
  int       m_StereoMovieFrameCounter;
  bool      m_StereoMovieEnable;
  bool      m_StereoFrameGenerate;
  vtkWindowToImageFilter *m_StereoMovieLeftEye;
  vtkWindowToImageFilter *m_StereoMovieRightEye;
  vtkImageAppend *m_StereoImage;
  vtkPNGWriter   *m_StereoMoviewFrameWriter;
  
  albaString  m_SaveDir;
  vtkCamera *m_Camera;
  bool       m_CustomInteractorStyle;
  bool m_CameraInteractionEnabled;  ///< true if the mouse moves the camera of this render window
  albaView *m_View;                 ///< the view this render window belongs to
  static albaRWIBase *m_LastMouseRWI; ///< the render window that got the last mouse event

  int m_LastX;
  int m_LastY;

  bool m_LeftDown;   ///< buttons pressed: released when the mouse capture is lost
  bool m_MiddleDown;
  bool m_RightDown;

	DECLARE_EVENT_TABLE()
};
#endif
