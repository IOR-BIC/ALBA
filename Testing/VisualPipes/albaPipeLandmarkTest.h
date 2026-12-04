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

#ifndef __CPP_UNIT_albaPipeLandmarkTest_H__
#define __CPP_UNIT_albaPipeLandmarkTest_H__

#include "albaTest.h"

/** Test for albaPipeLandmark */
class albaPipeLandmarkTest : public albaTest
{

public:
  // Executed before each test
  void BeforeTest();

  // Executed after each test
  void AfterTest();

  CPPUNIT_TEST_SUITE( albaPipeLandmarkTest );
  CPPUNIT_TEST( DynamicAllocationTest );
  CPPUNIT_TEST( TestSelectionCorners );
  CPPUNIT_TEST( TestCloudRadius );
  CPPUNIT_TEST_SUITE_END();

protected:
  void DynamicAllocationTest();
  /** The pipe draws only the selection corners, visible only when the landmark is selected */
  void TestSelectionCorners();
  /** The corners follow the radius of the cloud when the landmark is selected again */
  void TestCloudRadius();
};

#endif
