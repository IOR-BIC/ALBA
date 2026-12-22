/*=========================================================================

 Program: ALBA (Agile Library for Biomedical Applications)
 Module: albaGUIDialogTransferFunction2DWX
 Authors: Alexander Savenko
 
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

#include "albaGUIDialogTransferFunction2D.h"

//----------------------------------------------------------------------------
// Private classes of the dialog
//----------------------------------------------------------------------------
//----------------------------------------------------------------------------
// Include :
//----------------------------------------------------------------------------
#include "albaGUIDialog.h"
#include "albaColor.h"

#include "vtkProp.h"
#include "vtkALBATransferFunction2D.h"
#include <mutex>

//----------------------------------------------------------------------------
// forward refs :
//----------------------------------------------------------------------------
class wxNotebook;

class albaVME;
class mmaVolumeMaterial;
class albaRWIBase;
class albaGUI;
class albaGUIRangeSlider;

class vtkViewport;
class vtkRenderWindow;
class vtkRenderer;
class vtkVolumeProperty2;
class vtkALBATransferFunction2D;
class vtkSmartVolumeMapper;
class vtkImageMapper;
class vtkALBAImageMapToWidgetColors;
class vtkImageResample;
class vtkActor;
class vtkActor2D;
class vtkVolume;
class vtkTextActor;
class vtkWidgetActor;
class vtkInteractorStyleWidget;
class vtkInteractorStylePreviewImage;


//----------------------------------------------------------------------------
// albaGUIDialogTransferFunction2DWX :
//----------------------------------------------------------------------------
/** This dialog is used to define a 2D transfer function to make a volume Ray Cast.*/
class albaGUIDialogTransferFunction2DWX : public wxDialog, public albaObserver
{
  friend class vtkInteractorStylePreviewImage;
  friend class vtkInteractorStyleWidget;

public:
								albaGUIDialogTransferFunction2DWX();  // reads materials from file
               ~albaGUIDialogTransferFunction2DWX();  // store materials to file
	void ShowModal(albaVME *vme);
  void OnEvent(albaEventBase *alba_event);
	
protected:
  void CreateGUI();
  void ResizePreviewWindow();
  void InitializeControls();
  void SetControlsRange();
  void CreateWidgetList();
  void UpdatePreview();  

	/** Load volume transfer function from vme tag. */
	void LoadTransferFunction();
	
	/** Save volume transfer function to vme tag. */
	void SaveTransferFunction();

  // create/update widgets
  void UpdateWidgets();

  void OnIdle(wxIdleEvent& event);
  void OnSize(wxSizeEvent& event) { this->ResizePreviewWindow(); event.Skip(); }
  void OnCommand(wxCommandEvent &event) { this->OnEvent(&albaEvent(this, event.GetId())); }
  void OnMotion(wxMouseEvent &event) { m_StatusBar->SetStatusText("", 0); m_StatusBar->SetStatusText("", 1); }
  void SetWidget(const tfWidget &widget);

  // vme  
  albaVME                *m_Vme;
  mmaVolumeMaterial     *m_Material;
	vtkVolumeProperty2  	*m_VolumeProperty;
  vtkALBATransferFunction2D *m_TransferFunction;
  
  // slice preview
  wxNotebook            *m_PreviewBook;
  albaRWIBase    				*m_SliceRwi;
  vtkRenderWindow       *m_SliceWindow;
  vtkTextActor          *m_WaitActor;
  vtkRenderer           *m_SliceRenderer;
  vtkImageResample      *m_SliceResampler;
  vtkImageMapper        *m_SliceMapper;
  vtkALBAImageMapToWidgetColors *m_SliceFilter;
  vtkActor2D            *m_SliceActor;

  // 3d preview
  albaRWIBase    				  *m_Rwi3D;
  vtkRenderer             *m_Renderer3D;
  vtkRenderWindow         *m_Window3D;
  vtkSmartVolumeMapper*   m_Mapper3D;
  vtkVolume               *m_Volume3D;

  // graph/widget window
  albaRWIBase  		*m_GraphRwi;
  vtkRenderer     *m_GraphRenderer;
  vtkRenderWindow *m_GraphWindow;
  vtkWidgetActor  *m_WidgetActor;

  std::mutex m_CriticalSection;

  tfWidget   m_Widget;
  wxListBox *m_WidgetList;
  int        m_CurrentWidget;
  
  int             m_SliceNumber;
  albaGUIRangeSlider *m_WindowingSlider;
  double          m_SliceLevel;
  double          m_SliceWinowing;
  wxString        m_WidgetName;
  albaColor        m_WidgetColor;
  wxString        m_Filename;
  albaGUIRangeSlider *m_ValueSlider;
  albaGUIRangeSlider *m_GradientSlider;

  wxStatusBar *m_StatusBar;

  double m_DataRange[2];
  double m_GradientRange[2];

  // pipeline status
  enum { PipeNotReady, PipeReady, PipePlugged};
  
	bool m_DataReady;
  int  m_SlicePipeStatus;
  int  m_PipeStatus3D;

  static VTK_THREAD_RETURN_TYPE CreatePipe(void *ptr);

DECLARE_EVENT_TABLE()
};

//----------------------------------------------------------------------------
// vtkWidgetActor :
//----------------------------------------------------------------------------
class vtkWidgetActor : public vtkProp 
{
public:
  static vtkWidgetActor *New() { return new vtkWidgetActor(); }
  vtkTypeMacro(vtkWidgetActor, vtkProp);

  int RenderOverlay (vtkViewport *);

  void SetTransferFunction(vtkALBATransferFunction2D *tf);
  void SetViewportRange(double xmin, double xmax, double ymin, double ymax) { ViewportRange[0] = xmin; ViewportRange[1] = xmax; ViewportRange[2] = ymin; ViewportRange[3] = ymax; }
  const double *GetViewportRange() const { return this->ViewportRange; }

  void SetSelection(int index) { this->SelectedWidget = index; }
  void HighlightPoint(int widget, int point) { this->HighlightedWidget = widget; this->HighlightedPoint = point; }

  void SetCurrentPosition(double value, double gradient) { this->CurrentPoint[0] = value; this->CurrentPoint[1] = gradient; }

  int Pick(vtkViewport *viewport, int x, int y, int &pickedPoint);

protected:
  vtkWidgetActor();
 ~vtkWidgetActor();

  vtkWidgetActor(const vtkWidgetActor&); // no implementation
  void operator=(const vtkWidgetActor&); // no implementation

  vtkALBATransferFunction2D *TransferFunction;
  double                 ViewportRange[4]; // xmin, xmax, ymin, ymax
  int                    SelectedWidget;
  int                    HighlightedWidget;
  int                    HighlightedPoint;

  double                  CurrentPoint[2];
};

//////////////// interactor styles //////////////////

#include "vtkInteractorStyleImage.h"

//----------------------------------------------------------------------------
// vtkInteractorStylePreviewImage :
//----------------------------------------------------------------------------
class vtkInteractorStylePreviewImage : public vtkInteractorStyleImage 
{
public:
  static vtkInteractorStylePreviewImage *New() { return new vtkInteractorStylePreviewImage(); }
  vtkTypeMacro(vtkInteractorStylePreviewImage, vtkInteractorStyleImage);

	vtkInteractorStylePreviewImage() { this->m_Dialog = NULL; this->m_ActiveButton[0] = this->m_ActiveButton[1] = this->m_ActiveButton[2] = false; }

  void SetDialog(albaGUIDialogTransferFunction2DWX *dialog) { this->m_Dialog = dialog;  }

  void OnMouseMove();
  void OnLeftButtonUp() { this->m_ActiveButton[0] = false; }
  void OnMiddleButtonUp() { this->m_ActiveButton[1] = false; }
  void OnRightButtonUp() { this->m_ActiveButton[2] = false; }

  void OnLeftButtonDown();
  void OnMiddleButtonDown();
  void OnRightButtonDown();

protected:
  vtkInteractorStylePreviewImage(const vtkInteractorStylePreviewImage&);
  void operator=(const vtkInteractorStylePreviewImage&);

  bool m_ActiveButton[3];
  int  m_StartPosition[3][2];

  tfWidget m_Widget;

  albaGUIDialogTransferFunction2DWX *m_Dialog;
    
  bool FindValueAndGradient(int x, int y, double &value, double &gradient);
};

//----------------------------------------------------------------------------
// vtkInteractorStyleWidget :
//----------------------------------------------------------------------------
class vtkInteractorStyleWidget : public vtkInteractorStylePreviewImage 
{
public:
  static vtkInteractorStyleWidget *New() { return new vtkInteractorStyleWidget(); }
  vtkTypeMacro(vtkInteractorStyleWidget, vtkInteractorStylePreviewImage);

  vtkInteractorStyleWidget() { ; }
 ~vtkInteractorStyleWidget() { ; }

  void OnMouseMove();
  void OnLeftButtonDown();

protected:
  int m_SelectedPoint;

  vtkInteractorStyleWidget(const vtkInteractorStyleWidget&);
  void operator=(const vtkInteractorStyleWidget&);
};

#include <wx/event.h>
#include <wx/notebook.h>

#include <fstream>
#ifdef __APPLE__
#include <OpenGL/gl.h>
#else
#include <GL/gl.h>
#endif
#include "vtkDoubleArray.h"
#include "vtkCellPicker.h"
#include "vtkPointPicker.h"
#include "vtkTexture.h"

#include "albaDecl.h"
#include "albaGUIDecl.h"
#include "albaGUI.h"
#include "albaGUIRangeSlider.h"
#include "albaGUIButton.h"
#include "albaGUIPicButton.h"
#include "albaGUIFloatSlider.h"
#include "albaGUIWXDecl.h"
#include "albaRWIBase.h"
#include "albaRWI.h"
#include "mmaVolumeMaterial.h"
#include "albaGUIValidator.h"

#include "albaTagArray.h"
#include "albaTagItem.h"
#include "albaVME.h"
#include "albaVMEOutputVolume.h"

#include "vtkDataSet.h"
#include "vtkImageData.h"
#include "vtkPointData.h"
#include "vtkPolyData.h"
#include "vtkCellArray.h"
#include "vtkFloatArray.h"
#include "vtkRectilinearGrid.h"
#include "vtkRenderer.h"
#include "vtkLight.h"
#include "vtkCamera.h"
#include "vtkRenderWindow.h"
#include "vtkInteractorStyle.h"
#include "vtkRenderWindowInteractor.h"
#include "vtkActor.h"
#include "vtkActor2D.h"
#include "vtkTextActor.h"
#include "vtkImageMapper.h"
#include "vtkSmartVolumeMapper.h"
#include "vtkImageResample.h"
#include "vtkPolyDataMapper.h"
#include "vtkMultiThreader.h"
#include "vtkALBAImageMapToWidgetColors.h"
#include "vtkImageGradientMagnitude.h"
#include "vtkImageCast.h"
#include "wx/slider.h"


template<typename type> static inline type clip(type x, type xmin, type xmax) { if (x < xmin) return xmin; if (x > xmax) return xmax; return x; }

