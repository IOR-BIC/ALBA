/*=========================================================================
Program:   AlbaMaster
Module:    albaOpExtractIsosurface.cpp
Language:  C++
Date:      $Date: 2018-01-01 12:00:00 $
Version:   $Revision: 1.0.0.0 $
Authors:   Gianluigi Crimi, Nicola Vanella
==========================================================================
Copyright (c) BIC-IOR 2018 (https://github.com/IOR-BIC)

This software is distributed WITHOUT ANY WARRANTY; without even
the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR
PURPOSE. See the above copyright notice for more information.
=========================================================================*/

#include "albaDefines.h" 
//----------------------------------------------------------------------------
// NOTE: Every CPP file in the ALBA must include "albaDefines.h" as first.
// This force to include Window,wxWidgets and VTK exactly in this order.
// Failing in doing this will result in a run-time error saying:
// "Failure#0: The value of ESP was not properly saved across a function call"
//----------------------------------------------------------------------------

#include "albaPositionalEventRouter.h"
#include "albaOpExtractIsosurface.h"
#include "albaGUIBusyInfo.h"
#include "wx\statline.h"

#include "albaDecl.h"
#include "albaGUIDecl.h"
#include "albaGUI.h"

#include "albaGUIDialog.h"

#include "albaRWIBase.h"
#include "albaRWI.h"
#include "albaViewVTK.h"

#include "albaGUIPicButton.h"
#include "albaGUIFloatSlider.h"

#include "albaVMEIterator.h"
#include "albaVME.h"
#include "albaVMESurface.h"
#include "albaVMEGroup.h"
#include "albaVMEOutput.h"
#include "albaToolExtractIsosurface.h"
#include "mmaVolumeMaterial.h"

#include "vtkALBASmartPointer.h"
#include "vtkLight.h"
#include "vtkCamera.h"
#include "vtkRenderer.h"
#include "vtkRenderWindow.h"
#include "albaVMEVolumeGray.h"

#include "vtkMath.h"
#include "vtkDataSet.h"
#include "vtkPointData.h"
#include "vtkProperty.h"
#include "vtkActor.h"
#include "albaPipeIsosurface.h"
#include "vtkPolyDataMapper.h"
#include "vtkOutlineCornerFilter.h"
#include "vtkInteractorStyleTrackballCamera.h" 
#include "vtkPolyData.h"
#include "vtkALBAFixedCutter.h"
#include "vtkPlane.h"
#include "vtkImageData.h"
#include "vtkTexture.h"
#include "vtkALBAVolumeSlicer.h"
#include "vtkSmartPointer.h"
#include "vtkLookupTable.h"
#include "vtkVolume.h"
#include "vtkTriangleFilter.h"
#include "vtkCleanPolyData.h"
#include "vtkPolyDataConnectivityFilter.h"
#include "albaSceneNode.h"

const bool DEBUG_MODE = false;

//----------------------------------------------------------------------------
albaCxxTypeMacro(albaOpExtractIsosurface);
//----------------------------------------------------------------------------

//----------------------------------------------------------------------------
// widget ID's
//----------------------------------------------------------------------------
enum EXTRACT_ISOSURFACE_ID
{
	ID_ISO = MINID,
	ID_FIT,
	ID_SLICE,
	ID_VIEW_SLICE,
	ID_OPTIMIZE_CONTOUR,

	ID_MULTIPLE_CONTOURS,
	ID_NUM_OF_CONTOURS,
	ID_MIN_RANGE,
	ID_MAX_RANGE,

	ID_OK,
	ID_CANCEL,
	ID_TRIANGULATE,
	ID_CONNECTIVITY,
	ID_CLEAN,
	ID_TRILINEAR_INTERPOLATION_ON,
};

