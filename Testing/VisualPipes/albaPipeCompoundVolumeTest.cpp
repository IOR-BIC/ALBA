/*=========================================================================

 Program: ALBA (Agile Library for Biomedical Applications)
 Module: albaPipeCompoundVolumeTest
 Authors: Roberto Mucci
 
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

#include <cppunit/config/SourcePrefix.h>
#include "albaPipeCompoundVolumeTest.h"
#include "albaPipeCompoundVolume.h"
#include "albaPipeFactoryVME.h"
#include "albaSceneNode.h"
#include "albaVMEVolumeGray.h"
#include "vtkALBASmartPointer.h"
#include "vtkImageData.h"
#include "vtkPointData.h"
#include "vtkFloatArray.h"

//----------------------------------------------------------------------------
void albaPipeCompoundVolumeTest::TestFixture()
{
}
//----------------------------------------------------------------------------
void albaPipeCompoundVolumeTest::TestAllocation()
{
  albaPipeCompoundVolume *pipe = new albaPipeCompoundVolume;
  CPPUNIT_ASSERT(pipe->GetNumberOfPipes() == 4);
  albaDEL(pipe);
}
//----------------------------------------------------------------------------
void albaPipeCompoundVolumeTest::TestPipes()
{
  CPPUNIT_ASSERT(albaPipeFactoryVME::Initialize() == ALBA_OK);
  InitializeRenderWindow();

  vtkALBASmartPointer<vtkFloatArray> scalars;
  scalars->SetName("Scalars");
  for (int i = 0; i < 125; i++)
    scalars->InsertNextTuple1(i);

  vtkALBASmartPointer<vtkImageData> image;
  image->SetDimensions(5, 5, 5);
  image->SetSpacing(1., 1., 1.);
  image->GetPointData()->SetScalars(scalars);

  albaVMEVolumeGray *volume;
  albaNEW(volume);
  volume->SetDataByReference(image, 0.);
  volume->Update();
  albaSceneNode *sceneNode = new albaSceneNode(NULL, NULL, volume, m_Renderer);

  albaPipeCompoundVolume *pipe = new albaPipeCompoundVolume;
  pipe->Create(sceneNode);

  // The pipes of the list are created one at a time, the first one by default
  const char *pipes[4] = { "albaPipeIsosurface", "albaPipeVolumeMIP", "albaPipeVolumeDRR", "albaPipeVolumeVR" };
  for (int i = 0; i < 4; i++)
  {
    if (i > 0)
      pipe->SelectPipe(i);
    CPPUNIT_ASSERT(pipe->GetSelectedPipe() == i);
    CPPUNIT_ASSERT(pipe->GetCurrentPipe() != NULL);
    CPPUNIT_ASSERT(strcmp(pipe->GetCurrentPipe()->GetTypeName(), pipes[i]) == 0);
  }

  delete sceneNode; // deletes the pipe too
  albaDEL(volume);
}
