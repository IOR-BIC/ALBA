/*=========================================================================

 Program: ALBA (Agile Library for Biomedical Applications)
 Module: albaRWIBase
 Authors: Silvano Imboden - Paolo Quadrani - Daniele Giunchi (Save Image)
 
 Copyright (c) BIC
 All rights reserved. See Copyright.txt or


 This software is distributed WITHOUT ANY WARRANTY; without even
 the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR
 PURPOSE.  See the above copyright notice for more information.

=========================================================================*/


#include "albaDefines.h" 
//----------------------------------------------------------------------------
// NOTE: Every CPP file in the ALBA must include "albaDefines.h" as first.
// This force to include Window,wxWidgets and VTK exactly in this order.
// Failing in doing this will result in a run-time error saying:
// "Failure#0: The value of ESP was not properly saved across a function call"
//----------------------------------------------------------------------------


#include "albaRWIBase.h"
#include "albaDecl.h"
#include "albaGUIDecl.h"
#include "albaGUIWXDecl.h"
#include "albaView.h"

#include <wx/event.h>
#include <wx/utils.h>
#include <wx/dcclient.h>
#include <wx/image.h>
#include <wx/bitmap.h>
#include "wx/gdicmn.h"
#include "wx/timer.h"
#include "wx/filename.h"

#include "albaGUIApplicationSettings.h"
#include "albaPositionalEventRouter.h"
#include "albaServiceLocator.h"
#include "albaEvent.h"

#include "vtkALBASmartPointer.h"
#include "vtkRenderWindow.h"
#include "vtkRenderer.h"
#include "vtkCamera.h"
#include "vtkInteractorObserver.h"
#include "vtkInteractorStyle.h"
#include "vtkCommand.h"
#include "vtkMatrix4x4.h"
#include "vtkRendererCollection.h"
#include "vtkLight.h"
#include "vtkWindowToImageFilter.h"
#include "vtkBMPWriter.h"
#include "vtkJPEGWriter.h"
#include "vtkTIFFWriter.h"
#include "vtkPostScriptWriter.h"
#include "vtkPNGWriter.h"
#include "vtkImageData.h"
#include "vtkImageExport.h"
#include "vtkImageAppend.h"
#include "vtkBMPReader.h"
#include "vtkMath.h"

#include <fstream>

#define ID_albaRWIBase_TIMER 1001

//----------------------------------------------------------------------------
// albaRWIBaseWX: the window showing a render window, it sends its events to the albaRWIBase
//----------------------------------------------------------------------------
class albaRWIBaseWX : public wxWindow
{
public:
  albaRWIBaseWX(albaRWIBase *rwi, wxWindow *parent) : wxWindow(), m_RWI(rwi), m_Timer(this, ID_albaRWIBase_TIMER)
  {
    // created hidden: it waits on its parent (the frame for the views) until it is placed, not to appear there;
    // after m_RWI, which the events sent by Create (e.g. OnSize) use
    Hide();
    Create(parent, -1, wxDefaultPosition, wxDefaultSize, wxWANTS_CHARS);
  }
  ~albaRWIBaseWX()
  {
    if (m_RWI)
      m_RWI->m_Window = NULL;
  }

  /** Send the click to the parents (see albaGUIViewPage) */
  void NotifyClick()
  {
    wxCommandEvent e(wxEVT_COMMAND_BUTTON_CLICKED, VIEW_CLICKED);
    e.SetEventObject(this);
    ProcessEvent(e);
  }

  void StartTimer()
  {
    // it's a one shot timer
    if (!m_Timer.Start(10, true))
      assert(false);
  }

