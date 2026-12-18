/*=========================================================================
 Program: ALBA (Agile Library for Biomedical Applications)
 Module: albaOpSegmentation
 Authors: Eleonora Mambrini - Matteo Giacomoni, Gianluigi Crimi, Alberto Losi, Nicola Vanella
 ==========================================================================
 Copyright (c) BIC-IOR 2018 (https://github.com/IOR-BIC)

 This software is distributed WITHOUT ANY WARRANTY; without even
 the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR
 PURPOSE. See the above copyright notice for more information.
 =========================================================================*/

#include "albaDefines.h" 
#include "albaGUIDecl.h"

//----------------------------------------------------------------------------
// NOTE: Every CPP file in the ALBA must include "albaDefines.h" as first.
// This force to include Window,wxWidgets and VTK exactly in this order.
// Failing in doing this will result in a run-time error saying:
// "Failure#0: The value of ESP was not properly saved across a function call"
//----------------------------------------------------------------------------
#include "albaPositionalEventRouter.h"
#include "albaOpSegmentation.h"

#include "albaAbsLogicManager.h"
#include "albaAbsMatrixPipe.h"
#include "albaGUI.h"
#include "albaGUIListBox.h"
#include "albaGUIDialog.h"
#include "albaGUIDockManager.h"
#include "albaGUIHolder.h"
#include "albaGUILutHistogramSwatch.h"
#include "albaGUILutPreset.h"
#include "albaGUILutSlider.h"
#include "albaGUISlider.h"
#include "albaCursor.h"
#include "albaColor.h"
#include "albaGUIPicButton.h"
#include "albaGUIRollOut.h"
#include "albaToolSegmentationEdit.h"
#include "albaToolSegmentationThreshold.h"
#include "albaMatrix.h"
#include "albaOpManager.h"
#include "albaOpVolumeResample.h"
#include "albaPics.h"
#include "albaPipeVolumeOrthoSlice.h"
#include "albaRWI.h"
#include "albaTagArray.h"
#include "albaTagItem.h"
#include "albaTransformFrame.h"
#include "albaVME.h"
#include "albaVMEImage.h"
#include "albaVMEItemVTK.h"
#include "albaVMESurface.h"
#include "albaVMEVolumeGray.h"

#include "albaViewSliceSegmentation.h"
#include "mmaMaterial.h"
#include "mmaVolumeMaterial.h"

#include "vtkALBASmartPointer.h"
#include "vtkActor.h"
#include "vtkActor2D.h"
#include "vtkCamera.h"
#include "vtkConnectivityFilter.h"
#include "vtkDoubleArray.h"
#include "vtkImageCast.h"
#include "vtkImageClip.h"
#include "vtkLookupTable.h"
#include "vtkALBAVolumeOrthoSlicer.h"
#include "vtkALBAVolumeToClosedSmoothSurface.h"
#include "vtkMath.h"
#include "vtkPointData.h"
#include "vtkPoints.h"
#include "vtkPolyDataMapper.h"
#include "vtkProperty2D.h"
#include "vtkRenderer.h"
#include "vtkSphereSource.h"
#include "vtkImageData.h"
#include "vtkTextMapper.h"
#include "vtkTextProperty.h"
#include "vtkUnstructuredGrid.h"
#include "vtkVolumeProperty.h"
#include "vtkTransform.h"
#include "vtkTransformFilter.h"
#include "vtkMaskPolyDataFilter.h"

#include "albaGUIBusyInfo.h"
#include "albaProgressBarHelper.h"
#include "wx/bitmap.h"
#include "wx/sizer.h"
#include "wx/window.h"

#define SPACING_PERCENTAGE_BOUNDS 0.1
#define MAX_UNDOLIST_SIZE 25

enum INIT_MODALITY_TYPE
{
  GLOBAL_INIT = 0,
  RANGE_INIT,
	LOADSEGM_INIT,
	LOADMASK_INIT
};

enum EDIT_MODALITY_TYPE
{
	DRAW_EDIT = 0,
	FILL_EDIT,
	CONNECTIVITY_3D,
	SWITCH_PLANE,
};

static int glo_CurrVolDims[3] = {0,0,0};          //<Used to load only volume with the specified dimensions
static double glo_CurrVolSpacing[3] = {0,0,0};          //<Used to load only volume with the specified spacing
static albaVME *glo_CurrSeg = NULL;

//----------------------------------------------------------------------------
albaCxxTypeMacro(albaOpSegmentation);

//----------------------------------------------------------------------------
albaOpSegmentation::albaOpSegmentation(const albaString &label, int disableInit) : albaOp(label)
{
  m_OpType	= OPTYPE_OP;
  m_Canundo	= true;  

  m_Volume = NULL;
  m_VolumeDims[0] = m_VolumeDims[1] = m_VolumeDims[2] = 0;
  m_VolumeSpacing[0] = m_VolumeSpacing[1] = m_VolumeSpacing[2] = 0.0;
  m_VolumeBounds[0] = m_VolumeBounds[1] = m_VolumeBounds[2] = m_VolumeBounds[3] = m_VolumeBounds[4] = m_VolumeBounds[5] = 0.0;
	m_SliceIndexByPlane[0] = m_SliceIndexByPlane[1] = m_SliceIndexByPlane[2] = 1;
  m_OldSlicePlane = m_GUISlicePlane = m_SlicePlane =  XY;
	m_OldSliceIndex = m_GUISliceIndex = m_SliceIndex = 1;

  m_NumSliceSliderEvents = 0;
  m_SliceSlider = NULL;

	m_ShowLabels = true;
	m_DisableInit = disableInit;
	if(m_DisableInit)
		m_CurrentPhase = EDIT_SEGMENTATION;
	else
		m_CurrentPhase = INIT_SEGMENTATION;

  m_Dialog       = NULL;
  m_View         = NULL;      
  m_LutGui = NULL;
  m_SnippetsGui = NULL;

  m_LutWidget = NULL;
  m_LutSlider = NULL;
  m_ColorLUT  = NULL;

  m_OldVolumeParent = NULL;
  m_OutputSurface      =NULL;

  m_ThresholdTool = NULL;
  m_EditTool = NULL;
	
	m_AppendingOpGui = NULL;

	for (int i = 0; i < 2; i++)
	{
		m_SegmentationOperationsGui[i] = NULL;
	}

	m_SegmentationVolume = NULL;

  //////////////////////////////////////////////////////////////////////////
  //Manual initializations
  m_BrushShape = CIRCLE_BRUSH_SHAPE;
  m_BrushSize = 1;
  m_FillThesholdPerc = 10;

  m_BrushSizeSlider = NULL;
  m_OldSelectedView = NULL;
	 
 
	//////////////////////////////////////////////////////////////////////////
  //Automatic initializations
	m_AutomaticMouseThreshold = m_Threshold[0] = m_Threshold [1]= 0.0;
	m_CurrentRange = 0;
	m_IgnoreRangeSelEvent = false;
  m_RangesGuiList = NULL;
  m_AutomaticThresholdTextActor = NULL;
  m_AutomaticThresholdTextMapper = NULL;
  m_AutomaticSliceTextActor = NULL;
  m_AutomaticSliceTextMapper = NULL;
  m_AutomaticScalarTextActor = NULL;
  m_AutomaticScalarTextMapper = NULL;
  m_InitModality = GLOBAL_INIT;

  //////////////////////////////////////////////////////////////////////////
	m_BrushFillErase = 0;
	m_AutofillOnRelease = true;


  m_SliceBackup = NULL;
  m_LastMouseMovePointID = 0;

  m_OldAutomaticThreshold = MAXINT;
  m_OldAutomaticUpperThreshold = MAXINT;

  m_ManualSegmentationTools  = DRAW_EDIT;
  m_ManualBucketActions = 0;
	m_TriplePass = false;
}
//----------------------------------------------------------------------------
albaOpSegmentation::~albaOpSegmentation()
{
	m_CursorImages.clear();
}
//----------------------------------------------------------------------------
bool albaOpSegmentation::InternalAccept(albaVME *node)
{
  return (node && node->IsA("albaVMEVolumeGray") && node->GetOutput()->GetVTKData() && node->GetOutput()->GetVTKData()->IsA("vtkImageData") );
}
//----------------------------------------------------------------------------
albaOp *albaOpSegmentation::Copy()   
{
  return (new albaOpSegmentation(m_Label,m_DisableInit));
}
//----------------------------------------------------------------------------
void albaOpSegmentation::OpRun()   
{  
  //////////////////////////////////////////////////////////////////////////
  //Initialize of the volume matrix to the identity
  m_Volume=albaVMEVolumeGray::SafeDownCast(m_Input);

  m_Volume->Update();
  m_Matrix = m_Volume->GetMatrixPipe()->GetMatrix();
  albaMatrix matrixNoTransf;
  matrixNoTransf.Identity();

  m_Volume->SetAbsMatrix(matrixNoTransf);
  m_Volume->GetOutput()->Update();
  //////////////////////////////////////////////////////////////////////////

  // interface:
	InitVolumeDimensions();

  CreateOpDialog();
  InitializeView();

  m_OldVolumeParent = m_Volume->GetParent();

  // the picking goes through the volume during the segmentation
  bool volumePickable = m_Volume->GetPickable();
  m_Volume->SetPickable(false);

  m_View->VmeAdd(m_Volume);
  
  Init();

  int result = m_Dialog->ShowModal() == albaDIALOG_OK ? OP_RUN_OK : OP_RUN_CANCEL;

  DeleteOpDialog();
  m_Volume->SetPickable(volumePickable);
  m_Volume->SetMatrix(m_Matrix);
  m_Volume->GetOutput()->Update();
  OpStop(result);
}
//----------------------------------------------------------------------------
void albaOpSegmentation::OpDo()
{
	//GENERATIN SURFACE OUTPUT
  albaGUIBusyInfo wait("Wait! Generating Surface Output", m_TestMode);

	if (m_CurrentPhase == INIT_SEGMENTATION)
	{
		if (m_InitModality == GLOBAL_INIT)
			m_Helper.VolumeThreshold(m_Threshold);
		else if (m_InitModality == RANGE_INIT)
			m_Helper.VolumeThreshold(&m_RangesVector);
	}
	  
  vtkALBASmartPointer<vtkALBAVolumeToClosedSmoothSurface> volToSurface;
  albaProgressBarHelper progressHelper;
  progressHelper.SetTextMode(m_TestMode);
  progressHelper.BindToVTKFilter(volToSurface);
  volToSurface->SetInputData(m_SegmentationVolume->GetOutput()->GetVTKData());
  volToSurface->SetContourValue(127.5);
  volToSurface->Update();
  
  vtkPolyData *surface;
  surface=vtkPolyData::SafeDownCast(volToSurface->GetOutput());

  //Generating Surface VME
  albaNEW(m_OutputSurface);
  albaString surfaceName = albaString::Format("Segmentation Surface (%s)", m_Volume->GetName());
  m_OutputSurface->SetName(surfaceName);
  m_OutputSurface->SetData(surface,albaVMEVolumeGray::SafeDownCast(m_Input)->GetTimeStamp());
  m_OutputSurface->ReparentTo(m_Input);
  m_OutputSurface->Modified();
	m_OutputSurface->Update();
	GetLogicManager()->VmeShow(m_OutputSurface, true);
	vtkDEL(surface);
	albaDEL(m_OutputSurface);

  albaOp::OpDo();
}
//----------------------------------------------------------------------------
void albaOpSegmentation::OpUndo()
{
  if (m_SegmentationVolume)
  {
    m_SegmentationVolume->ReparentTo(NULL);
    albaDEL(m_SegmentationVolume);
  }
  if (m_OutputSurface)
  {
    m_OutputSurface->ReparentTo(NULL);
    albaDEL(m_OutputSurface);
  }

	GetViewManager()->CameraUpdate();
}
//----------------------------------------------------------------------------
void albaOpSegmentation::OpStop(int result)
{
  //remove vme now on cancel on ok vme will be removed by opdo method
  if (result == OP_RUN_CANCEL)
  {
    if (m_SegmentationVolume)
    {
			m_SegmentationVolume->ReparentTo(NULL);
      albaDEL(m_SegmentationVolume);
    }
  }

  NotifyOpEnd(result);
}