BEGIN_EVENT_TABLE(albaGUIDialogTransferFunction2DWX, wxDialog)
  EVT_IDLE(albaGUIDialogTransferFunction2DWX::OnIdle)
  EVT_MOTION(albaGUIDialogTransferFunction2DWX::OnMotion)
  EVT_SIZE(albaGUIDialogTransferFunction2DWX::OnSize)
  EVT_COMMAND_RANGE(MINID, MAXID, wxEVT_COMMAND_LISTBOX_SELECTED, albaGUIDialogTransferFunction2DWX::OnCommand)
  EVT_COMMAND_RANGE(MINID, MAXID, wxEVT_COMMAND_SLIDER_UPDATED,   albaGUIDialogTransferFunction2DWX::OnCommand)
  EVT_COMMAND_RANGE(MINID, MAXID, wxEVT_COMMAND_CHOICE_SELECTED,  albaGUIDialogTransferFunction2DWX::OnCommand)
END_EVENT_TABLE()

//----------------------------------------------------------------------------
// constant :
//----------------------------------------------------------------------------
enum TRANSFER_FUNCTION_DIALOG_ID
{
  ID_SLICE_NUMBER = MINID,
  ID_WINDOWING_SLIDER,
  ID_TF_WIDGET_LIST,
  ID_TF_NAME,
  ID_TF_COLOR,
  ID_TF_OPACITY,
  ID_TF_DIFFUSE,
  ID_TF_VALUE,
  ID_TF_VALUE_0,
  ID_TF_VALUE_1,
  ID_TF_VALUE_2,
  ID_TF_GRADIENT,
  ID_TF_GRADIENT_0,
  ID_TF_GRADIENT_1,
  ID_TF_GRADIENT_2,
  ID_TF_GRADIENT_INTERPOLATION,
  ID_TF_ADD,
  ID_TF_REMOVE,
  ID_TF_LOAD,
  ID_TF_SAVE,
};

//----------------------------------------------------------------------------
albaGUIDialogTransferFunction2DWX::albaGUIDialogTransferFunction2DWX() :
  wxDialog(albaGetFrame(), -1, "Choose Transfer Function", wxDefaultPosition, wxDefaultSize, wxDEFAULT_DIALOG_STYLE | wxCAPTION | wxRESIZE_BORDER)
//----------------------------------------------------------------------------
{
}

//----------------------------------------------------------------------------
albaGUIDialogTransferFunction2DWX::~albaGUIDialogTransferFunction2DWX() 
//----------------------------------------------------------------------------
{
}

