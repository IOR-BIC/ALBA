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
#include "vtkRenderWindowInteractor.h"

//----------------------------------------------------------------------------
// Forward References :
//----------------------------------------------------------------------------
class wxWindow;
class albaRWIBaseWX;
class vtkInteractorObserver;
class vtkCamera;
class albaView;
class vtkImageAppend;
class vtkPNGWriter;
class vtkWindowToImageFilter;
class vtkImageData;

//----------------------------------------------------------------------------
// albaRWIBase :
//----------------------------------------------------------------------------
/** albaRWIBase is the vtkRenderWindowInteractor of a render window.
The window that shows it on screen is created by albaRWI: the mouse and keyboard events of that window
call the methods below. A render window interactor created with New() has no window: its mouse events
can be sent by calling the same methods (e.g. in the tests).
\par Attention:
Destroy it by calling "Delete()": its window, if any, is destroyed with it.
*/
class ALBA_EXPORT albaRWIBase : public vtkRenderWindowInteractor
{
public:

  vtkTypeMacro(albaRWIBase,vtkRenderWindowInteractor);

  albaRWIBase();
  ~albaRWIBase();
  static albaRWIBase * New();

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
  // mouse events
  //::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::

  /** Press or release a mouse button (ALBA_LEFT_BUTTON, ALBA_MIDDLE_BUTTON, ALBA_RIGHT_BUTTON) at x, y,
  in pixels from the top left corner of the window. The event goes to the custom interactor style, if set,
  otherwise to the router of the mouse events. The mouse is captured by the first button pressed and released with the last one. */
  void MouseButtonDown(int button, int x, int y, bool ctrl = false, bool alt = false, bool shift = false);
  void MouseButtonUp(int button, int x, int y, bool ctrl = false, bool alt = false, bool shift = false);
  /** Move the mouse to x, y (see MouseButtonDown) */
  void MouseMove(int x, int y, bool ctrl = false, bool alt = false, bool shift = false);
  /** Turn the mouse wheel with the mouse at x, y (see MouseButtonDown) */
  void MouseWheel(int x, int y, double rotation, bool ctrl = false, bool alt = false, bool shift = false);
  /** The mouse capture was lost (alt-tab or a modal dialog during an interaction): the buttons still pressed are released */
  void MouseCaptureLost();
  /** Return true while the mouse is captured by a button pressed in this render window */
  bool HasMouseCapture() {return m_MouseCaptured;}

  //::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::
  // window methods
  //::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::

  /** Give the keyboard focus to the window */
  void SetFocus();
  /** Repaint the window at once, if it is waiting to be repainted */
  void Update();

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

  void SaveImageFromImageData(albaString &filename, vtkImageData *imageData);

  /**
  Save all images of the compound view. */
  void SaveAllImages(albaString filename, albaView *v);

	/** 
  Return the current used camera */
	vtkCamera* GetCamera();

  int CreateTimer(int timertype);
  int DestroyTimer();

  /** Redefined to set the m_CustomInteractorStyle flag. */
  void SetInteractorStyle(vtkInteractorObserver *o);

  bool m_Hidden;
  int  m_Width;
  int  m_Height;

  /** Generate stereo frames for movie.*/
  void GenerateStereoFrames();

protected:
  friend class albaRWIBaseWX;
  friend ALBA_EXPORT wxWindow *albaGUIWindow(albaRWIBase *rwi);
  friend ALBA_EXPORT albaRWIBase *albaGUINewRWIBase(wxWindow *parent);

  /** Notify the window that the view was clicked */
  void NotifyClick();
  /** Render, after the initialization at the first paint */
  void Paint();
  /** Store the new size of the window */
  void Resize(int width, int height);
  /** The timer started by CreateTimer elapsed */
  void TimerElapsed();
  /** Keyboard events of the window, sent to the custom interactor style if set */
  void KeyDown(int keyCode, bool ctrl, bool shift);
  void KeyUp(int keyCode, bool ctrl, bool shift);
  void Char(int keyCode, bool ctrl, bool shift);

  /** Capture the mouse, if not captured yet */
  void StartMouseCapture();
  /** Release the mouse when no button is pressed */
  void EndMouseCapture();

  albaRWIBaseWX *m_Window; ///< the window showing the render window, NULL if none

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
  bool m_MouseCaptured; ///< true while a button pressed holds the mouse
};
#endif
