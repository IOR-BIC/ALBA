/*=========================================================================

 Program: ALBA (Agile Library for Biomedical Applications)
 Module: albaTransformTest
 Authors: Stefano Perticoni
 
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
#include "albaTransformTest.h"

#include "albaMatrix.h"
#include "albaTransform.h"
#include "albaTransformFrame.h"
#include "albaSmartPointer.h"
#include "vtkALBASmartPointer.h"

#include "vtkMath.h"
#include "vtkTransform.h"
#include "vtkSmartPointer.h"

#include <iostream>

//----------------------------------------------------------------------------
void albaTransformTest::TestFixture()
//----------------------------------------------------------------------------
{
}

//----------------------------------------------------------------------------
void albaTransformTest::TestTranslateRotateScale()
//----------------------------------------------------------------------------
{
  albaTransform transform ;
  albaMatrix M;

  vtkTransform *vtk_transform=vtkTransform::New();

  double translation[3] = {vtkMath::Random(0.0, 10.0), 
    vtkMath::Random(0.0, 10.0), 
    vtkMath::Random(0.0, 10.0) };

  double angle[3] = {vtkMath::Random(0.0, 90.0), 
    vtkMath::Random(0.0, 90.0), 
    vtkMath::Random(0.0, 90.0) };

  double scale[3]	= {vtkMath::Random(0.0, 10),
    vtkMath::Random(0.0, 10),
    vtkMath::Random(0.0, 10)};

  transform.Translate(translation,PRE_MULTIPLY);
  transform.RotateX(angle[0],PRE_MULTIPLY);
  transform.RotateY(angle[1],PRE_MULTIPLY);
  transform.RotateZ(angle[2],PRE_MULTIPLY);
  transform.Scale(scale[0],scale[1],scale[2],PRE_MULTIPLY);

  M=transform.GetMatrix();

  // test using a VTK trasnform for comparison
  vtk_transform->Translate(translation);
  vtk_transform->RotateX(angle[0]);
  vtk_transform->RotateY(angle[1]);
  vtk_transform->RotateZ(angle[2]);
  vtk_transform->Scale(scale);

  CPPUNIT_ASSERT(transform.GetMatrix()==vtk_transform->GetMatrix());

  vtk_transform->Delete();

}

//----------------------------------------------------------------------------
void albaTransformTest::TestPolarDecomposition()
//----------------------------------------------------------------------------
{
  albaMatrix M;
  albaMatrix Q;
  albaMatrix S;
  albaMatrix QxS;
  albaMatrix invM; 
  albaMatrix invMxQxS;
  
  vtkTransform *vtk_transform=vtkTransform::New();

  double translation[3] = {vtkMath::Random(0.0, 10.0), 
    vtkMath::Random(0.0, 10.0), 
    vtkMath::Random(0.0, 10.0) };

  double angle[3] = {vtkMath::Random(0.0, 90.0), 
    vtkMath::Random(0.0, 90.0), 
    vtkMath::Random(0.0, 90.0) };

  double scale[3]	= {vtkMath::Random(0.0, 10),
    vtkMath::Random(0.0, 10),
    vtkMath::Random(0.0, 10)};

  // creating a simple transform
  vtk_transform->Translate(translation);
  vtk_transform->RotateX(angle[0]);
  vtk_transform->RotateY(angle[1]);
  vtk_transform->RotateZ(angle[2]);
  vtk_transform->Scale(scale);

  M = vtk_transform->GetMatrix();


  double T[3];

  std::cerr << "Creating mflTransform instance..." << std::endl;

  albaTransform mfl_t;

  std::cerr << "done!" << std::endl << std::endl;

  std::cerr << "Applying polar decomposition to random matrix:" << std::endl;
  std::cerr << "M = Q*S; the translation column T is extracted."<< std::endl;



  mfl_t.PolarDecomp(M, Q, S, T);

  std::cerr << "done!" << std::endl << std::endl;

  std::cerr << "############# M ###########" << std::endl;
  M.Print(std::cerr);
  std::cerr << "############# Q ###########" << std::endl;
  Q.Print(std::cerr);
  std::cerr << "############# S ###########" << std::endl;
  S.Print(std::cerr);
  std::cerr << "############# T ###########" << std::endl;
  std::cerr << T[0] << " " << T[1] << " " << T[2] << std::endl;



  albaMatrix::Multiply4x4(Q, S, QxS);

  std::cerr << "############# QxS ###########" << std::endl;

  QxS.Print(std::cerr);

  for (int i = 0; i < 3; i++)
  {
    M.SetElement(i, 3, 0);
  }

  albaMatrix::Invert(M, invM);
  albaMatrix::Multiply4x4(invM, QxS, invMxQxS);

  std::cerr << " ############# invMxQxS ########### " << std::endl;
  std::cerr << " ######(should be identity)######## " << std::endl;

  invMxQxS.Print(std::cerr);
  albaMatrix identity;
  double *mat1=*(identity.GetElements());
  double *mat2=*(invMxQxS.GetElements());
  for (int idx=0;idx<16;idx++)
  {  
    double diff = fabs(mat1[idx]-mat2[idx]);
    CPPUNIT_ASSERT(diff<.000000001);
  }

  albaSmartPointer<albaTransform> pose1;
  pose1->SetPosition(10,10,10);


  albaSmartPointer<albaTransform> pose_parent;
  pose_parent->SetPosition(-10,-10,-10);

  albaSmartPointer<albaTransform> pose2;
  pose2->SetPosition(20,20,20);
  
  albaTransformFrame change_frame;
  change_frame.SetTargetFrame(pose_parent);
  change_frame.SetInput(pose1);

  CPPUNIT_ASSERT(change_frame.GetMatrix()==pose2->GetMatrix());

  // cleanup
  vtk_transform->Delete();
}
