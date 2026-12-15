/*=========================================================================

 Program: ALBA (Agile Library for Biomedical Applications)
 Module: albaVMELabeledVolume
 Authors: Roberto Mucci
 
 Copyright (c) BIC
 All rights reserved. See Copyright.txt or


 This software is distributed WITHOUT ANY WARRANTY; without even
 the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR
 PURPOSE.  See the above copyright notice for more information.

=========================================================================*/

#include "albaDefines.h" 
#include "albaGUIDecl.h"
//----------------------------------------------------------------------------
// NOTE: Every CPP file in the ALBA must include "albaDefines.h" as first.
// This force to include Window,wxWidgets and VTK exactly in this order.
// Failing in doing this will result in a run-time error saying:
// "Failure#0: The value of ESP was not properly saved across a function call"
//----------------------------------------------------------------------------

#include "albaVMELabeledVolume.h"


#include "albaGUI.h"
#include "albaGUIDialogPreview.h"
#include "mmaMaterial.h"
#include "mmaVolumeMaterial.h"
#include "albaVME.h"
#include "albaTransform.h"
#include "albaGUICheckListBox.h"
#include "albaRWIBase.h"
#include "albaRWI.h"
#include "albaString.h"
#include "albaDataPipeCustom.h"
#include "albaStorageElement.h"
#include "albaVMEItemVTK.h" 
#include "albaTagItem.h"
#include "albaTagArray.h"
#include "albaVMEVolumeGray.h"
#include "albaVMEOutputVolume.h"

#include "vtkWindowLevelLookupTable.h"
#include "vtkImageData.h"
#include "vtkRectilinearGrid.h"
#include "vtkTexture.h"
#include "vtkPolyDataMapper.h"
#include "vtkCamera.h"
#include "vtkProbeFilter.h"
#include "vtkPlaneSource.h"
#include "vtkProperty.h"
#include "vtkPoints.h"
#include "vtkPointData.h"
#include "vtkDataSet.h"
#include "vtkRenderer.h"
#include "vtkRenderWindow.h"

#include <list>
#include <vector>

#define OUTRANGE_SCALAR -1000

//-------------------------------------------------------------------------
albaCxxTypeMacro(albaVMELabeledVolume);
//-------------------------------------------------------------------------

//------------------------------------------------------------------------------
albaVMELabeledVolume::albaVMELabeledVolume()
//------------------------------------------------------------------------------
{
  m_LabelCheckBox = NULL;
  m_EditMode = false;
  m_DataCopied = false;
  m_CheckMin = 0; 
  m_CheckMax = 0;
  m_MaxValue = 0;
  m_MinValue = 0;
  m_CheckListId = 0;

  m_VolumeLink = NULL;
  m_Dlg = NULL;
  m_Rwi = NULL;	
  m_DlgGui = NULL;
  m_LookUpTable = NULL;
  m_LookUpTableColor = NULL;
  m_ProbeFilter = NULL;  
  m_SP= NULL;
  m_RG = NULL;
  m_Texture = NULL;
  m_SMapper = NULL;
  m_ActorSlice = NULL;  

  m_LabelNameValue = "";

  albaNEW(m_Transform);
  albaVMEOutputVolume *output = albaVMEOutputVolume::New(); // an output with no data
  output->SetTransform(m_Transform); // force my transform in the output
  SetOutput(output);
 
  DependsOnLinkedNodeOn();

  // attach a data pipe which creates a bridge between VTK and ALBA
  albaDataPipeCustom *dpipe = albaDataPipeCustom::New();
  dpipe->SetDependOnAbsPose(true);
  SetDataPipe(dpipe);
  dpipe->SetInput(NULL);
   
  for(int i=0; i<6; i++) 
    m_BBox[i] = 0;
}
//------------------------------------------------------------------------------
albaVMELabeledVolume::~albaVMELabeledVolume()
//------------------------------------------------------------------------------
{
  albaDEL(m_Transform);
  if (m_DataCopied)
    albaDEL(m_Dataset);
  m_VolumeLink = NULL;
  m_CheckedVector.clear();
  m_LabelNameVector.clear();

  if ( m_Dlg )
    DeleteOpDialog();
}