// INITIALIZATION ////////////////////////////////////////////////////////////

//----------------------------------------------------------------------------
void albaOpSegmentation::InitializeView()
{
	m_View->SetTextureInterpolate(false);
	m_View->SetTrilinearInterpolation(false);

	// setting Visual pipes
	m_View->PlugVisualPipe("albaVMEVolumeGray", "albaPipeVolumeOrthoSlice");
	m_View->PlugVisualPipe("albaVMEImage", "albaPipeImage3D");
	m_View->PlugVisualPipe("albaVMESurface", "albaPipeSurfaceSlice");
}
//----------------------------------------------------------------------------
void albaOpSegmentation::Init()
{
	InitMouseCursors();
	InitSegmentationVolume();
	InitializeTools();
	UpdateWindowing();
	UpdateSliderValidator();
	InitRanges();

	m_Helper.SetVolumes(m_Volume, m_SegmentationVolume);
	m_View->VmeShow(m_Volume, true);
	m_View->VmeSegmentationShow(m_SegmentationVolume, true);

	OnSelectSlicePlane();
	OnUpdateSlice();

	if (m_DisableInit)
		OnEditStep();
	else
		OnChangeInitModality();
	
	UpdateSliceLabel();
}
//----------------------------------------------------------------------------
void albaOpSegmentation::InitSegmentationVolume()
{
	albaNEW(m_SegmentationVolume);
	glo_CurrSeg = m_SegmentationVolume;

	albaString volumeName = albaString::Format("Segmentation Output (%s)", m_Volume->GetName());
	m_SegmentationVolume->SetName(volumeName);
	//lutPreset(4, m_SegmentationVolume->GetMaterial()->m_ColorLut);
	/*
	m_SegmentationVolume->GetMaterial()->m_ColorLut->SetTableRange(0, 255);
	m_SegmentationVolume->GetMaterial()->UpdateFromTables();
	*/
	vtkLookupTable *lut = m_SegmentationVolume->GetMaterial()->m_ColorLut;
	if (lut)
	{
		lut->SetNumberOfTableValues(4);
		lut->SetTableValue(0, 0.0, 0.0, 0.0, 0.0);
		lut->SetTableValue(1, 0.3, 0.1, 0.1, 1.0);
		lut->SetTableValue(2, 0.05, 0.25, 0.9, 1.0);
		lut->SetTableValue(3, 0.0, 0.0, 0.95, 1.0);
		lut->SetTableRange(0, 255);
		m_SegmentationVolume->GetMaterial()->UpdateFromTables();
	}

	vtkDataSet *volData = m_Volume->GetOutput()->GetVTKData();
	vtkDataSet *segData = volData->NewInstance();
	segData->DeepCopy(volData);

	//Workaround we add an epsilon to ensure segmentation volume is always visible
	//albaViewSegmentation slices adds the same amount to the slice to compensate
	double newOrigin[3];
	((vtkImageData *)volData)->GetOrigin(newOrigin);
	newOrigin[0] += 0.0001;
	newOrigin[1] -= 0.0001;
	newOrigin[2] -= 0.0001;
	((vtkImageData *)segData)->SetOrigin(newOrigin);

	vtkDataArray *volScalars = volData->GetPointData()->GetScalars();
	vtkUnsignedCharArray *segScalars;
	vtkNEW(segScalars);
	segScalars->SetNumberOfTuples(volScalars->GetNumberOfTuples());
	segData->GetPointData()->SetScalars(segScalars);
	m_SegmentationVolume->SetData(segData, m_Volume->GetTimeStamp());

	m_SegmentationVolume->ReparentTo(m_Volume);
	m_SegmentationVolume->Update();

	m_View->VmeAdd(m_SegmentationVolume);
}
//----------------------------------------------------------------------------
void albaOpSegmentation::InitializeTools()
{
	assert(m_View);
	m_View->SetCanSpin(false);

	// the main mouse works on the view of the dialog: its events reach the PER of the interaction manager
	m_OldSelectedView = GetViewManager()->GetSelectedView();
	GetLogicManager()->SelectView(m_View);

	albaNEW(m_ThresholdTool);
	m_ThresholdTool->OperateOnlyOn(m_View->GetRWI());
	m_ThresholdTool->SetListener(this);

	albaNEW(m_EditTool);
	m_EditTool->OperateOnlyOn(m_View->GetRWI());
	m_EditTool->SetListener(this);

	GetPositionalEventRouter()->PushTool(m_ThresholdTool);
}
//----------------------------------------------------------------------------
void albaOpSegmentation::InitVolumeDimensions()
{
	vtkDataSet *inputDataSet = vtkDataSet::SafeDownCast(albaVMEVolumeGray::SafeDownCast(m_Volume)->GetOutput()->GetVTKData());

	if (inputDataSet)
	{
		inputDataSet->GetBounds(m_VolumeBounds);

		vtkImageData *sp = vtkImageData::SafeDownCast(inputDataSet);
		sp->GetDimensions(m_VolumeDims);
		sp->GetDimensions(glo_CurrVolDims);

		//Setting start slicing on the center of the volume
		for (int i = 0; i < 3; i++)
			m_SliceIndexByPlane[i] = m_VolumeDims[i] / 2;


		sp->GetSpacing(m_VolumeSpacing);
		sp->GetSpacing(glo_CurrVolSpacing);
	}
}

//----------------------------------------------------------------------------
void albaOpSegmentation::InitRanges()
{
	if (!m_DisableInit)
	{
		//Store the parameters
		AutomaticInfoRange range;
		range.m_StartSlice = 1;
		range.m_EndSlice = m_VolumeDims[2];
		range.m_Threshold[0] = m_Threshold[0];
		range.m_Threshold[1] = m_Threshold[1];

		m_RangesVector.push_back(range);

		m_RangesGuiList->Append(albaString::Format("[%d,%d] low:%.1f high:%.1f", range.m_StartSlice, range.m_EndSlice, m_Threshold[0], m_Threshold[1]));
		m_RangesGuiList->Select(0);
	}
}

