/*=========================================================================

 Program: ALBA (Agile Library for Biomedical Applications)
 Module: albaPipeSurfaceSliceTest
 Authors: Eleonora Mambrini, Matteo Giacomoni, Gianluigi Crimi
 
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
#include "albaPipeSurfaceSliceTest.h"

#include "albaSceneNode.h"
#include "albaVMERoot.h"
#include "albaPipeSurfaceSlice.h"
#include "albaVMESurface.h"
#include "albaVMELandmarkCloud.h"
#include "albaVMELandmark.h"
#include "mmaMaterial.h"

#include "vtkALBAAssembly.h"
#include "vtkALBASmartPointer.h"
#include "vtkMapper.h"
#include "vtkActor.h"
#include "vtkPointData.h"
#include "vtkPolyData.h"

// render window stuff
#include "vtkRenderWindowInteractor.h"
#include "vtkCamera.h"
#include "vtkSphereSource.h"
#include "vtkPropCollection.h"
#include "vtkRenderer.h"
#include "vtkRenderWindow.h"

#include <iostream>

#define NUM_OF_CENTERS 3
#define BOUNDS_TOLERANCE 1.0e-6

//----------------------------------------------------------------------------
// Return the input of the mapper of the slice actor of the pipe
static vtkDataSet *GetSliceData(albaPipeSurfaceSlice *pipe)
{
  vtkPropCollection *actors = vtkPropCollection::New();
  pipe->GetAssemblyFront()->GetActors(actors);
  vtkActor *actor = vtkActor::SafeDownCast(actors->GetItemAsObject(0));
  actors->Delete();
  if (actor == NULL)
    return NULL;
  actor->GetMapper()->Update();
  return actor->GetMapper()->GetInput();
}
//----------------------------------------------------------------------------
// Check the bounds of the slice at z=0 of spheres centered on the x axis from xMin to xMax.
// A sphere with an odd resolution has a vertex at +x, but not at -x: there the bound is a bit
// smaller than the radius (0.978 for 15), so it is checked with a tolerance; y is not checked.
static bool CheckSliceBounds(vtkDataSet *data, double xMin, double xMax, double radius)
{
  double b[6];
  data->GetBounds(b);
  return fabs(b[0] - (xMin - radius)) < 0.03 * radius && fabs(b[1] - (xMax + radius)) < BOUNDS_TOLERANCE && fabs(b[4]) < BOUNDS_TOLERANCE && fabs(b[5]) < BOUNDS_TOLERANCE;
}
//----------------------------------------------------------------------------
// Return a new pipe on the vme of the scene node, with the default slice at z=0.
// The scene node owns the pipe, and each pipe needs its own scene node, because GetSliceData
// takes the first actor of the assembly.
static albaPipeSurfaceSlice *CreateSlicePipe(albaSceneNode *sceneNode)
{
  albaPipeSurfaceSlice *pipe = new albaPipeSurfaceSlice;
  pipe->Create(sceneNode);
  return pipe;
}

//----------------------------------------------------------------------------
void albaPipeSurfaceSliceTest::TestFixture()
//----------------------------------------------------------------------------
{
}
//----------------------------------------------------------------------------
void albaPipeSurfaceSliceTest::BeforeTest()
//----------------------------------------------------------------------------
{
  InitializeRenderWindow();
}
//----------------------------------------------------------------------------
void albaPipeSurfaceSliceTest::AfterTest()
//----------------------------------------------------------------------------
{
}
//----------------------------------------------------------------------------
void albaPipeSurfaceSliceTest::TestCloudPipeExecution()
//----------------------------------------------------------------------------
{
  albaSmartPointer<albaVMELandmark> first;
  first->SetPoint(0.0,0.0,0.0);
  first->SetName("first");
  albaSmartPointer<albaVMELandmark> second;
  second->SetPoint(1.0,0.0,0.0);
  second->SetName("second");
  albaSmartPointer<albaVMELandmark> third;
  third->SetPoint(0.0,0.0,5.0);
  third->SetName("third");
  albaSmartPointer<albaVMELandmarkCloud> ldm;
  ldm->TestModeOn();
	first->ReparentTo(ldm);
	second->ReparentTo(ldm);
	third->ReparentTo(ldm);
  ldm->GetMaterial();
  ldm->GetMaterial()->m_MaterialType = mmaMaterial::USE_LOOKUPTABLE;
	ldm->ShowAllLandmarks();

  ldm->GetOutput()->Update();
  ldm->Update();

  double bounds[6];
  // the camera is set on the points, not on the spheres
  ldm->GetPointSetData()->GetBounds(bounds);

  //Assembly will be create when instancing albaSceneNode
  albaSceneNode *sceneNode;
  sceneNode = new albaSceneNode(NULL,NULL,ldm, m_Renderer);

  /////////// Pipe Instance and Creation ///////////
  albaPipeSurfaceSlice *pipeSlice = new albaPipeSurfaceSlice;
  pipeSlice->Create(sceneNode);

  ////////// ACTORS List ///////////////
  vtkPropCollection *actorList = vtkPropCollection::New();
  pipeSlice->GetAssemblyFront()->GetActors(actorList);

  actorList->InitTraversal();

  vtkProp *actor = actorList->GetNextProp();
  while(actor)
  {   
    m_Renderer->AddActor(actor);
    actor = actorList->GetNextProp();
  }

  m_Renderer->ResetCamera(bounds);
  m_RenderWindow->Render();

  double origins[3][NUM_OF_CENTERS] = {{0.0,0.0,0.0},{5.0,5.0,-5.0},{0.0,0.0,5.0}};
  for(int i=3;i<3+NUM_OF_CENTERS;i++)
  {
    pipeSlice->SetSlice(origins[i-3], NULL);

    pipeSlice->GetAssemblyFront()->GetActors(actorList);
    actorList->InitTraversal();
    vtkProp *actor = actorList->GetNextProp();

    while(actor)
    {   
      m_Renderer->AddActor(actor);
      actor = actorList->GetNextProp();
    }

    m_Renderer->ResetCamera(bounds);
    m_RenderWindow->Render();
		COMPARE_IMAGES("TestCloudClosePipeExecution", i);
  }

  vtkDEL(actorList);
  delete sceneNode;
}
//----------------------------------------------------------------------------
void albaPipeSurfaceSliceTest::TestSurfacePipeExecution()
//----------------------------------------------------------------------------
{
	
  ////// Create VME ////////////////////

  vtkALBASmartPointer<vtkSphereSource> sphere;
  sphere->SetRadius(8.0);
  sphere->Update();

  double bounds[6];
  sphere->GetOutput()->GetBounds(bounds);

  albaSmartPointer<albaVMESurface> surface;
  surface->SetData(sphere->GetOutput(),0.0);
  surface->GetOutput()->Update();
  surface->GetMaterial();
  surface->GetMaterial()->m_MaterialType = mmaMaterial::USE_LOOKUPTABLE;
  surface->Update();

  //Assembly will be create when instancing albaSceneNode
  albaSceneNode *sceneNode;
  sceneNode = new albaSceneNode(NULL,NULL,surface, m_Renderer);

  /////////// Pipe Instance and Creation ///////////
  albaPipeSurfaceSlice *pipeSlice = new albaPipeSurfaceSlice;
  pipeSlice->Create(sceneNode);

  ////////// ACTORS List ///////////////
  vtkPropCollection *actorList = vtkPropCollection::New();
  pipeSlice->GetAssemblyFront()->GetActors(actorList);

  actorList->InitTraversal();

  vtkProp *actor = actorList->GetNextProp();
  while(actor)
  {   
    m_Renderer->AddActor(actor);
    actor = actorList->GetNextProp();
  }

  m_Renderer->ResetCamera(bounds);
  m_RenderWindow->Render();

  double origins[3][NUM_OF_CENTERS] = {0.0,0.0,0.0,0.0,0.0,7.0,0.0,0.0,-3.0};
  for(int i=0;i<NUM_OF_CENTERS;i++)
  {
    pipeSlice->SetSlice(origins[i], NULL);

    pipeSlice->GetAssemblyFront()->GetActors(actorList);
    actorList->InitTraversal();
    vtkProp *actor = actorList->GetNextProp();

    while(actor)
    {   
      m_Renderer->AddActor(actor);
      actor = actorList->GetNextProp();
    }

    m_Renderer->ResetCamera(bounds);
    m_RenderWindow->Render();

		COMPARE_IMAGES("TestSurfacePipeExecution", i);
  }

  vtkDEL(actorList);

  delete sceneNode;
}

//----------------------------------------------------------------------------
void albaPipeSurfaceSliceTest::TestSurfacePipeCreation()
//----------------------------------------------------------------------------
{
  ////// Create VME ////////////////////

  vtkALBASmartPointer<vtkSphereSource> sphere;
  sphere->SetRadius(8.0);
  sphere->Update();

  double bounds[6];
  sphere->GetOutput()->GetBounds(bounds);

  albaSmartPointer<albaVMESurface> surface;
  surface->SetData(sphere->GetOutput(),0.0);
  surface->GetOutput()->Update();
  surface->GetMaterial();
  surface->GetMaterial()->m_MaterialType = mmaMaterial::USE_LOOKUPTABLE;
  surface->Update();

  //Assembly will be create when instancing albaSceneNode
  albaSceneNode *sceneNode;
  sceneNode = new albaSceneNode(NULL,NULL,surface, m_Renderer);

  /////////// Pipe Instance and Creation ///////////
  albaPipeSurfaceSlice *pipeSlice = new albaPipeSurfaceSlice;
  pipeSlice->Create(sceneNode);

  CPPUNIT_ASSERT(pipeSlice);

  delete sceneNode;
}

//----------------------------------------------------------------------------
void albaPipeSurfaceSliceTest::TestSetGetThickness()
//----------------------------------------------------------------------------
{
  ////// Create VME ////////////////////

  vtkALBASmartPointer<vtkSphereSource> sphere;
  sphere->SetRadius(8.0);
  sphere->Update();

  double bounds[6];
  sphere->GetOutput()->GetBounds(bounds);

  albaSmartPointer<albaVMESurface> surface;
  surface->SetData(sphere->GetOutput(),0.0);
  surface->GetOutput()->Update();
  surface->GetMaterial();
  surface->GetMaterial()->m_MaterialType = mmaMaterial::USE_LOOKUPTABLE;
  surface->Update();

  //Assembly will be create when instancing albaSceneNode
  albaSceneNode *sceneNode;
  sceneNode = new albaSceneNode(NULL,NULL,surface, m_Renderer);

  /////////// Pipe Instance and Creation ///////////
  albaPipeSurfaceSlice *pipeSlice = new albaPipeSurfaceSlice;
  pipeSlice->Create(sceneNode);

  ////////// ACTORS List ///////////////
  vtkPropCollection *actorList = vtkPropCollection::New();
  pipeSlice->GetAssemblyFront()->GetActors(actorList);

  actorList->InitTraversal();

  vtkProp *actor = actorList->GetNextProp();
  while(actor)
  {   
    m_Renderer->AddActor(actor);
    actor = actorList->GetNextProp();
  }

  m_Renderer->ResetCamera(bounds);
  m_RenderWindow->Render();

  double thickness = 1.0;
  pipeSlice->SetThickness(thickness);

  double result_thickness = pipeSlice->GetThickness();

  CPPUNIT_ASSERT(result_thickness == thickness);

  vtkDEL(actorList);

  delete sceneNode;
}
//----------------------------------------------------------------------------
void albaPipeSurfaceSliceTest::TestCloudSlice()
//----------------------------------------------------------------------------
{
  albaSmartPointer<albaVMELandmarkCloud> cloud;
  cloud->TestModeOn();
  cloud->AppendLandmark(0, 0, 0, "first");
  cloud->AppendLandmark(10, 0, 0, "second");
  cloud->SetRadius(2);
  cloud->SetSphereResolution(15);
  cloud->ShowAllLandmarks();
  cloud->GetMaterial()->m_MaterialType = mmaMaterial::USE_LOOKUPTABLE;
  cloud->GetOutput()->Update();

  albaSceneNode *sceneNode = new albaSceneNode(NULL, NULL, cloud, m_Renderer);
  albaPipeSurfaceSlice *pipe = CreateSlicePipe(sceneNode);

  vtkDataSet *slice = GetSliceData(pipe);
  CPPUNIT_ASSERT(slice != NULL && slice->GetNumberOfPoints() > 0);
  CPPUNIT_ASSERT(CheckSliceBounds(slice, 0, 10, 2));

  delete sceneNode;
}
//----------------------------------------------------------------------------
void albaPipeSurfaceSliceTest::TestLandmarkSlice()
//----------------------------------------------------------------------------
{
  albaSmartPointer<albaVMELandmarkCloud> cloud;
  cloud->TestModeOn();
  cloud->AppendLandmark(0, 0, 0, "first");
  cloud->AppendLandmark(10, 0, 0, "second");
  cloud->SetRadius(2);
  cloud->SetSphereResolution(15);
  cloud->ShowAllLandmarks();
  cloud->GetMaterial()->m_MaterialType = mmaMaterial::USE_LOOKUPTABLE;
  cloud->GetOutput()->Update();

  albaVMELandmark *landmark = cloud->GetLandmark("first");
  landmark->GetMaterial();
  landmark->GetOutput()->Update();

  albaSceneNode *sceneNode = new albaSceneNode(NULL, NULL, landmark, m_Renderer);
  albaPipeSurfaceSlice *pipe = CreateSlicePipe(sceneNode);

  vtkDataSet *slice = GetSliceData(pipe);
  CPPUNIT_ASSERT(slice != NULL && slice->GetNumberOfPoints() > 0);
  CPPUNIT_ASSERT(CheckSliceBounds(slice, 0, 0, 2));

  delete sceneNode;
}