//-------------------------------------------------------------------------
int albaVMELabeledVolume::DeepCopy(albaVME *a)
//-------------------------------------------------------------------------
{ 
  if (Superclass::DeepCopy(a) == ALBA_OK)
  {
    albaVMELabeledVolume *lab_volume = albaVMELabeledVolume::SafeDownCast(a);
    albaVME *linked_node = lab_volume->GetLink("VolumeLink");
    if (linked_node)
    {
      SetVolumeLink(linked_node);
    }
    m_Transform->SetMatrix(lab_volume->m_Transform->GetMatrix());

    return ALBA_OK;
  }  
  return ALBA_ERROR;
}
//-------------------------------------------------------------------------
bool albaVMELabeledVolume::Equals(albaVME *vme)
//-------------------------------------------------------------------------
{
  bool ret = false;
  if (Superclass::Equals(vme))
  {
    ret = m_Transform->GetMatrix() == ((albaVMELabeledVolume *)vme)->m_Transform->GetMatrix() && \
      GetLink("VolumeLink") == ((albaVMELabeledVolume *)vme)->GetLink("VolumeLink");
  }
  return ret;
}
//----------------------------------------------------------------------------
void albaVMELabeledVolume::DeleteOpDialog()
//----------------------------------------------------------------------------
{
  m_Rwi->m_RenFront->RemoveActor( m_ActorSlice );  

  vtkDEL( m_LookUpTable );
  vtkDEL( m_LookUpTableColor );
  vtkDEL( m_SP);
  vtkDEL( m_ProbeFilter );
  vtkDEL( m_Texture ); 
  vtkDEL( m_SMapper );
  vtkDEL( m_ActorSlice );  
  cppDEL( m_Dlg ); 
  m_DlgGui = NULL;
}

//-------------------------------------------------------------------------
void albaVMELabeledVolume::SetVolumeLink(albaVME *n)
//-------------------------------------------------------------------------
{
  SetLink("VolumeLink", n);
  CopyDataset();
  Modified();
}

//-------------------------------------------------------------------------
void albaVMELabeledVolume::InternalPreUpdate()
//-------------------------------------------------------------------------
{
  m_VolumeLink = GetVolumeLink();
  EnableWidgets(m_VolumeLink != NULL);

  if (m_VolumeLink == NULL)
  {
    return;
  }

  if (!m_DataCopied)
  {
    CopyDataset();
  }
  GenerateLabeledVolume(); 
}
//-------------------------------------------------------------------------
void albaVMELabeledVolume::CopyDataset()
//-------------------------------------------------------------------------
{
  m_VolumeLink = GetVolumeLink();
  if (m_VolumeLink)
  {
    vtkDataSet *data = m_VolumeLink->GetOutput()->GetVTKData();
    m_Dataset = data->NewInstance();
    m_Dataset->DeepCopy(data);
    ((albaDataPipeCustom *)GetDataPipe())->SetInput(m_Dataset); 
    RetrieveTag();
    m_DataCopied = true;

    double scalarRange[2];

    //Set the scalar values  of the labeled volume to OUTRANGE_SCALAR
    vtkDataArray *originalScalars;
    originalScalars = m_Dataset->GetPointData()->GetScalars();
    originalScalars->FillComponent(0, OUTRANGE_SCALAR);
    originalScalars->Modified();
    originalScalars->GetRange(scalarRange);

    mmaVolumeMaterial *volMaterial = GetMaterial();
//    albaNEW(volMaterial);  //@@@@@@@@ Do the code below needs for something??
    volMaterial->DeepCopy(((albaVMEVolumeGray *)m_VolumeLink)->GetMaterial());
    volMaterial->UpdateFromTables();

    mmaVolumeMaterial *labelMaterial = ((albaVMEOutputVolume *)this->GetOutput())->GetMaterial();
    if  (labelMaterial)
    {
      ((albaVMEOutputVolume *)this->GetOutput())->GetMaterial()->DeepCopy(volMaterial);
      labelMaterial->m_ColorLut->SetTableRange(scalarRange);
      labelMaterial->UpdateFromTables();
    }
    else
    {
      ((albaVMEOutputVolume *)this->GetOutput())->SetMaterial(volMaterial);
      ((albaVMEOutputVolume *)this->GetOutput())->Update();
      mmaVolumeMaterial *NewlabelMaterial = ((albaVMEOutputVolume *)this->GetOutput())->GetMaterial();
      NewlabelMaterial->m_ColorLut->SetTableRange(scalarRange);
      NewlabelMaterial->UpdateFromTables();
    }
  }
}

//-------------------------------------------------------------------------
void albaVMELabeledVolume::SetMatrix(const albaMatrix &mat)
//-------------------------------------------------------------------------
{
  m_Transform->SetMatrix(mat);
  Modified();
}

//-------------------------------------------------------------------------
void albaVMELabeledVolume::GetLocalTimeStamps(std::vector<albaTimeStamp> &kframes)
//-------------------------------------------------------------------------
{
  kframes.clear(); // no timestamps
}
//-------------------------------------------------------------------------
albaVME *albaVMELabeledVolume::GetVolumeLink()
//-------------------------------------------------------------------------
{
  return GetLink("VolumeLink");
}