//----------------------------------------------------------------------------
void albaGUIDialogTransferFunction2DWX::ShowModal(albaVME *vme)
//----------------------------------------------------------------------------
{
  this->m_Vme = vme;
  albaVMEOutputVolume *out_data = albaVMEOutputVolume::SafeDownCast(m_Vme->GetOutput());
  if (out_data != NULL)
  {
    m_Material = out_data->GetMaterial();
  }
  assert(m_Material);

  this->m_VolumeProperty = vtkVolumeProperty2::New();
  if (m_Material->m_VolumeProperty2 != NULL)
    this->m_VolumeProperty->DeepCopy(m_Material->m_VolumeProperty2);
  
  if (this->m_VolumeProperty->GetTransferFunction2D() == NULL) 
	{
    this->m_TransferFunction = vtkALBATransferFunction2D::New();
    this->m_VolumeProperty->SetTransferFunction2D(this->m_TransferFunction);
    this->m_TransferFunction->Delete();
  }
  else 
	{
    this->m_TransferFunction = this->m_VolumeProperty->GetTransferFunction2D();
  }

  this->m_WaitActor      = NULL;
  this->m_SliceRwi       = NULL;
  this->m_SliceRenderer  = NULL;
  this->m_SliceResampler = NULL;
  this->m_SliceMapper    = NULL;
  this->m_SliceFilter    = NULL;
  this->m_SliceActor     = NULL;

  this->m_Rwi3D = NULL;
  this->m_Renderer3D = NULL;
  this->m_Mapper3D = NULL;
  this->m_Volume3D = NULL;

  this->m_GraphRwi = NULL;
  this->m_GraphRenderer = NULL;

  this->m_CurrentWidget = 0;
  this->m_Filename = "";

  //initialize widget properties
  strcpy(this->m_Widget.Name, "new");

  this->m_DataReady = false;
  this->m_SlicePipeStatus = PipeNotReady;
  this->m_PipeStatus3D = PipeNotReady;

  this->m_WidgetActor = NULL;

  CreateGUI();

  vtkMultiThreader *threader = vtkMultiThreader::New();
  int threadID = threader->SpawnThread((vtkThreadFunctionType)CreatePipe, this);

	// Check for stored transfer function in volume vme
	if(m_Vme->GetTagArray()->IsTagPresent("VOLUME_TRANSFER_FUNCTION"))
		LoadTransferFunction();

  int x_pos,y_pos,w,h;
  albaGetFrame()->GetPosition(&x_pos,&y_pos);
  this->GetSize(&w,&h);
  this->SetSize(x_pos+5,y_pos+5,w,h);

  // open dialog
  this->wxDialog::ShowModal();

  ///////////////////// free memory
  this->m_CriticalSection.lock(); // wait for thread to finish
  this->m_CriticalSection.unlock();

  vtkDEL(this->m_VolumeProperty);
  
  m_SliceRenderer->GetActors();  //Paolo 23-06-2004 flushes the actors
  m_SliceRenderer->GetActors2D();//Paolo 23-06-2004 flushes the 2D actors
  vtkDEL(this->m_SliceRenderer);
  vtkDEL(this->m_SliceResampler);
  vtkDEL(this->m_SliceMapper);
  vtkDEL(this->m_SliceFilter);
  vtkDEL(this->m_SliceActor);
  vtkDEL(this->m_WaitActor);

  m_Renderer3D->GetVolumes();    //Paolo 23-06-2004 flushes the volumes
  vtkDEL(m_Renderer3D);
  vtkDEL(m_Mapper3D);
  vtkDEL(m_Volume3D);

  m_GraphRenderer->GetActors();  //Paolo 23-06-2004 flushes the actors
  vtkDEL(m_GraphRenderer);
  vtkDEL(this->m_WidgetActor);

  m_SliceRwi->SetRenderWindow(NULL);
  m_Rwi3D->SetRenderWindow(NULL);
  m_GraphRwi->SetRenderWindow(NULL);

  vtkDEL(this->m_SliceRwi); 
  vtkDEL(this->m_Rwi3D);
  vtkDEL(this->m_GraphRwi);

  threader->Delete();
}
//----------------------------------------------------------------------------
void albaGUIDialogTransferFunction2DWX::CreateGUI() 
//----------------------------------------------------------------------------
{
  static const wxSize controlTextSize(40, 16);

  // create two panes
  wxBoxSizer *mainSizer  = new wxBoxSizer(wxVERTICAL);
  wxBoxSizer *upPane     = new wxBoxSizer(wxHORIZONTAL);
  wxBoxSizer *bottomPane = new wxBoxSizer(wxHORIZONTAL);
  mainSizer->Add(upPane,     1, wxEXPAND | wxALIGN_TOP, 0);
  mainSizer->Add(bottomPane, 0, wxEXPAND, 0);

  wxBoxSizer *leftPane   = new wxBoxSizer(wxVERTICAL);
  wxBoxSizer *rightPane  = new wxBoxSizer(wxVERTICAL);
  wxBoxSizer *rightPaneU = new wxBoxSizer(wxVERTICAL);
  wxBoxSizer *rightPaneL = new wxBoxSizer(wxVERTICAL);
  upPane->Add(leftPane,  3, wxEXPAND | wxALIGN_LEFT, 0);
  upPane->Add(rightPane, 2, wxEXPAND, 0);
  rightPane->Add(rightPaneU, 1, wxEXPAND | wxALIGN_TOP, 0);
  rightPane->Add(rightPaneL, 0, wxALIGN_CENTER_HORIZONTAL | wxALIGN_BOTTOM, 0);

  //////////////////////////////////////// create left pane
  // slice preview notebook
  this->m_PreviewBook = new wxNotebook(this, -1, wxDefaultPosition, wxSize(360, 360));
  leftPane->Add(this->m_PreviewBook, 2, wxEXPAND, 0);
  // first page: slice preview
  wxPanel *previewPage = new wxPanel(this->m_PreviewBook);
  this->m_PreviewBook->AddPage(previewPage, "XY");
	wxFlexGridSizer *gridSizer = new wxFlexGridSizer(2, 2, 0, 0);
  gridSizer->AddGrowableCol(0);
  gridSizer->AddGrowableRow(0);
  previewPage->SetAutoLayout(true);
  previewPage->SetSizer(gridSizer);
  gridSizer->Fit(previewPage);
  gridSizer->SetSizeHints(previewPage);
  // render window
	m_SliceWindow = vtkRenderWindow::New();
  this->m_SliceRenderer	= vtkRenderer::New();
  m_SliceWindow->AddRenderer(this->m_SliceRenderer);
  this->m_SliceRenderer->SetBackground(0.f,0.f,0.f);
  this->m_SliceRenderer->LightFollowCameraOff();
  this->m_SliceRenderer->GetActiveCamera()->ParallelProjectionOn();
  
  this->m_WaitActor = vtkTextActor::New();
  this->m_WaitActor->SetInput("Initializing. Please wait...");
  vtkCoordinate *c  = this->m_WaitActor->GetPositionCoordinate();
  c->SetCoordinateSystemToNormalizedViewport();
  c->SetValue(0.35, 0.5f);
  this->m_SliceRenderer->AddActor(this->m_WaitActor);

  this->m_SliceRwi = albaGUINewRWIBase(previewPage);
	this->m_SliceRwi->SetRenderWindow(m_SliceWindow);
  vtkInteractorStylePreviewImage *pstyle = vtkInteractorStylePreviewImage::New();
  pstyle->SetDialog(this);
  m_SliceWindow->GetInteractor()->SetInteractorStyle(pstyle);
  pstyle->Delete();
  m_SliceWindow->SetInteractor(NULL);
  vtkDEL(m_SliceWindow);
  albaGUIWindow(this->m_SliceRwi)->Show(true);
	albaGUIWindow(this->m_SliceRwi)->SetSize(0, 0, 350, 320);
  gridSizer->Add(albaGUIWindow(this->m_SliceRwi), 1, wxEXPAND, 0);

  // slice slider
  this->m_SliceNumber = 0;
  wxSlider *sliceSlider = new wxSlider(previewPage, ID_SLICE_NUMBER, 0, 0, 1000, wxDefaultPosition, wxDefaultSize, wxSL_VERTICAL);
  gridSizer->Add(sliceSlider, 0, wxEXPAND, 0);

  // windowing slider
  this->m_WindowingSlider = new albaGUIRangeSlider(previewPage, ID_WINDOWING_SLIDER, wxDefaultPosition, wxSize(-1, 30), wxNO_BORDER);
  this->m_WindowingSlider->EnableCenterWidget(false);
  gridSizer->Add(this->m_WindowingSlider, 0, wxEXPAND, 0);

  // second page: 3D preview
  previewPage = new wxPanel(this->m_PreviewBook);
  this->m_PreviewBook->AddPage(previewPage, "3D");
  wxBoxSizer *tabSizer = new wxBoxSizer(wxVERTICAL);
  previewPage->SetAutoLayout(true);
  previewPage->SetSizer(tabSizer);
  tabSizer->Fit(previewPage);
  tabSizer->SetSizeHints(previewPage);
  // render window
 	m_Window3D = vtkRenderWindow::New();
  this->m_Renderer3D	= vtkRenderer::New();
  m_Window3D->AddRenderer(this->m_Renderer3D);
  this->m_Renderer3D->SetBackground(0.f,0.f,0.f);
  this->m_Rwi3D = albaGUINewRWIBase(previewPage);
	this->m_Rwi3D->SetRenderWindow(m_Window3D);
  m_Window3D->SetInteractor(NULL);
  vtkDEL(m_Window3D);
  albaGUIWindow(this->m_Rwi3D)->Show(true);
	albaGUIWindow(this->m_Rwi3D)->SetSize(0, 0, 350, 350);
  tabSizer->Add(albaGUIWindow(this->m_Rwi3D), 1, wxEXPAND, 0);

  // graph window
 	m_GraphWindow = vtkRenderWindow::New();
  this->m_GraphRenderer = vtkRenderer::New();
  m_GraphWindow->AddRenderer(this->m_GraphRenderer);
  this->m_GraphRenderer->SetBackground(0.f,0.f,0.f);
  this->m_GraphRenderer->LightFollowCameraOff();
  this->m_GraphRenderer->GetActiveCamera()->ParallelProjectionOn();
  this->m_GraphRwi = albaGUINewRWIBase(this);
	this->m_GraphRwi->SetRenderWindow(m_GraphWindow);
  vtkInteractorStyleWidget *wstyle = vtkInteractorStyleWidget::New();
  wstyle->SetDialog(this);
  m_GraphWindow->GetInteractor()->SetInteractorStyle(wstyle);
  wstyle->Delete();
  m_GraphWindow->SetInteractor(NULL);
  vtkDEL(m_GraphWindow);
  albaGUIWindow(this->m_GraphRwi)->Show(true);
	albaGUIWindow(this->m_GraphRwi)->SetSize(0, 0, 350, 180);
  wxStaticBoxSizer *tmpSizer = new wxStaticBoxSizer(new wxStaticBox(this, -1, "Value / Gradient graph"), wxVERTICAL);
  tmpSizer->Add(albaGUIWindow(this->m_GraphRwi), 1, wxEXPAND, 0);
  leftPane->Add(tmpSizer, 1, wxEXPAND, 0);

  // create right pane
  // tf selector
  this->m_WidgetList = new wxListBox(this, ID_TF_WIDGET_LIST, wxDefaultPosition, wxSize(-1, 70));
  tmpSizer = new wxStaticBoxSizer(new wxStaticBox(this, -1, "Widget: "), wxHORIZONTAL);
  rightPaneU->Add(tmpSizer, 0, wxEXPAND | wxALIGN_LEFT, 0);
  wxBoxSizer *addRemoveSizer = new wxBoxSizer(wxVERTICAL);
  tmpSizer->Add(this->m_WidgetList, 1, wxEXPAND, 0);
  tmpSizer->Add(addRemoveSizer, 0, wxALIGN_RIGHT | wxLEFT, 2);

  // add / remove buttons
  albaGUIButton  *b1, *b2;
  b1 = new albaGUIButton(this, ID_TF_ADD,    "add",wxDefaultPosition, wxSize(40, 20));
  b1->SetValidator(albaGUIValidator(this, ID_TF_ADD, b1));
  b2 = new albaGUIButton(this, ID_TF_REMOVE, "remove", wxDefaultPosition, wxSize(40, 20));
  b2->SetValidator(albaGUIValidator(this, ID_TF_REMOVE, b2));
  addRemoveSizer->Add(b1, 0, wxALIGN_TOP | wxALL, 6);
  addRemoveSizer->Add(b2, 0, wxALIGN_BOTTOM | wxALL, 6);

  // name
  rightPaneU->Add(new wxStaticText(this, -1, ""), 0, wxALIGN_CENTER);
  this->m_WidgetName = "";
  wxTextCtrl  *text = new wxTextCtrl(this, ID_TF_NAME, this->m_WidgetName, wxDefaultPosition, wxSize(-1, 20), wxNO_BORDER);
	text->SetValidator(albaGUIValidator(this, ID_TF_NAME, text, &this->m_WidgetName));
  wxBoxSizer *nameSizer = new wxBoxSizer(wxHORIZONTAL);
  nameSizer->Add(new wxStaticText(this, -1, "Name: ", wxDefaultPosition, controlTextSize), 0, wxALIGN_LEFT | wxRIGHT, 5);
  nameSizer->Add(text, 1);
  rightPaneU->Add(nameSizer, 0, wxEXPAND | wxALIGN_LEFT | wxALL, 5);

  // colour
  this->m_WidgetColor.SetRGB(this->m_Widget.Color[0] * 255, this->m_Widget.Color[1] * 255, this->m_Widget.Color[2] * 255);
  wxString bmp_id = "NODE_BLUE";
  albaGUIPicButton *colorOpen = new albaGUIPicButton(this, bmp_id, ID_TF_COLOR);
	wxTextCtrl   *colorBox = new wxTextCtrl  (this, ID_TF_COLOR, "", wxDefaultPosition, wxSize(-1,16), wxTE_READONLY|wxNO_BORDER);
  colorOpen->SetValidator( albaGUIValidator(this, ID_TF_COLOR, colorOpen, &this->m_WidgetColor, colorBox));
  
  wxBoxSizer *colorSizer = new wxBoxSizer(wxHORIZONTAL);
  colorSizer->Add(new wxStaticText(this, -1, "Colour: ", wxDefaultPosition, controlTextSize, wxALIGN_LEFT), 0, wxALIGN_LEFT | wxRIGHT, 5);
  colorSizer->Add(colorBox, 1, /*wxEXPAND |*/ wxALIGN_LEFT, 0);
  colorSizer->Add(colorOpen, 0, wxRIGHT);
  rightPaneU->Add(colorSizer, 0, wxEXPAND | wxALIGN_LEFT | wxALL, 5);

  // Opacity
  wxBoxSizer *opacitySizer = new wxBoxSizer(wxHORIZONTAL);

	text = new wxTextCtrl  (this, ID_TF_OPACITY, ""   , wxDefaultPosition, wxSize(35, 20), 0);
  albaGUIFloatSlider *slider = new albaGUIFloatSlider(this, ID_TF_OPACITY, 0, 0, 1, 40, 20);
  text->SetValidator(albaGUIValidator(this, ID_TF_OPACITY, text, &this->m_Widget.Opacity, slider, 0.f, 1.f));
	albaGUIWindow(slider)->SetValidator(albaGUIValidator(this, ID_TF_OPACITY, slider, &this->m_Widget.Opacity, text));

  opacitySizer->Add(new wxStaticText(this, -1, "Opacity: ", wxDefaultPosition, controlTextSize), 0, wxALIGN_LEFT | wxRIGHT, 5);
  opacitySizer->Add(text, 0, wxALIGN_CENTRE, 0);
  opacitySizer->Add(albaGUIWindow(slider),  1, wxEXPAND | wxLEFT, 5);
  rightPaneU->Add(opacitySizer, 0, wxEXPAND | wxALIGN_LEFT | wxALL, 5);

  // Diffuse
  wxBoxSizer *diffuseSizer = new wxBoxSizer(wxHORIZONTAL);

	text = new wxTextCtrl  (this, ID_TF_DIFFUSE, ""   , wxDefaultPosition, wxSize(35, 20), 0);
  slider = new albaGUIFloatSlider(this, ID_TF_DIFFUSE, 0, 0, 1, 40, 20);
  text->SetValidator(albaGUIValidator(this, ID_TF_DIFFUSE, text, &this->m_Widget.Diffuse, slider, 0.f, 1.f));
	albaGUIWindow(slider)->SetValidator(albaGUIValidator(this, ID_TF_DIFFUSE, slider, &this->m_Widget.Diffuse, text));

  diffuseSizer->Add(new wxStaticText(this, -1, "Diffuse: ", wxDefaultPosition, controlTextSize), 0, wxALIGN_LEFT | wxRIGHT, 5);
  diffuseSizer->Add(text, 0, wxALIGN_CENTRE, 0);
  diffuseSizer->Add(albaGUIWindow(slider),  1, wxEXPAND | wxLEFT, 5);
  rightPaneU->Add(diffuseSizer, 0, wxEXPAND | wxALIGN_LEFT | wxALL, 5);

  // value
  wxStaticBoxSizer *valueSizer = new wxStaticBoxSizer(new wxStaticBox(this, -1, "Value range"), wxVERTICAL);
  this->m_ValueSlider = new albaGUIRangeSlider(this, ID_TF_VALUE, wxDefaultPosition, wxSize(-1, 30), wxNO_BORDER);
  wxBoxSizer *sizer = new wxBoxSizer(wxHORIZONTAL);
  this->m_Widget.Range[0][0] = this->m_Widget.Range[0][1] = this->m_Widget.Range[0][2] = 0;
  int j;
  for (j = 0; j < 3; j++) 
	{
    text = new wxTextCtrl(this, ID_TF_VALUE_0 + j, "", wxDefaultPosition, wxSize(-1, 20), 0);
    text->SetValidator(albaGUIValidator(this, ID_TF_VALUE_0 + j, text, this->m_Widget.Range[0] + (j == 0 ? 0 : (j == 1 ? 2 : 1)), -99999, 99999, 0));
    sizer->Add(text, 1, wxEXPAND | wxALIGN_LEFT | wxLEFT | wxRIGHT, 5);
  }
  valueSizer->Add(this->m_ValueSlider, 0, wxEXPAND | wxALIGN_LEFT | wxTOP | wxBOTTOM, 5);
  valueSizer->Add(sizer, 0, wxEXPAND | wxALIGN_LEFT, 0);
  rightPaneU->Add(valueSizer, 0, wxEXPAND | wxALIGN_LEFT | wxALL, 5);

  wxStaticBoxSizer *gradientSizer = new wxStaticBoxSizer(new wxStaticBox(this, -1, "Gradient range"), wxVERTICAL);
  this->m_GradientSlider = new albaGUIRangeSlider(this, ID_TF_GRADIENT, wxDefaultPosition, wxSize(-1, 30), wxNO_BORDER);
  sizer = new wxBoxSizer(wxHORIZONTAL);
  this->m_Widget.Range[1][0] = this->m_Widget.Range[1][1] = this->m_Widget.Range[1][2] = 0;
  for (j = 0; j < 3; j++) 
	{
    text = new wxTextCtrl(this, ID_TF_GRADIENT_0 + j, "", wxDefaultPosition, wxSize(-1, 20), 0);
    text->SetValidator(albaGUIValidator(this, ID_TF_GRADIENT_0 + j, text, this->m_Widget.Range[1] + (j == 0 ? 0 : (j == 1 ? 2 : 1)), -99999, 99999, 0));
    sizer->Add(text, 1, wxEXPAND | wxALIGN_LEFT | wxLEFT | wxRIGHT, 5);
  }
  gradientSizer->Add(this->m_GradientSlider, 0, wxEXPAND | wxALIGN_LEFT | wxTOP | wxBOTTOM, 5);
  gradientSizer->Add(sizer, 0, wxEXPAND | wxALIGN_LEFT | wxBOTTOM, 8);
  
  sizer = new wxBoxSizer(wxHORIZONTAL);
  sizer->Add(new wxStaticText(this, -1, "interpolation: ", wxDefaultPosition, wxSize(70, 20)), 0, wxALIGN_LEFT | wxLEFT | wxRIGHT, 5);
  wxString interpolationTypeStrings[2] = { wxString("constant"), wxString("linear") };
  wxChoice *interpolationBox = new wxChoice(this, ID_TF_GRADIENT_INTERPOLATION, wxDefaultPosition, wxSize(-1, 20), 2, interpolationTypeStrings);
  interpolationBox->SetSelection(0);
  sizer->Add(interpolationBox, 1, wxEXPAND | wxLEFT | wxRIGHT, 5);
  gradientSizer->Add(sizer, 0, wxEXPAND | wxALIGN_LEFT | wxBOTTOM, 5);

  rightPaneU->Add(gradientSizer, 0, wxEXPAND | wxALIGN_LEFT | wxALL, 5);
  
  // library
//  b1 = new albaGUIButton(this, ID_TF_LOAD, "load", wxDefaultPosition, wxSize(-1, 20));
//  b1->SetValidator(albaGUIValidator(this, ID_TF_LOAD, b1));
//  b2 = new albaGUIButton(this, ID_TF_SAVE, "save",wxDefaultPosition, wxSize(-1, 20));
//  b2->SetValidator(albaGUIValidator(this, ID_TF_SAVE, b2));
//  wxBoxSizer *ioSizer = new wxBoxSizer(wxHORIZONTAL);
//  ioSizer->Add(b1, 0, wxALIGN_CENTER,  0);
//  ioSizer->Add(b2, 0, wxALIGN_CENTER | wxLEFT,  4);
//  rightPaneL->Add(ioSizer, 0, wxALIGN_CENTER_HORIZONTAL | wxBOTTOM, 0);
//  rightPaneL->Add(new wxStaticText(this, -1, "", wxDefaultPosition, wxSize(-1, 20)), wxEXPAND, 0);

  // ok, cancel
  b1 = new albaGUIButton(this, ID_GUI_OK,    "ok", wxDefaultPosition, wxSize(-1, 20));
  b1->SetValidator(albaGUIValidator(this, ID_GUI_OK, b1));
  b2 = new albaGUIButton(this, ID_GUI_CANCEL,    "cancel",wxDefaultPosition, wxSize(-1, 20));
  b2->SetValidator(albaGUIValidator(this, ID_GUI_CANCEL, b2));
  
  wxBoxSizer *applyOkCancelSizer = new wxBoxSizer(wxHORIZONTAL);
  applyOkCancelSizer->Add(b1, 0, wxALIGN_CENTER | wxLEFT,  12);
  applyOkCancelSizer->Add(b2, 0, wxALIGN_CENTER | wxLEFT,  12);
  rightPaneL->Add(applyOkCancelSizer, 0, wxALIGN_BOTTOM | wxALL, 5);

  // status bar
  this->m_StatusBar = new wxStatusBar(this, -1);
  this->m_StatusBar->SetFieldsCount(2);
  this->m_StatusBar->SetMinHeight(18);
  int widths[2] = { 70, -1 };
  this->m_StatusBar->SetStatusWidths(2, widths);
  bottomPane->Add(this->m_StatusBar, 1, wxEXPAND, 0);

  // switch auto-layout
  this->SetAutoLayout( true );
  this->SetSizer(mainSizer);
  mainSizer->Fit(this);
  mainSizer->SetSizeHints(this);

  this->InitializeControls();
  this->Enable(false);
}
//----------------------------------------------------------------------------
void albaGUIDialogTransferFunction2DWX::InitializeControls() 
//----------------------------------------------------------------------------
{
  // get data from widget
  if (this->m_TransferFunction) 
	{
    while (this->m_CurrentWidget >= this->m_TransferFunction->GetNumberOfWidgets())
      this->m_CurrentWidget--;
  }
  else 
	{
    this->m_CurrentWidget = -1;
  }

  if (this->m_CurrentWidget >= 0 && this->m_TransferFunction) 
	{
    this->m_Widget = this->m_TransferFunction->GetWidget(this->m_CurrentWidget);
    this->m_WidgetName = this->m_TransferFunction->GetWidgetName(this->m_CurrentWidget);
    this->m_WidgetColor.SetRGB(this->m_Widget.Color[0] * 255.f, this->m_Widget.Color[1] * 255.f, this->m_Widget.Color[2] * 255.f);
    
    TransferDataToWindow();
    this->m_ValueSlider->SetValue(0, this->m_Widget.Range[0][0]);
    this->m_ValueSlider->SetValue(1, this->m_Widget.Range[0][2]);
    this->m_ValueSlider->SetValue(2, this->m_Widget.Range[0][1]);
    this->m_GradientSlider->SetValue(0, this->m_Widget.Range[1][0]);
    this->m_GradientSlider->SetValue(1, this->m_Widget.Range[1][2]);
    this->m_GradientSlider->SetValue(2, this->m_Widget.Range[1][1]);
    ((wxChoice*)(this->FindWindow(ID_TF_GRADIENT_INTERPOLATION)))->SetSelection(this->m_Widget.GradientInterpolationOrder);
  }
  
  // enable/ disable some controls
  wxWindowList &list = this->GetChildren();
  for (wxWindowListNode *node = list.GetFirst(); node != NULL; node = node->GetNext() ) 
	{
    wxWindow *win = (wxWindow *)node->GetData();
    switch (win->GetId()) 
		{
      case ID_TF_COLOR:
      case ID_TF_OPACITY:
      case ID_TF_DIFFUSE:
      case ID_TF_VALUE:
      case ID_TF_VALUE_0:
      case ID_TF_VALUE_1:
      case ID_TF_VALUE_2:
      case ID_TF_GRADIENT:
      case ID_TF_GRADIENT_INTERPOLATION:
      case ID_TF_GRADIENT_0:
      case ID_TF_GRADIENT_1:
      case ID_TF_GRADIENT_2:
      case ID_TF_REMOVE:
        win->Enable(this->m_CurrentWidget >= 0);
      break;
      case ID_TF_SAVE:
        win->Enable(this->m_TransferFunction != NULL && this->m_TransferFunction->GetNumberOfWidgets() > 0);
      break;
      case ID_TF_LOAD:
      case ID_WINDOWING_SLIDER:
        win->Enable(this->m_DataReady && this->m_TransferFunction != NULL);
      break;
      case ID_TF_ADD:
        win->Enable(this->m_DataReady && this->m_TransferFunction != NULL && this->m_TransferFunction->GetNumberOfWidgets() < 12);
      default:
      break;
    }
  }
  if (this->m_SlicePipeStatus >= PipeReady)
    this->m_SliceFilter->SetWidgetIndex(this->m_CurrentWidget);
}
//----------------------------------------------------------------------------
void albaGUIDialogTransferFunction2DWX::SetWidget(const tfWidget &widget) 
//----------------------------------------------------------------------------
{
  this->m_Widget = widget;
  if (this->m_CurrentWidget >= 0 && this->m_TransferFunction) 
	{
    this->m_TransferFunction->SetWidget(this->m_CurrentWidget, widget);
    this->InitializeControls();
    this->UpdatePreview();
  }
}
//----------------------------------------------------------------------------
void albaGUIDialogTransferFunction2DWX::CreateWidgetList() 
//----------------------------------------------------------------------------
{
  if (this->m_TransferFunction == NULL)
    return;
  this->m_WidgetList->Clear();
  for (int i = 0; i < this->m_TransferFunction->GetNumberOfWidgets(); i++) 
	{
    char buffer[sizeof(this->m_Widget.Name) + 10];
    sprintf(buffer, "%d: %s", i, this->m_TransferFunction->GetWidgetName(i));
    this->m_WidgetList->Append(buffer);
  }

  while (this->m_CurrentWidget >= this->m_TransferFunction->GetNumberOfWidgets())
    this->m_CurrentWidget--;
  if (this->m_CurrentWidget >= 0)
    this->m_WidgetList->SetSelection(this->m_CurrentWidget);

  this->UpdateWidgets();
}
//----------------------------------------------------------------------------
void albaGUIDialogTransferFunction2DWX::SetControlsRange() 
//----------------------------------------------------------------------------
{
  assert(this->m_DataReady);
  
  if (this->m_TransferFunction == NULL || this->m_TransferFunction->GetNumberOfWidgets() == 0) 
	{
    this->m_Widget.Range[0][0] = this->m_DataRange[0];
    this->m_Widget.Range[0][1] = this->m_DataRange[1];
    this->m_Widget.Range[0][2] = 0.5f * (this->m_DataRange[0] + this->m_DataRange[1]);
    this->m_Widget.Range[1][0] = this->m_GradientRange[0];
    this->m_Widget.Range[1][1] = this->m_GradientRange[1];
    this->m_Widget.Range[1][2] = 0.5f * (this->m_GradientRange[0] + this->m_GradientRange[1]);
    this->m_ValueSlider->SetValue(0, this->m_Widget.Range[0][0]);
    this->m_ValueSlider->SetValue(1, this->m_Widget.Range[0][2]);
    this->m_ValueSlider->SetValue(2, this->m_Widget.Range[0][1]);
    this->m_GradientSlider->SetValue(0, this->m_Widget.Range[1][0]);
    this->m_GradientSlider->SetValue(1, this->m_Widget.Range[1][2]);
    this->m_GradientSlider->SetValue(2, this->m_Widget.Range[1][1]);
  }

  const double dx = 0.05 * (this->m_DataRange[1] - this->m_DataRange[0]);
  const double dy = 0.05 * (this->m_GradientRange[1] - this->m_GradientRange[0]);
  this->m_ValueSlider->SetRange(this->m_DataRange[0] - dx, this->m_DataRange[1] + dx);
  this->m_GradientSlider->SetRange(this->m_GradientRange[0] - dy, this->m_GradientRange[1] + dy);
  this->m_WindowingSlider->SetValue(0, this->m_SliceLevel - 0.5 * this->m_SliceWinowing);
  this->m_WindowingSlider->SetValue(1, this->m_SliceLevel);
  this->m_WindowingSlider->SetValue(2, this->m_SliceLevel + 0.5 * this->m_SliceWinowing);
  this->m_WindowingSlider->SetRange(this->m_DataRange[0] - dx, this->m_DataRange[1] + dx);

  wxSlider *slider = (wxSlider*)this->FindWindow(ID_SLICE_NUMBER);
  int extent[6];
	vtkRectilinearGrid *rg=vtkRectilinearGrid::SafeDownCast(this->m_Vme->GetOutput()->GetVTKData());
	vtkImageData *id=vtkImageData::SafeDownCast(this->m_Vme->GetOutput()->GetVTKData());

	if(rg)		
		rg->GetExtent(extent);
	else if(id)
		id->GetExtent(extent);
	
  slider->SetRange(0, extent[5] - extent[4]);
}