//----------------------------------------------------------------------------
albaOpExtractIsosurface::albaOpExtractIsosurface(const albaString &label) :
albaOp(label)
{
  m_OpType  = OPTYPE_OP;
  m_Canundo = true;

  m_IsoSlider   = NULL;
  m_SliceSlider = NULL;
  m_OutputGroup = NULL;

  m_Dialog = NULL;
  m_DialogGui = NULL;
  m_Rwi = NULL;

  m_IsoValue = 0;
  m_MinDensity = 0;
  m_MaxDensity = 0;

  m_Slice     = 0;
  m_SliceMin  = 0;
  m_SliceMax  = 0;
  m_ShowSlice = 1;
  m_Autolod = 1;
  m_Optimize     = 1;
	m_Triangulate = 1;
	m_Clean				= 1;
	m_Connectivity = 0;

  m_MultiContoursFlag = 0;
  m_NumberOfContours = 1;
  m_MinRange = 0;
  m_MaxRange = 0;

  for(int i=0; i<6; i++) 
    m_BoundingBox[i]=0;

  m_Box = NULL;

  m_PipeIso = NULL;
  m_OutlineFilter  = NULL;
  m_OutlineMapper  = NULL;
  m_VolNode = NULL;
  m_PipeIso = NULL;
  m_DensityPicker  = NULL;

  m_TrilinearInterpolationOn = true;
}
//----------------------------------------------------------------------------
albaOpExtractIsosurface::~albaOpExtractIsosurface()
{
  if (m_OutputGroup != NULL)
  {
    albaVMEIterator *iter = m_OutputGroup->NewIterator();
    for (albaVME *node = iter->GetFirstNode(); node; node = iter->GetNextNode())
    {
      if (node != NULL)
      {
        albaDEL(node);
      }
    }
    iter->Delete();
  }

  if(m_VolNode)
    m_VolNode->DeletePipe();
  cppDEL(m_VolNode);
  m_Output = NULL;
}
//----------------------------------------------------------------------------
albaOp* albaOpExtractIsosurface::Copy()
{
  /** return a copy of itself, needs to put it into the undo stack */
  return new albaOpExtractIsosurface(m_Label);
}
//----------------------------------------------------------------------------
bool albaOpExtractIsosurface::InternalAccept(albaVME* vme)
{  
  bool is3DData = false;
  double bounds[6];
  vme->GetOutput()->GetVMEBounds(bounds);
  is3DData = (bounds[0] != bounds[1] && bounds[2] != bounds[3] && bounds[4] != bounds[5]);
  return vme != NULL && vme->GetOutput()->IsA("albaVMEOutputVolume") && is3DData;
}
//----------------------------------------------------------------------------
void albaOpExtractIsosurface::OpRun()
{
  int result = OP_RUN_CANCEL;
  
  CreateOpDialog();
  CreateVolumePipeline();
  CreateSlicePipeline();
  
  int ret_dlg = m_Dialog->ShowModal();
  if( ret_dlg == albaDIALOG_OK )
  {
    result = OP_RUN_OK;
    ExtractSurface();
  }
  DeleteOpDialog();

  NotifyOpEnd(result);
}

//----------------------------------------------------------------------------
char ** albaOpExtractIsosurface::GetIcon()
{
#include "pic/MENU_OP_EXTACT_ISOSURFACE.xpm"
	return MENU_OP_EXTACT_ISOSURFACE_xpm;
}