//-------------------------------------------------------------------------
void albaVMELabeledVolume::UpdateScalars()
//-------------------------------------------------------------------------
{
  m_VolumeLink = GetVolumeLink();
  EnableWidgets(m_VolumeLink != NULL);
  if (m_VolumeLink)
  {
    vtkDataSet *data = m_VolumeLink->GetOutput()->GetVTKData();
    m_Dataset->GetPointData()->GetScalars()->DeepCopy(data->GetPointData()->GetScalars());
    m_Dataset->GetPointData()->GetScalars()->Modified();
  }
  else
  {
    //Set the scalar values of the labeled volume to OUTRANGE_SCALAR
    vtkDataArray *originalScalars;

    if ( m_Dataset->IsA( "vtkImageData" ) )
    {
      vtkImageData *sp = (vtkImageData*) m_Dataset;
      originalScalars = sp->GetPointData()->GetScalars();  
    }
    else if ( m_Dataset->IsA( "vtkRectilinearGrid" ) )
    {    
      vtkRectilinearGrid *rg = (vtkRectilinearGrid*) m_Dataset;
      originalScalars = rg->GetPointData()->GetScalars();  
    }

    int not = originalScalars->GetNumberOfTuples();
    for ( int i = 0; i < not; i++ )
    {
      originalScalars->SetTuple1( i, OUTRANGE_SCALAR ); 
    }
    originalScalars->Modified();
    m_Dataset->GetPointData()->SetScalars(originalScalars);
    m_Dataset->Modified();
  }
}

//-------------------------------------------------------------------------
void albaVMELabeledVolume::GenerateLabeledVolume()
//-------------------------------------------------------------------------
{
  UpdateScalars();

  if (m_VolumeLink)
  {
    vtkDataArray *labelScalars;
    vtkDataArray *volumeScalars;

    if ( m_Dataset->IsA( "vtkImageData" ) )
    {
      vtkImageData *sp = (vtkImageData*) m_Dataset;
      labelScalars = sp->GetPointData()->GetScalars();
      volumeScalars = sp->GetPointData()->GetScalars();  
    }
    else if ( m_Dataset->IsA( "vtkRectilinearGrid" ) )
    {    
      vtkRectilinearGrid *rg = (vtkRectilinearGrid*) m_Dataset;
      labelScalars = rg->GetPointData()->GetScalars();
      volumeScalars = rg->GetPointData()->GetScalars();  
    }
    int numberC = m_TagLabel->GetNumberOfComponents();
    bool lastComponent = false;
    int numberChecked = 0;

    std::vector<int> minVector;
    std::vector<int> maxVector;
    std::vector<int> labelIntVector;

    int counter= 0;
    //Fill the vectors of range and label value
    for (int c = 0; c < m_CheckedVector.size(); c++)
    {
      if (m_CheckedVector.at(c))
      {
        albaString label = m_LabelNameVector.at(c);
        m_LabelIntValue = GetLabelValue(label);
        labelIntVector.push_back(m_LabelIntValue);
        m_MinValue = GetMin(label);
        minVector.push_back(m_MinValue);
        m_MaxValue = GetMax(label);
        maxVector.push_back(m_MaxValue);
        counter++;
      }
    }
    
    int labelVlaue;
    if (counter != 0)
    {
      int not = volumeScalars->GetNumberOfTuples();
      for ( int i = 0; i < not; i++ )
      {
        bool modified = false;
        double scalarValue = volumeScalars->GetComponent( i, 0 );
        for (int c = 0; c < labelIntVector.size(); c++)
        {
          if ( scalarValue >= minVector.at(c) && scalarValue <= maxVector.at(c))
          { 
            labelVlaue = labelIntVector.at(c);
            labelScalars->SetTuple1( i, labelVlaue ); 
            modified = true;
          }
        }
        if (!modified)
        {
          labelScalars->SetTuple1( i, OUTRANGE_SCALAR); 
        }
      }
      
      labelScalars->Modified();
      m_Dataset->GetPointData()->SetScalars(labelScalars);
      m_Dataset->Modified();
    }
    else
    {
      int not = volumeScalars->GetNumberOfTuples();
      for ( int i = 0; i < not; i++ )
      {
        labelScalars->SetTuple1( i, OUTRANGE_SCALAR); 
      }
      labelScalars->Modified();
      m_Dataset->GetPointData()->SetScalars(labelScalars);
      m_Dataset->Modified();
    }

    double scalarRange[2];
    labelScalars->GetRange(scalarRange);

    mmaVolumeMaterial *labelMaterial = ((albaVMEOutputVolume *)this->GetOutput())->GetMaterial();
    labelMaterial->m_ColorLut->SetTableRange(scalarRange);
    labelMaterial->UpdateFromTables();

    GetViewManager()->CameraUpdate();
  }
}

//-----------------------------------------------------------------------
void albaVMELabeledVolume::RetrieveTag()
//----------------------------------------------------------------------
{ 
  bool tagPresent = this->GetTagArray()->IsTagPresent("LABELS");
  if (!tagPresent)
  {
    albaTagItem tag_Item;
    tag_Item.SetName("LABELS");
    this->GetTagArray()->SetTag(tag_Item);
  }
  m_TagLabel = new albaTagItem;
  m_TagLabel = this->GetTagArray()->GetTag( "LABELS" );
}