static const int WidgetTextureResolution = 256;

//----------------------------------------------------------------------------
void albaGUIDialogTransferFunction2DWX::UpdateWidgets() 
//----------------------------------------------------------------------------
{
  if (this->m_TransferFunction == NULL || !this->m_DataReady)
    return;
  
  // create widgets
  if (this->m_WidgetActor == NULL) 
	{
    this->m_WidgetActor = vtkWidgetActor::New();
    this->m_WidgetActor->SetTransferFunction(this->m_TransferFunction);
    
    const double dx = 0.05f * (this->m_DataRange[1] - this->m_DataRange[0]);
    const double dy = 0.05f * (this->m_GradientRange[1] - this->m_GradientRange[0]);
    this->m_WidgetActor->SetViewportRange(this->m_DataRange[0] - dx, this->m_DataRange[1] + dx, this->m_GradientRange[0] - dy, this->m_GradientRange[1] + dy);
    this->m_GraphRenderer->AddActor(this->m_WidgetActor);
  }

  this->m_WidgetActor->SetSelection(this->m_CurrentWidget);
}
//----------------------------------------------------------------------------
VTK_THREAD_RETURN_TYPE albaGUIDialogTransferFunction2DWX::CreatePipe(void *argDialog) 
//----------------------------------------------------------------------------
{
  albaGUIDialogTransferFunction2DWX *dialog = (albaGUIDialogTransferFunction2DWX*)(((ThreadInfoStruct *)argDialog)->UserData);

  dialog->m_CriticalSection.lock();

  // 3d pipe
  dialog->m_Volume3D = vtkVolume::New();
  dialog->m_Volume3D->SetProperty(dialog->m_VolumeProperty);
  dialog->m_Mapper3D = vtkSmartVolumeMapper::New();

  vtkImageCast *chardata = vtkImageCast::New();
  chardata->SetOutputScalarTypeToShort();
  vtkDataSet *data = dialog->m_Vme->GetOutput()->GetVTKData();

  // convert rect. data to image data
  vtkImageData *imageData = vtkImageData::SafeDownCast(data);
  vtkRectilinearGrid *gridData = vtkRectilinearGrid::SafeDownCast(data);

  // convert grid data to image data
  if (gridData && gridData->GetPointData() && gridData->GetPointData()->GetArray(0) &&
      gridData->GetXCoordinates()->GetNumberOfTuples() > 1 &&
      gridData->GetYCoordinates()->GetNumberOfTuples() > 1 &&
      gridData->GetZCoordinates()->GetNumberOfTuples() > 1) 
	{
    imageData = vtkImageData::New();
    imageData->ShallowCopy(gridData);
    imageData->SetDimensions(gridData->GetDimensions());
    double offset[3], spacing[3];
    offset[0] = gridData->GetXCoordinates()->GetTuple(0)[0];
    offset[1] = gridData->GetYCoordinates()->GetTuple(0)[0];
    offset[2] = gridData->GetZCoordinates()->GetTuple(0)[0];
    spacing[0] = gridData->GetXCoordinates()->GetTuple(1)[0] - offset[0];
    spacing[1] = gridData->GetYCoordinates()->GetTuple(1)[0] - offset[1];;
    spacing[2] = gridData->GetZCoordinates()->GetTuple(1)[0] - offset[2];;
    imageData->SetOrigin(offset);
    imageData->SetSpacing(spacing);
    // set type
    vtkDataArray *data = gridData->GetPointData()->GetArray(0);
    if (data->IsA("vtkUnsignedShortArray"))
      imageData->AllocateScalars(VTK_UNSIGNED_SHORT,gridData->GetPointData()->GetNumberOfComponents());
    else if (data->IsA("vtkShortArray"))
      imageData->AllocateScalars(VTK_SHORT,gridData->GetPointData()->GetNumberOfComponents());
    else if (data->IsA("vtkCharArray"))
      imageData->AllocateScalars(VTK_CHAR,gridData->GetPointData()->GetNumberOfComponents());
    else if (data->IsA("vtkSignedCharArray"))
      imageData->AllocateScalars(VTK_SIGNED_CHAR,gridData->GetPointData()->GetNumberOfComponents());
    else if (data->IsA("vtkUnsignedCharArray"))
      imageData->AllocateScalars(VTK_UNSIGNED_CHAR,gridData->GetPointData()->GetNumberOfComponents());
    else if (data->IsA("vtkFloatArray"))
      imageData->AllocateScalars(VTK_FLOAT,gridData->GetPointData()->GetNumberOfComponents());
    else if (data->IsA("vtkDoubleArray"))
      imageData->AllocateScalars(VTK_DOUBLE,gridData->GetPointData()->GetNumberOfComponents());
    else 
		{
      imageData->Delete();
      imageData = NULL;
    }
  }

  vtkDataArray *scalars = data->GetPointData()->GetScalars();
  if(scalars->GetDataType() != VTK_UNSIGNED_SHORT || 
    scalars->GetDataType() != VTK_SHORT ||
    scalars->GetDataType() != VTK_CHAR ||
    scalars->GetDataType() != VTK_UNSIGNED_CHAR)
  {
    chardata->SetInputData(imageData);
    chardata->Update();
    dialog->m_Mapper3D->SetInputConnection(chardata->GetOutputPort());
  }
  else
  {
    dialog->m_Mapper3D->SetInputData((vtkDataSet *)data);
  }
  dialog->m_Mapper3D->Update();
  dialog->m_Volume3D->SetMapper(dialog->m_Mapper3D);
  dialog->m_Renderer3D->GetActiveCamera()->ParallelProjectionOff();
  dialog->m_Renderer3D->GetActiveCamera()->SetPosition(0., 0., 0.);
  dialog->m_Renderer3D->GetActiveCamera()->SetFocalPoint(0., 0., 1.);
  dialog->m_Renderer3D->ResetCamera(dialog->m_Mapper3D->GetBounds());
  double *range = data->GetScalarRange();
  dialog->m_DataRange[0] = range[0];
  dialog->m_DataRange[1] = range[1];

	// Compute gradient magnitude of the input volume
	vtkSmartPointer<vtkImageGradientMagnitude> gradientFilter =
		vtkSmartPointer<vtkImageGradientMagnitude>::New();
	gradientFilter->SetInputData(data);
	gradientFilter->Update();
	// Get the output (gradient magnitudes)
	vtkImageData* gradientImage = gradientFilter->GetOutput();
  // Get the scalar range (min, max of gradient magnitudes)
	double *grandientRange=gradientImage->GetScalarRange();

  dialog->m_GradientRange[0] = 0.f;
  dialog->m_GradientRange[1] = grandientRange[1];
  dialog->m_DataReady = true;
  dialog->m_PipeStatus3D = PipeReady;

  // create slice preview
  dialog->m_SliceActor = vtkActor2D::New();
  dialog->m_SliceActor->PickableOff();

  // filter
  dialog->m_SliceFilter = vtkALBAImageMapToWidgetColors::New();
  dialog->m_SliceFilter->SetInputData(imageData);
  if (gridData && imageData)
    imageData->Delete();
  dialog->m_SliceWinowing = dialog->m_DataRange[1] - dialog->m_DataRange[0];
  dialog->m_SliceFilter->SetWindow(dialog->m_SliceWinowing);
  dialog->m_SliceLevel = 0.5f * (dialog->m_DataRange[1] + dialog->m_DataRange[0]);
  dialog->m_SliceFilter->SetLevel(dialog->m_SliceLevel);
  dialog->m_SliceFilter->SetTransferFunction(dialog->m_TransferFunction);
  dialog->m_SliceFilter->SetWidgetIndex(0);

  // resample image
  dialog->m_SliceResampler = vtkImageResample::New();
  dialog->m_SliceResampler->SetNumberOfThreads(1);
  dialog->m_SliceResampler->SetInputConnection(dialog->m_SliceFilter->GetOutputPort());
  dialog->m_SliceResampler->InterpolateOn();

  // mapper
  dialog->m_SliceMapper = vtkImageMapper::New();
  dialog->m_SliceMapper->SetInputConnection(dialog->m_SliceResampler->GetOutputPort());
  dialog->m_SliceMapper->SetColorWindow(255.f);
  dialog->m_SliceMapper->SetColorLevel(127.5f);
  dialog->m_SliceActor->SetMapper(dialog->m_SliceMapper);

  dialog->CreateWidgetList();
  dialog->SetControlsRange();
  dialog->InitializeControls();
  dialog->SetCursor(*wxSTANDARD_CURSOR);
  dialog->Enable();
  dialog->m_SlicePipeStatus = PipeReady;

  dialog->m_CriticalSection.unlock();
  
  return VTK_THREAD_RETURN_VALUE;
}
//----------------------------------------------------------------------------
void albaGUIDialogTransferFunction2DWX::OnEvent(albaEventBase *alba_event) 
//----------------------------------------------------------------------------
{
  if (this->m_SlicePipeStatus < PipeReady)
    return;

  static wxString wildcard = "txt file (*.txt)|*.txt|all files (*.*)|*.*";

  double framerate = 0;
  switch(alba_event->GetId()) 
	{
    case ID_GUI_OK:
      this->m_Material->m_VolumeProperty2->DeepCopy(this->m_VolumeProperty);
// 			this->m_Material->StoreToVme();
			SaveTransferFunction();
      this->EndModal(wxID_OK); 
    break;
    case ID_GUI_CANCEL:
      this->EndModal(wxID_CANCEL); 
    break;
    case ID_TF_SAVE:
/*      if (this->m_TransferFunction->GetNumberOfWidgets() > 0) 
			{
				if(m_Vme->GetTagArray()->FindTag("VOLUME_TRANSFER_FUNCTION") != -1)
					m_Vme->GetTagArray()->DeleteTag("VOLUME_TRANSFER_FUNCTION");
        albaTagItem tfTAG;
				tfTAG.SetName("VOLUME_TRANSFER_FUNCTION");
				tfTAG.SetValue(this->m_TransferFunction->SaveToString());
				m_Vme->GetTagArray()->AddTag(tfTAG);
      }*/
    break;
    case ID_TF_LOAD:
/*      if(m_Vme->GetTagArray()->FindTag("VOLUME_TRANSFER_FUNCTION") == -1)
			{
				wxMessageBox("No volume transfer function stored into this volume data!!","Warning");
				return;
			}
      {
			wxString string =	m_Vme->GetTagArray()->GetTag("VOLUME_TRANSFER_FUNCTION")->GetValue();
      vtkALBATransferFunction2D *newf = vtkALBATransferFunction2D::New();
			newf->DeepCopy(this->m_TransferFunction);
			if (newf->LoadFromString(string.ToAscii()))
				this->m_TransferFunction->DeepCopy(newf);
			newf->Delete();
			}

      this->m_CurrentWidget = 0;
      this->CreateWidgetList();
      this->InitializeControls();
      this->UpdatePreview();*/
    break;
    case ID_SLICE_NUMBER:
      if (this->m_SliceMapper != NULL) 
			{
        wxSlider *slider = (wxSlider*)this->FindWindow(ID_SLICE_NUMBER);
        this->m_SliceNumber = clip(slider->GetValue(), 0, this->m_SliceMapper->GetWholeZMax() - 1);
        this->m_SliceMapper->SetZSlice(this->m_SliceNumber);
        this->UpdatePreview();
      }
    break;
    case ID_TF_WIDGET_LIST: // change selection
      if (this->m_WidgetList->GetSelection() < 0 && this->m_WidgetList->GetCount() > 0)
        this->m_WidgetList->SetSelection(0);
      this->m_CurrentWidget = this->m_WidgetList->GetSelection();
      this->InitializeControls();
      this->UpdatePreview();
    break;
    case ID_TF_NAME:
      if (this->m_CurrentWidget >= 0 && this->m_CurrentWidget < this->m_TransferFunction->GetNumberOfWidgets())
        this->m_TransferFunction->SetWidgetName(this->m_CurrentWidget, this->m_WidgetName);
      this->CreateWidgetList();
      strncpy(this->m_Widget.Name, this->m_WidgetName, sizeof(this->m_Widget.Name) - 1);
    break;
    case ID_TF_COLOR:
      if (this->m_CurrentWidget >= 0 && this->m_CurrentWidget < this->m_TransferFunction->GetNumberOfWidgets()) 
			{
        this->m_Widget.Color[0] = this->m_WidgetColor.GetRed() / 255.f;
        this->m_Widget.Color[1] = this->m_WidgetColor.GetGreen() / 255.f;
        this->m_Widget.Color[2] = this->m_WidgetColor.GetBlue() / 255.f;
        this->m_TransferFunction->SetWidgetColor(this->m_CurrentWidget, this->m_Widget.Color);
        this->UpdatePreview();
      }
    break;
    case ID_TF_OPACITY:
      if (this->m_CurrentWidget >= 0 && this->m_CurrentWidget < this->m_TransferFunction->GetNumberOfWidgets() &&
          this->m_TransferFunction->SetWidgetOpacity(this->m_CurrentWidget, this->m_Widget.Opacity)) 
			{
        this->UpdatePreview();
      }
    break;
    case ID_TF_DIFFUSE:
      if (this->m_CurrentWidget >= 0 && this->m_CurrentWidget < this->m_TransferFunction->GetNumberOfWidgets() &&
          this->m_TransferFunction->SetWidgetDiffuse(this->m_CurrentWidget, this->m_Widget.Diffuse)) 
			{
        if (this->m_PreviewBook->GetSelection() == 1)
          this->UpdatePreview();
      }
      else 
			{
        this->InitializeControls();
      }
    break;
    case ID_TF_VALUE:
    case ID_TF_VALUE_0:
    case ID_TF_VALUE_1:
    case ID_TF_VALUE_2:
      if (alba_event->GetId() == ID_TF_VALUE) 
			{
        this->m_Widget.Range[0][0] = this->m_ValueSlider->GetValue(0);
        this->m_Widget.Range[0][1] = this->m_ValueSlider->GetValue(2);
        this->m_Widget.Range[0][2] = this->m_ValueSlider->GetValue(1);
        if (this->m_PreviewBook->GetSelection() == 1 && this->m_ValueSlider->IsDragging()) 
				{
          framerate = this->m_Renderer3D->GetRenderWindow()->GetDesiredUpdateRate();
          this->m_Renderer3D->GetRenderWindow()->SetDesiredUpdateRate(15.f);
        }
      }
      if (this->m_CurrentWidget >= 0 && this->m_CurrentWidget < this->m_TransferFunction->GetNumberOfWidgets() &&
          this->m_TransferFunction->SetWidgetValueRange(this->m_CurrentWidget, this->m_Widget.Range[0])) 
			{
        this->UpdatePreview();
      }
      if (framerate != 0)
        this->m_Renderer3D->GetRenderWindow()->SetDesiredUpdateRate(framerate);
      this->InitializeControls();
    break;
    case ID_TF_GRADIENT:
    case ID_TF_GRADIENT_0:
    case ID_TF_GRADIENT_1:
    case ID_TF_GRADIENT_2:
      if (alba_event->GetId() == ID_TF_GRADIENT) 
			{
        this->m_Widget.Range[1][0] = this->m_GradientSlider->GetValue(0);
        this->m_Widget.Range[1][1] = this->m_GradientSlider->GetValue(2);
        this->m_Widget.Range[1][2] = this->m_GradientSlider->GetValue(1);
      }
      if (this->m_CurrentWidget >= 0 && this->m_CurrentWidget < this->m_TransferFunction->GetNumberOfWidgets() &&
          this->m_TransferFunction->SetWidgetGradientRange(this->m_CurrentWidget, this->m_Widget.Range[1])) 
			{
        this->UpdatePreview();
      }
      this->InitializeControls();
    break;
    case ID_TF_GRADIENT_INTERPOLATION:
      if (this->m_CurrentWidget >= 0 && this->m_CurrentWidget < this->m_TransferFunction->GetNumberOfWidgets() &&
          this->m_TransferFunction->SetWidgetGradientInterpolation(this->m_CurrentWidget, ((wxChoice*)(this->FindWindow(ID_TF_GRADIENT_INTERPOLATION)))->GetSelection())) 
			{
        this->UpdatePreview();  
      }
      this->InitializeControls();
    break;
    case ID_TF_ADD:
      if (this->m_TransferFunction->AddWidget(this->m_Widget) >= 0) 
			{
        this->m_CurrentWidget = this->m_TransferFunction->GetNumberOfWidgets() - 1;
        this->CreateWidgetList();
        this->InitializeControls();
        this->UpdatePreview();
      }
    break;
    case ID_TF_REMOVE:
      if (this->m_CurrentWidget >= 0 && this->m_CurrentWidget < this->m_TransferFunction->GetNumberOfWidgets()) 
			{
        this->m_TransferFunction->RemoveWidget(this->m_CurrentWidget);
        this->m_CurrentWidget--;
        this->CreateWidgetList();
        this->InitializeControls();
        this->UpdatePreview();
      }
    break;
    case ID_WINDOWING_SLIDER:
      this->m_SliceLevel  = 0.5f * (this->m_WindowingSlider->GetValue(2) + this->m_WindowingSlider->GetValue(0));
      this->m_SliceWinowing = this->m_WindowingSlider->GetValue(2) - this->m_SliceLevel;
      if (this->m_SliceFilter) 
			{
        this->m_SliceFilter->SetWindow(this->m_SliceWinowing + 0.1f);
        this->m_SliceFilter->SetLevel(this->m_SliceLevel);
        this->UpdatePreview();
      }
    break;
  }
}
//----------------------------------------------------------------------------
void albaGUIDialogTransferFunction2DWX::OnIdle(wxIdleEvent& event) 
//----------------------------------------------------------------------------
{
  if (this->m_SlicePipeStatus == PipeReady) 
	{
    this->m_SlicePipeStatus = PipePlugged;
    this->ResizePreviewWindow();
    //this->m_WaitActor->VisibilityOff();
    m_SliceRenderer->RemoveActor(this->m_WaitActor);
    this->m_SliceRenderer->AddActor(this->m_SliceActor);
    this->UpdatePreview();
  }
  if (this->m_PipeStatus3D == PipeReady) 
	{
    this->m_PipeStatus3D = PipePlugged;
    this->m_Renderer3D->AddVolume(this->m_Volume3D);
    this->UpdatePreview();
  }
}
//----------------------------------------------------------------------------
void albaGUIDialogTransferFunction2DWX::UpdatePreview() 
//----------------------------------------------------------------------------
{
  if (!this->m_Vme)
    return;

  const int page = this->m_PreviewBook->GetSelection();
  if (page == 0 && this->m_SlicePipeStatus == PipePlugged && this->m_SliceRenderer)
    this->m_SliceRenderer->GetRenderWindow()->Render();
  else if (page == 1  && this->m_PipeStatus3D == PipePlugged)
    this->m_Renderer3D->GetRenderWindow()->Render();
  this->UpdateWidgets();
  this->m_GraphRenderer->GetRenderWindow()->Render();
}
//----------------------------------------------------------------------------
void albaGUIDialogTransferFunction2DWX::ResizePreviewWindow() 
//----------------------------------------------------------------------------
{
  if (this->m_Vme && this->m_SlicePipeStatus >= PipeReady) 
	{
    int extent[6];
		vtkRectilinearGrid *rg=vtkRectilinearGrid::SafeDownCast(this->m_Vme->GetOutput()->GetVTKData());
		vtkImageData *id=vtkImageData::SafeDownCast(this->m_Vme->GetOutput()->GetVTKData());

		if(rg)		
			rg->GetExtent(extent);
		else if(id)
			id->GetExtent(extent);
		
		double zoom = MIN(albaGUIWindow(m_SliceRwi)->GetClientSize().x / double(extent[1] - extent[0]), albaGUIWindow(m_SliceRwi)->GetClientSize().y / double(extent[3] - extent[2]));
    this->m_SliceResampler->SetAxisMagnificationFactor(0, zoom);
    this->m_SliceResampler->SetAxisMagnificationFactor(1, zoom);

    vtkCoordinate *viewportCenter = vtkCoordinate::New();
    viewportCenter->SetCoordinateSystemToNormalizedViewport();
    viewportCenter->SetValue(0.5, 0.5);
    vtkCoordinate *c  = this->m_SliceActor->GetPositionCoordinate();
    c->SetReferenceCoordinate(viewportCenter);
    c->SetCoordinateSystemToDisplay();
    c->SetValue(-0.5f * (extent[1] - extent[0]) * zoom, -0.5f * (extent[3] - extent[2]) * zoom);
    viewportCenter->Delete();
  }
}
//----------------------------------------------------------------------------
void albaGUIDialogTransferFunction2DWX::LoadTransferFunction()
//----------------------------------------------------------------------------
{
	wxString string =	m_Vme->GetTagArray()->GetTag("VOLUME_TRANSFER_FUNCTION")->GetValue();
  vtkALBATransferFunction2D *newf = vtkALBATransferFunction2D::New();
	newf->DeepCopy(this->m_TransferFunction);
	if (newf->LoadFromString(string.ToAscii()))
		this->m_TransferFunction->DeepCopy(newf);
	newf->Delete();

  this->m_CurrentWidget = 0;
}
//----------------------------------------------------------------------------
void albaGUIDialogTransferFunction2DWX::SaveTransferFunction()
//----------------------------------------------------------------------------
{
	if (this->m_TransferFunction->GetNumberOfWidgets() > 0) 
	{
		if(m_Vme->GetTagArray()->IsTagPresent("VOLUME_TRANSFER_FUNCTION"))
			m_Vme->GetTagArray()->DeleteTag("VOLUME_TRANSFER_FUNCTION");
    albaTagItem tfTAG;
		tfTAG.SetName("VOLUME_TRANSFER_FUNCTION");
		tfTAG.SetValue(this->m_TransferFunction->SaveToString());
		m_Vme->GetTagArray()->SetTag(tfTAG);
  }
}