// DIALOG GUI
//----------------------------------------------------------------------------
void albaOpSegmentation::CreateOpDialog()
{
	//////////////////////////////////////////////////////////////////////////
	// Dialog

	// ...................................
	// .                 .               .
	// .                 .               .
	// .     View        .   GuiDialog   .
	// .                 .               .
	// ...................               .
	// .   LutSlider     .               .
	// ...................................

	// ...................................
	// . Progress . SnipLabs   . Ok/Canc .
	// ...................................

	m_Dialog = new albaGUIDialog(m_Label.GetCStr(), albaCLOSEWINDOW);
	m_Dialog->SetListener(this);

	m_GuiDialog = new albaGUI(this);

	// the labels of the view are placed in pixels: the view keeps this size
	int viewSize[2] = { 800, 800 };

	//////////////////////////////////////////////////////////////////////////
	// Lut Slider, under the view
	m_LutGui = new albaGUI(this);
	m_LutSlider = new albaGUILutSlider(m_LutGui, -1, viewSize[0], 24, true);
	m_LutSlider->SetListener(this);
	m_LutGui->Add(m_LutSlider);

	//////////////////////////////////////////////////////////////////////////
	//Create rendering view, with the lut slider under it and the gui at its right
	m_View = new albaViewSliceSegmentation("View Segmentation Slice");
	m_Dialog->AddView(m_View, m_LutGui, m_GuiDialog);
	m_View->SetMinSize(viewSize[0], viewSize[1]);
	m_View->GetGui();

	m_View->VmeAdd(m_Input->GetRoot()); //add Root

	int labelOffset[2] = { 110, 15 };

	//////////////////////////////////////////////////////////////////////////
	// Label to indicate the threshold of the slice  
	vtkNEW(m_AutomaticThresholdTextMapper);
	m_AutomaticThresholdTextMapper->SetInput("Threshold  = ");
	m_AutomaticThresholdTextMapper->GetTextProperty()->SetColor(0.0, 1.0, 1.0);
	
	vtkNEW(m_AutomaticThresholdTextActor);
	m_AutomaticThresholdTextActor->SetMapper(m_AutomaticThresholdTextMapper);
	m_AutomaticThresholdTextActor->SetPosition(3, viewSize[1] - labelOffset[1]);
	m_AutomaticThresholdTextActor->GetProperty()->SetColor(1.0, 0.0, 0.0);

	m_View->GetFrontRenderer()->AddActor(m_AutomaticThresholdTextActor);

	//////////////////////////////////////////////////////////////////////////
	// Label to indicate the scalar value

	vtkNEW(m_AutomaticScalarTextMapper);
	m_AutomaticScalarTextMapper->SetInput("Scalar  = ");
	m_AutomaticScalarTextMapper->GetTextProperty()->SetColor(0.0, 1.0, 0.0);

	vtkNEW(m_AutomaticScalarTextActor);
	m_AutomaticScalarTextActor->SetMapper(m_AutomaticScalarTextMapper);
	m_AutomaticScalarTextActor->SetPosition(viewSize[0] - labelOffset[0], viewSize[1] - labelOffset[1]);
	m_AutomaticScalarTextActor->GetProperty()->SetColor(0.0, 1.0, 0.0);

	m_View->GetFrontRenderer()->AddActor(m_AutomaticScalarTextActor);

	//////////////////////////////////////////////////////////////////////////
	// Label to indicate the current slice

	vtkNEW(m_AutomaticSliceTextMapper);
	albaString text = albaString::Format("Slice = %d of %d", m_GUISliceIndex, m_VolumeDims[m_SlicePlane]);

	m_AutomaticSliceTextMapper->SetInput(text);
	m_AutomaticSliceTextMapper->GetTextProperty()->SetColor(1.0, 1.0, 0.0);

	vtkNEW(m_AutomaticSliceTextActor);
	m_AutomaticSliceTextActor->SetMapper(m_AutomaticSliceTextMapper);
	m_AutomaticSliceTextActor->SetPosition(viewSize[0] - labelOffset[0], 5);
	m_AutomaticSliceTextActor->GetProperty()->SetColor(1.0, 1.0, 0.0);

	m_View->GetFrontRenderer()->AddActor(m_AutomaticSliceTextActor);
	//////////////////////////////////////////////////////////////////////////

	//InitializeTools();

	// Display window
	m_View->m_Rwi->SetSize(0, 0, viewSize[0], viewSize[1]);
	m_View->m_Rwi->Show(true);

	m_LutSlider->Update();

	albaVMEOutputVolume *volumeOutput = albaVMEOutputVolume::SafeDownCast(m_Volume->GetOutput());
	m_ColorLUT = volumeOutput->GetMaterial()->m_ColorLut;

	//////////////////////////////////////////////////////////////////////////
	// Suggestions and Ok/Cancel buttons, under the view and the gui
	m_SnippetsText = " Ctrl + 'Left Click' select lower threshold. | Alt + 'Left Click' select upper threshold.";
	m_SnippetsGui = new albaGUI(this);
	m_SnippetsGui->BeginRow();
	m_SnippetsGui->SetBackgroundColor(albaColor(254, 221, 134));
	m_SnippetsGui->Label(&m_SnippetsText, true);
	m_SnippetsGui->ResetBackgroundColor();
	m_SnippetsGui->Button(ID_OK, "Ok");
	m_SnippetsGui->Button(ID_CANCEL, "Cancel");
	m_SnippetsGui->EndRow();
	m_Dialog->Add(m_SnippetsGui);

	//////////////////////////////////////////////////////////////////////////
	// GuiDialog

	m_GuiDialog->Divider();

	//m_GuiDialog->Bool(ID_ENABLE_TRILINEAR_INTERPOLATION,"Interpolation",&m_TrilinearInterpolationOn,1,"Enable/Disable tri-linear interpolation on slices");

	CreateSliceNavigationGui();
	if (!m_DisableInit)
		CreateInitSegmentationGui();
	else
		m_Threshold[0] = m_Threshold[1] = VTK_DOUBLE_MAX;
	CreateEditSegmentationGui();

	//////////////////////////////////////////////////////////////////////////
	// Segmentation Operations Phase Buttons
	if (!m_DisableInit)
	{
		m_GuiDialog->TwoButtons(ID_BUTTON_INIT, ID_BUTTON_EDIT, "Init", "Edit", GUI_EXPAND_WIDTH);
		m_GuiDialog->Enable(ID_BUTTON_INIT, false);
		m_GuiDialog->Enable(ID_BUTTON_EDIT, true);
		m_GuiDialog->Divider(1);
	}

	// Add Operation Phase Gui
	m_AppendingOpGui = new albaGUI(NULL);
	if(m_DisableInit)
		m_AppendingOpGui->AddGui(m_SegmentationOperationsGui[EDIT_SEGMENTATION]);
	else
		m_AppendingOpGui->AddGui(m_SegmentationOperationsGui[INIT_SEGMENTATION]);

	m_GuiDialog->AddGui(m_AppendingOpGui);

	//////////////////////////////////////////////////////////////////////////
	m_GuiDialog->FitGui();
	m_GuiDialog->Update();

	UpdateWindowing();
}
//----------------------------------------------------------------------------
void albaOpSegmentation::CreateSliceNavigationGui()
{
	if (!m_GuiDialog)
		return;

	m_GuiDialog->Label("View", true);

	////////////////////////////////////////////////////////////////////////
	// SLICE SLIDER

	m_SliceSlider = m_GuiDialog->Slider(ID_SLICE_SLIDER, "Slice", &m_GUISliceIndex, 1, m_VolumeDims[2], "", true, GUI_EXPAND_WIDTH, true);

	//////////////////////////////////////////////////////////////////////////
	// SLICE PLANES

	albaString planes[3]{ "YZ","XZ","XY" };

	m_GuiDialog->Radio(ID_SLICE_PLANE, "Plane: ", &m_GUISlicePlane, 3, planes, 3, "Slice Plane");

	//////////////////////////////////////////////////////////////////////////

	m_GuiDialog->Bool(ID_SHOW_LABELS, "Show labels", &m_ShowLabels, 1);
	m_GuiDialog->Divider(1);
}
//----------------------------------------------------------------------------
void albaOpSegmentation::CreateInitSegmentationGui()
{
	albaGUI *currentGui = new albaGUI(this);

	////////////////////////////////////////////////////////////////////////
	// THRESHOLD TYPE Selection

	currentGui->Label("Init Modality type", true);

	albaString choices[4] = { "Global","Z-Split", "Load", "Mask" };
	currentGui->Radio(ID_INIT_MODALITY, "", &m_InitModality, 4, choices, 2);
	currentGui->Divider(1);

	// THRESHOLD GLOBAL

	currentGui->Label("Threshold", true);

	std::vector<const char*> increaseLabels = { "+","+","+" };
	std::vector<const char*> decreaseLabels = { "-","-","-" };

	double sr[2];
	m_Volume->GetOutput()->GetVTKData()->GetScalarRange(sr);

	// Threshold 
	//[ + ] [ + ] [ + ]
	//[min][range][max]
	//[ - ] [ - ] [ - ] 
	m_Threshold[0] = ceil((sr[0] + sr[1]) / 2);
	m_Threshold[1] = sr[1];
	m_ThresholdSlider = new albaGUILutSlider(currentGui, -1, 300, 24, true);
	m_ThresholdSlider->SetListener(this);
	m_ThresholdSlider->SetText(1, "Threshold");
	m_ThresholdSlider->SetRange(sr);
	m_ThresholdSlider->SetSubRange(m_Threshold);

	std::vector<int> increaseTrIDs = { ID_AUTO_INC_MIN_THRESHOLD, ID_AUTO_INC_MIDDLE_THRESHOLD,ID_AUTO_INC_MAX_THRESHOLD };
	currentGui->MultipleButtons(3, 3, increaseTrIDs, increaseLabels);

	currentGui->Add(m_ThresholdSlider);

	std::vector<int> decreaseTrIDs = { ID_AUTO_DEC_MIN_THRESHOLD, ID_AUTO_DEC_MIDDLE_THRESHOLD, ID_AUTO_DEC_MAX_THRESHOLD };
	currentGui->MultipleButtons(3, 3, decreaseTrIDs, decreaseLabels);
	currentGui->Divider(1);

	// THRESHOLD RANGES

	currentGui->Label("Slice split settings:", true);

	m_RangesGuiList = currentGui->ListBox(ID_RANGE_SELECTION, "");
	currentGui->TwoButtons(ID_SPLIT_RANGE, ID_REMOVE_RANGE, ("Split"), "Remove");
	currentGui->Divider(1);

	// LOAD SEGMENTATION

	currentGui->Label("Mask Settings:",1);
	currentGui->Bool(ID_TRIPLE_PASS, "Reduce Glitch", &m_TriplePass, true);
	currentGui->Divider(1);
	currentGui->Label("");

	currentGui->Button(ID_LOAD, "Load");
	currentGui->Divider(1);

	m_SegmentationOperationsGui[INIT_SEGMENTATION] = currentGui;
}
//----------------------------------------------------------------------------
void albaOpSegmentation::CreateEditSegmentationGui()
{
	albaGUI *currentGui = new albaGUI(this);



	//////////////////////////////////////////////////////////////////////////
	// Plane switch section

	currentGui->Label("Plane switch", true);

	std::vector<const char*> switchLabels = { "YZ", "XZ", "XY" };
	std::vector<int> switchIds = { ID_SWITCH_TO_YZ, ID_SWITCH_TO_XZ, ID_SWITCH_TO_XY };

	currentGui->MultipleButtons(3, 3, switchIds, switchLabels);
	currentGui->Divider(1);

	/////////////////////////////////////////////////////////////////////////
	// Hint
	currentGui->HintBox(NULL, "Change Slice: \nAlt + Shift + 'Mouse Scroll' or \n'PageUp/PageDown'");

	//////////////////////////////////////////////////////////////////////////
	// Tool Selection

	currentGui->Label("Tools", true);

	std::vector<const char*> toolLabels = { "Brush", "Fill", "3D Connectivity" };
	std::vector<const char*> toolImageNames = { "TOOL_PEN" , "TOOL_FILL", "TOOL_CONNECTIVITY" };
	std::vector<int> toolIds = { ID_MANUAL_TOOLS_BRUSH, ID_MANUAL_TOOLS_FILL, ID_MANUAL_TOOLS_3D_CONNECTIVITY };

	currentGui->MultipleImageButtons(3, 3, toolIds, toolLabels, toolImageNames);
	currentGui->Divider(1);

	//////////////////////////////////////////////////////////////////////////
	// Brush Editing options

	currentGui->Label("Brush Options", true);

	albaString shapes[2] = { "circle" , "square" };
	currentGui->Radio(ID_MANUAL_BRUSH_SHAPE, "Shape", &m_BrushShape, 2, shapes, 2);

	m_BrushSize = 10;
	m_BrushSizeSlider = currentGui->Slider(ID_MANUAL_BRUSH_SIZE, "Size (unit)", &m_BrushSize, 1, int(min(m_VolumeDims[0], m_VolumeDims[1]) / 4), "", true, GUI_EXPAND_WIDTH);

	currentGui->Bool(ID_MANUAL_AUTOFILL_ON_RELASE, "Autofill on release", &m_AutofillOnRelease, 1);
	currentGui->Divider(1);

	//////////////////////////////////////////////////////////////////////////
	// Fill Editing options
	currentGui->Label("Fill Options", true);
	currentGui->Slider(ID_MANUAL_FILL_THRESHOLD, "Thresh %", &m_FillThesholdPerc, 1, 20, "", true, GUI_EXPAND_WIDTH);
	currentGui->Divider(1);
	currentGui->Button(ID_MANUAL_COPY_FROM_LAST_SLICE, "Copy from last slice");
	currentGui->TwoButtons(ID_MANUAL_UNDO, ID_MANUAL_REDO, "Undo", "Redo");

	m_SegmentationOperationsGui[EDIT_SEGMENTATION] = currentGui;
	EnableEditOptions(true, false);
}

//----------------------------------------------------------------------------
void albaOpSegmentation::EnableDisableGuiRange()
{
	bool rightModality = m_InitModality == RANGE_INIT;
	bool notBorder = !(m_SliceIndex == m_RangesVector[m_CurrentRange].m_StartSlice || m_SliceIndex == m_RangesVector[m_CurrentRange].m_EndSlice);

	m_SegmentationOperationsGui[INIT_SEGMENTATION]->Enable(ID_SPLIT_RANGE, rightModality && notBorder);
	m_SegmentationOperationsGui[INIT_SEGMENTATION]->Enable(ID_REMOVE_RANGE, rightModality && m_RangesVector.size() > 1);
	m_SegmentationOperationsGui[INIT_SEGMENTATION]->Enable(ID_RANGE_SELECTION, rightModality);
}
//----------------------------------------------------------------------------
void albaOpSegmentation::EnableEditOptions(bool brushOptions, bool fillOptions)
{
	albaGUI *gui = m_SegmentationOperationsGui[EDIT_SEGMENTATION];
	if (!gui)
		return;
	gui->Enable(ID_MANUAL_BRUSH_SHAPE, brushOptions);
	gui->Enable(ID_MANUAL_BRUSH_SIZE, brushOptions);
	gui->Enable(ID_MANUAL_AUTOFILL_ON_RELASE, brushOptions);
	gui->Enable(ID_MANUAL_FILL_THRESHOLD, fillOptions);
}
//----------------------------------------------------------------------------
void albaOpSegmentation::SetSnippet(const char *text)
{
	m_SnippetsText = text;
	if (m_SnippetsGui)
		m_SnippetsGui->Update();
}