//-----------------------------------------------------------------------
int albaVMELabeledVolume::InternalStore(albaStorageElement *parent)
//-----------------------------------------------------------------------
{  
  if (Superclass::InternalStore(parent)==ALBA_OK)
  {
    parent->StoreMatrix("Transform",&m_Transform->GetMatrix());
    return ALBA_OK;
  }
  return ALBA_ERROR;
}
//-----------------------------------------------------------------------
int albaVMELabeledVolume::InternalRestore(albaStorageElement *node)
//-----------------------------------------------------------------------
{
  if (Superclass::InternalRestore(node)==ALBA_OK)
  {
    albaMatrix matrix;
    if (node->RestoreMatrix("Transform",&matrix)==ALBA_OK)
    {
      m_Transform->SetMatrix(matrix);
      return ALBA_OK;
    }
  }

  return ALBA_ERROR;
}

//----------------------------------------------------------------------------
albaGUI* albaVMELabeledVolume::CreateGui()
//----------------------------------------------------------------------------
{
  m_VolumeLink = GetVolumeLink();
  if (m_VolumeLink)
  {
    CopyDataset();
  }
 
  // GUI
  m_Gui = albaVME::CreateGui(); // Called to show info about vmes' type and name
  m_Gui->SetListener(this); 

  // Settings for the buttons that will control the list box
	m_Gui->TwoButtons(ID_INSERT_LABEL, ID_REMOVE_LABEL, "Add Label", "Remove Label");
	m_Gui->Button(ID_EDIT_LABEL, "Edit label", "", "Edit a label");

  if (m_VolumeLink)
  {
    EnableWidgets(true);
  }

  m_Gui->Divider(2);  
  m_LabelCheckBox = m_Gui->CheckList(ID_LABELS,"Labels",360,"Chose label to visualize");
 
  typedef std::list< albaString > LIST;
  LIST myList;     
  LIST::iterator myListIter;   

  // If there already is a tag named "LABELS" then I have to load the old labels in the correct position in the listbox

  if (m_VolumeLink)
  {
    int noc = m_TagLabel->GetNumberOfComponents();
    if(noc != 0)
    {
      for ( unsigned int i = 0; i < noc; i++ )
      {
        albaString label = m_TagLabel->GetValue( i );
        if ( label != "" )
        {
          myList.push_back( label );
        }
      }     

      for( myListIter = myList.begin(); myListIter != myList.end(); myListIter++ )
      {
        for ( unsigned int j = 0; j < noc; j++ )
        {
          albaString component = m_TagLabel->GetValue( j );
          if ( component != "" )
          {
            albaString labelName = *myListIter;
            if ( component == labelName )
            {
              m_LabelCheckBox->AddItem(m_CheckListId, component, false);
              FillLabelVector(component, false);
              m_CheckListId++;
            }
          }
        }  
      }
    }
  }
    
  m_Gui->Update(); 
  
  return m_Gui;
}

//----------------------------------------------------------------------------
void albaVMELabeledVolume::FillLabelVector(albaString name, bool checked)
//----------------------------------------------------------------------------
{
  m_LabelNameVector.push_back(name);
  m_CheckedVector.push_back(checked);
}

//----------------------------------------------------------------------------
void albaVMELabeledVolume::ModifyLabelVector(int n, albaString name, bool checked)
//----------------------------------------------------------------------------
{
  if (n < m_LabelNameVector.size() )
  {
    m_LabelNameVector[n] = name;
    m_CheckedVector[n] = checked;
  }
  else
    return;
}

//----------------------------------------------------------------------------
void albaVMELabeledVolume::RemoveItemLabelVector(int n)
//----------------------------------------------------------------------------
{
  if (n < m_LabelNameVector.size() )
  {
    m_LabelNameVector.erase(m_LabelNameVector.begin() + n);
    m_CheckedVector.erase(m_CheckedVector.begin() + n);
  }
  else
    return;
}

