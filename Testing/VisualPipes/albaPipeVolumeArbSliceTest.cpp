/*=========================================================================

 Program: ALBA (Agile Library for Biomedical Applications)
 Module: albaPipeVolumeArbSliceTest
 Authors: Eleonora Mambrini
 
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
#include "albaPipeVolumeArbSliceTest.h"
#include "albaPipeVolumeArbSlice.h"

#include "albaSceneNode.h"
#include "albaVMEVolumeGray.h"
#include "albaGUILutPreset.h"
#include "mmaVolumeMaterial.h"
#include "albaPipeSurfaceSlice.h"
#include "albaPipeVolumeOrthoSlice.h"
#include "albaVMESurface.h"
#include "albaSmartPointer.h"

#include "vtkALBAAssembly.h"
#include "vtkMapper.h"
#include "vtkPointData.h"
#include "vtkStructuredPointsReader.h"
#include "vtkCamera.h"
#include "vtkLookupTable.h"
#include "vtkALBASmartPointer.h"
#include "vtkContourFilter.h"
#include "vtkImageConstantPad.h"
#include "vtkShortArray.h"
#include "vtkActor.h"
#include "vtkProperty.h"
#include "vtkMath.h"

// render window stuff
#include "vtkPropCollection.h"
#include "vtkRenderer.h"
#include "vtkRenderWindow.h"
#include "vtkRenderWindowInteractor.h"

#include <iostream>
#include <fstream>
#include "vtkImageData.h"

enum PIPE_BOX_ACTORS
{
  PIPE_BOX_ACTOR,
  PIPE_BOX_ACTOR_WIRED,
  PIPE_BOX_ACTOR_OUTLINE_CORNER,
  PIPE_BOX_NUMBER_OF_ACTORS,
};

//----------------------------------------------------------------------------
void albaPipeVolumeArbSliceTest::TestFixture()
//----------------------------------------------------------------------------
{
}
//----------------------------------------------------------------------------
void albaPipeVolumeArbSliceTest::BeforeTest()
//----------------------------------------------------------------------------
{
  InitializeRenderWindow();
}
//----------------------------------------------------------------------------
void albaPipeVolumeArbSliceTest::AfterTest()
//----------------------------------------------------------------------------
{
}

enum ID_TEST
{
	ID_TEST_PIPEEXECUTION = 0,
	ID_TEST_PIPEEXECUTION_SLICEOPACITY = 10,
	ID_TEST_PIPEEXECUTION_LUTRANGE = 20,
	ID_TEST_PIPEEXECUTION_COLORLOOKUPTABLE = 30,
	ID_TEST_PIPEEXECUTION_TICKS = 40,
	ID_TEST_PIPEEXECUTION_SHOWSLIDER = 50,
	ID_TEST_PIPEEXECUTION_ARBITRARY = 60,
};

//----------------------------------------------------------------------------
void albaPipeVolumeArbSliceTest::TestPipeExecution()
//----------------------------------------------------------------------------
{
  ////// Create VME (import vtkData) ////////////////////
  vtkStructuredPointsReader *importer;
  vtkNEW(importer);
  albaString filename1=ALBA_DATA_ROOT;
  filename1<<"/Test_PipeVolumeSlice/VolumeSP.vtk";
  importer->SetFileName(filename1.GetCStr());
  importer->Update();

  albaVMEVolumeGray *volumeInput;
  albaNEW(volumeInput);
  volumeInput->SetData((vtkImageData*)importer->GetOutput(),0.0);
  volumeInput->GetOutput()->Update();
  volumeInput->Update();

  mmaVolumeMaterial *material;
  albaNEW(material);

  albaVMEOutputVolume::SafeDownCast(volumeInput->GetOutput())->SetMaterial(material);

  //Assembly will be create when instancing albaSceneNode
  albaSceneNode *sceneNode;
  sceneNode = new albaSceneNode(NULL,NULL,volumeInput, NULL);

  double zValue[3][3]={{4.0,4.0,0.0},{4.0,4.0,1.0},{4.0,4.0,2.0}};

  for (int direction = albaPipeVolumeArbSlice::SLICE_X ; direction<=albaPipeVolumeArbSlice::SLICE_Z;direction++)
  {
    /////////// Pipe Instance and Creation ///////////
    albaPipeVolumeArbSlice *pipeSlice = new albaPipeVolumeArbSlice;
    pipeSlice->InitializeSliceParameters(direction,zValue[0],true);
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
    double x,y,z,vx,vy,vz;
    switch(direction)
    {
    case albaPipeVolumeArbSlice::SLICE_X:
      {
        //x=-1 ;y=0; z=0; vx=0; vy=0; vz=1;
        x=1 ;y=0; z=0; vx=0; vy=0; vz=1;
      }
      break;
    case albaPipeVolumeArbSlice::SLICE_Y:
      {
        x=0; y=-1; z=0; vx=0; vy=0; vz=1;
      }
      break;
    case albaPipeVolumeArbSlice::SLICE_Z:
      {
        //x=0; y=0; z=-1; vx=0; vy=-1; vz=0;
        x=0; y=0; z=-1; vx=0; vy=-1; vz=0;
      }
      break;
    }

    m_Renderer->GetActiveCamera()->ParallelProjectionOn();
    m_Renderer->GetActiveCamera()->SetFocalPoint(0,0,0);
    m_Renderer->GetActiveCamera()->SetPosition(x*100,y*100,z*100);
    m_Renderer->GetActiveCamera()->SetViewUp(vx,vy,vz);
    m_Renderer->GetActiveCamera()->SetClippingRange(0.1,1000);

    for(int i=0;i<3;i++)
    {
      //
      double normals[3];
      normals[0] = 0.0;
      normals[1] = 0.0;
      normals[2] = 0.0;
      pipeSlice->SetSlice(zValue[i], normals);
			
      m_Renderer->ResetCamera();

      char *strings="Slice";

			printf("\n Visualization: %s \n", strings);

			m_Renderer->ResetCamera();
      m_RenderWindow->Render();
			COMPARE_IMAGES("TestPipeExecution", 3 * direction + i);
    }

    m_Renderer->RemoveAllViewProps();
    vtkDEL(actorList);
		sceneNode->DeletePipe();
  }

  delete sceneNode;

  albaDEL(material);
  albaDEL(volumeInput);
  vtkDEL(importer);
}

//----------------------------------------------------------------------------
void albaPipeVolumeArbSliceTest::TestPipeExecution_SetSliceOpacity()
//----------------------------------------------------------------------------
{
  ////// Create VME (import vtkData) ////////////////////
  vtkStructuredPointsReader *importer;
  vtkNEW(importer);
  albaString filename1=ALBA_DATA_ROOT;
  filename1<<"/Test_PipeVolumeSlice/VolumeSP.vtk";
  importer->SetFileName(filename1.GetCStr());
  importer->Update();

  albaVMEVolumeGray *volumeInput;
  albaNEW(volumeInput);
  volumeInput->SetData((vtkImageData*)importer->GetOutput(),0.0);
  volumeInput->GetOutput()->Update();
  volumeInput->Update();

  mmaVolumeMaterial *material;
  albaNEW(material);

  albaVMEOutputVolume::SafeDownCast(volumeInput->GetOutput())->SetMaterial(material);

  //Assembly will be create when instancing albaSceneNode
  albaSceneNode *sceneNode;
  sceneNode = new albaSceneNode(NULL,NULL,volumeInput, NULL);

  double zValue[3][3]={{4.0,4.0,0.0},{4.0,4.0,1.0},{4.0,4.0,2.0}};

  for (int direction = albaPipeVolumeArbSlice::SLICE_X ; direction<=albaPipeVolumeArbSlice::SLICE_Z;direction++)
  {
    /////////// Pipe Instance and Creation ///////////
    albaPipeVolumeArbSlice *pipeSlice = new albaPipeVolumeArbSlice;
    pipeSlice->InitializeSliceParameters(direction,zValue[0],true);
    pipeSlice->Create(sceneNode);

    double opacity = 0.5;
    //opacity = rand()/RAND_MAX;

    pipeSlice->SetSliceOpacity(opacity);

    CPPUNIT_ASSERT(opacity == pipeSlice->GetSliceOpacity());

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
    double x,y,z,vx,vy,vz;
    switch(direction)
    {
    case albaPipeVolumeArbSlice::SLICE_X:
      {
        //x=-1 ;y=0; z=0; vx=0; vy=0; vz=1;
        x=1 ;y=0; z=0; vx=0; vy=0; vz=1;
      }
      break;
    case albaPipeVolumeArbSlice::SLICE_Y:
      {
        x=0; y=-1; z=0; vx=0; vy=0; vz=1;
      }
      break;
    case albaPipeVolumeArbSlice::SLICE_Z:
      {
        //x=0; y=0; z=-1; vx=0; vy=-1; vz=0;
        x=0; y=0; z=-1; vx=0; vy=-1; vz=0;
      }
      break;
    }

    m_Renderer->GetActiveCamera()->ParallelProjectionOn();
    m_Renderer->GetActiveCamera()->SetFocalPoint(0,0,0);
    m_Renderer->GetActiveCamera()->SetPosition(x*100,y*100,z*100);
    m_Renderer->GetActiveCamera()->SetViewUp(vx,vy,vz);
    m_Renderer->GetActiveCamera()->SetClippingRange(0.1,1000);

    for(int i=0;i<3;i++)
    {
      //
      double normals[3];
      normals[0] = 0.0;
      normals[1] = 0.0;
      normals[2] = 0.0;
      pipeSlice->SetSlice(zValue[i], normals);


      m_Renderer->ResetCamera();

      char *strings="Slice";

			printf("\n Visualization: %s \n", strings);

			m_Renderer->ResetCamera();
      m_RenderWindow->Render();
			COMPARE_IMAGES("TestPipeExecution_SetSliceOpacity", ID_TEST_PIPEEXECUTION_SLICEOPACITY + 3 * direction + i);
    }

    m_Renderer->RemoveAllViewProps();
    vtkDEL(actorList);
		sceneNode->DeletePipe();
  }

  delete sceneNode;

  albaDEL(material);
  albaDEL(volumeInput);
  vtkDEL(importer);
}

//----------------------------------------------------------------------------
void albaPipeVolumeArbSliceTest::TestPipeExecution_SetLutRange()
//----------------------------------------------------------------------------
{
  ////// Create VME (import vtkData) ////////////////////
  vtkStructuredPointsReader *importer;
  vtkNEW(importer);
  albaString filename1=ALBA_DATA_ROOT;
  filename1<<"/Test_PipeVolumeSlice/VolumeSP.vtk";
  importer->SetFileName(filename1.GetCStr());
  importer->Update();

  albaVMEVolumeGray *volumeInput;
  albaNEW(volumeInput);
  volumeInput->SetData((vtkImageData*)importer->GetOutput(),0.0);
  volumeInput->GetOutput()->Update();
  volumeInput->Update();

  mmaVolumeMaterial *material;
  albaNEW(material);

  albaVMEOutputVolume::SafeDownCast(volumeInput->GetOutput())->SetMaterial(material);

  //Assembly will be create when instancing albaSceneNode
  albaSceneNode *sceneNode;
  sceneNode = new albaSceneNode(NULL,NULL,volumeInput, NULL);

  double zValue[3][3]={{4.0,4.0,0.0},{4.0,4.0,1.0},{4.0,4.0,2.0}};

  for (int direction = albaPipeVolumeArbSlice::SLICE_X ; direction<=albaPipeVolumeArbSlice::SLICE_Z;direction++)
  {
    /////////// Pipe Instance and Creation ///////////
    albaPipeVolumeArbSlice *pipeSlice = new albaPipeVolumeArbSlice;
    pipeSlice->InitializeSliceParameters(direction,zValue[0],true);
    pipeSlice->Create(sceneNode);

    double range[2], range_out[2];
    range[0] = 0.2;
    range[1] = 0.5;

    pipeSlice->SetLutRange(range[0], range[1]);
    pipeSlice->GetLutRange(range_out);

    CPPUNIT_ASSERT(range[0] == range_out[0] && range[1] == range_out[1]);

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
    double x,y,z,vx,vy,vz;
    switch(direction)
    {
    case albaPipeVolumeArbSlice::SLICE_X:
      {
        //x=-1 ;y=0; z=0; vx=0; vy=0; vz=1;
        x=1 ;y=0; z=0; vx=0; vy=0; vz=1;
      }
      break;
    case albaPipeVolumeArbSlice::SLICE_Y:
      {
        x=0; y=-1; z=0; vx=0; vy=0; vz=1;
      }
      break;
    case albaPipeVolumeArbSlice::SLICE_Z:
      {
        //x=0; y=0; z=-1; vx=0; vy=-1; vz=0;
        x=0; y=0; z=-1; vx=0; vy=-1; vz=0;
      }
      break;
    }

    m_Renderer->GetActiveCamera()->ParallelProjectionOn();
    m_Renderer->GetActiveCamera()->SetFocalPoint(0,0,0);
    m_Renderer->GetActiveCamera()->SetPosition(x*100,y*100,z*100);
    m_Renderer->GetActiveCamera()->SetViewUp(vx,vy,vz);
    m_Renderer->GetActiveCamera()->SetClippingRange(0.1,1000);

    for(int i=0;i<3;i++)
    {
      //
      double normals[3];
      normals[0] = 0.0;
      normals[1] = 0.0;
      normals[2] = 0.0;
      pipeSlice->SetSlice(zValue[i], normals);

			m_Renderer->ResetCamera();

      char *strings="Slice";
			printf("\n Visualization: %s \n", strings);

			m_Renderer->ResetCamera();
      m_RenderWindow->Render();
			COMPARE_IMAGES("TestPipeExecution_SetLutRange", ID_TEST_PIPEEXECUTION_LUTRANGE + 3 * direction + i);
    }

    m_Renderer->RemoveAllViewProps();
    vtkDEL(actorList);
		sceneNode->DeletePipe();
  }

  delete sceneNode;

  albaDEL(material);
  albaDEL(volumeInput);
  vtkDEL(importer);
}

//----------------------------------------------------------------------------
void albaPipeVolumeArbSliceTest::TestPipeExecution_SetColorLookupTable()
{
  ////// Create VME (import vtkData) ////////////////////
  vtkStructuredPointsReader *importer;
  vtkNEW(importer);
  albaString filename1=ALBA_DATA_ROOT;
  filename1<<"/Test_PipeVolumeSlice/VolumeSP.vtk";
  importer->SetFileName(filename1.GetCStr());
  importer->Update();

  albaVMEVolumeGray *volumeInput;
  albaNEW(volumeInput);
  volumeInput->SetData((vtkImageData*)importer->GetOutput(),0.0);
  volumeInput->GetOutput()->Update();
  volumeInput->Update();

  mmaVolumeMaterial *material;
  albaNEW(material);

  albaVMEOutputVolume::SafeDownCast(volumeInput->GetOutput())->SetMaterial(material);

  //Assembly will be create when instancing albaSceneNode
  albaSceneNode *sceneNode;
  sceneNode = new albaSceneNode(NULL,NULL,volumeInput, NULL);

  double zValue[3][3]={{4.0,4.0,0.0},{4.0,4.0,1.0},{4.0,4.0,2.0}};

  for (int direction = albaPipeVolumeArbSlice::SLICE_X ; direction<=albaPipeVolumeArbSlice::SLICE_Z;direction++)
  {
    /////////// Pipe Instance and Creation ///////////
    albaPipeVolumeArbSlice *pipeSlice = new albaPipeVolumeArbSlice;
    pipeSlice->InitializeSliceParameters(direction,zValue[0],true);
    pipeSlice->Create(sceneNode);

    vtkLookupTable *lut = vtkLookupTable::New();
    lutPreset(6, lut);

    pipeSlice->SetColorLookupTable(lut);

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
    double x,y,z,vx,vy,vz;
    switch(direction)
    {
    case albaPipeVolumeArbSlice::SLICE_X:
      {
        //x=-1 ;y=0; z=0; vx=0; vy=0; vz=1;
        x=1 ;y=0; z=0; vx=0; vy=0; vz=1;
      }
      break;
    case albaPipeVolumeArbSlice::SLICE_Y:
      {
        x=0; y=-1; z=0; vx=0; vy=0; vz=1;
      }
      break;
    case albaPipeVolumeArbSlice::SLICE_Z:
      {
        //x=0; y=0; z=-1; vx=0; vy=-1; vz=0;
        x=0; y=0; z=-1; vx=0; vy=-1; vz=0;
      }
      break;
    }

    m_Renderer->GetActiveCamera()->ParallelProjectionOn();
    m_Renderer->GetActiveCamera()->SetFocalPoint(0,0,0);
    m_Renderer->GetActiveCamera()->SetPosition(x*100,y*100,z*100);
    m_Renderer->GetActiveCamera()->SetViewUp(vx,vy,vz);
    m_Renderer->GetActiveCamera()->SetClippingRange(0.1,1000);

    for(int i=0;i<3;i++)
    {
      //
      double normals[3];
      normals[0] = 0.0;
      normals[1] = 0.0;
      normals[2] = 0.0;
      pipeSlice->SetSlice(zValue[i], normals);


      m_Renderer->ResetCamera();

      char *strings="Slice";

      printf("\n Visualization: %s \n", strings);
      
			m_Renderer->ResetCamera();
			m_RenderWindow->Render();
      COMPARE_IMAGES("TestPipeExecution_SetColorLookupTable", ID_TEST_PIPEEXECUTION_COLORLOOKUPTABLE + 3 * direction + i);
    }

    m_Renderer->RemoveAllViewProps();
    vtkDEL(actorList);
    vtkDEL(lut);
		sceneNode->DeletePipe();
  }

  delete sceneNode;
  albaDEL(material);
  albaDEL(volumeInput);
  vtkDEL(importer);
}

//----------------------------------------------------------------------------
void albaPipeVolumeArbSliceTest::TestPipeExecution_TicksOnOff()
//----------------------------------------------------------------------------
{
  ////// Create VME (import vtkData) ////////////////////
  vtkStructuredPointsReader *importer;
  vtkNEW(importer);
  albaString filename1=ALBA_DATA_ROOT;
  filename1<<"/Test_PipeVolumeSlice/VolumeSP.vtk";
  importer->SetFileName(filename1.GetCStr());
  importer->Update();

  albaVMEVolumeGray *volumeInput;
  albaNEW(volumeInput);
  volumeInput->SetData((vtkImageData*)importer->GetOutput(),0.0);
  volumeInput->GetOutput()->Update();
  volumeInput->Update();

  mmaVolumeMaterial *material;
  albaNEW(material);

  albaVMEOutputVolume::SafeDownCast(volumeInput->GetOutput())->SetMaterial(material);

  //Assembly will be create when instancing albaSceneNode
  albaSceneNode *sceneNode;
  sceneNode = new albaSceneNode(NULL,NULL,volumeInput, NULL);

  double zValue[3][3]={{4.0,4.0,0.0},{4.0,4.0,1.0},{4.0,4.0,2.0}};

  int direction = albaPipeVolumeArbSlice::SLICE_X;

  for (int showticks = 0; showticks<2; showticks++)
  {
    /////////// Pipe Instance and Creation ///////////
    albaPipeVolumeArbSlice *pipeSlice = new albaPipeVolumeArbSlice;
    pipeSlice->InitializeSliceParameters(direction,zValue[0],true);
    pipeSlice->Create(sceneNode);
    if(showticks)
      pipeSlice->ShowTICKsOn();
    else
      pipeSlice->ShowTICKsOff();
		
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
    double x,y,z,vx,vy,vz;

    x=1 ;y=0; z=0; vx=0; vy=0; vz=1;

    m_Renderer->GetActiveCamera()->ParallelProjectionOn();
    m_Renderer->GetActiveCamera()->SetFocalPoint(0,0,0);
    m_Renderer->GetActiveCamera()->SetPosition(x*100,y*100,z*100);
    m_Renderer->GetActiveCamera()->SetViewUp(vx,vy,vz);
    m_Renderer->GetActiveCamera()->SetClippingRange(0.1,1000);

    for(int i=0;i<3;i++)
    {
      //
      double normals[3];
      normals[0] = i/10;
      normals[1] = 0.0;
      normals[2] = 0.0;
      pipeSlice->SetSlice(zValue[i], normals);


      m_Renderer->ResetCamera();

      char *strings="Slice";

      printf("\n Visualization: %s \n", strings);

      m_Renderer->ResetCamera();
			m_RenderWindow->Render();
			COMPARE_IMAGES("TestPipeExecution_TicksOnOff", ID_TEST_PIPEEXECUTION_TICKS + showticks * 3 + i);
    }

    m_Renderer->RemoveAllViewProps();
    vtkDEL(actorList);
		sceneNode->DeletePipe();
  }  

  delete sceneNode;

  albaDEL(material);
  albaDEL(volumeInput);
  vtkDEL(importer);
}

//----------------------------------------------------------------------------
void albaPipeVolumeArbSliceTest::TestPipeExecution_Arbitrary()
//----------------------------------------------------------------------------
{
	////// Create VME (import vtkData) ////////////////////
	vtkStructuredPointsReader *importer;
	vtkNEW(importer);
	albaString filename1 = ALBA_DATA_ROOT;
	filename1 << "/Test_PipeVolumeSlice/VolumeSP.vtk";
	importer->SetFileName(filename1.GetCStr());
	importer->Update();

	albaVMEVolumeGray *volumeInput;
	albaNEW(volumeInput);
	volumeInput->SetData((vtkImageData*)importer->GetOutput(), 0.0);
	volumeInput->GetOutput()->Update();
	volumeInput->Update();

	mmaVolumeMaterial *material;
	albaNEW(material);

	albaVMEOutputVolume::SafeDownCast(volumeInput->GetOutput())->SetMaterial(material);

	//Assembly will be create when instancing albaSceneNode
	albaSceneNode *sceneNode;
	sceneNode = new albaSceneNode(NULL, NULL, volumeInput, NULL);

	double zValue[3] = { 4.0,4.0,0.0 };

	int direction = albaPipeVolumeArbSlice::SLICE_ARB;

	/////////// Pipe Instance and Creation ///////////
	albaPipeVolumeArbSlice *pipeSlice = new albaPipeVolumeArbSlice;
	pipeSlice->InitializeSliceParameters(direction, zValue, true);
	pipeSlice->Create(sceneNode);

	////////// ACTORS List ///////////////
	vtkPropCollection *actorList = vtkPropCollection::New();
	pipeSlice->GetAssemblyFront()->GetActors(actorList);

	actorList->InitTraversal();
	vtkProp *actor = actorList->GetNextProp();
	while (actor)
	{
		m_Renderer->AddActor(actor);
		actor = actorList->GetNextProp();
	}
	double x, y, z, vx, vy, vz;

	x = 1; y = 0; z = 0; vx = 0; vy = 0; vz = 1;

	m_Renderer->GetActiveCamera()->ParallelProjectionOn();
	m_Renderer->GetActiveCamera()->SetFocalPoint(0, 0, 0);
	m_Renderer->GetActiveCamera()->SetPosition(x * 100, y * 100, z * 100);
	m_Renderer->GetActiveCamera()->SetViewUp(vx, vy, vz);
	m_Renderer->GetActiveCamera()->SetClippingRange(0.1, 1000);

	double normal[3] = { 1, -1, 1 };
	pipeSlice->SetSlice(zValue, normal);
	
	m_Renderer->ResetCamera();

	char *strings = "Slice";

	printf("\n Visualization: %s \n", strings);

	m_Renderer->ResetCamera();
	m_RenderWindow->Render();
	COMPARE_IMAGES("TestPipeExecution_Arbitrary", ID_TEST_PIPEEXECUTION_TICKS + 1);

	m_Renderer->RemoveAllViewProps();
	vtkDEL(actorList);
	sceneNode->DeletePipe();


	delete sceneNode;

	albaDEL(material);
	albaDEL(volumeInput);
	vtkDEL(importer);
}
//----------------------------------------------------------------------------
void albaPipeVolumeArbSliceTest::CreateBinaryBoxImage(vtkImageData *image)
//----------------------------------------------------------------------------
{
	//Binary volume with a large spacing: a box of ones (asymmetric, to detect flips) in a background of zeros
	int dims[3] = { 6, 6, 6 };
	image->SetDimensions(dims);
	image->SetSpacing(10, 10, 10);
	image->SetOrigin(0, 0, 0);

	vtkALBASmartPointer<vtkShortArray> scalars;
	scalars->SetName("scalars");
	scalars->SetNumberOfTuples(dims[0] * dims[1] * dims[2]);
	for (int k = 0; k < dims[2]; k++)
		for (int j = 0; j < dims[1]; j++)
			for (int i = 0; i < dims[0]; i++)
				scalars->SetValue(i + dims[0] * (j + dims[1] * k), (i >= 1 && i <= 3 && j >= 1 && j <= 2 && k >= 1 && k <= 4) ? 1 : 0);
	image->GetPointData()->SetScalars(scalars);
}
//----------------------------------------------------------------------------
void albaPipeVolumeArbSliceTest::TestSliceBoundaryPosition()
//----------------------------------------------------------------------------
{
	vtkALBASmartPointer<vtkImageData> image;
	CreateBinaryBoxImage(image);

	albaSmartPointer<albaVMEVolumeGray> volume;
	volume->SetData(image, 0.0);
	volume->GetOutput()->Update();
	volume->Update();

	albaSmartPointer<mmaVolumeMaterial> material;
	albaVMEOutputVolume::SafeDownCast(volume->GetOutput())->SetMaterial(material);

	//Reference boundary: the 0.5 isosurface, where the trilinear interpolation of the binary volume crosses 0.5
	vtkALBASmartPointer<vtkContourFilter> contour;
	contour->SetInputData(image);
	contour->SetValue(0, 0.5);
	contour->Update();

	albaSmartPointer<albaVMESurface> surface;
	surface->SetData(contour->GetOutput(), 0.0);
	surface->GetMaterial(); //creates the material used by the slice pipe
	surface->GetOutput()->Update();
	surface->Update();

	//slices: axis aligned at positions between the voxels, and an oblique one
	double origins[4][3] = { { 25, 25, 22 }, { 22, 25, 25 }, { 25, 13, 25 }, { 25, 20, 25 } };
	float xVects[4][3] = { { 1, 0, 0 }, { 0, 1, 0 }, { 1, 0, 0 }, { 1, -1, 0 } };
	float yVects[4][3] = { { 0, 1, 0 }, { 0, 0, 1 }, { 0, 0, 1 }, { 1, 1, -2 } };

	for (int gpu = 1; gpu >= 0; gpu--)
	{
		for (int s = 0; s < 4; s++)
		{
			albaSceneNode *volumeNode = new albaSceneNode(NULL, NULL, volume, NULL);
			albaPipeVolumeArbSlice *volumePipe = new albaPipeVolumeArbSlice;
			volumePipe->SetEnableGPU(gpu);
			volumePipe->InitializeSliceParameters(origins[s], xVects[s], yVects[s], false, false, false);
			volumePipe->Create(volumeNode);
			volumePipe->SetLutRange(0.49, 0.51);

			albaSceneNode *surfaceNode = new albaSceneNode(NULL, NULL, surface, m_Renderer);
			albaPipeSurfaceSlice *surfacePipe = new albaPipeSurfaceSlice;
			surfacePipe->Create(surfaceNode);

			float normal[3];
			vtkMath::Cross(xVects[s], yVects[s], normal);
			vtkMath::Normalize(normal);
			double surfaceNormal[3] = { normal[0], normal[1], normal[2] };
			surfacePipe->SetSlice(origins[s], surfaceNormal);
			surfacePipe->SetThickness(2);

			vtkPropCollection *actorList = vtkPropCollection::New();
			volumePipe->GetAssemblyFront()->GetActors(actorList);
			actorList->InitTraversal();
			for (vtkProp *actor = actorList->GetNextProp(); actor; actor = actorList->GetNextProp())
				m_Renderer->AddActor(actor);

			actorList->RemoveAllItems();
			surfacePipe->GetAssemblyFront()->GetActors(actorList);
			actorList->InitTraversal();
			for (vtkProp *actor = actorList->GetNextProp(); actor; actor = actorList->GetNextProp())
			{
				vtkActor *surfaceActor = vtkActor::SafeDownCast(actor);
				if (surfaceActor)
					surfaceActor->GetProperty()->SetColor(1, 0, 0);
				m_Renderer->AddActor(actor);
			}

			//look at the slice from the normal side, with the slice y axis up
			float yVect[3] = { yVects[s][0], yVects[s][1], yVects[s][2] };
			vtkMath::Normalize(yVect);
			vtkCamera *camera = m_Renderer->GetActiveCamera();
			camera->ParallelProjectionOn();
			camera->SetFocalPoint(origins[s]);
			camera->SetPosition(origins[s][0] + normal[0] * 200, origins[s][1] + normal[1] * 200, origins[s][2] + normal[2] * 200);
			camera->SetViewUp(yVect[0], yVect[1], yVect[2]);
			m_Renderer->ResetCamera();
			m_RenderWindow->Render();

			COMPARE_IMAGES("TestSliceBoundaryPosition", gpu * 10 + s);

			m_Renderer->RemoveAllViewProps();
			vtkDEL(actorList);
			delete volumeNode;
			delete surfaceNode;
		}
	}
}
//----------------------------------------------------------------------------
void albaPipeVolumeArbSliceTest::TestSliceOrthoComparison()
//----------------------------------------------------------------------------
{
	vtkALBASmartPointer<vtkImageData> image;
	CreateBinaryBoxImage(image);

	albaSmartPointer<albaVMEVolumeGray> volume;
	volume->SetData(image, 0.0);
	volume->GetOutput()->Update();
	volume->Update();

	albaSmartPointer<mmaVolumeMaterial> material;
	albaVMEOutputVolume::SafeDownCast(volume->GetOutput())->SetMaterial(material);

	//axial slice on a voxel layer: the ortho pipe shows the voxel values without interpolation between layers
	double origin[3] = { 25, 25, 20 };
	float xVect[3] = { 1, 0, 0 };
	float yVect[3] = { 0, 1, 0 };

	m_Renderer->SetBackground(0.1, 0.2, 0.4);

	//image 0: ortho pipe, image 1: arbitrary pipe on GPU, image 2: arbitrary pipe on CPU
	for (int img = 0; img < 3; img++)
	{
		albaSceneNode *volumeNode = new albaSceneNode(NULL, NULL, volume, NULL);
		albaPipe *pipe;
		if (img == 0)
		{
			albaPipeVolumeOrthoSlice *orthoPipe = new albaPipeVolumeOrthoSlice;
			orthoPipe->InitializeSliceParameters(albaPipeVolumeOrthoSlice::SLICE_Z, origin, false, false, false);
			orthoPipe->Create(volumeNode);
			orthoPipe->SetLutRange(0.49, 0.51);
			pipe = orthoPipe;
		}
		else
		{
			albaPipeVolumeArbSlice *arbPipe = new albaPipeVolumeArbSlice;
			arbPipe->SetEnableGPU(img == 1);
			arbPipe->InitializeSliceParameters(origin, xVect, yVect, false, false, false);
			arbPipe->Create(volumeNode);
			arbPipe->SetLutRange(0.49, 0.51);
			pipe = arbPipe;
		}

		vtkPropCollection *actorList = vtkPropCollection::New();
		pipe->GetAssemblyFront()->GetActors(actorList);
		actorList->InitTraversal();
		for (vtkProp *actor = actorList->GetNextProp(); actor; actor = actorList->GetNextProp())
			m_Renderer->AddActor(actor);

		//same fixed camera for the three images, so that they can be compared pixel by pixel
		vtkCamera *camera = m_Renderer->GetActiveCamera();
		camera->ParallelProjectionOn();
		camera->SetFocalPoint(origin);
		camera->SetPosition(origin[0], origin[1], origin[2] + 200);
		camera->SetViewUp(0, 1, 0);
		camera->SetParallelScale(30);
		m_Renderer->ResetCameraClippingRange();
		m_RenderWindow->Render();

		COMPARE_IMAGES("TestSliceOrthoComparison", img);

		m_Renderer->RemoveAllViewProps();
		vtkDEL(actorList);
		delete volumeNode;
	}
}
//----------------------------------------------------------------------------
void albaPipeVolumeArbSliceTest::TestSliceBorderVoxel()
//----------------------------------------------------------------------------
{
	//Binary volume 6x6x6, spacing 10, with ones on border voxels: a block on the x min, y min corner through all the z layers, and a column on the x max face
	int dims[3] = { 6, 6, 6 };
	vtkALBASmartPointer<vtkImageData> image;
	image->SetDimensions(dims);
	image->SetSpacing(10, 10, 10);
	image->SetOrigin(0, 0, 0);

	vtkALBASmartPointer<vtkShortArray> scalars;
	scalars->SetName("scalars");
	scalars->SetNumberOfTuples(dims[0] * dims[1] * dims[2]);
	for (int k = 0; k < dims[2]; k++)
		for (int j = 0; j < dims[1]; j++)
			for (int i = 0; i < dims[0]; i++)
				scalars->SetValue(i + dims[0] * (j + dims[1] * k), ((i <= 2 && j <= 1) || (i == 5 && j == 4)) ? 1 : 0);
	image->GetPointData()->SetScalars(scalars);

	albaSmartPointer<albaVMEVolumeGray> volume;
	volume->SetData(image, 0.0);
	volume->GetOutput()->Update();
	volume->Update();

	albaSmartPointer<mmaVolumeMaterial> material;
	albaVMEOutputVolume::SafeDownCast(volume->GetOutput())->SetMaterial(material);

	//Reference boundary: the 0.5 isosurface of the volume padded with a layer of zeros,
	//so that on the border it closes half a spacing outside the voxel centres, where the border voxels end
	vtkALBASmartPointer<vtkImageConstantPad> pad;
	pad->SetInputData(image);
	pad->SetOutputWholeExtent(-1, dims[0], -1, dims[1], -1, dims[2]);
	pad->SetConstant(0);

	vtkALBASmartPointer<vtkContourFilter> contour;
	contour->SetInputConnection(pad->GetOutputPort());
	contour->SetValue(0, 0.5);
	contour->Update();

	albaSmartPointer<albaVMESurface> surface;
	surface->SetData(contour->GetOutput(), 0.0);
	surface->GetMaterial(); //creates the material used by the slice pipe
	surface->GetOutput()->Update();
	surface->Update();

	//image 0: axial ortho, 1: axial arbitrary on GPU, 2: axial arbitrary on CPU, 3: oblique arbitrary on GPU, 4: oblique arbitrary on CPU
	double origins[2][3] = { { 25, 25, 20 }, { 25, 25, 25 } };
	float xVects[2][3] = { { 1, 0, 0 }, { 1, -1, 0 } };
	float yVects[2][3] = { { 0, 1, 0 }, { 1, 1, -2 } };

	m_Renderer->SetBackground(0.1, 0.2, 0.4);

	for (int img = 0; img < 5; img++)
	{
		int s = (img < 3) ? 0 : 1;

		albaSceneNode *volumeNode = new albaSceneNode(NULL, NULL, volume, NULL);
		albaPipe *pipe;
		if (img == 0)
		{
			albaPipeVolumeOrthoSlice *orthoPipe = new albaPipeVolumeOrthoSlice;
			orthoPipe->InitializeSliceParameters(albaPipeVolumeOrthoSlice::SLICE_Z, origins[s], false, false, false);
			orthoPipe->Create(volumeNode);
			orthoPipe->SetLutRange(0.49, 0.51);
			pipe = orthoPipe;
		}
		else
		{
			albaPipeVolumeArbSlice *arbPipe = new albaPipeVolumeArbSlice;
			arbPipe->SetEnableGPU(img == 1 || img == 3);
			arbPipe->InitializeSliceParameters(origins[s], xVects[s], yVects[s], false, false, false);
			arbPipe->Create(volumeNode);
			arbPipe->SetLutRange(0.49, 0.51);
			pipe = arbPipe;
		}

		albaSceneNode *surfaceNode = new albaSceneNode(NULL, NULL, surface, m_Renderer);
		albaPipeSurfaceSlice *surfacePipe = new albaPipeSurfaceSlice;
		surfacePipe->Create(surfaceNode);

		float normal[3];
		vtkMath::Cross(xVects[s], yVects[s], normal);
		vtkMath::Normalize(normal);
		double surfaceNormal[3] = { normal[0], normal[1], normal[2] };
		surfacePipe->SetSlice(origins[s], surfaceNormal);
		surfacePipe->SetThickness(2);

		vtkPropCollection *actorList = vtkPropCollection::New();
		pipe->GetAssemblyFront()->GetActors(actorList);
		actorList->InitTraversal();
		for (vtkProp *actor = actorList->GetNextProp(); actor; actor = actorList->GetNextProp())
			m_Renderer->AddActor(actor);

		actorList->RemoveAllItems();
		surfacePipe->GetAssemblyFront()->GetActors(actorList);
		actorList->InitTraversal();
		for (vtkProp *actor = actorList->GetNextProp(); actor; actor = actorList->GetNextProp())
		{
			vtkActor *surfaceActor = vtkActor::SafeDownCast(actor);
			if (surfaceActor)
				surfaceActor->GetProperty()->SetColor(1, 0, 0);
			m_Renderer->AddActor(actor);
		}

		//fixed camera, from the normal side with the slice y axis up, so that the images can be compared pixel by pixel
		float yVect[3] = { yVects[s][0], yVects[s][1], yVects[s][2] };
		vtkMath::Normalize(yVect);
		vtkCamera *camera = m_Renderer->GetActiveCamera();
		camera->ParallelProjectionOn();
		camera->SetFocalPoint(origins[s]);
		camera->SetPosition(origins[s][0] + normal[0] * 200, origins[s][1] + normal[1] * 200, origins[s][2] + normal[2] * 200);
		camera->SetViewUp(yVect[0], yVect[1], yVect[2]);
		camera->SetParallelScale(s == 0 ? 35 : 50);
		m_Renderer->ResetCameraClippingRange();
		m_RenderWindow->Render();

		COMPARE_IMAGES("TestSliceBorderVoxel", img);

		m_Renderer->RemoveAllViewProps();
		vtkDEL(actorList);
		delete volumeNode;
		delete surfaceNode;
	}
}