//----------------------------------------------------------------------------
void albaOpSegmentation::DeleteOpDialog()
{
	// the tools are removed and the previous view selected again before the view is deleted
	if (m_ThresholdTool)
	{
		GetPositionalEventRouter()->PopTool(m_ThresholdTool);
		GetPositionalEventRouter()->PopTool(m_EditTool);
		GetLogicManager()->SelectView(m_OldSelectedView);
	}
	albaDEL(m_ThresholdTool);
	albaDEL(m_EditTool);

	m_Volume->Update();
	m_View->VmeSegmentationShow(m_SegmentationVolume, false);
	m_View->VmeRemove(m_SegmentationVolume);
	m_View->VmeShow(m_Volume, false);
	m_View->VmeRemove(m_Volume);
	m_View->VmeRemove(m_Volume->GetRoot());

	//////////////////////////////////////////////////////////////////////////
	//Remove the threshold label
	if (m_AutomaticThresholdTextActor)
		m_View->GetFrontRenderer()->RemoveActor(m_AutomaticThresholdTextActor);
	vtkDEL(m_AutomaticThresholdTextActor);
	vtkDEL(m_AutomaticThresholdTextMapper);

	//////////////////////////////////////////////////////////////////////////
	//Remove the scalar label
	if (m_AutomaticScalarTextActor)
		m_View->GetFrontRenderer()->RemoveActor(m_AutomaticScalarTextActor);
	vtkDEL(m_AutomaticScalarTextActor);
	vtkDEL(m_AutomaticScalarTextMapper);

	//////////////////////////////////////////////////////////////////////////
	//Remove the slice label
	if (m_AutomaticSliceTextActor)
		m_View->GetFrontRenderer()->RemoveActor(m_AutomaticSliceTextActor);
	vtkDEL(m_AutomaticSliceTextActor);
	vtkDEL(m_AutomaticSliceTextMapper);

	//cppDEL(m_View);      
	cppDEL(m_LutWidget);

	cppDEL(m_SegmentationOperationsGui[INIT_SEGMENTATION]);
	cppDEL(m_SegmentationOperationsGui[EDIT_SEGMENTATION]);

	albaDEL(m_View);
	cppDEL(m_AppendingOpGui);
	cppDEL(m_GuiDialog);
	cppDEL(m_Dialog);

	// deleted with the dialog and its guis
	m_LutGui = m_SnippetsGui = NULL;
	m_LutSlider = m_ThresholdSlider = NULL;
	m_SliceSlider = m_BrushSizeSlider = NULL;

}

// UPDATE ////////////////////////////////////////////////////////////////////
//----------------------------------------------------------------------------
void albaOpSegmentation::UpdateWindowing()
{
	albaVMEOutputVolume *volumeOutput = albaVMEOutputVolume::SafeDownCast(m_Volume->GetOutput());
	double sr[2];
	volumeOutput->GetVTKData()->GetScalarRange(sr);
	mmaVolumeMaterial *material = volumeOutput->GetMaterial();
	if (material->GetTableRange()[1] < material->GetTableRange()[0])
	{
		material->SetTableRange(sr);
		material->UpdateProp();
	}
	m_LutSlider->SetRange(sr);
	m_LutSlider->SetSubRange(material->GetTableRange());
}
//----------------------------------------------------------------------------
void albaOpSegmentation::UpdateSliderValidator()
{
	int sliceMax = m_VolumeDims[m_SlicePlane];

	m_SliceSlider->SetRange(1, sliceMax);
	SetSlicingIndexes(m_SlicePlane, m_SliceIndexByPlane[m_SlicePlane]);
	m_GuiDialog->Update();
}
//----------------------------------------------------------------------------
void albaOpSegmentation::UpdateSlice()
{
	double posNew[3];
	UpdateThresholdLabel();
	UpdateSliceLabel();
	GetSliceOrigin(posNew);
	m_View->SetSlice(posNew);
	m_GuiDialog->Update();
	m_SliceIndexByPlane[m_SlicePlane] = m_SliceIndex;
}
//----------------------------------------------------------------------------
void albaOpSegmentation::UpdateSliceLabel()
{
	// Update slice text actor   
	albaString text = albaString::Format("Slice = %d of %d", m_SliceIndex, m_VolumeDims[m_SlicePlane]);
	m_AutomaticSliceTextMapper->SetInput(text);
}
//----------------------------------------------------------------------------
void albaOpSegmentation::UpdateThresholdLabel()
{
	if (m_CurrentPhase == INIT_SEGMENTATION && (m_InitModality != LOADSEGM_INIT))
	{
		albaString text = albaString::Format("Threshold low:%.1f high:%.1f", m_Threshold[0], m_Threshold[1]);
		m_AutomaticThresholdTextMapper->SetInput(text.GetCStr());
	}
	else
		m_AutomaticThresholdTextMapper->SetInput("");
}
//----------------------------------------------------------------------------
void albaOpSegmentation::UpdateThresholdRealTimePreview()
{
	if (m_InitModality == GLOBAL_INIT || m_InitModality == RANGE_INIT)
		m_Helper.SliceThreshold(m_Threshold);

	m_View->CameraUpdate();
}


// EVENTS ////////////////////////////////////////////////////////////////////
//----------------------------------------------------------------------------
void albaOpSegmentation::OnEvent(albaEventBase *alba_event)
{
	if (albaEvent *e = albaEvent::SafeDownCast(alba_event))
	{
		if (e->GetSender() == m_SegmentationOperationsGui[INIT_SEGMENTATION])
			OnInitEvent(e);
		else if (e->GetSender() == m_SegmentationOperationsGui[EDIT_SEGMENTATION])
			OnEditSegmentationEvent(e);
		else switch (e->GetId())
		{
		case KEY_PRESSED:
		case KEY_RELEASED:
			OnKeyEvent(e);
			break;
		case MOUSE_WHEEL:
		if (e->GetSender() == m_EditTool) // wheel with SHIFT in the view
		{
			// Shift+Alt Change Slice
			if (m_EditTool->GetAltDown())
			{
				if (e->GetArg() < 0)
				{
					SliceNext();
					SetCursor(CUR_SLICE_UP);
				}
				else
				{
					SlicePrev();
					SetCursor(CUR_SLICE_DOWN);
				}
			}
			else if (m_CurrentPhase == EDIT_SEGMENTATION)
			{
				if (m_ManualSegmentationTools == DRAW_EDIT) //BRUSH SIZE
				{
					if (e->GetArg() < 0)
						m_BrushSize++;
					else
						m_BrushSize--;

					RestoreSliceBackup();
					m_Helper.DrawBrush((double *)e->GetPointer(), m_SlicePlane, m_BrushSize, m_BrushShape, m_BrushFillErase);
				}
				else //FILLER
				{
					if (e->GetArg() < 0)
						m_FillThesholdPerc++;
					else
						m_FillThesholdPerc--;
				}
				m_View->CameraUpdate();
				m_SegmentationOperationsGui[EDIT_SEGMENTATION]->Update();
			}
		}
		break;
		case MOUSE_MOVE:
		{
			m_View->GetRWI()->SetFocus();
			
			if (e->GetSender() == m_ThresholdTool)
			{
				m_AutomaticMouseThreshold = e->GetDouble();
				albaString text = albaString::Format("Scalar = %.3f", m_AutomaticMouseThreshold);
				m_AutomaticScalarTextMapper->SetInput(text.GetCStr());
			}
			else if (e->GetSender() == m_EditTool)
			{
					if (m_ManualSegmentationTools == DRAW_EDIT) 
					{
						RestoreSliceBackup();
						if (e->GetArg())
							m_Helper.DrawBrush((double *)e->GetPointer(), m_SlicePlane, m_BrushSize, m_BrushShape, m_BrushFillErase);
					}
			}
			m_View->CameraUpdate();
		}
		break;
		case MOUSE_UP:
			if (m_Helper.IsDrawing())
			{
				m_Helper.EndDrawing(m_AutofillOnRelease);
				m_View->CameraUpdate();
				CreateSliceBackup();
			}
			break;
		case ID_BUTTON_EDIT:
			OnEditStep();
			break;
		case ID_BUTTON_INIT:
			OnPreviousStep();
			break;
		case ID_SLICE_SLIDER:
			SetSlicingIndexes(m_SlicePlane, m_GUISliceIndex);
			OnUpdateSlice();
			break;
		case ID_SLICE_PLANE:
			SetSlicingIndexes(m_GUISlicePlane, m_GUISliceIndex);
			OnSelectSlicePlane();
			break;
		case ID_SHOW_LABELS:
		{
			if (m_ShowLabels)
			{
				m_View->GetFrontRenderer()->AddActor(m_AutomaticThresholdTextActor);
				m_View->GetFrontRenderer()->AddActor(m_AutomaticScalarTextActor);
				m_View->GetFrontRenderer()->AddActor(m_AutomaticSliceTextActor);
			}
			else
			{
				m_View->GetFrontRenderer()->RemoveActor(m_AutomaticThresholdTextActor);
				m_View->GetFrontRenderer()->RemoveActor(m_AutomaticScalarTextActor);
				m_View->GetFrontRenderer()->RemoveActor(m_AutomaticSliceTextActor);
			}
			m_View->CameraUpdate();
		}
		break;
		case VME_PICKED:
			OnPickingEvent(e);
		break;
		case VME_PICKING:
			if (m_CurrentPhase == EDIT_SEGMENTATION && m_ManualSegmentationTools == DRAW_EDIT)
			{
				m_Helper.DrawBrush((double *)e->GetPointer(), m_SlicePlane, m_BrushSize, m_BrushShape, m_BrushFillErase);
				m_View->CameraUpdate();
			}
			break;
		case ID_OK:
			if (m_CurrentPhase == EDIT_SEGMENTATION)
			{
				SetSlicingIndexes(m_SlicePlane, m_SliceIndex);
				OnUpdateSlice();
			}
			m_Dialog->EndModal(albaDIALOG_OK);
			break;
		case ID_CANCEL:
			m_Dialog->EndModal(albaDIALOG_CANCEL);
			break;
		case ID_RANGE_MODIFIED:
		{
			//threshold slider
			if (e->GetSender() == m_ThresholdSlider)
			{
				OnThresholdUpate(e->GetId());
			}
			//Windowing
			else if (e->GetSender() == m_LutSlider)
			{
				double low, hi;
				m_LutSlider->GetSubRange(&low, &hi);
				m_ColorLUT->SetTableRange(low, hi);
				m_View->CameraUpdate();
			}
			break;
		}
		case ID_LUT_CHOOSER:
		{
			double *sr;
			sr = m_ColorLUT->GetRange();
			m_LutSlider->SetSubRange((long)sr[0], (long)sr[1]);
			m_View->CameraUpdate();
		}
		break;
		case ID_ENABLE_TRILINEAR_INTERPOLATION:
			m_View->CameraUpdate();
			break;
		default:
			break;
		}
	}
}