//----------------------------------------------------------------------------
void albaVMELabeledVolume::CreateOpDialog()
//----------------------------------------------------------------------------
{
  double b[6];
  m_Dataset->GetBounds(b);
  m_SliceMin = b[4];
  m_SliceMax = b[5];
  m_Slice = ( m_SliceMin + m_SliceMax) * 0.5;  

  int x_pos,y_pos,w,h;
  albaGetFrame()->GetPosition(&x_pos,&y_pos);
  m_Dlg = new albaGUIDialogPreview("Insert Label",albaCLOSEWINDOW | albaRESIZABLE | albaUSERWI);
  m_Dlg->GetSize(&w,&h);
  m_Dlg->SetSize(x_pos+5,y_pos+5,w,h); 

  m_Rwi = m_Dlg->GetRWI();

  m_DlgGui = new albaGUI(this);
  m_DlgGui->BeginRow();
  m_DlgGui->Label("Slice position:");
  m_DlgGui->FloatSlider(ID_SLICE_SLIDER, "", &m_Slice, m_SliceMin, m_SliceMax, "", true, GUI_EXPAND_WIDTH, true);
  m_DlgGui->EndRow();

  m_DlgGui->BeginRow();
  m_DlgGui->String(ID_D_LABEL_NAME, "Label name:", &m_LabelNameValue);
  m_DlgGui->Integer(ID_D_LABEL_VALUE, "Label value:", &m_LabelIntValue, m_MinMin, m_MaxMax);
  m_DlgGui->FlexibleSpace();
  m_DlgGui->Button(ID_FIT, "Reset camera");
  m_DlgGui->EndRow();

  m_DlgGui->Slider(ID_SLIDER_MIN, "Min:", &m_Min, m_MinMin, m_MinMax, "", true, GUI_EXPAND_WIDTH);
  m_DlgGui->Slider(ID_SLIDER_MAX, "Max:", &m_Max, m_MaxMin, m_MaxMax, "", true, GUI_EXPAND_WIDTH);
  m_DlgGui->TwoButtons(ID_OK, ID_CANCEL, "Ok", "Cancel", GUI_EXPAND_WIDTH);
  m_Dlg->Add(m_DlgGui);

  CreateSlicePipeline();  
  UpdateLookUpTable();
  this->m_Rwi->CameraUpdate();
}

//----------------------------------------------------------------------------
void albaVMELabeledVolume::CreateSlicePipeline()
//----------------------------------------------------------------------------
{
  // slicing the volume
  double srange[2],w,l, xspc = 0.33, yspc = 0.33;

  double min = m_MinAbsolute;
  double max = m_MaxAbsolute;

  m_Dataset->GetBounds(m_Bounds);
  m_Dataset->GetScalarRange(srange);
  w = srange[1] - srange[0];
  l = (srange[1] + srange[0]) * 0.5;

  m_Dataset->GetCenter(m_Origin);
  m_Slice = m_Origin[2];
  m_XVect[0] = 1.0;
  m_XVect[1] = 0.0;
  m_XVect[2] = 0.0;
  m_YVect[0] = 0.0;
  m_YVect[1] = 1.0;
  m_YVect[2] = 0.0;

  m_LookUpTable = vtkWindowLevelLookupTable::New();  
  m_LookUpTable->SetTableRange( srange[0], srange[1] );
  m_LookUpTable->SetWindow( srange[1] - srange[0] );
  float level = ( srange[1] + srange[0] ) / 2.0;
  m_LookUpTable->SetLevel( level );
  m_LookUpTable->Build();

  m_LookUpTableColor = vtkWindowLevelLookupTable::New();
  m_ProbeFilter = vtkProbeFilter::New(); 

  // Get the volume dimensions
  int dimensions[3];
  if ( m_Dataset->IsA( "vtkImageData" ) )
  {
    vtkImageData *sp = (vtkImageData*) m_Dataset;
    sp->GetDimensions( dimensions );

    // Compute the spacing values
    float xSpacing = ( m_Bounds[1] - m_Bounds[0] ) / ( dimensions[0] - 1 );
    float ySpacing = ( m_Bounds[3] - m_Bounds[2] ) / ( dimensions[1] - 1 );
    
    // Create vtkImageData with dimensions and spacing computed before
    m_SP = vtkImageData::New();
    m_SP->SetDimensions( dimensions[0], dimensions[1], 1 );  
    m_SP->SetSpacing( xSpacing, ySpacing, 1.0f);
    m_SP->SetOrigin( m_Bounds[0], m_Bounds[2], m_Slice );
    m_SP->Modified();

    // Create a probe filter with the volume as source and an image data as input
    m_ProbeFilter->SetSourceData( sp );
    m_ProbeFilter->SetInputData( m_SP );
  }
  else if ( m_Dataset->IsA( "vtkRectilinearGrid" ) )
  {    
    vtkRectilinearGrid *rg = (vtkRectilinearGrid*) m_Dataset;
    rg->GetDimensions( dimensions ); 

    // Compute the spacing values
    float xSpacing = ( m_Bounds[1] - m_Bounds[0] ) / ( dimensions[0] - 1 );
    float ySpacing = ( m_Bounds[3] - m_Bounds[2] ) / ( dimensions[1] - 1 );

    // Create vtkImageData with dimensions and spacing computed before
    m_SP = vtkImageData::New();
    m_SP->SetDimensions( dimensions[0], dimensions[1], 1 );  
    m_SP->SetSpacing( xSpacing, ySpacing, 1.0f);
    m_SP->SetOrigin( m_Bounds[0], m_Bounds[2], m_Slice );
    m_SP->Modified();

    // Create a probe filter with the volume as source and an image data as input
    m_ProbeFilter->SetSourceData( rg );
    m_ProbeFilter->SetInputData( m_SP );
  }

  // Create a texture with the default m_LookUpTable and with input the probeFilter output
  m_Texture = vtkTexture::New();	
  m_Texture->SetInputConnection( m_ProbeFilter->GetOutputPort() );
  m_Texture->InterpolateOn();
  m_Texture->SetLookupTable( m_LookUpTable );

  vtkPlaneSource * planeSource = vtkPlaneSource::New();
  planeSource->SetOrigin( m_Bounds[0], m_Bounds[3], m_Slice );
  planeSource->SetPoint1( m_Bounds[1], m_Bounds[3], m_Slice );
  planeSource->SetPoint2( m_Bounds[0], m_Bounds[2], m_Slice );
  
  float xCenter = ( m_Bounds[1] + m_Bounds[0] ) / 2.0;
  float yCenter = ( m_Bounds[3] + m_Bounds[2] ) / 2.0;
  planeSource->SetCenter( xCenter, yCenter, m_Slice );

  m_SMapper	= vtkPolyDataMapper::New();
  m_SMapper->SetInputConnection( planeSource->GetOutputPort() );
  vtkDEL( planeSource );

  m_ActorSlice= vtkActor::New();
  m_ActorSlice->SetMapper( m_SMapper );
  m_ActorSlice->SetTexture( m_Texture );
  m_ActorSlice->GetProperty()->SetAmbient(1.f);
  m_ActorSlice->GetProperty()->SetDiffuse(0.f);
  m_ActorSlice->PickableOff();

  m_Rwi->m_RenFront->AddActor(m_ActorSlice);
  m_Rwi->m_RenFront->ResetCamera(); 
}

