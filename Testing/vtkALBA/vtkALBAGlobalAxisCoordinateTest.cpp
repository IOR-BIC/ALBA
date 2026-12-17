/*=========================================================================

 Program: ALBA (Agile Library for Biomedical Applications)
 Module: vtkALBAGlobalAxisCoordinateTest
 Authors: Daniele Giunchi
 
 Copyright (c) BIC
 All rights reserved. See Copyright.txt or


 This software is distributed WITHOUT ANY WARRANTY; without even
 the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR
 PURPOSE.  See the above copyright notice for more information.

=========================================================================*/
#include "albaDefines.h"

#include <cppunit/config/SourcePrefix.h>

#include "vtkALBAGlobalAxisCoordinateTest.h"
#include "vtkALBAGlobalAxisCoordinate.h"

#include "vtkALBASmartPointer.h"

#include "vtkCamera.h"
#include "vtkRenderer.h"
#include "vtkRenderWindow.h"


void vtkALBAGlobalAxisCoordinateTest::TestFixture()
{

}

void vtkALBAGlobalAxisCoordinateTest::TestDynamicAllocation()
{
  vtkALBAGlobalAxisCoordinate *coord = NULL;
  coord = vtkALBAGlobalAxisCoordinate::New();

  coord->Delete();
  coord = NULL;
}
/*void vtkALBAGlobalAxisCoordinateTest::TestStaticAllocation()
{
  vtkALBAGlobalAxisCoordinate coord;
}*/
void vtkALBAGlobalAxisCoordinateTest::TestGetComputedUserDefinedValue()
{
  vtkALBASmartPointer<vtkALBAGlobalAxisCoordinate> coord;

  vtkALBASmartPointer<vtkCamera> camera;

  double w[4] = {2.,7.,5.,1.};
  coord->SetValue(w[0],w[1],w[2]);

  double *value;

  InitializeRenderWindow();
  m_Renderer->SetActiveCamera (camera);
  m_RenderWindow->SetSize (40, 40);
  value = coord->GetComputedUserDefinedValue(m_Renderer);

  //this computation is equal to a world to display transformation using a render window of h = 40 w = 40
  //and with a reset camera with |0.5| as bounds in every direction
  //control code
  double b = 0.5;
  m_Renderer->ResetCamera(-b,b,-b,b,-b,b);

  double control[3];
  m_Renderer->SetWorldPoint(w);
  m_Renderer->WorldToDisplay();
  m_Renderer->GetDisplayPoint(control);

  bool result = false;
  result = ((value[0] == control[0]) &&
           (value[1] == control[1]) &&
           (value[2] == control[2]));
  
  CPPUNIT_ASSERT(result);
}