  albaRWIBase *m_RWI;

protected:
  void OnPaint(wxPaintEvent &event)
  {
    wxPaintDC pDC(this);
    if (m_RWI)
      m_RWI->Paint();
  }
  void OnEraseBackground(wxEraseEvent &event) {event.Skip(false);}
  void OnMouseButton(wxMouseEvent &event)
  {
    if (!m_RWI)
      return;
    int button = ALBA_LEFT_BUTTON;
    if (event.GetButton() == wxMOUSE_BTN_MIDDLE)
      button = ALBA_MIDDLE_BUTTON;
    else if (event.GetButton() == wxMOUSE_BTN_RIGHT)
      button = ALBA_RIGHT_BUTTON;

    // the double click is the second press of the left button: it is sent as a button down
    if (event.ButtonDown() || event.ButtonDClick())
      m_RWI->MouseButtonDown(button, event.GetX(), event.GetY(), event.ControlDown(), event.AltDown(), event.ShiftDown());
    else
      m_RWI->MouseButtonUp(button, event.GetX(), event.GetY(), event.ControlDown(), event.AltDown(), event.ShiftDown());
  }
  void OnMouseMotion(wxMouseEvent &event)
  {
    if (m_RWI)
      m_RWI->MouseMove(event.GetX(), event.GetY(), event.ControlDown(), event.AltDown(), event.ShiftDown());
  }
  void OnMouseWheel(wxMouseEvent &event)
  {
    if (m_RWI)
      m_RWI->MouseWheel(event.GetX(), event.GetY(), event.GetWheelRotation(), event.ControlDown(), event.AltDown(), event.ShiftDown());
  }
  void OnMouseCaptureLost(wxMouseCaptureLostEvent &event)
  {
    if (m_RWI)
      m_RWI->MouseCaptureLost();
  }
  void OnTimer(wxTimerEvent &event)
  {
    if (m_RWI)
      m_RWI->TimerElapsed();
  }
  void OnKeyDown(wxKeyEvent &event)
  {
    if (m_RWI)
      m_RWI->KeyDown(event.GetKeyCode(), event.ControlDown(), event.ShiftDown());
    event.Skip();
  }
  void OnKeyUp(wxKeyEvent &event)
  {
    if (m_RWI)
      m_RWI->KeyUp(event.GetKeyCode(), event.ControlDown(), event.ShiftDown());
    event.Skip();
  }
  void OnChar(wxKeyEvent &event)
  {
    if (m_RWI)
      m_RWI->Char(event.GetKeyCode(), event.ControlDown(), event.ShiftDown());
    event.Skip();
  }
  void OnSize(wxSizeEvent &event)
  {
    if (m_RWI)
      m_RWI->Resize(event.GetSize().GetWidth(), event.GetSize().GetHeight());
  }

  wxTimer m_Timer;

  DECLARE_EVENT_TABLE()
};

BEGIN_EVENT_TABLE(albaRWIBaseWX, wxWindow)
  EVT_PAINT(albaRWIBaseWX::OnPaint)
  EVT_ERASE_BACKGROUND(albaRWIBaseWX::OnEraseBackground)
  EVT_LEFT_DCLICK(albaRWIBaseWX::OnMouseButton)
  EVT_LEFT_DOWN(albaRWIBaseWX::OnMouseButton)
  EVT_LEFT_UP(albaRWIBaseWX::OnMouseButton)
  EVT_MIDDLE_DOWN(albaRWIBaseWX::OnMouseButton)
  EVT_MIDDLE_UP(albaRWIBaseWX::OnMouseButton)
  EVT_RIGHT_DOWN(albaRWIBaseWX::OnMouseButton)
  EVT_RIGHT_UP(albaRWIBaseWX::OnMouseButton)
  EVT_MOUSEWHEEL(albaRWIBaseWX::OnMouseWheel)
  EVT_MOTION(albaRWIBaseWX::OnMouseMotion)
  EVT_TIMER(ID_albaRWIBase_TIMER, albaRWIBaseWX::OnTimer)
  EVT_KEY_DOWN(albaRWIBaseWX::OnKeyDown)
  EVT_KEY_UP(albaRWIBaseWX::OnKeyUp)
  EVT_CHAR(albaRWIBaseWX::OnChar)
  EVT_SIZE(albaRWIBaseWX::OnSize)
  EVT_MOUSE_CAPTURE_LOST(albaRWIBaseWX::OnMouseCaptureLost)
END_EVENT_TABLE()

//----------------------------------------------------------------------------
wxWindow *albaGUIWindow(albaRWIBase *rwi)
{
  return rwi ? rwi->m_Window : NULL;
}
//----------------------------------------------------------------------------
albaRWIBase *albaGUINewRWIBase(wxWindow *parent)
{
  albaRWIBase *rwi = albaRWIBase::New();
  rwi->m_Window = new albaRWIBaseWX(rwi, parent);
  return rwi;
}