//----------------------------------------------------------------------------
void albaVMELabeledVolume::OnEvent(albaEventBase *alba_event)
//----------------------------------------------------------------------------
{
  if (albaEvent *e = albaEvent::SafeDownCast(alba_event))
  {
    switch(e->GetId())
    {	
      case ID_INSERT_LABEL:
      {     
        UpdateScalars();
        if (m_VolumeLink)
        {
          m_EditMode = false;
          double sr[2];
          m_Dataset->GetScalarRange(sr);
          m_MinAbsolute = sr[0]; 
          m_MaxAbsolute = sr[1]; 

          // To initialize slider values
          m_MinMin = m_MinAbsolute;
          m_MinMax = m_MaxAbsolute;
          m_Min = ( m_MinMin + m_MinMax ) * 0.5;
          m_MaxMin = m_MinAbsolute;  
          m_MaxMax = m_MaxAbsolute;
          m_Max = ( m_MaxMin + m_MaxMax ) * 0.5;
          m_LabelNameValue = "";
          m_LabelIntValue = 1;
          CreateOpDialog();
          m_Dlg->ShowModal();      
        }
      }
      break;
      case ID_REMOVE_LABEL:
      {
        m_LabelCheckBox->RemoveItem(m_ItemSelected);
        RemoveItemLabelVector(m_ItemSelected);
        int noc = m_TagLabel->GetNumberOfComponents();
        for ( unsigned int w = 0; w < noc; w++ )
        {
          albaString component = m_TagLabel->GetValue( w );
          if ( m_ItemLabel == component )
          {
            RemoveLabelTag(w);
          }
        }
        EnableWidgets();
        GenerateLabeledVolume();
      }
      break;
      case ID_EDIT_LABEL:
      {
        if (m_VolumeLink)
        {
          m_EditMode = true;
          albaString componentName;
          int noc = m_TagLabel->GetNumberOfComponents();
          for ( unsigned int w = 0; w < noc; w++ )
          {
            componentName = m_TagLabel->GetValue( w );
            if ( m_ItemLabel == componentName )
            {
              albaString labelName = GetLabelName(componentName);
              int labelValue = GetLabelValue(componentName);
              int min = GetMin(componentName);
              int max = GetMax(componentName);

              UpdateScalars();
              double sr[2];
              m_Dataset->GetScalarRange(sr);
              m_MinAbsolute = sr[0]; 
              m_MaxAbsolute = sr[1]; 

              // To initialize slider values
              m_MinMin = m_MinAbsolute;
              m_MinMax = m_MaxAbsolute;
              m_MaxMin = m_MinAbsolute;  
              m_MaxMax = m_MaxAbsolute;
         
              m_LabelNameValue = labelName;
              m_LabelIntValue = labelValue;
              m_Min = min;
              m_Max = max;
              CreateOpDialog();
              m_Dlg->ShowModal();  
            }        
          }
        }  
        else
          break;
      }
      break;
      case ID_LABELS:
      {
        int itemId = e->GetArg();
        m_ItemLabel = m_LabelCheckBox->GetItemLabel(itemId);
        m_ItemSelected = m_LabelCheckBox->FindItemIndex(itemId);
        for (int i = 0; i < m_CheckedVector.size(); i++)
        {
          if (m_CheckedVector.at(i) != m_LabelCheckBox->IsItemChecked(i))
          {
            m_CheckedVector[i] = m_LabelCheckBox->IsItemChecked(i);
            GenerateLabeledVolume();
            InvokeEvent(this, VME_OUTPUT_DATA_UPDATE);
            break;
          }
        } 
      }
      break;
      case ID_SLIDER_MIN:      
      {       
        if ( m_CheckMin  && m_Min <= m_MinValue ) 
        {
          m_Min = m_MinValue; m_DlgGui->Update();
        }      
        UpdateLookUpTable();
      }
      break;
      case ID_SLIDER_MAX:      
      {      
        if ( m_CheckMax  && m_Max >= m_MaxValue )      
        {
          m_Max = m_MaxValue; m_DlgGui->Update();
        }
        UpdateLookUpTable();
      }      
      break;
      case ID_OK:
        EnableWidgets();
        UpdateLabel();
      break;
      case ID_CANCEL:
        {
         // UpdateLabel();
          GenerateLabeledVolume();
          m_Dlg->Close();
        }
        break;
      case ID_FIT:
        m_Rwi->m_RenFront->ResetCamera(m_BBox);
        m_Rwi->m_Camera->Dolly(1.2);
        m_Rwi->m_RenFront->ResetCameraClippingRange();
        m_Rwi->m_RenFront->ResetCamera();
        m_Rwi->m_RenderWindow->Render();
      break;    
      case ID_SLICE_SLIDER:
        UpdateSlice();
      break;
      case VME_PICKED:
      {
        vtkDataSet *vol = m_VolumeLink->GetOutput()->GetVTKData();
        double pos[3];
        vtkPoints *pts = NULL; 
        pts = (vtkPoints *)e->GetVtkObj();
        pts->GetPoint(0,pos);
        int pid = vol->FindPoint(pos);
        vtkDataArray *scalars = vol->GetPointData()->GetScalars();

      }
      break;
      default:
        albaVME::OnEvent(alba_event);
    }
  }
  else
  {
    Superclass::OnEvent(alba_event);
  }
}
//----------------------------------------------------------------------------
void albaVMELabeledVolume::UpdateLabel()
//----------------------------------------------------------------------------
{      
  if ( m_Max < m_Min )      
  {
    albaErrorMessage("Wrong values for Min and Max parameters");
    return;
  }
  albaString labelName = m_LabelNameValue;
 
  if ( labelName == "" )
    labelName = "no_name";
  else
    labelName.Replace(' ', '_');

  // Check if another name for the label already exists
  if( m_TagLabel && m_EditMode == false)
  {
    int noc = m_TagLabel->GetNumberOfComponents();
    for ( unsigned int i = 0; i < noc; i++ )
    {
      albaString component = m_TagLabel->GetValue( i );

      // Check if another name for the label already exists
      albaString currentLabelName = GetLabelName(component);       
      if ( currentLabelName == labelName )
      {          
        if (!albaAskYesNo("The name of this label already exists - Continue?", "Warning"))
        {
          m_LabelNameValue = "";
          if (m_DlgGui)
            m_DlgGui->Update();
          return;
        }
        else
          break; //exit from loop for only
      }
      // Check if another value for the label already exists
      int currentLabelValue = GetLabelValue( currentLabelName );
      if ( currentLabelValue == m_LabelIntValue )
      {
        if (!albaAskYesNo("The value for this label already exists - Continue?", "Warning"))
        {
          m_LabelIntValue = 1;
          if (m_DlgGui)
            m_DlgGui->Update();
          return;
        }
        else
          break; //exit from loop for only
      }
    }
  }
  albaString labelLine; 
  labelLine.Printf("%s %d %d %d", labelName.GetCStr(), m_LabelIntValue, m_Min, m_Max ); 

  if (m_Dlg)
  {
    m_Dlg->Close();
  }
   
  if (m_EditMode == false)
  {
    m_LabelCheckBox->AddItem(m_CheckListId, labelLine, true); 
    FillLabelVector(labelLine, true);
    m_CheckListId++;
    m_LabelCheckBox->Update();
    int nComp = m_TagLabel->GetNumberOfComponents();
    SetLabelTag(labelLine, nComp);
  }
  else
  {
    m_LabelCheckBox->SetItemLabel(m_ItemSelected, labelLine);
    m_LabelCheckBox->CheckItem(m_ItemSelected, true);
    ModifyLabelVector(m_ItemSelected, labelLine, true);
    m_LabelCheckBox->Update();

    int noc = m_TagLabel->GetNumberOfComponents();
    for ( unsigned int w = 0; w < noc; w++ )
    {
      albaString componentName = m_TagLabel->GetValue( w );
      if ( m_ItemLabel == componentName )
      {
        SetLabelTag(labelLine, w );
      }
    }
  }
  GenerateLabeledVolume();
}

