/*=========================================================================

 Program: ALBA (Agile Library for Biomedical Applications)
 Module: albaOpSegmentationRegionGrowingLocalAndGlobalThreshold
 Authors: Matteo Giacomoni
 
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

#include "albaOpSegmentationRegionGrowingLocalAndGlobalThreshold.h"
#include "albaGUIBusyInfo.h"

#include "albaDecl.h"
#include "albaGUI.h"
#include "albaVME.h"
#include "albaVMEVolumeGray.h"
#include "albaVMESurface.h"
#include "albaGUILutSlider.h"
#include "albaGUIHistogramWidget.h"
#include "albaGUIDialog.h"
#include "albaOpVolumeResample.h"
#include "albaProgressBarHelper.h"


#include "vtkMath.h"
#include "vtkALBASmartPointer.h"
#include "vtkALBARegionGrowingLocalGlobalThreshold.h"
#include "vtkImageData.h"
#include "vtkPointData.h"
#include "vtkImageTranslateExtent.h"
#include "vtkPolyDataConnectivityFilter.h"
#include "vtkImageMedian3D.h"
#include "vtkImageAccumulate.h"
#include "vtkImageCast.h"
#include "vtkFlyingEdges3D.h"
#include "vtkALBAHistogram.h"
#include "vtkImageDilateErode3D.h"

//----------------------------------------------------------------------------
albaCxxTypeMacro(albaOpSegmentationRegionGrowingLocalAndGlobalThreshold);

//----------------------------------------------------------------------------
albaOpSegmentationRegionGrowingLocalAndGlobalThreshold::albaOpSegmentationRegionGrowingLocalAndGlobalThreshold(albaString label) :
albaOp(label)
{
  m_OpType  = OPTYPE_OP;
  m_Canundo = true;
  m_InputPreserving = true;

  m_LowerLabel = -1;
  m_UpperLabel = 1;
  m_SphereRadius = 1;
  m_ApplyConnectivityFilter = false;

  m_VolumeOutputMorpho = NULL;
  m_VolumeOutputRegionGrowing = NULL;
  m_SurfaceOutput = NULL;

  m_SegmentedImage = NULL;
  m_MorphoImage = NULL;

  m_Histogram = NULL;
  m_Dialog = NULL;

  m_ComputedMedianFilter = false;

  m_Point1 = _("Bone Peak ");
  m_Point2 = _("Soft Peak ");
  m_Point3 = _("Bone Base ");
  m_Point4 = _("Soft Base ");

  m_CurrentPoint = 0;

  m_EliminateHistogramValues = true;
  m_ValuesToEliminate = -500;

  m_Threshold = 0.0;
  
}
//----------------------------------------------------------------------------
albaOpSegmentationRegionGrowingLocalAndGlobalThreshold::~albaOpSegmentationRegionGrowingLocalAndGlobalThreshold()
{
  albaDEL(m_VolumeOutputMorpho);
  albaDEL(m_VolumeOutputRegionGrowing);
  albaDEL(m_SurfaceOutput);
  vtkDEL(m_SegmentedImage);
  vtkDEL(m_MorphoImage);

  if (m_ComputedMedianFilter)
  {
    albaDEL(m_VolumeInput);
  }

  cppDEL(m_Dialog);
}
//----------------------------------------------------------------------------
albaOp* albaOpSegmentationRegionGrowingLocalAndGlobalThreshold::Copy()
{
  /** return a copy of itself, needs to put it into the undo stack */
  return new albaOpSegmentationRegionGrowingLocalAndGlobalThreshold(m_Label);
}
//----------------------------------------------------------------------------
bool albaOpSegmentationRegionGrowingLocalAndGlobalThreshold::InternalAccept(albaVME* vme)
{
  return vme && vme->IsA("albaVMEVolumeGray");
}
//----------------------------------------------------------------------------
void albaOpSegmentationRegionGrowingLocalAndGlobalThreshold::OpRun()
{
  m_VolumeInput = albaVMEVolumeGray::SafeDownCast(m_Input);

  vtkImageData *sp = vtkImageData::SafeDownCast(m_VolumeInput->GetOutput()->GetVTKData());
  vtkImageData *im = vtkImageData::SafeDownCast(m_VolumeInput->GetOutput()->GetVTKData());
  if (sp == NULL && im == NULL)
  {
    int answer = wxMessageBox(_("The data will be resampled! Proceed?"),_("Confirm"), wxYES_NO|wxICON_EXCLAMATION , NULL);
    if(answer == wxNO)
    {
      OpStop(OP_RUN_CANCEL);
      return;
    }
    albaGUIBusyInfo wait_info1("Resampling...", m_TestMode);
    albaOpVolumeResample *op = new albaOpVolumeResample();
    op->SetInput(m_VolumeInput);
    op->TestModeOn();
    op->OpRun();
    op->AutoSpacing();
    op->Resample();
    albaVMEVolumeGray *volOut=albaVMEVolumeGray::SafeDownCast(op->GetOutput());
    volOut->GetOutput()->Update();
    volOut->Update();

    albaDEL(op);

    m_VolumeInput=volOut;
  }

  m_VolumeInput->Update();

  int answer = wxMessageBox(_("Would you like to apply median filter to the data?"),_("Confirm"), wxYES_NO|wxICON_EXCLAMATION , NULL);
  if(answer == wxYES)
  {
    m_ComputedMedianFilter = true;

    vtkALBASmartPointer<vtkImageMedian3D> median;
    median->SetInputData(vtkImageData::SafeDownCast(m_VolumeInput->GetOutput()->GetVTKData()));
    median->SetKernelSize(3,3,3);
    median->Update();

    albaVMEVolumeGray *volMediano;
    albaNEW(volMediano);
    vtkDataSet *d = median->GetOutput();
    int k = d->GetNumberOfPoints();
    double sr[2];
    d->GetPointData()->GetScalars()->GetRange(sr);
    albaString name = m_Input->GetName();
    name<<" - Applied Median Filter";
    volMediano->SetName(name);
    // move the extent to zero, keeping the image position
    vtkALBASmartPointer<vtkImageTranslateExtent> f;
    f->SetInputConnection(median->GetOutputPort());
    f->SetTranslation(-median->GetOutput()->GetExtent()[0], -median->GetOutput()->GetExtent()[2], -median->GetOutput()->GetExtent()[4]);
    f->Update();
    volMediano->SetData(f->GetOutput(),m_VolumeInput->GetTimeStamp());
    volMediano->ReparentTo(m_VolumeInput);
    volMediano->Update();

    m_VolumeInput = volMediano;
  }

  albaNEW(m_VolumeOutputMorpho);
  albaNEW(m_VolumeOutputRegionGrowing);
  albaNEW(m_SurfaceOutput);

  vtkNEW(m_SegmentedImage);
  vtkNEW(m_MorphoImage);
  
  CreateGui();
  CreateHistogramDialog();
}
//----------------------------------------------------------------------------
void albaOpSegmentationRegionGrowingLocalAndGlobalThreshold::MorphologicalMathematics()
{
  //Perform the morphological closing operation
	albaProgressBarHelper progressHelper;
	progressHelper.SetTextMode(m_TestMode);
	progressHelper.InitProgressBar("Please wait, morphological mathematics...");

	int kernelSize = 2 * m_SphereRadius + 1;

	vtkALBASmartPointer<vtkImageDilateErode3D> dilateFilter;
	dilateFilter->SetInputData(m_SegmentedImage);
	dilateFilter->SetKernelSize(kernelSize, kernelSize, kernelSize);
	dilateFilter->SetDilateValue(m_LowerLabel);
	dilateFilter->SetErodeValue(m_UpperLabel);
	dilateFilter->Update();
	progressHelper.UpdateProgressBar(50);

	vtkALBASmartPointer<vtkImageDilateErode3D> erodeFilter;
	erodeFilter->SetInputConnection(dilateFilter->GetOutputPort());
	erodeFilter->SetKernelSize(kernelSize, kernelSize, kernelSize);
	erodeFilter->SetDilateValue(m_UpperLabel);
	erodeFilter->SetErodeValue(m_LowerLabel);
	erodeFilter->Update();
	progressHelper.UpdateProgressBar(100);

	m_MorphoImage->DeepCopy(erodeFilter->GetOutput());
}
//----------------------------------------------------------------------------
void albaOpSegmentationRegionGrowingLocalAndGlobalThreshold::RegionGrowing()
{
	albaProgressBarHelper progressHelper;
	progressHelper.SetTextMode(m_TestMode);
	progressHelper.InitProgressBar("Please wait, region growing...");
	
  //Get the vtk data from the input
  vtkImageData *imageData = vtkImageData::SafeDownCast(m_VolumeInput->GetOutput()->GetVTKData());

  //Get the thresholds values selected by the user
  //double lower,upper;
  //m_Histogram->GetThresholds(&lower,&upper);
  
  //Apply the region growing filter
  vtkALBASmartPointer<vtkALBARegionGrowingLocalGlobalThreshold> localFilter;
  localFilter->SetInput(imageData);
  localFilter->SetLowerLabel(m_LowerLabel);
  localFilter->SetLowerThreshold(m_Threshold);
  localFilter->SetUpperLabel(m_UpperLabel);
  localFilter->SetUpperThreshold(m_Threshold+400);
  localFilter->Update();

  //Save the result of the region growing
  m_SegmentedImage->DeepCopy(localFilter->GetOutput());

}
//----------------------------------------------------------------------------
// widget ID's
enum REGION_GROWING_ID
{
  ID_TO_START = MINID,
  ID_SLIDER_LABELS,
  ID_ROLLOUT_LABELS,
  ID_SPHERE_RADIUS,
  ID_APPLY_CONNECTIVITY_FILTER,
  ID_REGION_GROWING,
  ID_MORPHOLOGICAL,
  ID_APPLY_MEDIAN_FILTER,
  ID_DIALOG_HISTOGRAM,
  ID_DIALOG_OK,
  ID_ELIMINATE_HISTOGRAM_VALUES,
  ID_VALUES_TO_ELIMINATE,
  ID_THRESHOLD,
};
//----------------------------------------------------------------------------
void albaOpSegmentationRegionGrowingLocalAndGlobalThreshold::CreateGui()
{
  m_Gui = new albaGUI(this);

  m_Gui->Button(ID_DIALOG_HISTOGRAM,_("Select points"));
  m_Gui->Label(&m_Point1,false,true);
  m_Gui->Label(&m_Point2,false,true);
  m_Gui->Label(&m_Point3,false,true);
  m_Gui->Label(&m_Point4,false,true);
  m_BoneParam1 = "";
  m_BoneParam2 = "";
  m_BoneParam3 = "";
  m_Gui->Label(&m_BoneParam1,false,true);
  m_Gui->Label(&m_BoneParam2,false,true);
  m_Gui->Label(&m_BoneParam3,false,true);
  m_SoftParam1 = "";
  m_SoftParam2 = "";
  m_SoftParam3 = "";
  m_Gui->Label(&m_SoftParam1,false,true);
  m_Gui->Label(&m_SoftParam2,false,true);
  m_Gui->Label(&m_SoftParam3,false,true);
  m_Gui->Bool(ID_ELIMINATE_HISTOGRAM_VALUES,_("Eliminate Values"),&m_EliminateHistogramValues,1);
  m_Gui->Double(ID_VALUES_TO_ELIMINATE,_(""),&m_ValuesToEliminate);
  m_Gui->Enable(ID_VALUES_TO_ELIMINATE,m_EliminateHistogramValues == true);
  m_Gui->Divider(1);

  m_Gui->Double(ID_THRESHOLD,_("Threshold"),&m_Threshold);

  m_GuiLabels = new albaGUI(this);
  m_Gui->RollOut(ID_ROLLOUT_LABELS, _("Labels"), m_GuiLabels, false);

  m_LowerLabel = VTK_UNSIGNED_CHAR_MIN;
  m_UpperLabel = VTK_UNSIGNED_CHAR_MAX;

  wxBoxSizer *sizer2 = new wxBoxSizer(wxHORIZONTAL);
  m_SliderLabels = new albaGUILutSlider(m_GuiLabels,ID_SLIDER_LABELS ,wxPoint(0,0),wxSize(10,24), 0, "Label");
  m_SliderLabels->SetListener(this);
  m_SliderLabels->SetSize(5,24);
  m_SliderLabels->SetMinSize(wxSize(5,24));
  m_SliderLabels->SetRange(m_LowerLabel,m_UpperLabel);
  m_SliderLabels->SetSubRange(m_LowerLabel,m_UpperLabel);

  sizer2->Add(m_SliderLabels,wxALIGN_CENTER|wxRIGHT);

  m_GuiLabels->Add(sizer2);
  m_GuiLabels->FitGui();

  m_Gui->Divider(1);
  m_Gui->Integer(ID_SPHERE_RADIUS,_("Radius"),&m_SphereRadius);
  m_Gui->Enable(ID_SPHERE_RADIUS,false);
  m_Gui->Divider(1);
  m_Gui->Bool(ID_APPLY_CONNECTIVITY_FILTER,_("Extract biggest region"),&m_ApplyConnectivityFilter,1);
  m_Gui->Enable(ID_APPLY_CONNECTIVITY_FILTER,false);
  m_Gui->Divider(1);
  m_Gui->Button(ID_REGION_GROWING,_("Region growing"));
  m_Gui->Button(ID_MORPHOLOGICAL,_("Morphological closing"));
  m_Gui->Enable(ID_MORPHOLOGICAL,false);

	//////////////////////////////////////////////////////////////////////////
	m_Gui->Label("");
	m_Gui->Divider(1);
	m_Gui->OkCancel();
	m_Gui->Label("");

	m_Gui->Enable(ID_GUI_OK, false);

  m_Gui->FitGui();
  ShowGui();
}