//----------------------------------------------------------------------------
void albaOpExtractIsosurface::CreateOpDialog()
{
 
  vtkDataSet *dataset = m_Input->GetOutput()->GetVTKData();
  double sr[2];
  dataset->GetScalarRange(sr);
  m_MinDensity = sr[0];
  m_MaxDensity = sr[1];
  m_MinRange = m_MinDensity;
  m_MaxRange = m_MaxDensity;

  m_IsoValue = (m_MinDensity + m_MaxDensity)*0.5;

  double b[6];
  dataset->GetBounds(b);
  m_SliceMin = b[4];
  m_SliceMax = b[5];
  m_Slice = (m_SliceMin + m_SliceMax)*0.5;
	
  //===== setup interface ====
  m_Dialog = new albaGUIDialog("Extract Isosurface", albaCLOSEWINDOW | albaRESIZABLE);

  m_PIPRen = vtkRenderer::New();

  // the dialog has a real view: the mouse, the picking of the PER and the tools work on it
  m_View = new albaViewVTK("Extract Isosurface", CAMERA_PERSPECTIVE, false);
  m_Dialog->AddView(m_View);

  // the view GUI, built by the side bar when the view is selected, needs the selected VME
  m_View->VmeSelect(m_Input, true);

  m_Rwi = m_View->m_Rwi;
  m_Rwi->CameraSet(CAMERA_PERSPECTIVE);
  //m_Rwi->SetAxesVisibility(true);
  //m_Rwi->SetGridVisibility(false);
  
  m_Rwi->SetSize(0,0,500,500);
  m_Rwi->m_RenderWindow->AddRenderer(m_PIPRen);
  m_Rwi->m_RenderWindow->SetDesiredUpdateRate(0.0001f);
  m_Rwi->Show(true);
  m_OldSelectedView = GetViewManager()->GetSelectedView();
  GetLogicManager()->SelectView(m_View);
  albaNEW(m_DensityPicker);
  m_DensityPicker->SetListener(this);	
  m_DensityPicker->OperateOnlyOn(m_View->GetRWI());
  GetPositionalEventRouter()->PushTool(m_DensityPicker);
  m_PIPRen->SetViewport(.6, .01, .99, .4);
  m_PIPRen->GetActiveCamera()->SetFocalPoint(0,0,0);
  m_PIPRen->GetActiveCamera()->SetPosition(0,0,-70);
  m_PIPRen->GetActiveCamera()->SetViewUp(0,-1,0);
  m_PIPRen->GetActiveCamera()->ParallelProjectionOn();

  m_DialogGui = new albaGUI(this);

  // iso interface
  m_IsoSlider = m_DialogGui->FloatSlider(ID_ISO, "Contour value", &m_IsoValue, m_MinDensity, m_MaxDensity, "", true, GUI_EXPAND_WIDTH, true);
  m_IsoSlider->SetNumberOfSteps(sr[1]-sr[0]);
  m_IsoValue = m_IsoSlider->GetValue();

  // slice interface
  m_SliceSlider = m_DialogGui->FloatSlider(ID_SLICE, "Slice position", &m_Slice, m_SliceMin, m_SliceMax, "", true, GUI_EXPAND_WIDTH, true);
  m_SliceSlider->SetNumberOfSteps(200);
  m_SliceMin = m_SliceSlider->GetMin();
  m_SliceMax = m_SliceSlider->GetMax();
  m_Slice = m_SliceSlider->GetValue();

  m_DialogGui->BeginRow();
  m_DialogGui->Bool(ID_TRILINEAR_INTERPOLATION_ON, "Interpolation", &m_TrilinearInterpolationOn, 1);
  m_DialogGui->Bool(ID_OPTIMIZE_CONTOUR, "Optimize", &m_Optimize, 1);
  m_DialogGui->Bool(ID_VIEW_SLICE, "Slice", &m_ShowSlice, 1);
  m_DialogGui->Bool(ID_CLEAN, "Clean", &m_Clean, 1);
  m_DialogGui->Bool(ID_TRIANGULATE, "Triangulate", &m_Triangulate, 1);
  m_DialogGui->Bool(ID_CONNECTIVITY, "Connectivity", &m_Connectivity, 1);
  m_DialogGui->EndRow();

  m_DialogGui->BeginRow();
  m_DialogGui->Bool(ID_MULTIPLE_CONTOURS, "Multi contours", &m_MultiContoursFlag, 1);
  m_DialogGui->Integer(ID_NUM_OF_CONTOURS, "Num", &m_NumberOfContours, 1, 100);
  m_DialogGui->Double(ID_MIN_RANGE, "Range", &m_MinRange, m_MinDensity, m_MaxDensity);
  m_DialogGui->Double(ID_MAX_RANGE, "-", &m_MaxRange, m_MinDensity, m_MaxDensity);
  m_DialogGui->EndRow();

  m_DialogGui->Divider(1);
  m_DialogGui->BeginRow();
  m_DialogGui->Button(ID_FIT, "Reset camera", "", "", GUI_EXPAND_WIDTH);
  m_DialogGui->Button(ID_OK, "Ok", "", "", GUI_EXPAND_WIDTH);
  m_DialogGui->Button(ID_CANCEL, "Cancel", "", "", GUI_EXPAND_WIDTH);
  m_DialogGui->EndRow();
  m_DialogGui->Update();
  m_Dialog->Add(m_DialogGui);

  this->m_Rwi->CameraUpdate();
}
//----------------------------------------------------------------------------
void albaOpExtractIsosurface::CreateVolumePipeline()
{
  vtkDataSet* dataset = m_Input->GetOutput()->GetVTKData();
	if (!m_TestMode)
		m_VolNode = new albaSceneNode(NULL, NULL, m_Input, m_Rwi->m_RenFront);
  else
		m_VolNode = new albaSceneNode(NULL, NULL, m_Input, NULL);


	m_PipeIso = new albaPipeIsosurface;
  m_PipeIso->Create(m_VolNode);

  double min = m_MinDensity;
  double max = m_MaxDensity;

  double range[2] = {0, 0};
  dataset->GetScalarRange(range);

 
  m_IsoValue=(range[0]+range[1])/2.0;
  m_PipeIso->SetContourValue(m_IsoValue);


  if (!m_TestMode)
  {
    // bounding box actor
    m_OutlineFilter = vtkOutlineCornerFilter::New();
    m_OutlineFilter->SetInputData(dataset);

    m_OutlineMapper = vtkPolyDataMapper::New();
    m_OutlineMapper->SetInputConnection(m_OutlineFilter->GetOutputPort());

    m_Box = vtkActor::New();
    m_Box->SetMapper(m_OutlineMapper);
    m_Box->VisibilityOn();
    m_Box->PickableOff();
    m_Box->GetProperty()->SetColor(0,0,0.8);
    m_Box->GetProperty()->SetAmbient(1);
    m_Box->GetProperty()->SetRepresentationToWireframe();
    m_Box->GetProperty()->SetInterpolationToFlat();
    m_Rwi->m_RenFront->AddActor(m_Box);

    m_Box->GetBounds(m_BoundingBox);
    m_Rwi->SetGridPosition(m_BoundingBox[4]);
    m_Rwi->m_RenFront->ResetCamera(m_BoundingBox);
    m_Rwi->m_Camera->Dolly(1.2);
    m_Rwi->m_RenFront->ResetCameraClippingRange();
  }
}
//----------------------------------------------------------------------------
void albaOpExtractIsosurface::CreateSlicePipeline()
{
  // slicing the volume
  double srange[2],w,l, xspc = 0.33, yspc = 0.33, ext[6];

  vtkDataSet *dataset = m_Input->GetOutput()->GetVTKData();
  dataset->GetBounds(ext);
  dataset->GetScalarRange(srange);
  w = srange[1] - srange[0];
  l = (srange[1] + srange[0]) * 0.5;

  dataset->GetCenter(m_SliceOrigin);
  m_Slice = m_SliceOrigin[2];
  m_SliceXVect[0] = 1.0;
  m_SliceXVect[1] = 0.0;
  m_SliceXVect[2] = 0.0;
  m_SliceYVect[0] = 0.0;
  m_SliceYVect[1] = 1.0;
  m_SliceYVect[2] = 0.0;

  m_ArbSlicer = vtkALBAVolumeSlicer::New();
  m_ArbSlicer->SetPlaneOrigin(m_SliceOrigin);
  m_ArbSlicer->SetPlaneAxisX(m_SliceXVect);
  m_ArbSlicer->SetPlaneAxisY(m_SliceYVect);
  m_ArbSlicer->SetInputData(dataset);

	
  m_SliceImage = vtkImageData::New();

  double textureRes = 512;
	m_ArbSlicer->SetOutputDimentions(textureRes,textureRes,1);
	m_ArbSlicer->SetOutputSpacing(xspc, yspc, 1.0f);
  m_ArbSlicer->Update();

	m_SliceImage->DeepCopy(m_ArbSlicer->GetTextureOutput());

  mmaVolumeMaterial *material = ((albaVMEVolume *)m_Input)->GetMaterial();
  double sr[2];
  ((albaVMEVolume*)m_Input)->GetOutput()->GetVTKData()->GetScalarRange(sr);
  material->m_ColorLut->SetRange(sr[0],sr[1]);
  material->UpdateFromTables();

  // if the lookup table has not yet been initialized...
  if (material->GetTableRange()[1] < material->GetTableRange()[0]) 
  {
    double scalarRange[2];

    dataset->GetScalarRange(scalarRange);

    double low = scalarRange[0];
    double high = scalarRange[1];

    // ...initialize it
    material->m_Window_LUT = high-low;
    material->m_Level_LUT  = (low+high)*.5;
		material->SetTableRange(low, high);
  }
  material->UpdateProp();

  m_SliceTexture = vtkTexture::New();
  m_SliceTexture->RepeatOff();
  m_SliceTexture->InterpolateOn();
  m_SliceTexture->SetQualityTo32Bit();
  m_SliceTexture->SetLookupTable(material->m_ColorLut);
  m_SliceTexture->SetInputData(m_SliceImage);

  m_Polydata	= vtkPolyData::New();
	m_Polydata->DeepCopy(m_ArbSlicer->GetPolyDataOutput());

  m_SlicerMapper	= vtkPolyDataMapper::New();
  m_SlicerMapper->SetInputData(m_Polydata);
  m_SlicerMapper->ScalarVisibilityOff();

  m_SlicerActor = vtkActor::New();
  m_SlicerActor->SetMapper(m_SlicerMapper);
  m_SlicerActor->SetTexture(m_SliceTexture);
  m_SlicerActor->GetProperty()->SetAmbient(1.f);
  m_SlicerActor->GetProperty()->SetDiffuse(0.f);

  m_PIPRen->AddActor(m_SlicerActor);

  m_CutterPlane = vtkPlane::New();
  m_CutterPlane->SetOrigin(m_SliceImage->GetOrigin());
  m_CutterPlane->SetNormal(0,0,1);

  m_IsosurfaceCutter = vtkALBAFixedCutter::New();
  m_IsosurfaceCutter->SetCutFunction(m_CutterPlane);  
  UpdateCutterInput();
  
  m_PolydataMapper	= vtkPolyDataMapper::New();
  m_PolydataMapper->SetInputConnection(m_IsosurfaceCutter->GetOutputPort());
  m_PolydataMapper->ScalarVisibilityOff();

  m_PolydataActor = vtkActor::New();
  m_PolydataActor->SetMapper(m_PolydataMapper);
  m_PolydataActor->GetProperty()->SetColor(1,0,0);

  m_PIPRen->AddActor(m_PolydataActor);
  m_PIPRen->ResetCamera();
}
//----------------------------------------------------------------------------
void albaOpExtractIsosurface::DeleteOpDialog()
{
  GetPositionalEventRouter()->PopTool(m_DensityPicker);

  m_VolNode->DeletePipe();
  cppDEL(m_VolNode);
  m_Rwi->m_RenFront->RemoveActor(m_Box);

	if (m_VolNode)
		m_VolNode->DeletePipe();
	cppDEL(m_VolNode);
	vtkDEL(m_Box);
  vtkDEL(m_OutlineFilter);
  vtkDEL(m_OutlineMapper);
  albaDEL(m_DensityPicker);

  m_PIPRen->RemoveActor(m_SlicerActor);
  m_PIPRen->RemoveActor(m_PolydataActor);
  m_Rwi->m_RenderWindow->RemoveRenderer(m_PIPRen);

  vtkDEL(m_PIPRen);
  vtkDEL(m_ArbSlicer);
  vtkDEL(m_SliceImage);
  vtkDEL(m_SliceTexture);
  vtkDEL(m_Polydata);
  vtkDEL(m_SlicerMapper);
  vtkDEL(m_SlicerActor);
  vtkDEL(m_IsosurfaceCutter);
  vtkDEL(m_CutterPlane);
  vtkDEL(m_PolydataMapper);
  vtkDEL(m_PolydataActor);

  // the previous view is selected again before the view of the dialog is deleted
  if (m_View)
    GetLogicManager()->SelectView(m_OldSelectedView);
  albaDEL(m_View);
  m_Rwi = NULL;
  cppDEL(m_Dialog);
  m_DialogGui = NULL; // deleted with the dialog
  m_IsoSlider = NULL;
  m_SliceSlider = NULL;
}

