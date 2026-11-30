/*=========================================================================

 Program: ALBA (Agile Library for Biomedical Applications)
 Module: albaPipeLandmarkCloudTest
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

#include "albaPipeLandmarkCloudTest.h"
#include "albaPipeLandmarkCloud.h"
#include "albaVMELandmark.h"
#include "albaVMELandmarkCloud.h"
#include "albaSceneNode.h"
#include "mmaMaterial.h"

#include "vtkALBASmartPointer.h"
#include "vtkALBAAssembly.h"
#include "vtkRenderWindowInteractor.h"
#include "vtkPointData.h"
#include "vtkDoubleArray.h"
#include "vtkLogLookupTable.h"
#include "vtkCellData.h"
#include "vtkDataSetWriter.h"
#include "vtkPolyData.h"
#include "vtkRenderer.h"
#include "vtkRenderWindow.h"
#include "vtkActor.h"
#include "vtkMapper.h"
#include "vtkPropCollection.h"
#include "vtkSphereSource.h"

#define BOUNDS_TOLERANCE 1.0e-6

//----------------------------------------------------------------------------
// Return the input of the mapper of the index-th actor of the pipe: 0 the spheres, 1 the selection box
static vtkDataSet *GetActorInput(albaPipe *pipe, int index)
{
  vtkPropCollection *actors = vtkPropCollection::New();
  pipe->GetAssemblyFront()->GetActors(actors);
  vtkActor *actor = vtkActor::SafeDownCast(actors->GetItemAsObject(index));
  actors->Delete();
  if (actor == NULL)
    return NULL;
  actor->GetMapper()->Update();
  return actor->GetMapper()->GetInput();
}
//----------------------------------------------------------------------------
// Return the number of points of a sphere with the given resolution
static int GetSpherePoints(int resolution)
{
  vtkALBASmartPointer<vtkSphereSource> sphere;
  sphere->SetThetaResolution(resolution);
  sphere->SetPhiResolution(resolution);
  sphere->Update();
  return sphere->GetOutput()->GetNumberOfPoints();
}
//----------------------------------------------------------------------------
// Fill the cloud with three shown landmarks on the x axis, at 10, 20 and 30, radius 2 and resolution 15
static void CreateCloud(albaVMELandmarkCloud *cloud)
{
  cloud->TestModeOn();
  cloud->AppendLandmark(10, 0, 0, "first");
  cloud->AppendLandmark(20, 0, 0, "second");
  cloud->AppendLandmark(30, 0, 0, "third");
  cloud->SetRadius(2);
  cloud->SetSphereResolution(15);
  cloud->ShowAllLandmarks();
  cloud->GetMaterial();
  cloud->GetOutput()->Update();
}
//----------------------------------------------------------------------------
// Check that the bounds go from xMin-radius to xMax+radius along x and from -radius to radius along z.
// A sphere with an odd resolution has a vertex at the poles and at +x, but not at -x: there the bound
// is a bit smaller than the radius (0.978 for 15), so it is checked with a tolerance; y is not checked.
static bool CheckBounds(vtkDataSet *data, double xMin, double xMax, double radius)
{
  if (data == NULL)
    return false;
  double b[6];
  data->GetBounds(b);
  return fabs(b[0] - (xMin - radius)) < 0.03 * radius && fabs(b[1] - (xMax + radius)) < BOUNDS_TOLERANCE && fabs(b[4] + radius) < BOUNDS_TOLERANCE && fabs(b[5] - radius) < BOUNDS_TOLERANCE;
}

//----------------------------------------------------------------------------
void albaPipeLandmarkCloudTest::BeforeTest()
//----------------------------------------------------------------------------
{
  InitializeRenderWindow();
}
//----------------------------------------------------------------------------
void albaPipeLandmarkCloudTest::AfterTest()
//----------------------------------------------------------------------------
{
}
//----------------------------------------------------------------------------
void albaPipeLandmarkCloudTest::DynamicAllocationTest()
//----------------------------------------------------------------------------
{
  albaPipeLandmarkCloud *pipeCloud = new albaPipeLandmarkCloud();

  delete pipeCloud;
}
//----------------------------------------------------------------------------
void albaPipeLandmarkCloudTest::TestPipeExecution()
//----------------------------------------------------------------------------
{
  albaSmartPointer<albaVMELandmarkCloud> cloud;
  cloud->TestModeOn();
  cloud->AppendLandmark(10.0,0.0,0.0,"first");
  cloud->AppendLandmark(20.0,0.0,0.0,"second");
  cloud->AppendLandmark(30.0,0.0,0.0,"third");
  cloud->AppendLandmark(40.0,0.0,0.0,"fourth");

  cloud->GetOutput()->Update();

	//Setting standard material to avoid random color selection
	cloud->GetMaterial()->m_Diffuse[0]=0.3;
	cloud->GetMaterial()->m_Diffuse[1]=0.6;
	cloud->GetMaterial()->m_Diffuse[2]=0.9;
	cloud->GetMaterial()->UpdateProp();

  cloud->Update();

  vtkALBASmartPointer<vtkDoubleArray> scalars;
  scalars->InsertNextTuple1(0.0);//This is a special value, with this value the pipe will not show the landmark
  scalars->InsertNextTuple1(10.0);
  scalars->InsertNextTuple1(20.0);
  scalars->InsertNextTuple1(30.0);
  scalars->SetName("scalars");

  vtkPolyData *ds = vtkPolyData::SafeDownCast(cloud->GetOutput()->GetVTKData());
  int p = ds->GetNumberOfPoints();
  int c = ds->GetNumberOfCells();
  ds->GetPointData()->SetScalars(scalars);

  cloud->GetMaterial();
  cloud->GetOutput()->Update();
  cloud->Update();

  albaSceneNode *sceneNode;
  sceneNode = new albaSceneNode(NULL,NULL,cloud, NULL);

  albaPipeLandmarkCloud *pipe = new albaPipeLandmarkCloud();
  pipe->Create(sceneNode);
  pipe->Select(true);

  ////////// ACTORS List ///////////////
  vtkPropCollection *actorList = vtkPropCollection::New();
  pipe->GetAssemblyFront()->GetActors(actorList);

  actorList->InitTraversal();

  vtkProp *actor = actorList->GetNextProp();
  while(actor)
  {   
    m_Renderer->AddActor(actor);
    actor = actorList->GetNextProp();
  }

  m_Renderer->ResetCamera();
	m_RenderWindow->Render();
	COMPARE_IMAGES("TestPipeExecution", 0);

  m_Renderer->RemoveAllViewProps();

	
  pipe->SetScalarVisibility(true);
  pipe->OnEvent(&albaEvent(this,albaPipeLandmarkCloud::ID_SCALAR_VISIBILITY));
  actorList->RemoveAllItems();
  pipe->GetAssemblyFront()->GetActors(actorList);

  actorList->InitTraversal();

  actor = actorList->GetNextProp();
  while(actor)
  {   
    m_Renderer->AddActor(actor);
    actor = actorList->GetNextProp();
  }

  m_Renderer->ResetCamera();
	m_RenderWindow->Render();
	COMPARE_IMAGES("TestPipeExecution", 1);

  m_Renderer->RemoveAllViewProps();
  m_RenderWindow->Render();

  pipe->SetScalarVisibility(false);
  pipe->OnEvent(&albaEvent(this,albaPipeLandmarkCloud::ID_SCALAR_VISIBILITY));

  actorList->RemoveAllItems();
  pipe->GetAssemblyFront()->GetActors(actorList);

  actorList->InitTraversal();

  actor = actorList->GetNextProp();
  while(actor)
  {   
    m_Renderer->AddActor(actor);
    actor = actorList->GetNextProp();
  }

  m_Renderer->ResetCamera();
	m_RenderWindow->Render();
	COMPARE_IMAGES("TestPipeExecution", 2);

  delete sceneNode;
  actorList->Delete();
}
//----------------------------------------------------------------------------
void albaPipeLandmarkCloudTest::TestCloudSpheres()
//----------------------------------------------------------------------------
{
  albaSmartPointer<albaVMELandmarkCloud> cloud;
  CreateCloud(cloud);

  albaSceneNode *sceneNode = new albaSceneNode(NULL, NULL, cloud, NULL);
  albaPipeLandmarkCloud *pipe = new albaPipeLandmarkCloud();
  pipe->Create(sceneNode);

  vtkDataSet *spheres = GetActorInput(pipe, 0);
  CPPUNIT_ASSERT(spheres != NULL);
  CPPUNIT_ASSERT(spheres->GetNumberOfPoints() == 3 * GetSpherePoints(15));
  CPPUNIT_ASSERT(CheckBounds(spheres, 10, 30, 2));

  delete sceneNode;
}
//----------------------------------------------------------------------------
void albaPipeLandmarkCloudTest::TestCloudSelection()
//----------------------------------------------------------------------------
{
  albaSmartPointer<albaVMELandmarkCloud> cloud;
  CreateCloud(cloud);

  albaSceneNode *sceneNode = new albaSceneNode(NULL, NULL, cloud, NULL);
  albaPipeLandmarkCloud *pipe = new albaPipeLandmarkCloud();
  pipe->Create(sceneNode);

  // the selection box is visible, and returned by GetActors, only when selected
  CPPUNIT_ASSERT(GetActorInput(pipe, 1) == NULL);
  pipe->Select(true);
  vtkDataSet *box = GetActorInput(pipe, 1);
  CPPUNIT_ASSERT(box != NULL);
  CPPUNIT_ASSERT(CheckBounds(box, 10, 30, 2));

  delete sceneNode;
}
//----------------------------------------------------------------------------
void albaPipeLandmarkCloudTest::TestCloudHiddenLandmark()
//----------------------------------------------------------------------------
{
  albaSmartPointer<albaVMELandmarkCloud> cloud;
  CreateCloud(cloud);
  cloud->ShowLandmark(cloud->GetLandmark("third"), false);
  cloud->GetOutput()->Update();

  albaSceneNode *sceneNode = new albaSceneNode(NULL, NULL, cloud, NULL);
  albaPipeLandmarkCloud *pipe = new albaPipeLandmarkCloud();
  pipe->Create(sceneNode);

  // a hidden landmark has no sphere
  vtkDataSet *spheres = GetActorInput(pipe, 0);
  CPPUNIT_ASSERT(spheres != NULL);
  CPPUNIT_ASSERT(spheres->GetNumberOfPoints() == 2 * GetSpherePoints(15));
  CPPUNIT_ASSERT(CheckBounds(spheres, 10, 20, 2));

  delete sceneNode;
}
//----------------------------------------------------------------------------
void albaPipeLandmarkCloudTest::TestLandmarkSpheres()
//----------------------------------------------------------------------------
{
  albaSmartPointer<albaVMELandmarkCloud> cloud;
  CreateCloud(cloud);

  albaVMELandmark *landmark = cloud->GetLandmark("second");
  landmark->GetOutput()->Update();

  albaSceneNode *sceneNode = new albaSceneNode(NULL, NULL, landmark, NULL);
  albaPipeLandmarkCloud *pipe = new albaPipeLandmarkCloud();
  pipe->Create(sceneNode);
  pipe->Select(true);

  // a single sphere in the origin of the landmark, the position is in the matrix of the assembly
  vtkDataSet *sphere = GetActorInput(pipe, 0);
  CPPUNIT_ASSERT(sphere != NULL);
  CPPUNIT_ASSERT(sphere->GetNumberOfPoints() == GetSpherePoints(15));
  CPPUNIT_ASSERT(CheckBounds(sphere, 0, 0, 2));
  vtkDataSet *box = GetActorInput(pipe, 1);
  CPPUNIT_ASSERT(box != NULL);
  CPPUNIT_ASSERT(CheckBounds(box, 0, 0, 2));

  delete sceneNode;
}