//----------------------------------------------------------------------------
void albaVMELabeledVolume::SetLabelTag(albaString label, int component )
//----------------------------------------------------------------------------
{
  m_TagLabel->SetValue(label, component);
}

//----------------------------------------------------------------------------
void albaVMELabeledVolume::RemoveLabelTag(int component)
//----------------------------------------------------------------------------
{
  m_TagLabel->RemoveValue(component);
}

//----------------------------------------------------------------------------
 void albaVMELabeledVolume::UpdateSlice()
//----------------------------------------------------------------------------
{
  m_Origin[2] = m_Slice;
  m_SP->SetOrigin( m_Bounds[0], m_Bounds[2], m_Origin[2] );
  m_ProbeFilter->Update();

  this->m_Rwi->m_RenFront->ResetCameraClippingRange();
  m_Rwi->m_RwiBase->Render();
  m_Rwi->m_RenderWindow->SetDesiredUpdateRate(15.f);  
}

//-------------------------------------------------------------------------
mmaVolumeMaterial * albaVMELabeledVolume::GetMaterial()
//-------------------------------------------------------------------------
{
  mmaVolumeMaterial *material = (mmaVolumeMaterial *)GetAttribute("VolumeMaterialAttributes");
  if (material == NULL)
  {
    material = mmaVolumeMaterial::New();
    SetAttribute("VolumeMaterialAttributes", material);
    if (m_Output)
    {
      ((albaVMEOutputVolume *)m_Output)->SetMaterial(material);
    }
  }
  return material;
}
//----------------------------------------------------------------------------
albaString albaVMELabeledVolume::GetLabelName(albaString &item)
//----------------------------------------------------------------------------
{
  albaString name = item;
  int space = name.FindChr(' ');
  if (space >= 0)
    name.Erase(space);
  return name;
}
//----------------------------------------------------------------------------
int albaVMELabeledVolume::GetLabelValue( albaString &item )
//----------------------------------------------------------------------------
{
  int value = 0;
  sscanf(item.GetCStr(), "%*s %d", &value);
  return value;
}
//----------------------------------------------------------------------------
int albaVMELabeledVolume::GetMin( albaString &item )
//----------------------------------------------------------------------------
{
  int min = 0;
  sscanf(item.GetCStr(), "%*s %*d %d", &min);
  return min;
}