albaRWIBase *albaRWIBase::m_LastMouseRWI = NULL;
//----------------------------------------------------------------------------
albaRWIBase::albaRWIBase() : vtkRenderWindowInteractor()
//----------------------------------------------------------------------------
{
  m_Window = NULL;
  m_Hidden = true;
  m_SaveDir = "";
  m_Camera = NULL;
  m_View = NULL;
  m_CameraInteractionEnabled = true;
  m_StereoMovieDir = "";
  m_StereoMovieFrameCounter = 0;
  m_StereoMovieLeftEye = m_StereoMovieRightEye = NULL;
  m_StereoImage = NULL;
  m_StereoMoviewFrameWriter = NULL;
  m_StereoMovieEnable = m_StereoFrameGenerate = false;
  m_CustomInteractorStyle = false;
  m_Width = m_Height = 10;
  m_LastX = m_LastY = 0;
  m_LeftDown = m_MiddleDown = m_RightDown = false;
  m_MouseCaptured = false;
}
//----------------------------------------------------------------------------
albaRWIBase::~albaRWIBase()
//----------------------------------------------------------------------------
{
  // the interaction in progress ends: the router must not keep a destroyed render window
  ReleaseButtons();

  vtkDEL(m_StereoMovieLeftEye);
  vtkDEL(m_StereoMovieRightEye);
  vtkDEL(m_StereoImage);
  vtkDEL(m_StereoMoviewFrameWriter);

  if (m_LastMouseRWI == this)
    m_LastMouseRWI = NULL;
  this->SetRenderWindow(NULL);

  if (m_Window)
  {
    m_Window->m_RWI = NULL;
    m_Window->Destroy();
    m_Window = NULL;
  }
}
//----------------------------------------------------------------------------
albaRWIBase * albaRWIBase::New()
//----------------------------------------------------------------------------
{
  return new albaRWIBase();
}
//----------------------------------------------------------------------------
void albaRWIBase::SetFocus()
{
  if (m_Window)
    m_Window->SetFocus();
}
//----------------------------------------------------------------------------
void albaRWIBase::Update()
{
  if (m_Window)
    m_Window->Update();
}
//----------------------------------------------------------------------------
void albaRWIBase::Initialize()
//----------------------------------------------------------------------------
{
  // if don't have render window then stuck
  if (!RenderWindow)
    return;

#ifdef __WXMSW__
  if (RenderWindow->GetGenericWindowId() == 0 && m_Window)
    RenderWindow->SetWindowId( (HWND) m_Window->GetHWND() );
#endif

  // set minimum size of window
  int *size = RenderWindow->GetSize();
  size[0] = ((size[0] > 0) ? size[0] : 300);
  size[1] = ((size[1] > 0) ? size[1] : 300);

  // enable everything and start rendering
  Enable();
  RenderWindow->Start();

  // set the size in the render window interactor
  Size[0] = size[0];
  Size[1] = size[1];

  // this is initialized
  Initialized = 1;
}
//----------------------------------------------------------------------------
void albaRWIBase::Enable()
//----------------------------------------------------------------------------
{
  // if already enabled then done
  if (Enabled)
    return;

  // that's it
  Enabled = 1;
  Modified();
}
//----------------------------------------------------------------------------
void albaRWIBase::Disable()
//----------------------------------------------------------------------------
{
  // if already disabled then done
  if (!Enabled)
    return;

  // the interaction in progress ends: the button up of a disabled render window is ignored
  ReleaseButtons();
  Enabled = 0;
  Modified();
}
//----------------------------------------------------------------------------
void albaRWIBase::Start()
//----------------------------------------------------------------------------
{
  // the interactor cannot control the event loop
  albaLogMessage("albaRWIBase::Start() interactor cannot control event loop.");
}
//----------------------------------------------------------------------------
void albaRWIBase::UpdateSize(int x, int y)
//----------------------------------------------------------------------------
{
  // if the size changed tell render window
  if (( (x != Size[0]) || (y != Size[1]) ) && (RenderWindow != 0))
  {
    Size[0] = x;
    Size[1] = y;
    RenderWindow->SetSize(x, y);
  }
}
//----------------------------------------------------------------------------
int albaRWIBase::CreateTimer(int timertype)
//----------------------------------------------------------------------------
{
  if (m_Window)
    m_Window->StartTimer();
  return 1;
}
//----------------------------------------------------------------------------
int albaRWIBase::DestroyTimer()
//----------------------------------------------------------------------------
{
  // do nothing
  return 1;
}
//----------------------------------------------------------------------------
void albaRWIBase::TerminateApp()
//----------------------------------------------------------------------------
{
}
//----------------------------------------------------------------------------
void albaRWIBase::Paint()
{
  if(!RenderWindow) 
    return; //rare - may happen during Debug

  if(!Initialized) 
    Initialize();
  Render();
}
//----------------------------------------------------------------------------
void albaRWIBase::StartMouseCapture()
{
  if (m_MouseCaptured)
    return;
  m_MouseCaptured = true;
  if (m_Window && wxWindow::GetCapture() != m_Window)
    m_Window->CaptureMouse();
}
//----------------------------------------------------------------------------
void albaRWIBase::EndMouseCapture()
{
  if (!m_MouseCaptured || m_LeftDown || m_MiddleDown || m_RightDown)
    return;
  m_MouseCaptured = false;
  if (m_Window && m_Window->HasCapture())
    m_Window->ReleaseMouse();
}
//----------------------------------------------------------------------------
void albaRWIBase::MouseButtonDown(int button, int x, int y, bool ctrl, bool alt, bool shift)
{
  if (!Enabled) return;

  // the mouse is captured by the first button pressed and released with the last one
  StartMouseCapture();
  if (button == ALBA_LEFT_BUTTON)
    m_LeftDown = true;
  else if (button == ALBA_MIDDLE_BUTTON)
    m_MiddleDown = true;
  else
    m_RightDown = true;
  NotifyClick(); 

  if (m_CustomInteractorStyle)
  {
    SetEventInformation(x, m_Height - y - 1, ctrl, shift);
    if (button == ALBA_LEFT_BUTTON)
      InvokeEvent(vtkCommand::LeftButtonPressEvent, NULL);
    else if (button == ALBA_MIDDLE_BUTTON)
      InvokeEvent(vtkCommand::MiddleButtonPressEvent, NULL);
    else
      InvokeEvent(vtkCommand::RightButtonPressEvent, NULL);
  }
  else
  {
    m_LastMouseRWI = this;
    double pos[2] = {(double)x, (double)(m_Height - y - 1)};
    albaPositionalEventRouter *per = albaServiceLocator::GetPositionalEventRouter();
    per->SetModifierKeys(ctrl, alt, shift);
    vtkRenderer *ren = FindPokedRenderer((int)pos[0], (int)pos[1]);
    if (button == ALBA_LEFT_BUTTON)
      per->OnLeftButtonDown(this, ren, pos);
    else if (button == ALBA_MIDDLE_BUTTON)
      per->OnMiddleButtonDown(this, ren, pos);
    else
      per->OnRightButtonDown(this, ren, pos);
  }
}
//----------------------------------------------------------------------------
void albaRWIBase::MouseButtonUp(int button, int x, int y, bool ctrl, bool alt, bool shift)
{
  if (button == ALBA_LEFT_BUTTON)
    m_LeftDown = false;
  else if (button == ALBA_MIDDLE_BUTTON)
    m_MiddleDown = false;
  else
    m_RightDown = false;
  EndMouseCapture();

  if (!Enabled) return;

  m_StereoFrameGenerate = false;

  if (m_CustomInteractorStyle)
  {
    SetEventInformation(x, m_Height - y - 1, ctrl, shift);
    if (button == ALBA_LEFT_BUTTON)
      InvokeEvent(vtkCommand::LeftButtonReleaseEvent, NULL);
    else if (button == ALBA_MIDDLE_BUTTON)
      InvokeEvent(vtkCommand::MiddleButtonReleaseEvent, NULL);
    else
      InvokeEvent(vtkCommand::RightButtonReleaseEvent, NULL);
  }
  else
  {
    m_LastMouseRWI = this;
    double pos[2] = {(double)x, (double)(m_Height - y - 1)};
    albaPositionalEventRouter *per = albaServiceLocator::GetPositionalEventRouter();
    per->SetModifierKeys(ctrl, alt, shift);
    vtkRenderer *ren = FindPokedRenderer((int)pos[0], (int)pos[1]);
    if (button == ALBA_LEFT_BUTTON)
      per->OnLeftButtonUp(this, ren, pos);
    else if (button == ALBA_MIDDLE_BUTTON)
      per->OnMiddleButtonUp(this, ren, pos);
    else
      per->OnRightButtonUp(this, ren, pos);
  }
}
//----------------------------------------------------------------------------
void albaRWIBase::MouseMove(int x, int y, bool ctrl, bool alt, bool shift)
{
  if (!Enabled) return;

  if (m_LastX == x && m_LastY == y)
    return;
  m_LastX = x;
  m_LastY = y;

  if (m_StereoMovieEnable && m_StereoFrameGenerate)
    GenerateStereoFrames();

  if (m_CustomInteractorStyle)
  {
    SetEventInformation(x, m_Height - y - 1, ctrl, shift);
    InvokeEvent(vtkCommand::MouseMoveEvent, NULL);
  }
  else
  {
    m_LastMouseRWI = this;
    double pos[2] = {(double)x, (double)(m_Height - y - 1)};
    albaPositionalEventRouter *per = albaServiceLocator::GetPositionalEventRouter();
    per->SetModifierKeys(ctrl, alt, shift);
    per->OnMouseMove(this, FindPokedRenderer((int)pos[0], (int)pos[1]), pos);
  }
}
//----------------------------------------------------------------------------
void albaRWIBase::MouseWheel(int x, int y, double rotation, bool ctrl, bool alt, bool shift)
{
  if (!Enabled) return;

  m_LastMouseRWI = this;
  double pos[2] = {(double)x, (double)(m_Height - y - 1)};
  albaPositionalEventRouter *per = albaServiceLocator::GetPositionalEventRouter();
  per->SetModifierKeys(ctrl, alt, shift);
  per->OnMouseWheel(this, FindPokedRenderer((int)pos[0], (int)pos[1]), pos, rotation);
}
//----------------------------------------------------------------------------
void albaRWIBase::MouseCaptureLost()
{
  // the window has no longer the mouse: the buttons still pressed are released
  m_MouseCaptured = false;
  ReleaseButtons();
}
//----------------------------------------------------------------------------
void albaRWIBase::TimerElapsed()
{
  if (!Enabled) return;

  if (m_CustomInteractorStyle)
    InvokeEvent(vtkCommand::TimerEvent, NULL);
}
//----------------------------------------------------------------------------
void albaRWIBase::KeyDown(int keyCode, bool ctrl, bool shift)
{
  if (!Enabled) return;

  if (m_CustomInteractorStyle)
  {
    SetKeyEventInformation(ctrl, shift, keyCode, 1, "none");
    InvokeEvent(vtkCommand::KeyPressEvent, NULL);
  }
}
//----------------------------------------------------------------------------
void albaRWIBase::KeyUp(int keyCode, bool ctrl, bool shift)
{
  if (!Enabled) return;

  if (m_CustomInteractorStyle)
  {
    SetKeyEventInformation(ctrl, shift, keyCode, 1, "none");
    InvokeEvent(vtkCommand::KeyReleaseEvent, NULL);
  }
}
//----------------------------------------------------------------------------
void albaRWIBase::Char(int keyCode, bool ctrl, bool shift)
{
  if (!Enabled) return;

  if (m_CustomInteractorStyle)
  {
    SetKeyEventInformation(ctrl, shift, keyCode, 1);
    InvokeEvent(vtkCommand::CharEvent, NULL);
  }
}
//----------------------------------------------------------------------------
void albaRWIBase::ReleaseButtons()
{
  // the buttons pressed are released at the last position
  if (m_LeftDown)
    MouseButtonUp(ALBA_LEFT_BUTTON, m_LastX, m_LastY);
  if (m_MiddleDown)
    MouseButtonUp(ALBA_MIDDLE_BUTTON, m_LastX, m_LastY);
  if (m_RightDown)
    MouseButtonUp(ALBA_RIGHT_BUTTON, m_LastX, m_LastY);
}
//----------------------------------------------------------------------------
void albaRWIBase::NotifyClick()
//----------------------------------------------------------------------------
{
  m_StereoFrameGenerate = m_StereoMovieEnable;
  if (m_Window)
    m_Window->NotifyClick();
}
//----------------------------------------------------------------------------
void albaRWIBase::Resize(int width, int height)
{
  m_Width = width;
  m_Height = height;

  if (m_CustomInteractorStyle)
    InvokeEvent(vtkCommand::ConfigureEvent, NULL);
}
//----------------------------------------------------------------------------
void albaRWIBase::GetImage(vtkImageData *image, int magnification)
//----------------------------------------------------------------------------
{
	vtkRendererCollection * renderers = GetRenderWindow()->GetRenderers();

  GetRenderWindow()->OffScreenRenderingOn();
	  vtkALBASmartPointer<vtkWindowToImageFilter> w2i;
	  w2i->SetInput(GetRenderWindow());
    w2i->SetScale(magnification, magnification);
	  w2i->Update();
  GetRenderWindow()->OffScreenRenderingOff();

	vtkRenderer * renderer;
	vtkCollectionSimpleIterator rsit;
	renderers->InitTraversal(rsit);
	renderer = renderers->GetNextRenderer(rsit);
	while (renderer)
	{
		renderer->SetRenderWindow(GetRenderWindow());
		renderer = renderers->GetNextRenderer(rsit);
	}

	image->DeepCopy(w2i->GetOutput());
}
//----------------------------------------------------------------------------
void albaRWIBase::SaveImage(albaString filename)
//---------------------------------------------------------------------------
{
 
  long pixelXMeterX = 0;
  long pixelXMeterY = 0;
  vtkRenderWindow *rw = this->GetRenderWindow();
  if(rw)
  {
    vtkRendererCollection *rc = rw->GetRenderers();
    if(rc)
    {
      rc->InitTraversal();
      vtkRenderer *ren = rc->GetNextItem();
      if(ren)
      {
        //wxMessageBox(albaString::Format("%d", ren->GetActiveCamera()->GetParallelProjection()));
        double wp0x[4], wp1x[4];
        ren->SetDisplayPoint(0,0,0); //x
        ren->DisplayToWorld();
        ren->GetWorldPoint(wp0x);

        ren->SetDisplayPoint(10,0,0); //x
        ren->DisplayToWorld();
        ren->GetWorldPoint(wp1x);

        double pixelSpacingX = sqrt(vtkMath::Distance2BetweenPoints(wp1x,wp0x))/10;
        double meter = 1000; //millimeters
        pixelXMeterX = meter/pixelSpacingX;
        //wxMessageBox(albaString::Format("pixelXMeter = %f", meter/pixelSpacingX));

        double wp0y[4], wp1y[4];
        ren->SetDisplayPoint(0,0,0); //y
        ren->DisplayToWorld();
        ren->GetWorldPoint(wp0y);

        ren->SetDisplayPoint(0,10,0); //y
        ren->DisplayToWorld();
        ren->GetWorldPoint(wp1y);

        double pixelSpacingY = sqrt(vtkMath::Distance2BetweenPoints(wp1y,wp0y))/10;
        pixelXMeterY = meter/pixelSpacingY;
      }
    }

  }

  vtkALBASmartPointer<vtkWindowToImageFilter> w2i;
  w2i->SetInput(GetRenderWindow());
  w2i->Update();
  vtkImageData *imageData=w2i->GetOutput();
  
  SaveImageFromImageData(filename, imageData);
  return;
}