//----------------------------------------------------------------------------
// Interactors of the dialog
///////////////////////////////////////////////////////////////////////////////
//------------------------------------------------------------------------
void vtkInteractorStylePreviewImage::OnLeftButtonDown()
//------------------------------------------------------------------------
{
  if (m_Dialog->m_SlicePipeStatus != albaGUIDialogTransferFunction2DWX::PipePlugged)
    return;

  int x = this->Interactor->GetEventPosition()[0];
  int y = this->Interactor->GetEventPosition()[1];

  double value = 0, gradientNorm = 0;
  if (!this->FindValueAndGradient(this->Interactor->GetEventPosition()[0], this->Interactor->GetEventPosition()[1], value, gradientNorm))
    return; // image was not picked

  this->m_ActiveButton[0] = true; 
  this->m_StartPosition[0][0] = x; 
  this->m_StartPosition[0][1] = y; 
  
  // position widgets
  this->m_Widget = this->m_Dialog->m_Widget;
  double range = (m_Dialog->m_DataRange[1] - m_Dialog->m_DataRange[0]) * 0.04f;
  this->m_Widget.Range[0][0] = value - range;
  this->m_Widget.Range[0][1] = value + range;
  this->m_Widget.Range[0][2] = value;
  range = (m_Dialog->m_GradientRange[1] - m_Dialog->m_GradientRange[0]) * 0.04f;
  this->m_Widget.Range[1][0] = gradientNorm - range;
  this->m_Widget.Range[1][1] = gradientNorm + range;
  this->m_Widget.Range[1][2] = gradientNorm;
  this->m_Dialog->SetWidget(this->m_Widget);
}