//----------------------------------------------------------------------------
void albaOpSegmentation::SliceNext()
{
	if (m_SliceIndex < m_VolumeDims[m_SlicePlane])
	{
		SetSlicingIndexes(m_SlicePlane, m_SliceIndex + 1);
	}
	OnUpdateSlice();
}
//----------------------------------------------------------------------------
void albaOpSegmentation::SlicePrev()
{
	if (m_SliceIndex > 1)
	{
		SetSlicingIndexes(m_SlicePlane, m_SliceIndex - 1);
	}
	OnUpdateSlice();
}

//----------------------------------------------------------------------------
void albaOpSegmentation::OnEditStep()
{
	m_GuiDialog->Enable(ID_LOAD, false);
	m_GuiDialog->Enable(ID_TRIPLE_PASS, false);

	UpdateThresholdLabel();

	m_CurrentPhase = EDIT_SEGMENTATION;
	
	if (!m_DisableInit)
	{
		m_AppendingOpGui->Remove(m_SegmentationOperationsGui[INIT_SEGMENTATION]);
		m_AppendingOpGui->AddGui(m_SegmentationOperationsGui[EDIT_SEGMENTATION]);
	}

	m_GuiDialog->Enable(ID_BUTTON_INIT, true);
	m_GuiDialog->Enable(ID_BUTTON_EDIT, false);
	m_Dialog->Update();
	
	if (m_DisableInit || m_InitModality == GLOBAL_INIT)
		m_Helper.VolumeThreshold(m_Threshold);
	else if (m_InitModality == RANGE_INIT)
		m_Helper.VolumeThreshold(&m_RangesVector);

	//gui stuff
	//set brush cursor - enable drawing
	// brush size slider: min = 1; max = slice size
	SetSnippet(" 'Left Click' Draw. | Ctrl + 'Left Click' Erase. | Shift + Scroll set brush size.");

	m_BrushSize = 10;
	m_SegmentationOperationsGui[EDIT_SEGMENTATION]->Update();
	
	m_View->CameraUpdate();

	GetPositionalEventRouter()->PopTool(m_ThresholdTool);
	GetPositionalEventRouter()->PushTool(m_EditTool);

	m_AutomaticScalarTextMapper->SetInput("");

	SetCursor(CUR_PENCIL);

	m_SegmentationOperationsGui[EDIT_SEGMENTATION]->Enable(ID_MANUAL_PICKING_MODALITY, m_SlicePlane);
	m_SegmentationOperationsGui[EDIT_SEGMENTATION]->Enable(ID_MANUAL_UNDO, false);
	m_SegmentationOperationsGui[EDIT_SEGMENTATION]->Enable(ID_MANUAL_REDO, false);
	m_SegmentationOperationsGui[EDIT_SEGMENTATION]->Enable(ID_SWITCH_TO_YZ, m_SlicePlane != 0);
	m_SegmentationOperationsGui[EDIT_SEGMENTATION]->Enable(ID_SWITCH_TO_XZ, m_SlicePlane != 1);
	m_SegmentationOperationsGui[EDIT_SEGMENTATION]->Enable(ID_SWITCH_TO_XY, m_SlicePlane != 2);


	m_GuiDialog->Enable(ID_BUTTON_EDIT, false);
	
	m_ManualSegmentationTools = DRAW_EDIT;

	EnableEditOptions(true, false);
	m_SegmentationOperationsGui[EDIT_SEGMENTATION]->Update();

	UpdateSlice();
	m_View->CameraUpdate();
	CreateSliceBackup();
}
//----------------------------------------------------------------------------
void albaOpSegmentation::OnPreviousStep()
{
	if (!albaAskYesNo("Current changes will be lost if you go on previous Step \nDo you want to continue?", "Warning"))
		return;

	OnEditStepExit();

	SetSnippet(" Ctrl + 'Left Click' select lower threshold. | Alt + 'Left Click' select upper threshold.");
	m_CurrentPhase = INIT_SEGMENTATION;

	m_AppendingOpGui->Remove(m_SegmentationOperationsGui[EDIT_SEGMENTATION]);
	m_AppendingOpGui->AddGui(m_SegmentationOperationsGui[INIT_SEGMENTATION]);

	m_GuiDialog->Enable(ID_BUTTON_INIT, false);
	m_GuiDialog->Enable(ID_BUTTON_EDIT, true);
	m_Dialog->Update();

	OnThresholdUpate();
}

// INIT PHASE EVENTS
//----------------------------------------------------------------------------
void albaOpSegmentation::OnInitEvent(albaEvent *e)
{
	switch (e->GetId())
	{
	case ID_AUTO_INC_MIN_THRESHOLD:
	case ID_AUTO_INC_MAX_THRESHOLD:
	case ID_AUTO_INC_MIDDLE_THRESHOLD:
	case ID_AUTO_DEC_MIN_THRESHOLD:
	case ID_AUTO_DEC_MAX_THRESHOLD:
	case ID_AUTO_DEC_MIDDLE_THRESHOLD:
		OnThresholdUpate(e->GetId());
		break;
	case ID_AUTO_THRESHOLD:
	{
		m_ThresholdSlider->GetSubRange(m_Threshold);
		UpdateThresholdLabel();
	}
	break;
	case ID_INIT_MODALITY:
	{
		OnChangeInitModality();
		OnThresholdUpate();
	}
	break;
	case ID_RANGE_SELECTION:
	{
		if (!m_IgnoreRangeSelEvent && m_RangesGuiList->GetSelection() != -1)//Check if a range is selected
		{
			m_CurrentRange = m_RangesGuiList->GetSelection();
			SetSlicingIndexes(m_SlicePlane, (m_RangesVector[m_CurrentRange].m_StartSlice + m_RangesVector[m_CurrentRange].m_EndSlice) / 2);
			OnUpdateSlice();
			SetThresholdByRange();
			EnableDisableGuiRange();
		}
	}
	break;
	case ID_SPLIT_RANGE:
		OnSplitRange();
		break;
	case ID_REMOVE_RANGE:
		OnRemoveRange();
		break;
	case ID_LOAD:
		if (m_InitModality == LOADSEGM_INIT)
			OnLoadSegmentation();
		else // m_InitModality == LOADMASK_INIT
			OnLoadMask();
		break;
	default:
		Superclass::OnEvent(e);
		return;
	}
	m_GuiDialog->Update();
}
//----------------------------------------------------------------------------
void albaOpSegmentation::OnSelectSlicePlane()
{
	if (m_CurrentPhase == EDIT_SEGMENTATION)
	{
		RestoreSliceBackup();
		m_Helper.ApplySliceChangesToVolume(m_OldSlicePlane, m_OldSliceIndex);
	}
	UpdateSliderValidator();

	m_SegmentationOperationsGui[EDIT_SEGMENTATION]->Enable(ID_MANUAL_COPY_FROM_LAST_SLICE, false);

	m_View->SetSliceAxis(m_SlicePlane);

	albaPipeVolumeOrthoSlice *pipeOrtho = (albaPipeVolumeOrthoSlice *)m_View->GetNodePipe(m_Volume);
	m_VolumeSlice = (vtkImageData*)(pipeOrtho->GetSlicer(pipeOrtho->GetSliceDirection())->GetOutput());

	pipeOrtho = (albaPipeVolumeOrthoSlice *)m_View->GetNodePipe(m_SegmentationVolume);
	pipeOrtho->SetSliceOpacity(0.4);
	pipeOrtho->SetLutRange(0, 255);
	m_SegmentationSlice = (vtkImageData*)(pipeOrtho->GetSlicer(pipeOrtho->GetSliceDirection())->GetOutput());

	m_Helper.SetSlices(m_VolumeSlice, m_SegmentationSlice);

	m_GuiDialog->Update();

	UpdateSlice();

	m_View->CameraReset();
	m_View->CameraUpdate();

	
	if (m_CurrentPhase == INIT_SEGMENTATION)
		OnThresholdUpate(); 
	else if (m_CurrentPhase == EDIT_SEGMENTATION)
	{
		UpdateSlice();
		CreateSliceBackup();

		m_SegmentationOperationsGui[EDIT_SEGMENTATION]->Enable(ID_SWITCH_TO_YZ, m_SlicePlane != 0);
		m_SegmentationOperationsGui[EDIT_SEGMENTATION]->Enable(ID_SWITCH_TO_XZ, m_SlicePlane != 1);
		m_SegmentationOperationsGui[EDIT_SEGMENTATION]->Enable(ID_SWITCH_TO_XY, m_SlicePlane != 2);

		m_SegmentationOperationsGui[EDIT_SEGMENTATION]->Update();
	}

}
//----------------------------------------------------------------------------
void albaOpSegmentation::OnPickingEvent(albaEvent * e)
{
	//Picking during automatic segmentation
	if (m_CurrentPhase == INIT_SEGMENTATION)
	{
		if (e->GetArg() == ALBA_ALT_KEY)
		{
			m_Threshold[1] = m_AutomaticMouseThreshold;
			m_Threshold[0] = min(m_Threshold[1], m_Threshold[0]);
		}
		else if (e->GetArg() == ALBA_CTRL_KEY)
		{
			m_Threshold[0] = m_AutomaticMouseThreshold;
			m_Threshold[1] = max(m_Threshold[1], m_Threshold[0]);
		}
		m_SegmentationOperationsGui[INIT_SEGMENTATION]->Update();
		m_ThresholdSlider->SetSubRange(m_Threshold);
		OnThresholdUpate();
	}
	//Picking during manual segmentation
	else if (m_CurrentPhase == EDIT_SEGMENTATION)
	{
		//if the sender is the segmentation picker we need to draw / else erase
		if (m_ManualSegmentationTools == FILL_EDIT) // bucket
			Fill(e);
		else if (m_ManualSegmentationTools == DRAW_EDIT) // brush
			StartDraw(e);
		else if (m_ManualSegmentationTools == SWITCH_PLANE)
			SwitchPlane(e);
		else
			Conntectivity3D(e);

	}
}