//----------------------------------------------------------------------------
void albaRWIBase::SaveImageFromImageData(albaString &filename, vtkImageData *imageData)
{
	wxString path, name, ext;
	wxFileName::SplitPath(filename.GetCStr(), &path, &name, &ext);
	if (filename.IsEmpty() || ext.IsEmpty())
	{
		wxString wildc = "Image (*.bmp)|*.bmp|Image (*.jpg)|*.jpg|Image (*.png)|*.png|Image (*.ps)|*.ps|Image (*.tiff)|*.tiff";
		wxString file = "";

		file.Append(filename);
		file = albaGetSaveFile(file, wildc).GetCStr();
		if (file.IsEmpty())
			return;
		filename = file;
	}

	wxString temporary = filename.GetCStr();
	temporary = temporary.AfterLast('\\').AfterFirst('.');


	albaString basename = filename.BaseName();
	if (basename.IsEmpty())
	{
		filename = m_SaveDir << "\\" << filename;
	}

	wxBeginBusyCursor();

	wxFileName::SplitPath(filename.GetCStr(), &path, &name, &ext);
	ext.MakeLower();
	if (ext == "bmp")
	{
		vtkALBASmartPointer<vtkBMPWriter> w;
		w->SetInputData(imageData);
		w->SetFileName(filename.GetCStr());
		w->Write();
	}
	else if (ext == "jpg")
	{
		vtkALBASmartPointer<vtkJPEGWriter> w;
		w->SetInputData(imageData);
		w->SetFileName(filename.GetCStr());
		w->Write();
	}
	else if (ext == "tiff")
	{
		vtkALBASmartPointer<vtkTIFFWriter> w;
		w->SetInputData(imageData);
		w->SetFileName(filename.GetCStr());
		w->Write();
	}
	else if (ext == "ps")
	{
		vtkALBASmartPointer<vtkPostScriptWriter> w;
		w->SetInputData(imageData);
		w->SetFileName(filename.GetCStr());
		w->Write();
	}
	else if (ext == "png")
	{
		vtkALBASmartPointer<vtkPNGWriter> w;
		w->SetInputData(imageData);
		w->SetFileName(filename.GetCStr());
		w->Write();
	}
	else
	{
		wxMessageBox("Image can not be saved. Not valid file!", "Warning");
	}
	::wxEndBusyCursor();
}

