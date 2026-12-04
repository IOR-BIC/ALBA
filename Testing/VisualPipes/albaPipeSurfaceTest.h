/*=========================================================================

 Program: ALBA (Agile Library for Biomedical Applications)
 Module: albaPipeSurfaceTest
 Authors: Matteo Giacomoni
 
 Copyright (c) BIC
 All rights reserved. See Copyright.txt or


 This software is distributed WITHOUT ANY WARRANTY; without even
 the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR
 PURPOSE.  See the above copyright notice for more information.

=========================================================================*/

#ifndef __CPP_UNIT_albaPipeSurfaceTest_H__
#define __CPP_UNIT_albaPipeSurfaceTest_H__

#include "albaTest.h"

class vtkPolyData;
class vtkRenderWindowInteractor;
class vtkProp;
class vtkPropCollection;

class albaPipeSurfaceTest : public albaTest
{
  public: 
  // Executed before each test
  void BeforeTest();

  // Executed after each test
  void AfterTest();

	CPPUNIT_TEST_SUITE( albaPipeSurfaceTest );
  CPPUNIT_TEST(TestFixture); // just to test that the fixture has no leaks
	CPPUNIT_TEST(TestPipeExecution);
	CPPUNIT_TEST(TestPipeDensityMap);
	CPPUNIT_TEST(TestCloudSpheres);
	CPPUNIT_TEST(TestCloudSelection);
	CPPUNIT_TEST(TestCloudHiddenLandmark);
	CPPUNIT_TEST(TestCloudPickable);
	CPPUNIT_TEST(TestCloudRadius);
	CPPUNIT_TEST_SUITE_END();

protected:
  void TestFixture();
	void TestPipeExecution();
	void TestPipeDensityMap();
	/** A landmark cloud is drawn as a surface: its output gives a sphere for each shown landmark */
	void TestCloudSpheres();
	void TestCloudSelection();
	void TestCloudHiddenLandmark();
	/** The actor follows the pickable flag of the VME, in every pipe that draws it */
	void TestCloudPickable();
	/** The spheres of an existing pipe follow the radius and the resolution of the cloud */
	void TestCloudRadius();

  /** Select The Actor that will be controlled*/
  vtkProp *SelectActorToControl(vtkPropCollection* propList, int index);
};

#endif
