/*=========================================================================

 Program: ALBA (Agile Library for Biomedical Applications)
 Module: albaPipeLandmarkTest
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

#include <cppunit/config/SourcePrefix.h>

#include "albaPipeLandmarkTest.h"
#include "albaPipeLandmark.h"
#include "albaVMELandmark.h"
#include "albaVMELandmarkCloud.h"
#include "albaSceneNode.h"

#include "vtkALBASmartPointer.h"
#include "vtkALBAAssembly.h"
#include "vtkPolyData.h"
#include "vtkActor.h"
#include "vtkMapper.h"
#include "vtkProp3DCollection.h"

#define BOUNDS_TOLERANCE 1.0e-6

//----------------------------------------------------------------------------
// Return the number of parts of the pipe, visible or not
static int GetNumberOfActors(albaPipe *pipe)
{
  return pipe->GetAssemblyFront()->GetParts()->GetNumberOfItems();
}
//----------------------------------------------------------------------------
// Return the first part of the pipe, visible or not
static vtkActor *GetActor(albaPipe *pipe)
{
  return vtkActor::SafeDownCast(pipe->GetAssemblyFront()->GetParts()->GetItemAsObject(0));
}
//----------------------------------------------------------------------------
// Check that the input of the actor goes from -radius to radius on every axis, around the origin of the landmark
static bool CheckCorners(vtkActor *actor, double radius)
{
  actor->GetMapper()->Update();
  vtkDataSet *data = actor->GetMapper()->GetInput();
  if (data == NULL || data->GetNumberOfPoints() == 0)
    return false;
  double b[6];
  data->GetBounds(b);
  for (int i = 0; i < 3; i++)
    if (fabs(b[2 * i] + radius) > BOUNDS_TOLERANCE || fabs(b[2 * i + 1] - radius) > BOUNDS_TOLERANCE)
      return false;
  return true;
}
//----------------------------------------------------------------------------
// Fill the cloud with three shown landmarks on the x axis, at 10, 20 and 30, radius 2
static void CreateCloud(albaVMELandmarkCloud *cloud)
{
  cloud->TestModeOn();
  cloud->AppendLandmark(10, 0, 0, "first");
  cloud->AppendLandmark(20, 0, 0, "second");
  cloud->AppendLandmark(30, 0, 0, "third");
  cloud->SetRadius(2);
  cloud->ShowAllLandmarks();
}

//----------------------------------------------------------------------------
void albaPipeLandmarkTest::BeforeTest()
//----------------------------------------------------------------------------
{
}
//----------------------------------------------------------------------------
void albaPipeLandmarkTest::AfterTest()
//----------------------------------------------------------------------------
{
}
//----------------------------------------------------------------------------
void albaPipeLandmarkTest::DynamicAllocationTest()
//----------------------------------------------------------------------------
{
  albaPipeLandmark *pipe = new albaPipeLandmark();
  delete pipe;
}
//----------------------------------------------------------------------------
void albaPipeLandmarkTest::TestSelectionCorners()
//----------------------------------------------------------------------------
{
  albaSmartPointer<albaVMELandmarkCloud> cloud;
  CreateCloud(cloud);
  albaVMELandmark *landmark = cloud->GetLandmark("second");

  albaSceneNode *sceneNode = new albaSceneNode(NULL, NULL, landmark, NULL);
  albaPipeLandmark *pipe = new albaPipeLandmark();
  pipe->Create(sceneNode);

  // a single actor, the corners: the sphere of the landmark is drawn by the cloud
  CPPUNIT_ASSERT(GetNumberOfActors(pipe) == 1);
  vtkActor *corners = GetActor(pipe);
  CPPUNIT_ASSERT(corners != NULL);
  CPPUNIT_ASSERT(!corners->GetVisibility());
  CPPUNIT_ASSERT(!corners->GetPickable());

  pipe->Select(true);
  CPPUNIT_ASSERT(corners->GetVisibility());
  // the box is around the origin of the landmark, the position is in the matrix of the assembly
  CPPUNIT_ASSERT(CheckCorners(corners, 2));

  pipe->Select(false);
  CPPUNIT_ASSERT(!corners->GetVisibility());

  delete sceneNode;
}
//----------------------------------------------------------------------------
void albaPipeLandmarkTest::TestCloudRadius()
//----------------------------------------------------------------------------
{
  albaSmartPointer<albaVMELandmarkCloud> cloud;
  CreateCloud(cloud);
  albaVMELandmark *landmark = cloud->GetLandmark("second");

  albaSceneNode *sceneNode = new albaSceneNode(NULL, NULL, landmark, NULL);
  albaPipeLandmark *pipe = new albaPipeLandmark();
  pipe->Create(sceneNode);
  pipe->Select(true);
  CPPUNIT_ASSERT(CheckCorners(GetActor(pipe), 2));

  cloud->SetRadius(3);
  pipe->Select(true);
  CPPUNIT_ASSERT(CheckCorners(GetActor(pipe), 3));

  delete sceneNode;
}
