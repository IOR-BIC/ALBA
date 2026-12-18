/*=========================================================================

 Program: ALBA (Agile Library for Biomedical Applications)
 Module: albaOpSegmentationRegionGrowingConnectedThreshold
 Authors: Matteo Giacomoni, Alessandro Chiarini, Grazia Di Cosmo, Gianluigi Crimi
 
 Copyright (c) BIC
 All rights reserved. See Copyright.txt or


 This software is distributed WITHOUT ANY WARRANTY; without even
 the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR
 PURPOSE.  See the above copyright notice for more information.

=========================================================================*/


//----------------------------------------------------------------------------
// NOTE: Every CPP file in the ALBA must include "albaDefines.h" as first.
// This force to include Window,wxWidgets and VTK exactly in this order.
// Failing in doing this will result in a run-time error saying:
// "Failure#0: The value of ESP was not properly saved across a function call"
//----------------------------------------------------------------------------

#include "albaDefines.h"

#include "albaOpSegmentationRegionGrowingConnectedThreshold.h"
#include "albaProgressBarHelper.h"
#include "albaOpVolumeResample.h"
#include "albaGUIBusyInfo.h"

#include "albaGUI.h"
#include "albaVME.h"
#include "albaVMEVolumeGray.h"
#include "albaVMESurface.h"
#include "albaToolPicker.h"
#include "albaPositionalEventRouter.h"
#include "albaTagArray.h"

#include "vtkDataSet.h"
#include "vtkImageData.h"
#include "vtkPoints.h"
#include "vtkSphereSource.h"
#include "vtkALBASmartPointer.h"
#include "vtkImageTranslateExtent.h"
#include "vtkRectilinearGrid.h"
#include "vtkALBAVolumeToClosedSmoothSurface.h"
#include "vtkImageConnectivityFilter.h"
#include "vtkPolyData.h"

#include <queue>
#include <vector>

#define IMAGE_DIMENSION 3
#define SPACING_PERCENTAGE_BOUNDS 0.1
using namespace std;

//----------------------------------------------------------------------------
albaCxxTypeMacro(albaOpSegmentationRegionGrowingConnectedThreshold);
//----------------------------------------------------------------------------