//----------------------------------------------------------------------------
void albaOpExtractIsosurface::OnEvent(albaEventBase *alba_event)
{
  if (albaEvent *e = albaEvent::SafeDownCast(alba_event))
  {
    switch(e->GetId())
    {	
    case ID_OK:
      m_Dialog->EndModal(albaDIALOG_OK);
      break;
    case ID_CANCEL:
      m_Dialog->EndModal(albaDIALOG_CANCEL);
      break;
    case ID_FIT:
      m_Rwi->m_RenFront->ResetCamera(m_BoundingBox);
      m_Rwi->m_Camera->Dolly(1.2);
      m_Rwi->m_RenFront->ResetCameraClippingRange();
      m_PIPRen->ResetCamera();
      m_Rwi->m_RenderWindow->Render();
      break;
    case ID_ISO:
      // the value is moved to the nearest step of the slider
      if (m_DialogGui)
      {
        m_DialogGui->Update();
        m_IsoValue = m_IsoSlider->GetValue();
        m_DialogGui->Update();
      }
      UpdateSurface();
      break;
    case ID_SLICE:
      if (m_DialogGui)
      {
        m_DialogGui->Update();
        m_Slice = m_SliceSlider->GetValue();
        m_DialogGui->Update();
      }
      UpdateSlice();
      break;
    case ID_VIEW_SLICE:
      if(this->m_ShowSlice)
      {
        UpdateCutterInput();

        m_Rwi->m_RenderWindow->AddRenderer(m_PIPRen);
      }
      else
        m_Rwi->m_RenderWindow->RemoveRenderer(m_PIPRen);

      m_Rwi->m_RenderWindow->Render();
      break;
    case VME_PICKED:
      {
        vtkDataSet *vol = m_Input->GetOutput()->GetVTKData();
        double pos[3];
        vtkPoints *pts = NULL; 
        pts = (vtkPoints *)e->GetVtkObj();
        pts->GetPoint(0,pos);
        int pid = vol->FindPoint(pos);
        vtkDataArray *scalars = vol->GetPointData()->GetScalars();
        if (scalars && pid != -1)
        {
          scalars->GetTuple(pid,&m_IsoValue);
          OnEvent(&albaEvent(this,ID_ISO));
        }
        else
        {
          albaWarningMessage("Invalid picked point!!");
        }
      }
      break;
    case ID_MULTIPLE_CONTOURS:
      if (m_MultiContoursFlag == 0)
      {
        m_NumberOfContours = 1;
      }
      break;
    case ID_NUM_OF_CONTOURS:
      break;
    case ID_MIN_RANGE:
      if (m_MinRange > m_MaxRange)
      {
        m_MinRange = m_MaxRange;
        m_DialogGui->Update();
      }
      break;
    case ID_MAX_RANGE:
      if (m_MaxRange < m_MinRange)
      {
        m_MaxRange = m_MinRange;
        m_DialogGui->Update();
      }
      break;
    case ID_TRILINEAR_INTERPOLATION_ON:
      {
        m_ArbSlicer->SetTrilinearInterpolation(m_TrilinearInterpolationOn == true);
        m_Rwi->CameraUpdate();
      }
    default:
      Superclass::OnEvent(alba_event);
      break; 
    }
  }
}