//----------------------------------------------------------------------------
void albaOpSegmentationRegionGrowingLocalAndGlobalThreshold::CreateHistogramDialog()
{
  m_Dialog = new albaGUIDialog("Histogram", albaCLOSEWINDOW | albaRESIZABLE);

  m_Histogram = new albaGUIHistogramWidget(m_Gui,-1,wxPoint(0,0),wxSize(400,500),wxTAB_TRAVERSAL);
  m_Histogram->SetListener(this);
  vtkImageData *hd = vtkImageData::SafeDownCast(m_VolumeInput->GetOutput()->GetVTKData());
  m_Histogram->SetData(hd->GetPointData()->GetScalars());

  albaGUI *gui = new albaGUI(this);
  gui->Add(m_Histogram,1);
  gui->AddGui(m_Histogram->GetGui());
  gui->Button(ID_DIALOG_OK,_("OK"));
  gui->FitGui();
  gui->Update();

  m_Dialog->Add(gui,1);
  m_Dialog->SetMinSize(wxSize(600,600));
}
//----------------------------------------------------------------------------
void albaOpSegmentationRegionGrowingLocalAndGlobalThreshold::ComputeParam()
{
  double boneParameters[3],softIssueParameters[3];
  double boneMean = (double)m_Point1Value;
  //double boneStDev = (double)abs(m_Point3Value-boneMean)/3;
  //double boneStDev = (double)1/(m_Point1HistogramValue*sqrt(vtkMath::DoublePi()));
  //double softIssueStDev = (double)1/(m_Point2HistogramValue*sqrt(vtkMath::DoublePi()));
  double softIssueMean = (double)m_Point2Value;
  //double softIssueStDev = (double)abs(m_Point4Value-softIssueMean)/3;
  boneParameters[0] = (double)m_Point1HistogramValue;
  boneParameters[1] = (double)boneMean;
  boneParameters[2] = (double)abs(m_Point3Value-boneMean)/3;

  softIssueParameters[0] = (double)m_Point2HistogramValue;
  softIssueParameters[1] = (double)softIssueMean;
  softIssueParameters[2] = (double)abs(m_Point4Value-softIssueMean)/3;

  m_BoneParam1 = "bone " + albaString(boneParameters[0]);
  m_BoneParam2 = "bone " + albaString(boneParameters[1]);
  m_BoneParam3 = "bone " + albaString(boneParameters[2]);

  m_SoftParam1 = "soft " + albaString(softIssueParameters[0]);
  m_SoftParam2 = "soft " + albaString(softIssueParameters[1]);
  m_SoftParam3 = "soft " + albaString(softIssueParameters[2]);

  m_Gui->Update();
}
//----------------------------------------------------------------------------
void albaOpSegmentationRegionGrowingLocalAndGlobalThreshold::WriteHistogramFiles()
{
  vtkImageData *hd = vtkImageData::SafeDownCast(m_VolumeInput->GetOutput()->GetVTKData());
  double sr[2];
  hd->GetScalarRange(sr);
  double srw = sr[1]-sr[0];

  vtkALBASmartPointer<vtkImageData> imageData;
  imageData->SetDimensions(hd->GetPointData()->GetScalars()->GetNumberOfTuples(),1,1);
  imageData->AllocateScalars(hd->GetPointData()->GetScalars()->GetDataType(),1);
  imageData->GetPointData()->SetScalars(hd->GetPointData()->GetScalars());
  imageData->GetScalarRange(sr);

  vtkALBASmartPointer<vtkImageAccumulate> accumulate;
  accumulate->SetInputData(imageData);
  accumulate->SetComponentOrigin(sr[0],0,0);  
  accumulate->SetComponentExtent(0,srw,0,0,0,0);
  accumulate->SetComponentSpacing(1,0,0); // bins maps all the Scalars Range
  accumulate->Update();

  wxString newDir = (albaGetApplicationDirectory()).GetCStr();
  wxString oldDir = wxGetCwd();
  wxSetWorkingDirectory(newDir);

  double val = accumulate->GetOutput()->GetPointData()->GetScalars()->GetTuple1(178);
  int numOfValues = 0;
  int startIndex = -1;
  int numOfTuples = accumulate->GetOutput()->GetPointData()->GetScalars()->GetNumberOfTuples();
  double step = (double)(srw+1)/numOfTuples;
  if (m_EliminateHistogramValues == true)
  {
    for (int i=0;i<accumulate->GetOutput()->GetPointData()->GetScalars()->GetNumberOfTuples();i++)
    {
      if (((step*i) + sr[0])>m_ValuesToEliminate)
      {
        if (startIndex == -1)
        {
          startIndex = i;
        }
        numOfValues++;
      }
    }
  }
  else
  {
    startIndex = 0;
    numOfValues = accumulate->GetOutput()->GetPointData()->GetScalars()->GetNumberOfTuples();
  }
  double *x = new double[numOfValues];
  double *y = new double[numOfValues];

  ofstream xFile;
  xFile.open("x.txt");
  ofstream yFile;
  yFile.open("y.txt");
  xFile<<"[";
  yFile<<"[";
  for (int j=startIndex, i=0;j<accumulate->GetOutput()->GetPointData()->GetScalars()->GetNumberOfTuples();j++,i++)
  {
    x[i] = floor((step*j) + sr[0]);
    if (x[i] == 0) //&& (i>0 && j+1<accumulate->GetOutput()->GetPointData()->GetScalars()->GetNumberOfTuples()))//To delete a peak in the zero value
    {
      y[i] = (y[i-1] + accumulate->GetOutput()->GetPointData()->GetScalars()->GetTuple1(j+1))/2;
    }
    else
    {
      y[i] = accumulate->GetOutput()->GetPointData()->GetScalars()->GetTuple1(j);
    }
    

    xFile<<x[i];
    yFile<<y[i];
    if (i != numOfValues-1)
    {
      xFile<<",";
      yFile<<",";
    }
  }

  xFile<<"]";
  xFile.close();

  yFile<<"]";
  yFile.close();

  wxSetWorkingDirectory(oldDir);
}
//----------------------------------------------------------------------------
void albaOpSegmentationRegionGrowingLocalAndGlobalThreshold::OnHistogramBinPicked(int histogramValue, double scalar)
{
  // the CTRL+clicks on the histogram set in turn the bone peak, the soft peak, the bone base and the soft base
  if (m_CurrentPoint % 4 == 0)
  {
    m_Point1 = albaString::Format("Bone Peak : %d",histogramValue);
    m_Point1Value = scalar;
    m_Point1HistogramValue = histogramValue;
  }
  if (m_CurrentPoint % 4 == 1)
  {
    m_Point2 = albaString::Format("Soft Peak : %d",histogramValue);
    m_Point2Value = scalar;
    m_Point2HistogramValue = histogramValue;
  }
  if (m_CurrentPoint % 4 == 2)
  {
    m_Point3 = albaString::Format("Bone Base : %.2f",scalar);
    m_Point3Value = scalar;
  }
  if (m_CurrentPoint % 4 == 3)
  {
    m_Point4 = albaString::Format("Soft Base : %.2f",scalar);
    m_Point4Value = scalar;

    ComputeParam();
    WriteHistogramFiles();
  }

  m_CurrentPoint++;

  m_Gui->Update();
}
//----------------------------------------------------------------------------
void albaOpSegmentationRegionGrowingLocalAndGlobalThreshold::OnEvent(albaEventBase *alba_event)
{
  if (albaEvent *e = albaEvent::SafeDownCast(alba_event))
  {
    // the ids of the histogram widget start from MINID as the ones of the gui: the sender tells them apart
    if (e->GetSender() == m_Histogram && e->GetId() == albaGUIHistogramWidget::ID_BIN_PICKED)
      OnHistogramBinPicked(e->GetArg(), e->GetDouble());
    else switch(e->GetId())
    {
    case ID_ELIMINATE_HISTOGRAM_VALUES:
      {
        m_Gui->Enable(ID_VALUES_TO_ELIMINATE,m_EliminateHistogramValues == true);
      }
      break;
    case ID_DIALOG_OK:
      {
        m_Dialog->EndModal(wxID_OK);
      }
      break;
    case ID_DIALOG_HISTOGRAM:
      {
        m_Dialog->ShowModal();
      }
      break;
    case ID_REGION_GROWING:
      {
        RegionGrowing();

        //Move the extent of the region growing output to zero, keeping its position
        vtkALBASmartPointer<vtkImageTranslateExtent> filter;
        filter->SetInputData(m_SegmentedImage);
        filter->SetTranslation(-m_SegmentedImage->GetExtent()[0], -m_SegmentedImage->GetExtent()[2], -m_SegmentedImage->GetExtent()[4]);
        filter->Update();

        //Generate the vme output of the region growing
        m_VolumeOutputRegionGrowing->SetData((vtkImageData *)filter->GetOutput(),m_VolumeInput->GetTimeStamp());
        m_VolumeOutputRegionGrowing->SetName(_("Segmentation Output - first step"));
        m_VolumeOutputRegionGrowing->ReparentTo(m_VolumeInput);
        m_VolumeOutputRegionGrowing->Update();

        GetLogicManager()->VmeShow(m_VolumeOutputRegionGrowing, true);

        if (m_SegmentedImage != NULL)
        {
          m_Gui->Enable(ID_SPHERE_RADIUS,true);
          m_Gui->Enable(ID_APPLY_CONNECTIVITY_FILTER,true);
          m_Gui->Enable(ID_MORPHOLOGICAL,true);
          m_Gui->Update();
        }
      }
      break;
    case ID_MORPHOLOGICAL:
      {
        MorphologicalMathematics();

        //Move the extent of the morphological closing output to zero, keeping its position
        vtkALBASmartPointer<vtkImageTranslateExtent> filter;
        filter->SetInputData(m_MorphoImage);
        filter->SetTranslation(-m_MorphoImage->GetExtent()[0], -m_MorphoImage->GetExtent()[2], -m_MorphoImage->GetExtent()[4]);
        filter->Update();

        //Generate the vme output of the morphological closing
        m_VolumeOutputMorpho->SetData((vtkImageData *)filter->GetOutput(),m_VolumeInput->GetTimeStamp());
        m_VolumeOutputMorpho->SetName(_("Segmentation Output - second step"));
        m_VolumeOutputMorpho->ReparentTo(m_VolumeInput);
        m_VolumeOutputMorpho->Update();

        vtkALBASmartPointer<vtkFlyingEdges3D> extractIsosurface;
        extractIsosurface->SetInputConnection(filter->GetOutputPort());
        extractIsosurface->SetNumberOfContours(1);
        extractIsosurface->SetValue(0,m_UpperLabel);
        extractIsosurface->Update();

        vtkALBASmartPointer<vtkPolyDataConnectivityFilter> connectivityFilter;
        int result = ALBA_OK;
        if (m_ApplyConnectivityFilter == true)
        {
          connectivityFilter->SetInputData(extractIsosurface->GetOutput());
          connectivityFilter->SetExtractionModeToLargestRegion();
          connectivityFilter->Update();

          result = m_SurfaceOutput->SetData(connectivityFilter->GetOutput(),m_VolumeInput->GetTimeStamp());
        }
        else
        {
          result = m_SurfaceOutput->SetData(extractIsosurface->GetOutput(),m_VolumeInput->GetTimeStamp());
        }

        if (result == ALBA_ERROR)
        {
          wxMessageBox("There was an error during extracting the surface!");
          m_Gui->Enable(ID_GUI_OK,false);
        }
        else
        {
        	m_SurfaceOutput->SetName(_("Segmentation Output - extract isosurface"));
        	m_SurfaceOutput->ReparentTo(m_VolumeInput);
        	m_SurfaceOutput->Update();
  
        	GetLogicManager()->VmeShow(m_VolumeOutputMorpho, true);
          m_Gui->Enable(ID_GUI_OK,true);
        }


      }
      break;
    case ID_RANGE_MODIFIED:
      {
        if (e->GetSender() == m_SliderLabels)
        {
          //Get the label values modified by the user
          m_SliderLabels->GetSubRange(&m_LowerLabel,&m_UpperLabel);
        }
      }
      break;
    case ID_GUI_OK:
      {
        this->OpStop(OP_RUN_OK);
        return;
      }
      break;
    case ID_GUI_CANCEL:
      {
        this->OpStop(OP_RUN_CANCEL);
        return;
      }
      break;
    default:
      Superclass::OnEvent(alba_event);
      break; 
    }
  }
}
//----------------------------------------------------------------------------
void albaOpSegmentationRegionGrowingLocalAndGlobalThreshold::OpStop(int result)
{
  if (result == OP_RUN_CANCEL)
  {
	  if (m_VolumeOutputRegionGrowing)
	  {
	    m_VolumeOutputRegionGrowing->ReparentTo(NULL);
	  }
	  if (m_VolumeOutputMorpho)
	  {
	    m_VolumeOutputMorpho->ReparentTo(NULL);
	  }
	  if (m_SurfaceOutput)
	  {
	    m_SurfaceOutput->ReparentTo(NULL);
	  }

		GetViewManager()->CameraUpdate();
  }

  if (m_Gui)
  {
  	HideGui();
  }
  NotifyOpEnd(result);        
}
//----------------------------------------------------------------------------
void albaOpSegmentationRegionGrowingLocalAndGlobalThreshold::OpDo()
{
  if (m_VolumeOutputRegionGrowing )
  {
    m_VolumeOutputRegionGrowing->ReparentTo(m_Input);
  }
  if (m_VolumeOutputMorpho)
  {
    m_VolumeOutputMorpho->ReparentTo(m_Input);
  }
  if (m_SurfaceOutput)
  {
    m_SurfaceOutput->ReparentTo(m_Input);
  }

  if (m_VolumeOutputMorpho == NULL && m_VolumeOutputRegionGrowing == NULL && m_SurfaceOutput == NULL)
  {
    return;
  }
	GetViewManager()->CameraUpdate();
}
//----------------------------------------------------------------------------
void albaOpSegmentationRegionGrowingLocalAndGlobalThreshold::OpUndo()
{
  if (m_VolumeOutputRegionGrowing)
  {
    GetLogicManager()->VmeRemove(m_VolumeOutputRegionGrowing);
  }
  if (m_VolumeOutputMorpho)
  {
    GetLogicManager()->VmeRemove(m_VolumeOutputMorpho);
  }
  if (m_SurfaceOutput)
  {
    GetLogicManager()->VmeRemove(m_SurfaceOutput);
  }

  if (m_VolumeOutputMorpho == NULL && m_VolumeOutputRegionGrowing == NULL && m_SurfaceOutput == NULL)
  {
    return;
  }
	GetViewManager()->CameraUpdate();
}