//----------------------------------------------------------------------------
void albaOpSegmentation::OnUpdateSlice()
{
	if (m_CurrentPhase == EDIT_SEGMENTATION)
	{
		RestoreSliceBackup();
		m_Helper.ApplySliceChangesToVolume(m_OldSlicePlane, m_OldSliceIndex);
	}
	
	UpdateSlice();

	if (m_CurrentPhase == INIT_SEGMENTATION)
	{
		if (m_InitModality == RANGE_INIT)
		{
			//Range update
			if (m_SliceIndex<m_RangesVector[m_CurrentRange].m_StartSlice || m_SliceIndex>m_RangesVector[m_CurrentRange].m_EndSlice)
				SelectRangeByCurrentSlice();
			EnableDisableGuiRange();
		}

		UpdateThresholdRealTimePreview();
	}
	else // EDIT_SEGMENTATION
	{
		CreateSliceBackup();
		m_View->CameraUpdate();
	}
}
//----------------------------------------------------------------------------
void albaOpSegmentation::OnChangeInitModality()
{
	if (!m_DisableInit)
	{
		EnableDisableGuiRange();

		int thesholdIDs[] = { ID_AUTO_INC_MIN_THRESHOLD, ID_AUTO_INC_MIDDLE_THRESHOLD, ID_AUTO_INC_MAX_THRESHOLD, ID_AUTO_DEC_MIN_THRESHOLD, ID_AUTO_DEC_MIDDLE_THRESHOLD, ID_AUTO_DEC_MAX_THRESHOLD };
		for (int i = 0; i < 6; i++)
			m_SegmentationOperationsGui[INIT_SEGMENTATION]->Enable(thesholdIDs[i], m_InitModality != LOADSEGM_INIT && m_InitModality != LOADMASK_INIT);
		m_ThresholdSlider->Enable(m_InitModality != LOADSEGM_INIT && m_InitModality != LOADMASK_INIT);

		m_SegmentationOperationsGui[INIT_SEGMENTATION]->Enable(ID_LOAD, m_InitModality == LOADSEGM_INIT || m_InitModality == LOADMASK_INIT);
		m_SegmentationOperationsGui[INIT_SEGMENTATION]->Enable(ID_TRIPLE_PASS, m_InitModality == LOADMASK_INIT);

		if (m_InitModality == LOADSEGM_INIT)
		{
			//forcing slice update
			double tmp[3] = { VTK_DOUBLE_MAX, VTK_DOUBLE_MAX, VTK_DOUBLE_MAX };
			m_View->SetSlice(tmp);
			UpdateSlice();
		}
		else if (m_InitModality == RANGE_INIT)
			SelectRangeByCurrentSlice();

		UpdateThresholdLabel();
	}
}
//----------------------------------------------------------------------------
void albaOpSegmentation::OnThresholdUpate(int eventID)
{
	m_ThresholdSlider->GetSubRange(m_Threshold);
	//Fine tuning threshold selection, get the event and update relative values
	switch (eventID)
	{
	case ID_AUTO_INC_MIN_THRESHOLD:
		m_Threshold[0]++;
		break;
	case ID_AUTO_INC_MAX_THRESHOLD:
		m_Threshold[1]++;
		break;
	case ID_AUTO_DEC_MAX_THRESHOLD:
		m_Threshold[1]--;
		break;
	case ID_AUTO_DEC_MIN_THRESHOLD:
		m_Threshold[0]--;
		break;
	case ID_AUTO_INC_MIDDLE_THRESHOLD:
		m_Threshold[0]++;
		m_Threshold[1]++;
		break;
	case ID_AUTO_DEC_MIDDLE_THRESHOLD:
		m_Threshold[0]--;
		m_Threshold[1]--;
		break;
	case ID_RANGE_MODIFIED:
	default:
		break;
	}

	m_ThresholdSlider->SetSubRange(m_Threshold);
	if (m_InitModality == RANGE_INIT)
	{
		m_RangesVector[m_CurrentRange].m_Threshold[0] = m_Threshold[0];
		m_RangesVector[m_CurrentRange].m_Threshold[1] = m_Threshold[1];
		m_RangesGuiList->SetString(m_CurrentRange, albaString::Format("[%d,%d] low:%.1f high:%.1f", m_RangesVector[m_CurrentRange].m_StartSlice, m_RangesVector[m_CurrentRange].m_EndSlice, m_Threshold[0], m_Threshold[1]));
	}

	UpdateThresholdLabel();
	UpdateThresholdRealTimePreview();
	m_View->CameraUpdate();
}
//----------------------------------------------------------------------------
void albaOpSegmentation::OnSplitRange()
{
	//Store the parameters
	AutomaticInfoRange range;
	range.m_StartSlice = m_SliceIndex + 1;
	range.m_EndSlice = m_RangesVector[m_CurrentRange].m_EndSlice;
	range.m_Threshold[0] = m_Threshold[0];
	range.m_Threshold[1] = m_Threshold[1];

	//update current range
	m_RangesVector[m_CurrentRange].m_EndSlice = m_SliceIndex;
	m_RangesGuiList->SetString(m_CurrentRange, albaString::Format("[%d,%d] low:%.1f high:%.1f", m_RangesVector[m_CurrentRange].m_StartSlice, m_RangesVector[m_CurrentRange].m_EndSlice, m_Threshold[0], m_Threshold[1]));

	//insert new range
	m_RangesVector.insert(m_RangesVector.begin() + m_CurrentRange + 1, range);
	m_RangesGuiList->Insert(albaString::Format("[%d,%d] low:%.1f high:%.1f", range.m_StartSlice, range.m_EndSlice, m_Threshold[0], m_Threshold[1]), m_CurrentRange + 1);

	m_SegmentationOperationsGui[INIT_SEGMENTATION]->Update();
	EnableDisableGuiRange();
}
//----------------------------------------------------------------------------
void albaOpSegmentation::OnRemoveRange()
{
	if (m_CurrentRange >= 1) //delete current and merge with prev range
	{
		m_RangesVector[m_CurrentRange - 1].m_EndSlice = m_RangesVector[m_CurrentRange].m_EndSlice;
		m_RangesVector.erase(m_RangesVector.begin() + m_CurrentRange);
		m_RangesGuiList->Delete(m_CurrentRange);
		m_CurrentRange--;
		SetRangeListSelection(m_CurrentRange);
	}
	else
	{
		m_RangesVector[m_CurrentRange + 1].m_StartSlice = 1;
		m_RangesVector.erase(m_RangesVector.begin());
		m_RangesGuiList->Delete(m_CurrentRange);
	}

	m_ThresholdSlider->SetSubRange(m_RangesVector[m_CurrentRange].m_Threshold);
	m_RangesGuiList->SetString(m_CurrentRange, albaString::Format("[%d,%d] low:%.1f high:%.1f", m_RangesVector[m_CurrentRange].m_StartSlice, m_RangesVector[m_CurrentRange].m_EndSlice, m_Threshold[0], m_Threshold[1]));
	m_SegmentationOperationsGui[INIT_SEGMENTATION]->Update();
	EnableDisableGuiRange();
	OnThresholdUpate();
}
//----------------------------------------------------------------------------
void albaOpSegmentation::OnLoadSegmentation()
{
	albaVME *vme = GetLogicManager()->ChooseVME("Select a segmentation:", &albaOpSegmentation::SegmentedVolumeAccept);
	albaVMEVolumeGray *newVolume = albaVMEVolumeGray::SafeDownCast(vme);

	if (newVolume)
	{
		m_SegmentationOperationsGui[INIT_SEGMENTATION]->Update();
		vtkDataSet * loadVtkData = newVolume->GetOutput()->GetVTKData();
		m_SegmentationVolume->SetData((vtkImageData*)loadVtkData, m_SegmentationVolume->GetTimeStamp());
		UpdateSlice();
	}
}

//----------------------------------------------------------------------------
void albaOpSegmentation::OnLoadMask()
{
	albaVME *vme = GetLogicManager()->ChooseVME("Select a mask:", &albaOpSegmentation::MaskAccept);

	vtkPolyData *maskPolydata = vtkPolyData::SafeDownCast(vme->GetOutput()->GetVTKData());
	if (!maskPolydata)
		return;

	albaGUIBusyInfo wait("Masking: Please wait!", m_TestMode);


	vtkPolyData *transformedMaskPolydata = NULL;
	vtkTransform *transform = NULL;
	vtkTransformFilter *transformFilter = NULL;
	albaMatrix identityMatrix;
	albaMatrix maskABSMatrix = *vme->GetOutput()->GetAbsMatrix();
	albaMatrix volumeABSMatrix = m_Matrix;

	bool isMaskMatrixIdentity = maskABSMatrix.Equals(&identityMatrix);
	bool isVolumeMatrixIdentity = volumeABSMatrix.Equals(&identityMatrix);

	if (isMaskMatrixIdentity && isVolumeMatrixIdentity)
		transformedMaskPolydata = maskPolydata;
	else
	{
		// if VME matrix is not identity apply it to dataset
		albaMatrix meshVolumeAlignMatrix;

		//Calculate align matrix 
		volumeABSMatrix.Invert();
		albaMatrix::Multiply4x4(volumeABSMatrix, maskABSMatrix, meshVolumeAlignMatrix);

		// apply abs matrix to geometry
		transform = vtkTransform::New();
		transform->SetMatrix(meshVolumeAlignMatrix.GetVTKMatrix());

		// to delete
		transformFilter = vtkTransformFilter::New();

		transformFilter->SetInputData(maskPolydata);
		transformFilter->SetTransform(transform);
		transformFilter->Update();

		transformedMaskPolydata = transformFilter->GetPolyDataOutput();
	}

	vtkMaskPolyDataFilter *maskPolydataFilter;

	vtkNEW(maskPolydataFilter);
	albaVMEVolumeGray *volume = albaVMEVolumeGray::SafeDownCast(m_SegmentationVolume);
	maskPolydataFilter->SetInputData(volume->GetOutput()->GetVTKData());
	maskPolydataFilter->SetDistance(0);
	maskPolydataFilter->SetInsideValue(255);
	maskPolydataFilter->SetOutsideValue(0);
	maskPolydataFilter->SetInsideOut(false);
	maskPolydataFilter->SetBinarize(true);
	maskPolydataFilter->SetTriplePass(m_TriplePass);
	maskPolydataFilter->SetMask(transformedMaskPolydata);

	albaProgressBarHelper progressHelper;
	progressHelper.SetTextMode(m_TestMode);
	progressHelper.BindToVTKFilter(maskPolydataFilter);
	maskPolydataFilter->Update();

	m_SegmentationVolume->SetData(maskPolydataFilter->GetOutput(), m_SegmentationVolume->GetTimeStamp());
	UpdateSlice();

	vtkDEL(maskPolydataFilter);
	vtkDEL(transform);
	vtkDEL(transformFilter);
}

//----------------------------------------------------------------------------
bool albaOpSegmentation::SegmentedVolumeAccept(albaVME*node)
{
	if (node != NULL && node != glo_CurrSeg && node->IsALBAType(albaVMEVolumeGray)	&& (albaVMEVolumeGray *)node->GetOutput() != NULL && (albaVMEVolumeGray *)node->GetOutput()->GetVTKData() != NULL)
	{
		albaVMEVolumeGray *volumeToCheck = (albaVMEVolumeGray *)node;
		volumeToCheck->Update();
		/* loaded volume is of the same vtk type of the input volume */
		vtkImageData * imageData = vtkImageData::SafeDownCast(volumeToCheck->GetOutput()->GetVTKData());
		if (imageData == NULL)
			return false;

		/* loaded volume must have the same bounds of the input volume */
		double checkVolBounds[6];
		int checkVolDim[3];
		double checkVolSpacing[3];

		imageData->GetDimensions(checkVolDim);
		imageData->GetSpacing(checkVolSpacing);
		for (int i = 0; i < 3; i++)
			if (checkVolDim[i] != glo_CurrVolDims[i] || checkVolSpacing[i] != glo_CurrVolSpacing[i])
				return false;

		/* scalar range should be 0 - 255 */
		double sr[2];
		if (imageData->GetPointData() != NULL && imageData->GetPointData()->GetScalars() != NULL)
		{
			imageData->GetPointData()->GetScalars()->GetRange(sr);
			if (sr[0] < 0 || sr[1] > 255) /* scalar range could be 0-0 empty masc or 255-255 full mask */
				return false;
		}
		else
		{
			return false;
		}
		
		return true;
	}

	return false;
}