//------------------------------------------------------------------------------
void albaOpExtractIsosurface::UpdateCutterInput()
{
	vtkPolyData* contourPD = vtkPolyData::New();
	m_PipeIso->ExctractIsosurface(contourPD);

	m_IsosurfaceCutter->SetInputData(contourPD);
	m_IsosurfaceCutter->Update();

	contourPD->Delete();
}

//------------------------------------------------------------------------------
// Modify and extract the isosurface
// Called from various gui events in OnEvent()
void albaOpExtractIsosurface::UpdateSurface()
{
  if (!m_TestMode)
  {
    m_Rwi->m_RenderWindow->SetDesiredUpdateRate(0.001f);
  }
  if (m_PipeIso->GetContourValue() != m_IsoValue) 
  {
    m_PipeIso->SetContourValue(m_IsoValue);

    if (DEBUG_MODE)
    {
      albaLogMessage(m_Input->GetName());
      std::ostringstream stringStream;
      albaLogMessage(stringStream.str().c_str());
    }
    
    if (!m_TestMode && m_ShowSlice)
      UpdateCutterInput();
  }

  if (!m_TestMode)
  {
    m_Rwi->m_RenderWindow->Render();
  }
}

//----------------------------------------------------------------------------
void albaOpExtractIsosurface::UpdateSlice()
{
  m_SliceOrigin[2] = m_Slice;
  m_ArbSlicer->SetPlaneOrigin(m_SliceOrigin[0], m_SliceOrigin[1], m_SliceOrigin[2]);
  m_ArbSlicer->SetPlaneAxisX(m_SliceXVect);
  m_ArbSlicer->SetPlaneAxisY(m_SliceYVect);

  m_ArbSlicer->Update();

  m_CutterPlane->SetOrigin(m_ArbSlicer->GetPlaneOrigin());
  m_IsosurfaceCutter->Update();

  this->m_PIPRen->ResetCameraClippingRange();
  m_Rwi->m_RenderWindow->SetDesiredUpdateRate(0.001f);
  m_Rwi->m_RenderWindow->Render();
}

