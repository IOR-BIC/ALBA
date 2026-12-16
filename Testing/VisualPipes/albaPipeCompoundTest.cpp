/*=========================================================================

 Program: ALBA (Agile Library for Biomedical Applications)
 Module: albaPipeCompoundTest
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
#include "albaPipeCompoundTest.h"
#include "albaPipeCompound.h"
#include "albaPipeFactoryVME.h"
#include "albaSceneNode.h"
#include "albaVMEVolumeGray.h"
#include "vtkALBASmartPointer.h"
#include "vtkImageData.h"
#include "vtkPointData.h"
#include "vtkFloatArray.h"

//----------------------------------------------------------------------------
// Compound pipe with two pipes, whose GUI can be driven by the test
class DummyPipeCompound : public albaPipeCompound
{
public:
  albaTypeMacro(DummyPipeCompound, albaPipeCompound);
  DummyPipeCompound() { AddPipe("albaPipeVolumeMIP", "MIP"); AddPipe("albaPipeVolumeDRR", "DRR"); }
  /** Selects a pipe as the radio of the GUI does */
  void ChooseInGui(int index) { m_SelectedPipe = index; OnEvent(&albaEvent(this, ID_PIPE)); }
};
albaCxxTypeMacro(DummyPipeCompound);

//----------------------------------------------------------------------------
static albaVMEVolumeGray *CreateVolume()
{
  vtkALBASmartPointer<vtkFloatArray> scalars;
  scalars->SetName("Scalars");
  for (int i = 0; i < 125; i++)
    scalars->InsertNextTuple1(i);

  vtkALBASmartPointer<vtkImageData> image;
  image->SetDimensions(5, 5, 5);
  image->SetSpacing(1., 1., 1.);
  image->GetPointData()->SetScalars(scalars);

  albaVMEVolumeGray *volume = albaVMEVolumeGray::New();
  volume->Register(NULL);
  volume->SetDataByReference(image, 0.);
  volume->Update();
  return volume;
}
//----------------------------------------------------------------------------
static bool IsPipe(albaPipe *pipe, const char *className)
{
  return pipe != NULL && strcmp(pipe->GetTypeName(), className) == 0;
}

//----------------------------------------------------------------------------
void albaPipeCompoundTest::TestFixture()
{
}
//----------------------------------------------------------------------------
void albaPipeCompoundTest::TestAllocation()
{
  DummyPipeCompound *pipe = new DummyPipeCompound;
  CPPUNIT_ASSERT(pipe->GetNumberOfPipes() == 2);
  CPPUNIT_ASSERT(pipe->GetCurrentPipe() == NULL);
  albaDEL(pipe);
}
//----------------------------------------------------------------------------
void albaPipeCompoundTest::TestCreate()
{
  CPPUNIT_ASSERT(albaPipeFactoryVME::Initialize() == ALBA_OK);
  InitializeRenderWindow();
  albaVMEVolumeGray *volume = CreateVolume();
  albaSceneNode *sceneNode = new albaSceneNode(NULL, NULL, volume, m_Renderer);

  DummyPipeCompound *pipe = new DummyPipeCompound;
  pipe->Create(sceneNode);
  CPPUNIT_ASSERT(pipe->GetSelectedPipe() == 0);
  CPPUNIT_ASSERT(IsPipe(pipe->GetCurrentPipe(), "albaPipeVolumeMIP"));

  delete sceneNode; // deletes the pipe too
  albaDEL(volume);
}
//----------------------------------------------------------------------------
void albaPipeCompoundTest::TestSelectPipe()
{
  CPPUNIT_ASSERT(albaPipeFactoryVME::Initialize() == ALBA_OK);
  InitializeRenderWindow();
  albaVMEVolumeGray *volume = CreateVolume();
  albaSceneNode *sceneNode = new albaSceneNode(NULL, NULL, volume, m_Renderer);

  DummyPipeCompound *pipe = new DummyPipeCompound;
  pipe->Create(sceneNode);

  pipe->SelectPipe(1);
  CPPUNIT_ASSERT(pipe->GetSelectedPipe() == 1);
  CPPUNIT_ASSERT(IsPipe(pipe->GetCurrentPipe(), "albaPipeVolumeDRR"));

  // An index out of the list changes nothing
  pipe->SelectPipe(2);
  pipe->SelectPipe(-1);
  CPPUNIT_ASSERT(pipe->GetSelectedPipe() == 1);
  CPPUNIT_ASSERT(IsPipe(pipe->GetCurrentPipe(), "albaPipeVolumeDRR"));

  pipe->SelectPipe(0);
  CPPUNIT_ASSERT(IsPipe(pipe->GetCurrentPipe(), "albaPipeVolumeMIP"));

  delete sceneNode; // deletes the pipe too
  albaDEL(volume);
}
//----------------------------------------------------------------------------
void albaPipeCompoundTest::TestOnEvent()
{
  CPPUNIT_ASSERT(albaPipeFactoryVME::Initialize() == ALBA_OK);
  InitializeRenderWindow();
  albaVMEVolumeGray *volume = CreateVolume();
  albaSceneNode *sceneNode = new albaSceneNode(NULL, NULL, volume, m_Renderer);

  DummyPipeCompound *pipe = new DummyPipeCompound;
  pipe->Create(sceneNode);

  pipe->ChooseInGui(1);
  CPPUNIT_ASSERT(IsPipe(pipe->GetCurrentPipe(), "albaPipeVolumeDRR"));

  delete sceneNode; // deletes the pipe too
  albaDEL(volume);
}