//----------------------------------------------------------------------------
bool albaOpSegmentation::MaskAccept(albaVME* node)
{
	return(node != NULL && node->GetOutput()->IsA("albaVMEOutputSurface"));
}

// EDIT PHASE EVENTS
//------------------------------------------------------------------------
void albaOpSegmentation::OnEditSegmentationEvent(albaEvent *e)
{
	switch (e->GetId())
	{
		case ID_MANUAL_BUCKET_GLOBAL:
		{
			m_SegmentationOperationsGui[EDIT_SEGMENTATION]->Update();
		}
		break;
		
		case ID_SWITCH_TO_YZ:
		case ID_SWITCH_TO_XZ:
		case ID_SWITCH_TO_XY:
		{
			m_OldManualSegmentationTools = m_ManualSegmentationTools;
			m_ManualSegmentationTools = SWITCH_PLANE;
			m_SwitchTO = e->GetId();

			SetSnippet(" Click on the image to switch to the selected plane");
		
			SetCursor(CUR_DEFAULT);

			EnableEditOptions(false, false);
			m_GuiDialog->Enable(ID_SLICE_PLANE, false);
			m_GuiDialog->Enable(ID_SLICE_SLIDER, false);
			m_GuiDialog->Enable(ID_BUTTON_INIT, false);
			m_GuiDialog->Enable(ID_MANUAL_COPY_FROM_LAST_SLICE, false);


			m_SegmentationOperationsGui[EDIT_SEGMENTATION]->Update();
		}
		break;
		case ID_MANUAL_TOOLS_BRUSH:
			OnToolBrush();
		break;
		case ID_MANUAL_TOOLS_FILL:
			OnFillEdit();
		break;
		case ID_MANUAL_TOOLS_3D_CONNECTIVITY:
			OnConnectivity3d();
		case ID_MANUAL_BRUSH_SHAPE:
		case ID_MANUAL_BRUSH_SIZE:
		{
			RestoreSliceBackup();
			m_View->CameraUpdate();
		}
		break;
		case ID_MANUAL_COPY_FROM_LAST_SLICE:
		{
			CopyFromLastSlice();
		}
		break;
		case ID_MANUAL_UNDO:
			OnUndoRedo(true);
			break;
		case ID_MANUAL_REDO:
			OnUndoRedo(false);
			break;
		default:
			Superclass::OnEvent(e);
	}
	m_GuiDialog->SetFocusIgnoringChildren();
}

//----------------------------------------------------------------------------
void albaOpSegmentation::OnToolBrush()
{
	m_ManualSegmentationTools = DRAW_EDIT;

	SetSnippet(" 'Left Click' Draw. | Ctrl + 'Left Click' Erase. | Shift + Scroll set brush size.");

	if (m_BrushFillErase)
		SetCursor(CUR_ERASE);
	else
		SetCursor(CUR_PENCIL);

	EnableEditOptions(true, false);
	m_SegmentationOperationsGui[EDIT_SEGMENTATION]->Update();
}

//----------------------------------------------------------------------------
void albaOpSegmentation::OnConnectivity3d()
{
	m_ManualSegmentationTools = CONNECTIVITY_3D;

	SetSnippet(" 'Left Click' Select connected area");

	SetCursor(CUR_FILL);

	EnableEditOptions(false, false);
	m_SegmentationOperationsGui[EDIT_SEGMENTATION]->Update();
	RestoreSliceBackup();
	OnUpdateSlice();
}

//----------------------------------------------------------------------------
void albaOpSegmentation::OnUndoRedo(bool undo)
{
	std::vector<UndoRedoState> &from = undo ? m_UndoList : m_RedoList; 
	std::vector<UndoRedoState> &to   = undo ? m_RedoList : m_UndoList; 
	
	int fromIndex = from.size()-1;
	
	if (from[fromIndex].m_Plane != -1) //Slice UndoRedo State
	{
		//if i changed slice/plane from last edit the redo information
		//are in the plane-slice of last edit (where i saved last undo info).
		if (m_SlicePlane != from[fromIndex].m_Plane)
		{
			SetSlicingIndexes(from[fromIndex].m_Plane, from[fromIndex].m_Slice);
			OnSelectSlicePlane();
		}
		else if (m_SliceIndex != from[fromIndex].m_Slice)
		{
			SetSlicingIndexes(m_SlicePlane, from[fromIndex].m_Slice);
			OnUpdateSlice();
		}

		to.push_back(CreateUndoRedoState());

		m_SliceBackup->DeepCopy(from[fromIndex].m_Scalars);
		RestoreSliceBackup();

		vtkDEL(from[fromIndex].m_Scalars);
		from.pop_back();
	}
	else //Volume UndoRedo state
	{
		to.push_back(CreateVolumeUndoRedoState());

		vtkDataArray* segScalars = m_SegmentationVolume->GetOutput()->GetVTKData()->GetPointData()->GetScalars();
		segScalars->DeepCopy(from[fromIndex].m_Scalars);
		ForceSlicing();

		vtkDEL(from[fromIndex].m_Scalars);
		from.pop_back();
	}

	m_View->CameraUpdate();

	//Enable-disable buttons
	m_SegmentationOperationsGui[EDIT_SEGMENTATION]->Enable(ID_MANUAL_UNDO, m_UndoList.size() > 0);
	m_SegmentationOperationsGui[EDIT_SEGMENTATION]->Enable(ID_MANUAL_REDO, m_RedoList.size() > 0);
}

//----------------------------------------------------------------------------
void albaOpSegmentation::OnEditStepExit()
{
	RestoreSliceBackup();
	m_Helper.ApplySliceChangesToVolume(m_SlicePlane, m_SliceIndex);
	vtkDEL(m_SliceBackup);

	ClearManualUndoList();
	ClearManualRedoList();

  // Gui stuff
  // Set default cursor - Remove draw actor
	SetCursor(CUR_DEFAULT);

  // Logic stuff
  GetPositionalEventRouter()->PopTool(m_EditTool);
  GetPositionalEventRouter()->PushTool(m_ThresholdTool);
   
  SetSnippet("");
}


// DRAW //////////////////////////////////////////////////////////////////////
//----------------------------------------------------------------------------
void albaOpSegmentation::Fill(albaEvent *e)
{
	AddUndoStep();
	m_Helper.Fill((double *)e->GetPointer(), m_SlicePlane, m_FillThesholdPerc, m_BrushFillErase);

	//On edit a new branch of redo-list starts, i need to clear the redo stack
	ClearManualRedoList();

	m_View->CameraUpdate();
	CreateSliceBackup();
}

//----------------------------------------------------------------------------
void albaOpSegmentation::SwitchPlane(albaEvent * e)
{
	int plane, indexes[2],index;
	m_Helper.GetSlicePoint(m_SlicePlane, (double *)e->GetPointer(), indexes);

	if (m_SwitchTO == ID_SWITCH_TO_YZ)
	{
		plane = 0; index = indexes[0] + 1;
	}
	else if (m_SwitchTO == ID_SWITCH_TO_XZ)
	{
		plane = 1; 
		if (m_SlicePlane == 0)
			index = indexes[0] + 1;
		else
			index = indexes[1] + 1;
	}
	else
	{
		plane = 2; index = indexes[1]+1;
	}

	SetSlicingIndexes(plane, m_SliceIndex);
	OnSelectSlicePlane();
	SetSlicingIndexes(m_SlicePlane, index);
	OnUpdateSlice();


	//Restore old status

	m_GuiDialog->Enable(ID_SLICE_PLANE, true);
	m_GuiDialog->Enable(ID_SLICE_SLIDER, true);
	m_GuiDialog->Enable(ID_BUTTON_INIT, true);
	m_SegmentationOperationsGui[EDIT_SEGMENTATION]->Enable(ID_MANUAL_COPY_FROM_LAST_SLICE, false);


	if (m_OldManualSegmentationTools == DRAW_EDIT)
		OnToolBrush();
	else if (m_OldManualSegmentationTools == FILL_EDIT)
		OnFillEdit();
	else if (m_OldManualSegmentationTools == CONNECTIVITY_3D)
		OnConnectivity3d();
	else
		assert(false);
	
}


//----------------------------------------------------------------------------
void albaOpSegmentation::CopyFromLastSlice()
{
	AddUndoStep();
	m_Helper.CopyVolumeDataToSlice(m_SlicePlane, m_OldSliceIndex);

	//On edit a new branch of redo-list starts, i need to clear the redo stack
	ClearManualRedoList();

	m_View->CameraUpdate();
	CreateSliceBackup();
}

//----------------------------------------------------------------------------
void albaOpSegmentation::StartDraw(albaEvent *e)
{
	AddUndoStep();
	
	m_Helper.StartDrawing();

	//On edit a new branch of redo-list starts, i need to clear the redo stack
	ClearManualRedoList();
}
//----------------------------------------------------------------------------
void albaOpSegmentation::AddUndoStep()
{
	if (m_UndoList.size() == 1 && m_UndoList[0].m_Plane == -1)
		ClearManualUndoList();

	if (m_UndoList.size() == MAX_UNDOLIST_SIZE)
	{
		vtkDEL(m_UndoList[0].m_Scalars);
		m_UndoList.erase(m_UndoList.begin());
	}
	m_UndoList.push_back(CreateUndoRedoState());
}

//----------------------------------------------------------------------------
void albaOpSegmentation::AddFullVolumeUndoStep()
{
	ClearManualUndoList();

	m_UndoList.push_back(CreateVolumeUndoRedoState());
}

//----------------------------------------------------------------------------
UndoRedoState albaOpSegmentation::CreateVolumeUndoRedoState()
{
	//Create State 
	UndoRedoState urs;
	urs.m_Scalars = vtkUnsignedCharArray::New();
	vtkImageData * segmentation = (vtkImageData *)m_SegmentationVolume->GetOutput()->GetVTKData();
	urs.m_Scalars->DeepCopy(segmentation->GetPointData()->GetScalars());
	urs.m_Plane = -1;
	urs.m_Slice = -1;

	return urs;
}
//----------------------------------------------------------------------------
UndoRedoState albaOpSegmentation::CreateUndoRedoState()
{
	//Picking starts here I need to save an undo stack
	RestoreSliceBackup();

	//Create State 
	UndoRedoState urs;
	urs.m_Scalars = vtkUnsignedCharArray::New();
	urs.m_Scalars->DeepCopy(m_SliceBackup);
	urs.m_Plane = m_SlicePlane;
	urs.m_Slice = m_SliceIndex;

	return urs;
}
//----------------------------------------------------------------------------
void albaOpSegmentation::CreateSliceBackup()
{
	if (!m_SliceBackup)
		vtkNEW(m_SliceBackup);
	
	m_SliceBackup->DeepCopy(m_SegmentationSlice->GetPointData()->GetScalars());
}
//----------------------------------------------------------------------------
void albaOpSegmentation::RestoreSliceBackup()
{
	if (m_SliceBackup)
	{
		vtkDataArray* scalars = m_SegmentationSlice->GetPointData()->GetScalars();
		scalars->DeepCopy(m_SliceBackup);
		scalars->Modified();
	}
}
// GET SET ///////////////////////////////////////////////////////////////////