//------------------------------------------------------------------------
void vtkInteractorStylePreviewImage::OnMiddleButtonDown()
//------------------------------------------------------------------------
{
  if (m_Dialog->m_SlicePipeStatus != albaGUIDialogTransferFunction2DWX::PipePlugged)
    return;

  int x = this->Interactor->GetEventPosition()[0];
  int y = this->Interactor->GetEventPosition()[1];

  this->m_ActiveButton[1] = true; 
  this->m_StartPosition[1][0] = x; 
  this->m_StartPosition[1][1] = y; 
}

//------------------------------------------------------------------------
void vtkInteractorStylePreviewImage::OnRightButtonDown()  
//------------------------------------------------------------------------
{
  if (m_Dialog->m_SlicePipeStatus != albaGUIDialogTransferFunction2DWX::PipePlugged)
    return;

  int x = this->Interactor->GetEventPosition()[0];
  int y = this->Interactor->GetEventPosition()[1];

  this->m_ActiveButton[2] = true; 
  this->m_StartPosition[2][0] = x; 
  this->m_StartPosition[2][1] = y; 
}

//------------------------------------------------------------------------
void vtkInteractorStylePreviewImage::OnMouseMove()
//------------------------------------------------------------------------
{
  if (m_Dialog->m_SlicePipeStatus != albaGUIDialogTransferFunction2DWX::PipePlugged)
    return;

  int x = this->Interactor->GetEventPosition()[0], y = this->Interactor->GetEventPosition()[1];

  // print current value and gradient
  double value = 0, gradientNorm = 0;
  if (this->FindValueAndGradient(x, y, value, gradientNorm)) 
  {
    wxString label;
    label.Printf("%.0f %.0f", value, gradientNorm);
    m_Dialog->m_StatusBar->SetStatusText(label, 0);

    m_Dialog->m_WidgetActor->SetCurrentPosition(value, gradientNorm);
    m_Dialog->m_GraphRenderer->GetRenderWindow()->Render();
  }
  else 
  {
    m_Dialog->m_StatusBar->SetStatusText("", 0);
  }

  // handle dragging 
  if (this->m_ActiveButton[0]) 
  {
    double drange = (m_Dialog->m_DataRange[1] - m_Dialog->m_DataRange[0]);
    double grange = (m_Dialog->m_GradientRange[1] - m_Dialog->m_GradientRange[0]);

    double dx = 0.5f * drange * double(x - this->m_StartPosition[0][0]) / m_Dialog->m_SliceRenderer->GetSize()[0];
    double dy = 0.5f * grange * double(y - this->m_StartPosition[0][1]) / m_Dialog->m_SliceRenderer->GetSize()[1];

    // modify range
    tfWidget widget = this->m_Dialog->m_Widget;
    widget.Range[0][0] = clip(this->m_Widget.Range[0][0] - dx, m_Dialog->m_DataRange[0] - (double)0.04 * drange, this->m_Widget.Range[0][2]);
    widget.Range[0][1] = clip(this->m_Widget.Range[0][1] + dx, this->m_Widget.Range[0][2], m_Dialog->m_DataRange[1] + (double)0.04 * drange);
    
    widget.Range[1][0] = clip(this->m_Widget.Range[1][0] - dy, m_Dialog->m_GradientRange[0] - (double)0.04 * grange, this->m_Widget.Range[1][2]);
    widget.Range[1][1] = clip(this->m_Widget.Range[1][1] + dy, this->m_Widget.Range[1][2], m_Dialog->m_GradientRange[1] + (double)0.04 * grange);
    this->m_Dialog->SetWidget(widget);
  }
}