void albaRWIBase::SaveAllImages(albaString filename, albaView *v)
{
	if (v == NULL) return;

	vtkALBASmartPointer<vtkImageData> imageData;
	v->GetImage(imageData);

	int dims[3];
	imageData->GetDimensions(dims);
	if (dims[0] <= 0 || dims[1] <= 0) return;

	SaveImageFromImageData(filename, imageData);
}
//----------------------------------------------------------------------------
vtkCamera* albaRWIBase::GetCamera()
//---------------------------------------------------------------------------
{
  if(m_Camera == NULL)
  {
    vtkRenderWindow *rw = this->GetRenderWindow();
    if(rw)
    {
      vtkRendererCollection *rc = rw->GetRenderers();
      if(rc)
      {
	rc->InitTraversal();
	vtkRenderer *ren = rc->GetNextItem(); 
	if(ren)
	{  
	  m_Camera = ren->GetActiveCamera();
	}	
      }			 
    }
  }  
  return m_Camera;
}
//---------------------------------------------------------------------------
void albaRWIBase::SetInteractorStyle(vtkInteractorObserver *o)
//---------------------------------------------------------------------------
{
  vtkRenderWindowInteractor::SetInteractorStyle(o);
  m_CustomInteractorStyle = o != NULL;
}
//----------------------------------------------------------------------------
void albaRWIBase::SetStereoMovieDirectory(const char *dir)
//----------------------------------------------------------------------------
{
  m_StereoMovieDir = dir;
}
//----------------------------------------------------------------------------
void albaRWIBase::GenerateStereoFrames()
//----------------------------------------------------------------------------
{
  RenderWindow->SetStereoTypeToLeft();
  RenderWindow->Render();
  m_StereoMovieLeftEye->Modified();
  m_StereoMovieLeftEye->Update();
  RenderWindow->SetStereoTypeToRight();
  RenderWindow->Render();
  m_StereoMovieRightEye->Modified();
  m_StereoMovieRightEye->Update();
  m_StereoImage->Modified();
  m_StereoImage->Update();
  albaString filename;
  filename = m_StereoMovieDir;
  filename += "\\movie_";
  filename += albaString::Format("%05d",m_StereoMovieFrameCounter);
  filename += ".png";
  m_StereoMoviewFrameWriter->SetFileName(filename.GetCStr());
  m_StereoMoviewFrameWriter->Write();
  m_StereoMovieFrameCounter++;
}
//----------------------------------------------------------------------------
void albaRWIBase::EnableStereoMovie(bool enable)
//----------------------------------------------------------------------------
{
  m_StereoMovieEnable = enable;

  if (m_StereoMovieEnable && m_StereoMovieLeftEye == NULL)
  {
    // Build Stereo Movie pipeline
    vtkNEW(m_StereoMovieLeftEye);
    m_StereoMovieLeftEye->SetInput(RenderWindow);

    vtkNEW(m_StereoMovieRightEye);
    m_StereoMovieRightEye->SetInput(RenderWindow);

    vtkNEW(m_StereoImage);
    m_StereoImage->AddInputConnection(m_StereoMovieLeftEye->GetOutputPort());
    m_StereoImage->AddInputConnection(m_StereoMovieRightEye->GetOutputPort());

    vtkNEW(m_StereoMoviewFrameWriter);
    m_StereoMoviewFrameWriter->SetInputConnection(m_StereoImage->GetOutputPort());
  }
}
