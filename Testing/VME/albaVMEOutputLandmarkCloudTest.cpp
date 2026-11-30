/*=========================================================================

 Program: ALBA (Agile Library for Biomedical Applications)
 Module: albaVMEOutputLandmarkCloudTest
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
#include "albaVMEOutputLandmarkCloudTest.h"

#include "albaVMEOutputLandmarkCloud.h"
#include "albaVMELandmarkCloud.h"
#include "albaVMELandmark.h"
#include "mmaMaterial.h"

#include "vtkDataSet.h"
#include "vtkPolyData.h"
#include "vtkPointData.h"
#include "vtkDataArray.h"

#define TEST_RESULT CPPUNIT_ASSERT(m_Result)
#define TOLERANCE 1.0e-3

//----------------------------------------------------------------------------
void albaVMEOutputLandmarkCloudTest::TestFixture()
//----------------------------------------------------------------------------
{
}
//----------------------------------------------------------------------------
void albaVMEOutputLandmarkCloudTest::TestStaticAllocation()
//----------------------------------------------------------------------------
{
  albaVMEOutputLandmarkCloud outputLandmarkCloud;
}
//----------------------------------------------------------------------------
void albaVMEOutputLandmarkCloudTest::TestDynamicAllocation()
//----------------------------------------------------------------------------
{
  albaVMEOutputLandmarkCloud *outputLandmarkCloud = new albaVMEOutputLandmarkCloud();
  cppDEL(outputLandmarkCloud);
}
//----------------------------------------------------------------------------
void albaVMEOutputLandmarkCloudTest::TestGetVTKData()
//----------------------------------------------------------------------------
{
  albaSmartPointer<albaVMELandmarkCloud> lcloud;
  lcloud->TestModeOn();
  lcloud->AppendLandmark(0.0,0.0,0.0,"first");
  lcloud->AppendLandmark(1.0,0.0,0.0,"second");
  lcloud->AppendLandmark(0.0,1.0,0.0,"third");
  lcloud->AppendLandmark(0.0,0.0,1.0,"fourth");

  albaVMEOutputLandmarkCloud *outputLandmarkCloud = NULL;
  outputLandmarkCloud = (albaVMEOutputLandmarkCloud*)lcloud->GetOutput();
  m_Result = outputLandmarkCloud->GetVTKData() == lcloud->GetOutput()->GetVTKData();

  TEST_RESULT;

  m_Result = 4 == lcloud->GetOutput()->GetVTKData()->GetNumberOfPoints();

  TEST_RESULT;

  outputLandmarkCloud = (albaVMEOutputLandmarkCloud*)lcloud->GetOutput();
  m_Result = lcloud->GetOutput()->GetVTKData() != NULL;

  TEST_RESULT;
}
//----------------------------------------------------------------------------
void albaVMEOutputLandmarkCloudTest::TestGetNumberOfLandmarksSTR()
//----------------------------------------------------------------------------
{
  albaSmartPointer<albaVMELandmarkCloud> lcloud;
  lcloud->TestModeOn();
  lcloud->AppendLandmark(0.0,0.0,0.0,"first");
  lcloud->AppendLandmark(1.0,0.0,0.0,"second");
  lcloud->AppendLandmark(0.0,1.0,0.0,"third");
  lcloud->AppendLandmark(0.0,0.0,1.0,"fourth");

  albaVMEOutputLandmarkCloud *outputLandmarkCloud = NULL;
  outputLandmarkCloud = (albaVMEOutputLandmarkCloud*)lcloud->GetOutput();

  outputLandmarkCloud->Update();

  m_Result = outputLandmarkCloud->GetNumberOfLandmarksSTR() == "4";

  TEST_RESULT;

}
//----------------------------------------------------------------------------
void albaVMEOutputLandmarkCloudTest::TestGetPointSetData()
//----------------------------------------------------------------------------
{
  albaSmartPointer<albaVMELandmarkCloud> cloud;
  cloud->TestModeOn();
  cloud->AppendLandmark(1, 2, 3, "first");
  cloud->AppendLandmark(4, 5, 6, "second");
  cloud->AppendLandmark(7, 8, 9, "third");
  cloud->ShowAllLandmarks();
  cloud->ShowLandmark(cloud->GetLandmark("second"), false);

  albaVMEOutputLandmarkCloud *output = albaVMEOutputLandmarkCloud::SafeDownCast(cloud->GetOutput());
  CPPUNIT_ASSERT(output != NULL);
  output->Update();

  vtkPolyData *data = output->GetPointSetData();
  CPPUNIT_ASSERT(data != NULL);
  CPPUNIT_ASSERT(data == output->GetVTKData());

  // one point for each landmark, a vertex only for the shown ones
  CPPUNIT_ASSERT(data->GetNumberOfPoints() == 3);
  CPPUNIT_ASSERT(data->GetNumberOfVerts() == 2);
  double xyz[3];
  data->GetPoint(2, xyz);
  CPPUNIT_ASSERT(xyz[0] == 7 && xyz[1] == 8 && xyz[2] == 9);

  // the scalar is the visibility
  vtkDataArray *scalars = data->GetPointData()->GetScalars();
  CPPUNIT_ASSERT(scalars != NULL && scalars->GetNumberOfTuples() == 3);
  CPPUNIT_ASSERT(scalars->GetTuple1(0) == 1 && scalars->GetTuple1(1) == 0 && scalars->GetTuple1(2) == 1);
}
//----------------------------------------------------------------------------
void albaVMEOutputLandmarkCloudTest::TestSetGetMaterial()
//----------------------------------------------------------------------------
{
  albaSmartPointer<albaVMELandmarkCloud> cloud;
  cloud->TestModeOn();
  cloud->AppendLandmark(1, 2, 3, "first");
  albaVMEOutputLandmarkCloud *output = albaVMEOutputLandmarkCloud::SafeDownCast(cloud->GetOutput());

  // the material of the VME is shared with the output
  mmaMaterial *material = cloud->GetMaterial();
  CPPUNIT_ASSERT(material != NULL);
  CPPUNIT_ASSERT(output->GetMaterial() == material);

  // a material set in the output replaces the one of the VME
  albaSmartPointer<mmaMaterial> other;
  output->SetMaterial(other.GetPointer());
  CPPUNIT_ASSERT(output->GetMaterial() == other.GetPointer());
  CPPUNIT_ASSERT(cloud->GetMaterial() == material);
  output->SetMaterial(material);
}
//----------------------------------------------------------------------------
void albaVMEOutputLandmarkCloudTest::TestGetCloud()
//----------------------------------------------------------------------------
{
  albaSmartPointer<albaVMELandmarkCloud> cloud;
  cloud->TestModeOn();
  cloud->AppendLandmark(1, 2, 3, "first");
  albaVMELandmark *landmark = cloud->GetLandmark("first");

  // the cloud is the VME itself, or the parent of a landmark
  albaVMEOutputLandmarkCloud *cloudOutput = albaVMEOutputLandmarkCloud::SafeDownCast(cloud->GetOutput());
  CPPUNIT_ASSERT(cloudOutput != NULL && cloudOutput->GetCloud() == cloud.GetPointer());
  albaVMEOutputLandmarkCloud *landmarkOutput = albaVMEOutputLandmarkCloud::SafeDownCast(landmark->GetOutput());
  CPPUNIT_ASSERT(landmarkOutput != NULL && landmarkOutput->GetCloud() == cloud.GetPointer());

  // a landmark without a cloud
  albaSmartPointer<albaVMELandmark> single;
  albaVMEOutputLandmarkCloud *singleOutput = albaVMEOutputLandmarkCloud::SafeDownCast(single->GetOutput());
  CPPUNIT_ASSERT(singleOutput != NULL && singleOutput->GetCloud() == NULL);
}
//----------------------------------------------------------------------------
void albaVMEOutputLandmarkCloudTest::TestLandmarkOutput()
//----------------------------------------------------------------------------
{
  albaSmartPointer<albaVMELandmark> landmark;
  albaSmartPointer<albaVMELandmark> landmark1;
  landmark->SetPoint(5, 10, 15.5);
  landmark1->SetPoint(5, 10, 15.5);

  albaVMEOutputLandmarkCloud *output = albaVMEOutputLandmarkCloud::SafeDownCast(landmark->GetOutput());
  CPPUNIT_ASSERT(output != NULL);
  CPPUNIT_ASSERT(output->GetPointSetData() == landmark->GetOutput()->GetVTKData());

  // the vertices of a landmark are shown as its number of points
  output->Update();
  CPPUNIT_ASSERT(output->GetNumberOfLandmarksSTR() == "0");

  // the material is shared between the landmark and its output
  mmaMaterial *material = landmark->GetMaterial();
  CPPUNIT_ASSERT(output->GetMaterial() == material);

  albaVMEOutputLandmarkCloud *output1 = albaVMEOutputLandmarkCloud::SafeDownCast(landmark1->GetOutput());
  output1->SetMaterial(material);
  CPPUNIT_ASSERT(output1->GetMaterial() == output->GetMaterial());
}