//------------------------------------------------------------------------
bool vtkInteractorStylePreviewImage::FindValueAndGradient(int x, int y, double &value, double &gradientNorm) 
//------------------------------------------------------------------------
{
  const int *actorCoordinates = m_Dialog->m_SliceActor->GetActualPositionCoordinate()->GetComputedDisplayValue(this->m_Dialog->m_SliceRenderer);
  const int *imageSize = m_Dialog->m_SliceMapper->GetInput()->GetDimensions();
  x -= actorCoordinates[0];
  y -= actorCoordinates[1];
  if (x >= 0 && y >= 0 && x < imageSize[0] && y < imageSize[1]) 
  {
    vtkImageData *data = vtkImageData::SafeDownCast(m_Dialog->m_SliceFilter->GetInput());
    const int *origImageSize = data->GetDimensions();
    x = int(double(x) / imageSize[0] * origImageSize[0] + 0.5f);
    y = int(double(y) / imageSize[1] * origImageSize[1] + 0.5f);
    int z = m_Dialog->m_SliceMapper->GetZSlice();
    value = data->GetScalarComponentAsDouble(x, y, z, 0);
    double gradient[3];
    data->GetPointGradient(x, y, z, data->GetPointData()->GetScalars(), gradient);
    gradientNorm =  sqrt(gradient[0] * gradient[0] + gradient[1] * gradient[1] + gradient[2] * gradient[2]);
    return true;
  }
  else 
  {
    return false;
  }
}

//------------------------------------------------------------------------
void vtkInteractorStyleWidget::OnMouseMove() 
//------------------------------------------------------------------------
{
  if (this->m_Dialog->m_SlicePipeStatus != albaGUIDialogTransferFunction2DWX::PipePlugged)
    return;

  int x = this->Interactor->GetEventPosition()[0], y = this->Interactor->GetEventPosition()[1];
  
  // no dragging
  if (!this->m_ActiveButton[0] && !this->m_ActiveButton[1] && !this->m_ActiveButton[2]) 
  {
    int widgetIndex, pointIndex;
    widgetIndex = this->m_Dialog->m_WidgetActor->Pick(this->m_Dialog->m_GraphRenderer, x, y, pointIndex);
    m_Dialog->m_StatusBar->SetStatusText(widgetIndex >= 0 ? "Click to select the widget" : "", 1);
    this->m_Dialog->m_WidgetActor->HighlightPoint(widgetIndex, pointIndex);
    m_Dialog->m_GraphRenderer->GetRenderWindow()->Render();
  }
  else if (this->m_ActiveButton[0]) 
  { // dragging
    const double sx = this->m_Dialog->m_GraphRenderer->GetSize()[0], sy = this->m_Dialog->m_GraphRenderer->GetSize()[1];
    const double *viewportRange = this->m_Dialog->m_WidgetActor->GetViewportRange();

    double drange[3], grange[3];
    memcpy(drange, this->m_Widget.Range[0], sizeof(drange));
    memcpy(grange, this->m_Widget.Range[1], sizeof(grange));

    if (this->m_SelectedPoint != -1) 
    {
      const double fx = x / sx * (viewportRange[1] - viewportRange[0]) + viewportRange[0];
      const double fy = y / sy * (viewportRange[3] - viewportRange[2]) + viewportRange[2];
      
      if (this->m_SelectedPoint == 0) 
      {
        drange[0] = clip(fx, viewportRange[0], drange[2]);
        m_Dialog->m_TransferFunction->SetWidgetValueRange(m_Dialog->m_CurrentWidget, drange);
        grange[1] = clip(fy, grange[2], viewportRange[3]);
        m_Dialog->m_TransferFunction->SetWidgetGradientRange(m_Dialog->m_CurrentWidget, grange);
      }
      else if (this->m_SelectedPoint == 1) 
      {
        drange[1] = clip(fx, drange[2], viewportRange[1]);
        m_Dialog->m_TransferFunction->SetWidgetValueRange(m_Dialog->m_CurrentWidget, drange);
        grange[1] = clip(fy, grange[2], viewportRange[3]);
        m_Dialog->m_TransferFunction->SetWidgetGradientRange(m_Dialog->m_CurrentWidget, grange);
      }
      else if (this->m_SelectedPoint == 2) 
      {
        double ratio = clip((fx - drange[2]) / (drange[1] - drange[2]), (double)0.f, (double)1.f);
        m_Dialog->m_TransferFunction->SetWidgetValueRatio(m_Dialog->m_CurrentWidget, ratio);
        grange[0] = clip(fy, (double)0.0, grange[2]);
        m_Dialog->m_TransferFunction->SetWidgetGradientRange(m_Dialog->m_CurrentWidget, grange);
      }
      else if (this->m_SelectedPoint == 3) 
      {
        double ratio = clip((fx - drange[2]) / (drange[0] - drange[2]), (double)0.f, (double)1.f);
        m_Dialog->m_TransferFunction->SetWidgetValueRatio(m_Dialog->m_CurrentWidget, ratio);
        grange[0] = clip(fy, (double)0.f, grange[2]);
        m_Dialog->m_TransferFunction->SetWidgetGradientRange(m_Dialog->m_CurrentWidget, grange);
      }
      else if (this->m_SelectedPoint == 4) 
      { // center
        drange[2] = clip(fx, drange[0], drange[1]);
        m_Dialog->m_TransferFunction->SetWidgetValueRange(m_Dialog->m_CurrentWidget, drange);
        grange[2] = clip(fy, grange[0], grange[1]);
        m_Dialog->m_TransferFunction->SetWidgetGradientRange(m_Dialog->m_CurrentWidget, grange);
      }

      m_Dialog->InitializeControls();
      m_Dialog->UpdatePreview();
    }
    else 
    { // the whole widget
      const double dx = (x - this->m_StartPosition[0][0]) / sx * (viewportRange[1] - viewportRange[0]);
      const double dy = (y - this->m_StartPosition[0][1]) / sy * (viewportRange[3] - viewportRange[2]);
      drange[0] = clip(drange[0] + dx, viewportRange[0], viewportRange[1]);
      drange[1] = clip(drange[1] + dx, viewportRange[0], viewportRange[1]);
      drange[2] = clip(drange[2] + dx, viewportRange[0], viewportRange[1]);
      m_Dialog->m_TransferFunction->SetWidgetValueRange(m_Dialog->m_CurrentWidget, drange);
      grange[0] = clip(grange[0] + dy, viewportRange[2], viewportRange[3]);
      grange[1] = clip(grange[1] + dy, viewportRange[2], viewportRange[3]);
      grange[2] = clip(grange[2] + dy, viewportRange[2], viewportRange[3]);
      m_Dialog->m_TransferFunction->SetWidgetGradientRange(m_Dialog->m_CurrentWidget, grange);

      m_Dialog->InitializeControls();
      m_Dialog->UpdatePreview();
    }
  }
}