//----------------------------------------------------------------------------
void albaOpSegmentation::GetSliceOrigin(double *origin)
{
	vtkImageData *sp = vtkImageData::SafeDownCast(m_Volume->GetOutput()->GetVTKData());
	double spc[3];
	sp->GetSpacing(spc);
	sp->GetOrigin(origin);

	if (m_SlicePlane == XY)
		origin[2] = (m_SliceIndex - 1)*spc[2] + origin[2];
	else if (m_SlicePlane == XZ)
		origin[1] = (m_SliceIndex - 1)*spc[1] + origin[1];
	else if (m_SlicePlane == YZ)
		origin[0] = (m_SliceIndex - 1)*spc[0] + origin[0];
}

//----------------------------------------------------------------------------
void albaOpSegmentation::SelectRangeByCurrentSlice()
{
	m_CurrentRange = 0;
	int rangesLimit = m_RangesVector.size() - 1;
	while (m_SliceIndex > m_RangesVector[m_CurrentRange].m_EndSlice && m_CurrentRange < rangesLimit)
		m_CurrentRange++;
	m_Threshold[0] = m_RangesVector[m_CurrentRange].m_Threshold[0];
	m_Threshold[1] = m_RangesVector[m_CurrentRange].m_Threshold[1];
	m_ThresholdSlider->SetSubRange(m_Threshold);
	SetRangeListSelection(m_CurrentRange);
	EnableDisableGuiRange();
}

//----------------------------------------------------------------------------
void albaOpSegmentation::Conntectivity3D(albaEvent * e)
{
	albaGUIBusyInfo wait("3D Connectivity: Please wait", m_TestMode);
	
	AddFullVolumeUndoStep();
	m_Helper.Connectivity3d((double *)e->GetPointer(), m_SlicePlane, m_SliceIndex-1);

	ForceSlicing();
	
	//On edit a new branch of redo-list starts, i need to clear the redo stack
	ClearManualRedoList();

	m_View->CameraUpdate();
	CreateSliceBackup();
}

//----------------------------------------------------------------------------
void albaOpSegmentation::ForceSlicing()
{
	albaPipeVolumeOrthoSlice *pipeOrtho = (albaPipeVolumeOrthoSlice *)m_View->GetNodePipe(m_SegmentationVolume);
	vtkALBAVolumeOrthoSlicer * slicer = pipeOrtho->GetSlicer(pipeOrtho->GetSliceDirection());
	slicer->Modified();
	slicer->Update();
}



//----------------------------------------------------------------------------
void albaOpSegmentation::SetRangeListSelection(int index)
{
	m_IgnoreRangeSelEvent = true;
	m_RangesGuiList->SetSelection(index);
	m_RangesGuiList->Update();
	m_RangesGuiList->NotifySelection();
	m_IgnoreRangeSelEvent = false;
}
//----------------------------------------------------------------------------
void albaOpSegmentation::SetThresholdByRange()
{
	m_Threshold[0] = m_RangesVector[m_CurrentRange].m_Threshold[0];
	m_Threshold[1] = m_RangesVector[m_CurrentRange].m_Threshold[1];
	m_ThresholdSlider->SetSubRange(m_Threshold);
	UpdateSlice();
	UpdateThresholdRealTimePreview();
}

// RESET /////////////////////////////////////////////////////////////////////
//----------------------------------------------------------------------------
void albaOpSegmentation::ClearManualRedoList()
{
  for (int i=0;i<m_RedoList.size();i++)
    vtkDEL(m_RedoList[i].m_Scalars);
  m_RedoList.clear();

	m_SegmentationOperationsGui[EDIT_SEGMENTATION]->Enable(ID_MANUAL_UNDO, m_UndoList.size()>0);
	m_SegmentationOperationsGui[EDIT_SEGMENTATION]->Enable(ID_MANUAL_REDO, false);
}
//----------------------------------------------------------------------------
void albaOpSegmentation::ClearManualUndoList()
{
  for (int i=0;i<m_UndoList.size();i++)
    vtkDEL(m_UndoList[i].m_Scalars);
  m_UndoList.clear();
}


//----------------------------------------------------------------------------
void albaOpSegmentation::SetSlicingIndexes(int planeindex, int sliceIndex)
{

	if (m_CurrentPhase == EDIT_SEGMENTATION)
		m_SegmentationOperationsGui[EDIT_SEGMENTATION]->Enable(ID_MANUAL_COPY_FROM_LAST_SLICE, m_SlicePlane == planeindex);
		
	m_OldSlicePlane = m_SlicePlane;
	m_OldSliceIndex = m_SliceIndex;
	m_GUISlicePlane = m_SlicePlane = planeindex; 
	m_GUISliceIndex = m_SliceIndex = sliceIndex;

	if (m_CurrentPhase == EDIT_SEGMENTATION)
		m_SegmentationOperationsGui[EDIT_SEGMENTATION]->Update();
	else
		m_SegmentationOperationsGui[INIT_SEGMENTATION]->Update();
}

//----------------------------------------------------------------------------
int albaOpSegmentation::PressKey(int keyCode, bool ctrl, bool alt, bool shift)
{
	int result = -1;

	if (m_CurrentPhase == INIT_SEGMENTATION)
	{
		if (m_InitModality != LOADSEGM_INIT && m_InitModality != LOADMASK_INIT)
		{
			if (ctrl) // Pick Min
			{
				SetCursor(CUR_COLOR_PICK_MIN);
				result = 1;
			}
			else if (alt) // Pick Max
			{
				SetCursor(CUR_COLOR_PICK_MAX);
				result = 1;
			}
		}
	}
	else if (m_CurrentPhase == EDIT_SEGMENTATION)
	{
		if (ctrl)
		{
			if (m_ManualSegmentationTools == DRAW_EDIT) // Erase
			{
				m_BrushFillErase = !m_BrushFillErase;
				if (m_BrushFillErase)
					SetCursor(CUR_ERASE);
				else
					SetCursor(CUR_PENCIL);
				m_Helper.DrawBrush(NULL, m_SlicePlane, m_BrushSize, m_BrushShape, m_BrushFillErase);
				m_View->CameraUpdate();
				result = 1;
			}
			else	if (m_ManualSegmentationTools == FILL_EDIT) // Fill
			{
				SetCursor(CUR_FILL_ERASE);
				result = 1;
			}
		}
	}
	else SetCursor(CUR_DEFAULT);

	return result;
}

//----------------------------------------------------------------------------
void albaOpSegmentation::OnKeyEvent(albaEvent *e)
{
	albaToolSegmentation *tool = (albaToolSegmentation *)e->GetSender();
	bool ctrl = tool->GetCtrlDown();
	bool alt = tool->GetAltDown();
	bool shift = tool->GetShiftDown();

	int result;
	if (e->GetId() == KEY_PRESSED)
		result = PressKey(e->GetArg(), ctrl, alt, shift);
	else
		result = ReleaseKey(e->GetArg(), ctrl, alt, shift);
	e->SetBool(result == 1);
}

//----------------------------------------------------------------------------
int albaOpSegmentation::ReleaseKey(int keyCode, bool ctrl, bool alt, bool shift)
{
	int result = -1;

	if (m_CurrentPhase == INIT_SEGMENTATION)
	{
		SetCursor(CUR_DEFAULT);
	}
	else if (m_CurrentPhase == EDIT_SEGMENTATION)
	{
		if (m_ManualSegmentationTools == FILL_EDIT) // Fill
		{
			SetCursor(CUR_FILL);
			result = 1;
		}

		if (ctrl)
		{
			if (keyCode == 'Z' && m_UndoList.size() > 0)
			{
				OnUndoRedo(true);
				result = 1;
			}
			else if (keyCode == 'Y' && m_RedoList.size() > 0)
			{
				OnUndoRedo(false);
				result = 1;
			}
		}
	} 
	else SetCursor(CUR_DEFAULT);

	if (keyCode == 312 || keyCode == 317)//WXK_PAGEUP)
	{
		SliceNext();
		result = 1;
	}
	else if (keyCode == 313|| keyCode == 319)//WXK_PAGEDOWN)
	{
		SlicePrev();
		result = 1;
	}

	return result;
}

//----------------------------------------------------------------------------
void albaOpSegmentation::SetCursor(int cursorId)
{
	m_CursorId = cursorId;
	if (cursorId < 0)
		albaCursor::SetCursor(m_View->GetWindow(), ALBA_CURSOR_ARROW);
	else
		albaCursor::SetCursor(m_View->GetWindow(), m_CursorImages[cursorId], 0, 63); // hot spot at the bottom left
}

//----------------------------------------------------------------------------
void albaOpSegmentation::InitMouseCursors()
{
#include "pic/Cursor/Pencil.xpm"
#include "pic/Cursor/Pencil_Erase.xpm"
#include "pic/Cursor/Fill.xpm"
#include "pic/Cursor/Fill_Erase.xpm"
#include "pic/Cursor/Color_Pick.xpm"
#include "pic/Cursor/Color_Pick_Up.xpm"
#include "pic/Cursor/Color_Pick_Down.xpm"
#include "pic/Cursor/Pencil_Size.xpm"
#include "pic/Cursor/Pencil_Erase_Size.xpm"
#include "pic/Cursor/Slice_Up.xpm"
#include "pic/Cursor/Slice_Down.xpm"

	m_CursorImages.clear();

	m_CursorImages.push_back(Pencil_xpm);
	m_CursorImages.push_back(Pencil_Erase_xpm);
	m_CursorImages.push_back(Fill_xpm);
	m_CursorImages.push_back(Fill_Erase_xpm);
	m_CursorImages.push_back(Color_Pick_xpm);
	m_CursorImages.push_back(Color_Pick_Up_xpm);
	m_CursorImages.push_back(Color_Pick_Down_xpm);
	m_CursorImages.push_back(Pencil_Size_xpm);
	m_CursorImages.push_back(Pencil_Erase_Size_xpm);
	m_CursorImages.push_back(Slice_Up_xpm);
	m_CursorImages.push_back(Slice_Down_xpm);
}

//----------------------------------------------------------------------------
void albaOpSegmentation::OnFillEdit()
{
	m_ManualSegmentationTools = FILL_EDIT;

	SetSnippet(" 'Left Click' Fill. | Ctrl + 'Left Click' Erase. | Shift + Scroll set threshold.");

	SetCursor(CUR_FILL);

	EnableEditOptions(false, true);
	m_SegmentationOperationsGui[EDIT_SEGMENTATION]->Update();
	RestoreSliceBackup();
	//OnUpdateSlice();
}
