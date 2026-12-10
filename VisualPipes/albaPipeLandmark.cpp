/*=========================================================================

 Program: ALBA (Agile Library for Biomedical Applications)
 Module: albaPipeLandmark
 Authors: Paolo Quadrani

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

#include "albaPipeLandmark.h"
#include "albaSceneNode.h"
#include "albaVMELandmark.h"
#include "albaVMEOutput.h"

#include "vtkALBASmartPointer.h"
#include "vtkALBAAssembly.h"
#include "vtkALBALandmarkCloudOutlineCornerFilter.h"
#include "vtkPolyDataMapper.h"
#include "vtkActor.h"
#include "vtkProperty.h"
#include "vtkRenderer.h"

//----------------------------------------------------------------------------
albaCxxTypeMacro(albaPipeLandmark);
//----------------------------------------------------------------------------

//----------------------------------------------------------------------------
albaPipeLandmark::albaPipeLandmark()
:albaPipe()
//----------------------------------------------------------------------------
{
	m_CornerFilter = NULL;
  m_SelectionActor = NULL;
}
//----------------------------------------------------------------------------
void albaPipeLandmark::Create(albaSceneNode *n)
//----------------------------------------------------------------------------
{
  Superclass::Create(n);

  m_Selected = false;
  albaVMELandmark *landmark = albaVMELandmark::SafeDownCast(m_Vme);
  assert(landmark);

	// the corners of the box around the point of the landmark, enlarged by the radius of the cloud
  vtkNEW(m_CornerFilter);
  m_CornerFilter->SetInputConnection(landmark->GetOutput()->GetVTKOutputPort());
	m_CornerFilter->SetCloudRadius(landmark->GetRadius());

  vtkALBASmartPointer<vtkPolyDataMapper> corner_mapper;
  corner_mapper->SetInputConnection(m_CornerFilter->GetOutputPort());

  vtkALBASmartPointer<vtkProperty> corner_props;
  corner_props->SetColor(1,1,1);
  corner_props->SetAmbient(1);
  corner_props->SetRepresentationToWireframe();
  corner_props->SetInterpolationToFlat();

  vtkNEW(m_SelectionActor);
  m_SelectionActor->SetMapper(corner_mapper);
  m_SelectionActor->VisibilityOff();
  m_SelectionActor->PickableOff();
  m_SelectionActor->SetProperty(corner_props);
  m_SelectionActor->SetScale(1.01,1.01,1.01);

  if (m_AssemblyFront)
  	m_AssemblyFront->AddPart(m_SelectionActor);
  else if (m_RenFront)
    m_RenFront->AddActor(m_SelectionActor);
}
//----------------------------------------------------------------------------
albaPipeLandmark::~albaPipeLandmark()
//----------------------------------------------------------------------------
{
  if (m_SelectionActor)
  {
    if (m_AssemblyFront)
      m_AssemblyFront->RemovePart(m_SelectionActor);
    else if (m_RenFront)
      m_RenFront->RemoveActor(m_SelectionActor);
  }

	vtkDEL(m_SelectionActor);
	vtkDEL(m_CornerFilter);
}
//----------------------------------------------------------------------------
void albaPipeLandmark::Select(bool sel)
//----------------------------------------------------------------------------
{
	m_Selected = sel;
	if (sel)
		m_CornerFilter->SetCloudRadius(((albaVMELandmark *)m_Vme)->GetRadius());
	m_SelectionActor->SetVisibility(sel);
}