//------------------------------------------------------------------------
void vtkInteractorStyleWidget::OnLeftButtonDown() 
//------------------------------------------------------------------------
{
  if (m_Dialog->m_SlicePipeStatus != albaGUIDialogTransferFunction2DWX::PipePlugged)
    return;

  int x = this->Interactor->GetEventPosition()[0], y = this->Interactor->GetEventPosition()[1];
  int widgetIndex = this->m_Dialog->m_WidgetActor->Pick(this->m_Dialog->m_GraphRenderer, x, y, this->m_SelectedPoint);
  if (widgetIndex >= 0) 
  {
    if (widgetIndex != m_Dialog->m_CurrentWidget && widgetIndex < m_Dialog->m_TransferFunction->GetNumberOfWidgets()) 
    {
      m_Dialog->m_CurrentWidget = widgetIndex;
      m_Dialog->CreateWidgetList();
      m_Dialog->InitializeControls();
      m_Dialog->UpdatePreview();
    }
    m_Dialog->m_StatusBar->SetStatusText(_("Drag to change widget range"), 1);
    this->m_Widget = m_Dialog->m_TransferFunction->GetWidget(widgetIndex);
    this->m_ActiveButton[0] = true; 
    this->m_StartPosition[0][0] = x; 
    this->m_StartPosition[0][1] = y; 
  }
}

///////////////////////////////////////////////////////////////////////////////////
//-----------------------------------------------------------
vtkWidgetActor::vtkWidgetActor() 
//------------------------------------------------------------------------
{
  this->TransferFunction = NULL;
  this->SelectedWidget = -1;
  this->HighlightedWidget = -1;
  this->HighlightedPoint  = -1;

  this->CurrentPoint[0] = this->CurrentPoint[1] = VTK_DOUBLE_MIN;
}

//------------------------------------------------------------------------
vtkWidgetActor::~vtkWidgetActor() 
//------------------------------------------------------------------------
{
  if (this->TransferFunction)
    this->TransferFunction->Delete();
}

//------------------------------------------------------------------------
void vtkWidgetActor::SetTransferFunction(vtkALBATransferFunction2D *tf) 
//------------------------------------------------------------------------
{
  if (this->TransferFunction == tf)
    return;
  if (this->TransferFunction)
    this->TransferFunction->Delete();
  this->TransferFunction = tf;
  this->TransferFunction->Register(this);
}

//------------------------------------------------------------------------
int vtkWidgetActor::RenderOverlay (vtkViewport *viewport) 
//------------------------------------------------------------------------
{
  if (this->TransferFunction == NULL)
    return 0;

  // init GL
  glPushAttrib(GL_ALL_ATTRIB_BITS);
  glDisable(GL_POINT_SMOOTH);
  glDisable(GL_BLEND);
  glDisable(GL_LIGHTING);
  glDisable(GL_TEXTURE_2D);
  glPixelStorei(GL_PACK_ALIGNMENT, 1);
  glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
  glMatrixMode(GL_MODELVIEW);
  glPushMatrix();
  glLoadIdentity();
  glMatrixMode(GL_PROJECTION);
  glPushMatrix();
  glLoadIdentity();

  const double sx = viewport->GetSize()[0], sy = viewport->GetSize()[1];
  const int  isx = viewport->GetSize()[0], isy = viewport->GetSize()[1];

  glViewport(0, 0, isx, isy);

  // draw background
  const int numPixels = isx * isy;
  double *opacityTable = new double [numPixels + isx + isy];
  unsigned char *rgbdTable = new unsigned char[4 * numPixels];
  double *vTable = opacityTable + numPixels;
  double *gTable = vTable + isx;
  const double kx = (this->ViewportRange[1] - this->ViewportRange[0]) / sx;
  for (int x = 0; x < isx; x++)
    vTable[x] = double(x) * kx + this->ViewportRange[0];
  const double ky = (this->ViewportRange[3] - this->ViewportRange[2]) / sy;
  for (int y = 0; y < isy; y++)
    gTable[y] = double(y) * ky + this->ViewportRange[2];
  this->TransferFunction->GetTable(isx, vTable, isy, gTable, opacityTable, rgbdTable, false);
  unsigned char *background = (unsigned char *)rgbdTable;
  for (int pos = 0; pos < numPixels; pos++) 
  {
    double a = opacityTable[pos];
    unsigned char *rgb = rgbdTable + (pos << 2);
    *(background++) = (unsigned char)(rgb[0] * a);
    *(background++) = (unsigned char)(rgb[1] * a);
    *(background++) = (unsigned char)(rgb[2] * a);
  }

  glRasterPos3i(-1, -1, 0);
  glDisable(GL_DEPTH_TEST);
  glDrawPixels(isx, isy, GL_RGB, GL_UNSIGNED_BYTE, rgbdTable);
  delete [] opacityTable;
  delete [] rgbdTable;

  glOrtho(this->ViewportRange[0], this->ViewportRange[1], this->ViewportRange[2], this->ViewportRange[3], 0, 2);
  for (int iteration = 0; iteration < 2; iteration++) 
  {
    for (int index = 0; index < this->TransferFunction->GetNumberOfWidgets(); index++) 
    {
      if (iteration == 0 && index != this->SelectedWidget || iteration != 0 && index == this->SelectedWidget)
        continue;

      // define points
      const double (&range)[2][3] = this->TransferFunction->GetWidget(index).Range;
      const double   origRatio = this->TransferFunction->GetWidget(index).Ratio;
      const double   z = this->SelectedWidget == index ? 0.f : -1.f;
      const double   ratio = origRatio + (1.f - origRatio) * (range[1][2] - range[1][0]) / (range[1][1] - range[1][0]);
      
      double points[5][3] = { {range[0][0], range[1][1], z},
        {range[0][1], range[1][1], z},
        {range[0][2] + origRatio * (range[0][1] - range[0][2]), range[1][0], z},
        {range[0][2] + origRatio * (range[0][0] - range[0][2]), range[1][0], z},
        {range[0][2], range[1][2], z}};

      // draw frame: stippled
      if (this->SelectedWidget != index) 
      {
        glEnable(GL_LINE_STIPPLE);
        glLineStipple(1, 0xf0f0);
        glDisable(GL_DEPTH_TEST);
        glColor3d(0.2, 0.2, 0.2);
        glBegin(GL_LINE_LOOP);
        glVertex3dv(points[0]);
        glVertex3dv(points[1]);
        glVertex3dv(points[2]);
        glVertex3dv(points[3]);
        glEnd();
      }
      
      // draw frame: solid
      glDisable(GL_LINE_STIPPLE);
      glEnable(GL_DEPTH_TEST);
      glColor3d(this->SelectedWidget == index ? 1.0: 0.3, 0.3, 0.3);
      glBegin(GL_LINE_LOOP);
      glVertex3dv(points[0]);
      glVertex3dv(points[1]);
      glVertex3dv(points[2]);
      glVertex3dv(points[3]);
      glEnd();
      
      // draw markers
      for (int i = 0; i < 5; i++) 
      {
        glPointSize((index == this->HighlightedWidget && this->HighlightedPoint == i) ? 9.f : 3.f);
        glBegin(GL_POINTS);
        glVertex3dv(points[i]);
        glEnd();
      }

      // modify z-buffer to hide other lines
      glColorMask(GL_FALSE, GL_FALSE, GL_FALSE, GL_FALSE);
      glBegin(GL_QUADS);
      glVertex3dv(points[0]);
      glVertex3dv(points[1]);
      glVertex3dv(points[2]);
      glVertex3dv(points[3]);
      glEnd();
      glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
    }
  }

  // draw current point
  if (this->CurrentPoint[0] != VTK_DOUBLE_MIN) 
  {
    glColor3d(0.2, 1.0, 0.2);
    glDisable(GL_DEPTH_TEST);
    glPointSize(3.f);
    glBegin(GL_POINTS);
    glVertex2d(this->CurrentPoint[0], this->CurrentPoint[1]);
    glEnd();
    glColor3d(0.2, 0.2, 0.2);
    glPointSize(1.0);
    glBegin(GL_POINTS);
    glVertex2d(this->CurrentPoint[0], this->CurrentPoint[1]);
    glEnd();
    this->CurrentPoint[0] = VTK_DOUBLE_MIN;
  }

  // restore gl state
  glMatrixMode(GL_MODELVIEW);
  glPopMatrix();
  glMatrixMode(GL_PROJECTION);
  glPopMatrix();

  glPopAttrib();

  return 1;
}

//------------------------------------------------------------------------
int vtkWidgetActor::Pick(vtkViewport *viewport, int x, int y, int &pickedPoint) 
//------------------------------------------------------------------------
{
  const double sx = viewport->GetSize()[0], sy = viewport->GetSize()[1];
  const double fx = x / sx * (this->ViewportRange[1] - this->ViewportRange[0]) + this->ViewportRange[0];
  const double fy = y / sy * (this->ViewportRange[3] - this->ViewportRange[2]) + this->ViewportRange[2];

  const double dx = 7.f * (this->ViewportRange[1] - this->ViewportRange[0]) / sx;
  const double dy = 7.f * (this->ViewportRange[3] - this->ViewportRange[2]) / sy;

  pickedPoint = -1;
  for (int iteration = 0; iteration < 2; iteration++) 
  {
    for (int index = 0; index < this->TransferFunction->GetNumberOfWidgets(); index++) 
    {
      if (iteration == 0 && index != this->SelectedWidget || iteration != 0 && index == this->SelectedWidget)
        continue;

      // intersect with widget
      const tfWidget &widget = this->TransferFunction->GetWidget(index);

      // test points
      const double (&range)[2][3] = this->TransferFunction->GetWidget(index).Range;
      const double origRatio = this->TransferFunction->GetWidget(index).Ratio;
      const double z = this->SelectedWidget == index ? 0.f : -1.f;
      const double ratio = origRatio + (1.f - origRatio) * (range[1][2] - range[1][0]) / (range[1][1] - range[1][0]);
      
      double points[5][3] = { {range[0][0], range[1][1], z},
        {range[0][1], range[1][1], z},
        {range[0][2] + origRatio * (range[0][1] - range[0][2]), range[1][0], z},
        {range[0][2] + origRatio * (range[0][0] - range[0][2]), range[1][0], z},
        {range[0][2], range[1][2], z}};

      // test intersection
      for(pickedPoint = 4; pickedPoint >= 0; pickedPoint--) 
      {
        if (fabs(points[pickedPoint][0] - fx) < dx && fabs(points[pickedPoint][1] - fy) < dy)
          break;
      }

      if (widget.Attenuation(fx, fy) == 0.0 && pickedPoint == -1)
         continue;

      return index;
    }
  }

  return -1;      
}

//----------------------------------------------------------------------------
// albaGUIDialogTransferFunction2D
//----------------------------------------------------------------------------
albaGUIDialogTransferFunction2D::albaGUIDialogTransferFunction2D()
{
	m_Dialog = new albaGUIDialogTransferFunction2DWX();
}
//----------------------------------------------------------------------------
albaGUIDialogTransferFunction2D::~albaGUIDialogTransferFunction2D()
{
	delete m_Dialog;
}
//----------------------------------------------------------------------------
void albaGUIDialogTransferFunction2D::ShowModal(albaVME *vme)
{
	m_Dialog->ShowModal(vme);
}
