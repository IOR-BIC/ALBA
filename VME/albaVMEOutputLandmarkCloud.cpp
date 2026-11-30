/*=========================================================================

 Program: ALBA (Agile Library for Biomedical Applications)
 Module: albaVMEOutputLandmarkCloud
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

#include "albaVMEOutputLandmarkCloud.h"
#include "albaGUI.h"
#include "albaDataPipe.h"

#include "albaVME.h"
#include "albaVMELandmarkCloud.h"
#include "mmaMaterial.h"

#include "vtkPolyData.h"

#include <assert.h>

//-------------------------------------------------------------------------
albaCxxTypeMacro(albaVMEOutputLandmarkCloud)
//-------------------------------------------------------------------------

//-------------------------------------------------------------------------
albaVMEOutputLandmarkCloud::albaVMEOutputLandmarkCloud()
//-------------------------------------------------------------------------
{
  m_NumLandmarks = "0";
  m_Material = NULL;
  m_Gui = NULL;
}

//-------------------------------------------------------------------------
albaVMEOutputLandmarkCloud::~albaVMEOutputLandmarkCloud()
//-------------------------------------------------------------------------
{
}

//-------------------------------------------------------------------------
vtkPolyData *albaVMEOutputLandmarkCloud::GetPointSetData()
//-------------------------------------------------------------------------
{
  return (vtkPolyData *)GetVTKData();
}

//-------------------------------------------------------------------------
albaVMELandmarkCloud *albaVMEOutputLandmarkCloud::GetCloud()
//-------------------------------------------------------------------------
{
  if (m_VME == NULL)
    return NULL;

  albaVMELandmarkCloud *cloud = albaVMELandmarkCloud::SafeDownCast(m_VME);
  if (cloud)
    return cloud;

  return albaVMELandmarkCloud::SafeDownCast(m_VME->GetParent());
}

//-------------------------------------------------------------------------
mmaMaterial *albaVMEOutputLandmarkCloud::GetMaterial()
//-------------------------------------------------------------------------
{
  // if the VME set the material directly in the output return it
  if (m_Material)
    return m_Material;

  // search for a material attribute in the VME connected to this output
  return m_VME ? mmaMaterial::SafeDownCast(m_VME->GetAttribute("MaterialAttributes")) : NULL;
}

//-------------------------------------------------------------------------
void albaVMEOutputLandmarkCloud::SetMaterial(mmaMaterial *material)
//-------------------------------------------------------------------------
{
  m_Material = material;
}

//-------------------------------------------------------------------------
albaGUI* albaVMEOutputLandmarkCloud::CreateGui()
//-------------------------------------------------------------------------
{
  assert(m_Gui == NULL);
  m_Gui = albaVMEOutput::CreateGui();

  if (albaVMELandmarkCloud::SafeDownCast(m_VME) == NULL && GetPointSetData())
    m_VME->Update();
  UpdateNumberOfLandmarks();
  m_Gui->Label(_("Points:"), &m_NumLandmarks, true);

  m_Gui->Divider();
	return m_Gui;
}
//-------------------------------------------------------------------------
void albaVMEOutputLandmarkCloud::Update()
//-------------------------------------------------------------------------
{
  assert(m_VME);
  m_VME->Update();
  UpdateNumberOfLandmarks();
  if (m_Gui)
  {
    m_Gui->Update();
  }
}
//-------------------------------------------------------------------------
void albaVMEOutputLandmarkCloud::UpdateNumberOfLandmarks()
//-------------------------------------------------------------------------
{
  albaVMELandmarkCloud *cloud = albaVMELandmarkCloud::SafeDownCast(m_VME);
  if (cloud)
    m_NumLandmarks = cloud->GetNumberOfLandmarks();
  else if (GetPointSetData())
    m_NumLandmarks = GetPointSetData()->GetNumberOfVerts();
  else
    m_NumLandmarks = "0";
}