//----------------------------------------------------------------------------
albaOpSegmentationRegionGrowingConnectedThreshold::albaOpSegmentationRegionGrowingConnectedThreshold(albaString label) : albaOp(label)
//----------------------------------------------------------------------------
{
  m_OpType  = OPTYPE_OP;
  m_Canundo = true;
  m_InputPreserving = true;

  m_Lower = 0;
  m_Upper = 0;
  m_Replace = 255;

  m_ImageDim = IMAGE_DIMENSION;

  m_Seed = new int[m_ImageDim];
  for (int i=0;i<m_ImageDim;i++)
  {
    m_Seed[i]=0;
  }

  m_Picker = NULL;

  m_Sphere = NULL;
  m_SphereVTK = NULL;
  m_VolumeOut = NULL;
  m_SurfaceOut = NULL;
  m_Resample=NULL;
  m_ResampleInput= NULL;

  m_SeedScalarValue = "";

  m_VolumeBounds[0] = m_VolumeBounds[1] = m_VolumeBounds[2] = \
  m_VolumeBounds[3] = m_VolumeBounds[4] = m_VolumeBounds[5] = 0;

  m_VolumeSpacing[0] = m_VolumeSpacing[1] = m_VolumeSpacing[2] = 1;
}
//----------------------------------------------------------------------------
albaOpSegmentationRegionGrowingConnectedThreshold::~albaOpSegmentationRegionGrowingConnectedThreshold( ) 
//----------------------------------------------------------------------------
{
  delete []m_Seed;
  albaDEL(m_VolumeOut);
  albaDEL(m_SurfaceOut);
  albaDEL(m_Picker);
  vtkDEL(m_SphereVTK);
}
//----------------------------------------------------------------------------
bool albaOpSegmentationRegionGrowingConnectedThreshold::InternalAccept(albaVME*node)
//----------------------------------------------------------------------------
{
  // accepts albaVMEVolumeGray data
  return  (node->IsA("albaVMEVolumeGray")) && node->GetOutput()->GetVTKData();
}
//----------------------------------------------------------------------------
albaOp* albaOpSegmentationRegionGrowingConnectedThreshold::Copy()   
//----------------------------------------------------------------------------
{
  return new albaOpSegmentationRegionGrowingConnectedThreshold(m_Label);
}
//----------------------------------------------------------------------------
void albaOpSegmentationRegionGrowingConnectedThreshold::OpRun()   
//----------------------------------------------------------------------------
{
  CreateGui();
  if (CreateResample())
  {
    
	  albaNEW(m_Picker);
	  m_Picker->SetListener(this);
	  m_Picker->AddTargetVME(m_ResampleInput);
	  GetPositionalEventRouter()->PushTool(m_Picker);

	  albaNEW(m_Sphere);
	  m_Sphere->GetTagArray()->SetTag(albaTagItem("VISIBLE_IN_THE_TREE", 0.0));
	  m_Sphere->SetVisibleToTraverse(false);
	  m_Sphere->ReparentTo(m_ResampleInput->GetParent());

	  vtkNEW(m_SphereVTK);
    double bounds[6];
		m_ResampleInput->GetOutput()->GetBounds(bounds);
	  m_SphereVTK->SetRadius((bounds[5]-bounds[4])/256);
    albaLogMessage("Sphere radius = %f",(bounds[5]-bounds[4])/256);
	  m_SphereVTK->Update();

	  m_Sphere->SetData(m_SphereVTK->GetOutput(),0.0);
	  m_Sphere->Update(); 
  }
  else
    OpStop(OP_RUN_CANCEL);
}
//----------------------------------------------------------------------------
void albaOpSegmentationRegionGrowingConnectedThreshold::OpDo()
//----------------------------------------------------------------------------
{
  if(m_Output)
  {
    m_Output->ReparentTo(m_ResampleInput);
    GetLogicManager()->VmeShow(m_Output, true);
		GetViewManager()->CameraUpdate();
  }
}
//----------------------------------------------------------------------------
void albaOpSegmentationRegionGrowingConnectedThreshold::CreateGui()   
//----------------------------------------------------------------------------
{
  m_Gui = new albaGUI(this);

  m_Gui->Label(_("Parameters"), true);
  m_Gui->Integer(ID_LOWER,_("Lower"),&m_Lower,MINLONG,MAXLONG,_("Minimum intensity value to be included in segmentation"));
  m_Gui->Integer(ID_UPPER,_("Upper"),&m_Upper,MINLONG,MAXLONG,_("Maximum intensity value to be included in segmentation"));
  m_Gui->Integer(ID_REPLACE,_("Replace"),&m_Replace,0,MAXINT,_("Segmented region value"));
  m_Gui->Label(_("Voxel value:"),&m_SeedScalarValue, true, false, false, 0.45);
  m_Gui->VectorN(ID_SEED,_("Seed"),m_Seed,m_ImageDim,MININT,MAXINT,"Seed point to start growing, in image coordinates");

	m_Gui->Label("");
	m_Gui->Divider(1);
	m_Gui->OkCancel();
	m_Gui->Label("");

	ShowGui();

  ShowGui();
}
//----------------------------------------------------------------------------
void albaOpSegmentationRegionGrowingConnectedThreshold::OpStop(int result)   
//----------------------------------------------------------------------------
{  
  if (result==OP_RUN_OK)
  {
    GetLogicManager()->VmeShow(m_Sphere, false);
    m_Sphere->ReparentTo(NULL);

		GetPositionalEventRouter()->PopTool(m_Picker);
    m_ResampleInput->Update();

    HideGui();
    NotifyOpEnd(result);
  } 
  else if (result==OP_RUN_CANCEL)
  { 
    if(m_Sphere!=NULL )
    {
      GetLogicManager()->VmeShow(m_Sphere, false);
      m_Sphere->ReparentTo(NULL);
  
			GetPositionalEventRouter()->PopTool(m_Picker);
      m_ResampleInput->Update();
    }
    
    if(m_ResampleInput!=NULL && m_ResampleInput!=m_Input)
    {
      GetLogicManager()->VmeShow(m_ResampleInput, false);
      GetLogicManager()->VmeSelect(m_ResampleInput);
      GetLogicManager()->VmeSelect(m_Input);
      GetLogicManager()->VmeShow(m_Input, true);
      m_ResampleInput->ReparentTo(NULL);
      m_ResampleInput->Update();
    }
    albaDEL(m_Resample); 
    HideGui();
    NotifyOpEnd(result);
  }
}
//----------------------------------------------------------------------------
void albaOpSegmentationRegionGrowingConnectedThreshold::Algorithm()
//----------------------------------------------------------------------------
{
  albaProgressBarHelper progressHelper;
  progressHelper.SetTextMode(m_TestMode);
  progressHelper.InitProgressBar("Please wait");

  // In test mode resampling is performed here because it is not created before
  // calling the algorithm.
  if (m_TestMode)
    CreateResample();

  vtkImageData *inputImage = vtkImageData::SafeDownCast(m_ResampleInput->GetOutput()->GetVTKData());

  if (inputImage == NULL)
  {
    return;
  }

  // Convert the seed from image coordinates to a physical point. The
  // connectivity filter receives seed points in the physical coordinate system.
  int extent[6];
  inputImage->GetExtent(extent);

  vtkIdType sizeX = extent[1] - extent[0] + 1;
  vtkIdType sizeY = extent[3] - extent[2] + 1;
  vtkIdType sizeZ = extent[5] - extent[4] + 1;

  if (sizeX <= 0 || sizeY <= 0 || sizeZ <= 0)
  {
    return;
  }

  vtkIdType seedX = extent[0] + m_Seed[0];
  vtkIdType seedY = extent[2] + m_Seed[1];
  vtkIdType seedZ = extent[4] + m_Seed[2];

  if (seedX < extent[0] || seedX > extent[1] || seedY < extent[2] || seedY > extent[3] || seedZ < extent[4] || seedZ > extent[5])
  {
    return;
  }

  vtkIdType xySize = sizeX * sizeY;
  vtkIdType seedId = (seedZ - extent[4]) * xySize + (seedY - extent[2]) * sizeX + (seedX - extent[0]);

  double seedPoint[3];
  inputImage->GetPoint(seedId, seedPoint);

  // vtkImageConnectivityFilter uses 6-connectivity for three-dimensional
  // images. Only voxels whose scalar value is inside the inclusive range are
  // considered part of the connected region.
  vtkALBASmartPointer<vtkPoints> seedPoints;
  seedPoints->InsertNextPoint(seedPoint);

  vtkALBASmartPointer<vtkPolyData> seedData;
  seedData->SetPoints(seedPoints);

  vtkALBASmartPointer<vtkImageConnectivityFilter> connectedFilter;
  connectedFilter->SetInputData(inputImage);
  connectedFilter->SetSeedData(seedData);
  connectedFilter->SetScalarRange(m_Lower, m_Upper);
  connectedFilter->SetExtractionModeToSeededRegions();
  connectedFilter->SetLabelModeToConstantValue();
  connectedFilter->SetLabelConstantValue(m_Replace);
  connectedFilter->SetLabelScalarTypeToInt();
  progressHelper.BindToVTKFilter(connectedFilter);
  connectedFilter->Update();

  // The filter output is a label image. Voxels outside the connected region
  // contain the background value zero, while the selected region contains
  // m_Replace.
  vtkImageData *image = connectedFilter->GetOutput();

  albaNEW(m_VolumeOut);
  m_VolumeOut->SetName("Connected Threshold");

  // move the extent to zero, keeping the image position
  vtkALBASmartPointer<vtkImageTranslateExtent> zeroExtent;
  zeroExtent->SetInputData(image);
  zeroExtent->SetTranslation(-image->GetExtent()[0], -image->GetExtent()[2], -image->GetExtent()[4]);
  zeroExtent->Update();

  m_VolumeOut->SetData(zeroExtent->GetOutput(), m_ResampleInput->GetTimeStamp());

  albaTagItem tagNature;
  tagNature.SetName("VME_NATURE");
  tagNature.SetValue("SYNTHETIC");
  m_VolumeOut->GetTagArray()->SetTag(tagNature);

  m_VolumeOut->Update();
  m_VolumeOut->GetTagArray()->SetTag(albaTagItem("VOLUME_TYPE", "BINARY"));

  // Generate a surface halfway between the background value and the selected
  // region value.
  vtkALBASmartPointer<vtkALBAVolumeToClosedSmoothSurface> volToSurface;
  volToSurface->SetInputData(m_VolumeOut->GetOutput()->GetVTKData());
  volToSurface->SetContourValue(m_Replace / 2.0);
  progressHelper.BindToVTKFilter(volToSurface);
  volToSurface->Update();

  vtkPolyData *surface = vtkPolyData::SafeDownCast(volToSurface->GetOutput());

  //Generating Surface VME
  albaNEW(m_SurfaceOut);
  m_SurfaceOut->SetName("Connected Threshold Surface");
  m_SurfaceOut->SetData(surface, m_ResampleInput->GetTimeStamp());
  m_SurfaceOut->ReparentTo(m_ResampleInput);
  m_SurfaceOut->Modified();
  m_SurfaceOut->Update();

  //Volume output is a child of surface out
  //The result tree is Input
  //                     |-Surface
  //                          |-Binary volume
  m_VolumeOut->ReparentTo(m_SurfaceOut);

  m_Output = m_SurfaceOut;

}
//----------------------------------------------------------------------------
void albaOpSegmentationRegionGrowingConnectedThreshold::OnEvent(albaEventBase *alba_event)
//----------------------------------------------------------------------------
{
  if (albaEvent *e = albaEvent::SafeDownCast(alba_event))
  {
    switch(e->GetId())
    {
    case ID_SEED:
      {
        double b[6],spacing[3],origin[3];
        albaVMEVolumeGray::SafeDownCast(m_ResampleInput)->GetOutput()->GetBounds(b);

        vtkImageData *sp = vtkImageData::SafeDownCast(albaVMEVolumeGray::SafeDownCast(m_ResampleInput)->GetOutput()->GetVTKData());

        sp->GetSpacing(spacing);
        sp->GetOrigin(origin);
        
        double pos[3];
        for (int i=0;i<3;i++)
        {
        	pos[i] = (m_Seed[i]*spacing[i])+origin[i]+b[i*2];
        }

        m_SphereVTK->SetCenter(pos);
        m_SphereVTK->Update();

        m_Sphere->SetData(m_SphereVTK->GetOutput(),0.0);
        m_Sphere->Update();

				GetViewManager()->CameraUpdate();
      }
      break;
    case VME_PICKED:
      {
      	vtkPoints *pts = vtkPoints::SafeDownCast(e->GetVtkObj());
      	if (pts)
      	{
          double position[3];
      	  pts->GetPoint(0,position);

          m_SphereVTK->SetCenter(position);
          m_SphereVTK->Update();

          m_Sphere->SetData(m_SphereVTK->GetOutput(),0.0);
          m_Sphere->Update();

          GetLogicManager()->VmeShow(m_Sphere, true);
					GetViewManager()->CameraUpdate();

          vtkImageData *sp = vtkImageData::SafeDownCast(albaVMEVolumeGray::SafeDownCast(m_ResampleInput)->GetOutput()->GetVTKData());

          int id;
          id = e->GetArg();
          double point[3],spacing[3],origin[3];
          sp->GetOrigin(origin);
          sp->GetPoint(id,point);
          sp->GetSpacing(spacing);
          int ix = (point[0]-origin[0])/spacing[0];
          int iy = (point[1]-origin[1])/spacing[1];
          int iz = (point[2]-origin[2])/spacing[2];

          m_Seed[0] = ix;
          m_Seed[1] = iy;
          m_Seed[2] = iz;

          double scalarValue = e->GetDouble();
          m_SeedScalarValue = scalarValue;
          m_Lower = scalarValue - 64;
          m_Upper = scalarValue + 64;

      	  m_Gui->Update();
      	}
      }

      break;
    case ID_GUI_OK:
      {
        Algorithm();
        OpStop(OP_RUN_OK);
      }
      break;
    case ID_GUI_CANCEL:
      {
        OpStop(OP_RUN_CANCEL);
      }
      break;
    default:
      Superclass::OnEvent(alba_event);
      break;
    }
  }
}
//----------------------------------------------------------------------------
void albaOpSegmentationRegionGrowingConnectedThreshold::SetSeed(int *seed)
//----------------------------------------------------------------------------
{
  for (int i=0;i<m_ImageDim;i++)
  {
    m_Seed[i]=seed[i];
  }
}
//----------------------------------------------------------------------------
void albaOpSegmentationRegionGrowingConnectedThreshold::GetSeed(int *seed)
//----------------------------------------------------------------------------
{
  for (int i=0;i<m_ImageDim;i++)
  {
    seed[i]=m_Seed[i];
  }
}
//----------------------------------------------------------------------------
int albaOpSegmentationRegionGrowingConnectedThreshold::CreateResample()
//----------------------------------------------------------------------------
{
 
  // if the volume is a rectilinear grid we resample it 
  if(m_Input->GetOutput()->GetVTKData()->IsA("vtkRectilinearGrid"))
  { 

    m_Resample=new albaOpVolumeResample();
    m_Resample->SetInput(m_Input);
    m_Resample->TestModeOn();
    m_Resample->AutoSpacing();
    m_Resample->GetSpacing(m_VolumeSpacing);
      
    m_Input->GetOutput()->GetVMELocalBounds(m_VolumeBounds);
    m_Resample->SetBounds(m_VolumeBounds,albaOpVolumeResample::CUSTOMBOUNDS);
          
    if (!CheckSpacing())
    {
      int answer = wxMessageBox( "Spacing values are too little and could generate memory problems - Continue?", "Warning", wxYES_NO, NULL);
      if (answer == wxNO)
      {
        return false;
      }
    }

		albaProgressBarHelper progressHelper;
		progressHelper.SetTextMode(m_TestMode);
		progressHelper.InitProgressBar("Waiting for volume to be resampled");

    m_Resample->Resample();
     
    albaVME *Output = m_Resample->GetOutput();
    m_ResampleInput=albaVMEVolumeGray::SafeDownCast(Output);
    m_ResampleInput->Update();

    // show volume resampled
    GetLogicManager()->VmeShow(m_ResampleInput, true);
    GetLogicManager()->VmeSelect(m_ResampleInput);
		GetViewManager()->CameraUpdate();
     
  }
  else 
  {
    m_ResampleInput=albaVMEVolumeGray::SafeDownCast(m_Input);
  }
  return true;

}
//----------------------------------------------------------------------------
bool albaOpSegmentationRegionGrowingConnectedThreshold::CheckSpacing()
//----------------------------------------------------------------------------
{
  if ((m_VolumeSpacing[0]/(m_VolumeBounds[1] - m_VolumeBounds[0]))*100 < SPACING_PERCENTAGE_BOUNDS)
  {
    return false;
  }
  if ((m_VolumeSpacing[1]/(m_VolumeBounds[3] - m_VolumeBounds[2]))*100 < SPACING_PERCENTAGE_BOUNDS)
  {
    return false;
  }
  if ((m_VolumeSpacing[2]/(m_VolumeBounds[5] - m_VolumeBounds[4]))*100 < SPACING_PERCENTAGE_BOUNDS)
  {
    return false;
  }

  return true;
}