//----------------------------------------------------------------------------
int albaVMELabeledVolume::GetMax( albaString &item )
//----------------------------------------------------------------------------
{
  int max = 0;
  sscanf(item.GetCStr(), "%*s %*d %*d %d", &max);
  return max;
}

//----------------------------------------------------------------------------
void albaVMELabeledVolume::UpdateLookUpTable()
//----------------------------------------------------------------------------
{ 
  m_LookUpTableColor->DeepCopy( m_LookUpTable );
  for ( int i = m_Min; i <= m_Max; i++ )
  {
    vtkIdType index = m_LookUpTableColor->GetIndex( i );                
    m_LookUpTableColor->SetTableValue( index, 1.0f, 0.0f, 0.0f );
  }
  m_Texture->SetLookupTable( m_LookUpTableColor );    
  m_Rwi->m_RwiBase->Render(); 
}  

//----------------------------------------------------------------------------
void albaVMELabeledVolume::EnableWidgets(bool enable)
//----------------------------------------------------------------------------
{
  if (m_Gui)
  {
    if (!enable || !m_VolumeLink)
    {
      m_Gui->Enable(ID_INSERT_LABEL,enable);
      m_Gui->Enable(ID_REMOVE_LABEL,enable);
      m_Gui->Enable(ID_EDIT_LABEL,enable);
    }
    else
    {
      int noc = m_TagLabel->GetNumberOfComponents();
      bool labelPresent = noc != 0;
      m_Gui->Enable(ID_INSERT_LABEL,enable);
      m_Gui->Enable(ID_REMOVE_LABEL,labelPresent);
      m_Gui->Enable(ID_EDIT_LABEL,labelPresent);
    }
    m_Gui->Update();
  }
}
//-------------------------------------------------------------------------
char** albaVMELabeledVolume::GetIcon() 
//-------------------------------------------------------------------------
{
#include "albaVMEVolume.xpm"
  return albaVMEVolume_xpm;
}

//-------------------------------------------------------------------------
bool albaVMELabeledVolume::IsDataAvailable()
//-------------------------------------------------------------------------
{
  albaVME *volume = GetVolumeLink();
  if (volume != NULL)
  {
    return volume->IsDataAvailable();
  }
  return false;
}