//------------------------------------------------------------------------------
// Extract the surface for the first time and create the isosurface VME
// Called from OpRun()
void albaOpExtractIsosurface::ExtractSurface()
{

  albaGUIBusyInfo wait("Extracting Isosurface: please wait ...", m_TestMode);


	if (m_NumberOfContours > 1)
	{
		albaNEW(m_OutputGroup);
		m_OutputGroup->SetName("Extract isosurface output");
	}

  if (m_MultiContoursFlag == 0)
    m_NumberOfContours = 1;

	// IMPORTANT, extract the isosurface from m_ContourVolumeMapper in this way
	// and then call surface->Delete() when the VME is created
	int divisor = m_NumberOfContours - 1;
	divisor = divisor == 0 ? 1 : divisor;
	double step = (m_MaxRange - m_MinRange) / divisor;

  

	for (int contour = 0; contour < m_NumberOfContours; contour++)
	{
		if (m_MultiContoursFlag != 0)
		{
			m_IsoValue = m_MinRange + step * contour;
			m_PipeIso->SetContourValue(m_IsoValue);
		}
		
		vtkPolyData* surface = vtkPolyData::New();

  m_PipeIso->ExctractIsosurface(surface);

  vtkALBASmartPointer<vtkCleanPolyData>clearFilter;
  vtkALBASmartPointer<vtkTriangleFilter>triangleFilter;

  if (m_Clean)
  {
    clearFilter->SetInputData(surface);
    surface->Delete();
    clearFilter->ConvertLinesToPointsOff();
    clearFilter->ConvertPolysToLinesOff();
    clearFilter->ConvertStripsToPolysOff();
    //clearFilter->PointMergingOff();
    clearFilter->Update();
    surface = clearFilter->GetOutput();
  }

  if (m_Triangulate)
  {
    triangleFilter->SetInputData(surface);
    if (!m_Clean)
      surface->Delete();
    triangleFilter->Update();
    surface = triangleFilter->GetOutput();
  }

  if (m_Connectivity)
  {
    vtkALBASmartPointer<vtkPolyDataConnectivityFilter> connectivityFilter;
    connectivityFilter->SetInputData(surface);
    connectivityFilter->Update();

    surface->DeepCopy((vtkPolyData*)(connectivityFilter->GetOutput()));
  }

  if (surface == NULL)
  {
    albaMessage("Operation out of memory");
    return;
  }

  albaString name = albaString::Format("%s Isosurface %g", m_Input->GetName(), m_IsoValue);

  albaVMESurface* vme_surf;
  albaNEW(vme_surf);
  vme_surf->SetName(name.GetCStr());
  //vme_surf->SetDataByDetaching(surface,0);
  vme_surf->SetData(surface, 0);
  vme_surf->GetOutput()->Update();
  if (!m_Clean && !m_Triangulate) {
    surface->Delete();
  }

  if (m_OutputGroup != NULL)
  {
    vme_surf->ReparentTo(m_OutputGroup);
  }
  else
  {
    m_Output = vme_surf;
  }
	}

	if (m_OutputGroup != NULL)
	{
		m_Output = m_OutputGroup;
	}
}


//----------------------------------------------------------------------------
void albaOpExtractIsosurface::SetIsoValue(double isoValue)
{
  vtkDataSet *dataset = m_Input->GetOutput()->GetVTKData();
  double sr[2];
  dataset->GetScalarRange(sr);
  m_MinDensity = sr[0];
  m_MaxDensity = sr[1];

  if (isoValue >= m_MinDensity && isoValue <= m_MaxDensity)
  {
    m_IsoValue = isoValue;
  }
}
//----------------------------------------------------------------------------
void albaOpExtractIsosurface::SetTriangulate( bool triangulate )
{
  m_Triangulate = triangulate;
}
//----------------------------------------------------------------------------
void albaOpExtractIsosurface::SetClean( bool clean )
{
  m_Clean = clean;
}
//----------------------------------------------------------------------------
void albaOpExtractIsosurface::SetConnectivity(bool connectivity)
{
	m_Connectivity = connectivity;
}
