/*=========================================================================

 Program: ALBA (Agile Library for Biomedical Applications)
 Module: vtkALBAExtrudeToCircleTest
 Authors: Nigel McFarlane
 
 Copyright (c) BIC
 All rights reserved. See Copyright.txt or


 This software is distributed WITHOUT ANY WARRANTY; without even
 the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR
 PURPOSE.  See the above copyright notice for more information.

=========================================================================*/


//----------------------------------------------------------------------------
// NOTE: Every CPP file in the ALBA must include "albaDefines.h" as first.
// This force to include Window,wxWidgets and VTK exactly in this order.
// Failing in doing this will result in a run-time error saying:
// "Failure#0: The value of ESP was not properly saved across a function call"
//----------------------------------------------------------------------------
#include "albaDefines.h" 

#include <cppunit/config/SourcePrefix.h>

#include "vtkPolyData.h"
#include "vtkCylinderSource.h"
#include "vtkFeatureEdges.h"
#include "vtkPolyDataConnectivityFilter.h"
#include "vtkCleanPolyData.h"
#include "vtkALBAExtrudeToCircle.h"
#include "vtkALBAExtrudeToCircleTest.h"

#include "albaConfigure.h"


void vtkALBAExtrudeToCircleTest::BeforeTest()
{
  m_testData = NULL ;
  m_extrusion = NULL ;
}

void vtkALBAExtrudeToCircleTest::AfterTest()
{
  vtkDEL(m_testData);
	vtkDEL(m_extrusion);
}


void vtkALBAExtrudeToCircleTest::TestFixture()
{
}


//------------------------------------------------------------------------------
// Create test data
void vtkALBAExtrudeToCircleTest::CreateTestData() 
//------------------------------------------------------------------------------
{
  // create a cylinder with open ends
  vtkCylinderSource *cyl = vtkCylinderSource::New() ;
  cyl->SetResolution(10) ;
  cyl->SetHeight(10) ;
  cyl->SetRadius(1.0) ;
  cyl->SetCapping(0) ;

  cyl->Update() ;
  m_testData = vtkPolyData::New() ;
  m_testData->DeepCopy(cyl->GetOutput()) ;


  // mess up the shape of the cylinder.
  int i ;
  double xa[3], xb[3] ;

  double xinc[10] = {0.303844709,0.342944797,0.325211305,-0.081062732,-0.37609408,-0.513841563,-0.190581172,-0.394675426,0.127765989,0.456488174} ;
  double zinc[10] = {-0.119779481,0.12174925,0.355289816,0.463100679,0.458244457,-0.240880002,-0.119889833,-0.347051271,-0.23729248,-0.333491135} ;

  // change the shape of the ends, keeping points in same plane
  for (i = 0 ;  i < 10 ;  i++){
    m_testData->GetPoint(2*i, xa) ;
    m_testData->GetPoints()->SetPoint(2*i, xa[0]+xinc[i], xa[1], xa[2]+zinc[i]) ;
    m_testData->GetPoint(2*i+1, xb) ;
    m_testData->GetPoints()->SetPoint(2*i+1, xb[0]+xinc[i], xb[1], xb[2]+zinc[i]) ;
  }

  // shear the cylinder
  for (i = 0 ;  i < 10 ;  i++){
    m_testData->GetPoint(2*i, xa) ;
    m_testData->GetPoints()->SetPoint(2*i, xa[0], xa[1]+0.2*xa[0], xa[2]) ;
    m_testData->GetPoint(2*i+1, xb) ;
    m_testData->GetPoints()->SetPoint(2*i+1, xb[0], xb[1]+0.2*xb[0], xb[2]) ;
  }

  cyl->Delete() ;
}



//------------------------------------------------------------------------------
// Test extrusion filter
void vtkALBAExtrudeToCircleTest::TestExtrusion() 
//------------------------------------------------------------------------------
{
  //----------------------------------------------------------------------------
  // Create the test polydata
  //----------------------------------------------------------------------------
  CreateTestData() ;


  //----------------------------------------------------------------------------
  // Find and select holes in input polydata
  //----------------------------------------------------------------------------

  // This filter extracts the edge features of the mesh
  vtkFeatureEdges *fEdges1 = vtkFeatureEdges::New() ;
  fEdges1->BoundaryEdgesOn() ;
  fEdges1->FeatureEdgesOff() ;
  fEdges1->NonManifoldEdgesOff() ;
  fEdges1->ManifoldEdgesOff() ;
  fEdges1->SetInputData(m_testData) ;

  // This filter extracts connected regions of the polydata.
  // Note: it does this by changing the cells, but it does not delete the points !!
  vtkPolyDataConnectivityFilter *PDCF = vtkPolyDataConnectivityFilter::New() ;
  PDCF->SetInputConnection(fEdges1->GetOutputPort()) ;
  PDCF->SetExtractionModeToSpecifiedRegions() ; // sets mode to extract only requested regions
  PDCF->InitializeSpecifiedRegionList() ;
  PDCF->AddSpecifiedRegion(0) ;                 // request this region to be extracted

  // Clean the unused points from the polydata
  vtkCleanPolyData *CPD = vtkCleanPolyData::New() ;
  CPD->SetInputConnection(PDCF->GetOutputPort()) ;



  //----------------------------------------------------------------------------
  // Extrusion Pipeline
  //----------------------------------------------------------------------------

  vtkALBAExtrudeToCircle *ETC = vtkALBAExtrudeToCircle::New() ;
  ETC->SetInputConnection(CPD->GetOutputPort()) ;
  double direc[3] = {0.0, -1.0, 0.0} ;
  ETC->SetDirection(direc) ;
  ETC->Update() ;
  m_extrusion = vtkPolyData::New() ;
  m_extrusion->DeepCopy(ETC->GetOutput()) ;


  // delete vtk objects
  fEdges1->Delete() ;
  PDCF->Delete() ;
  CPD->Delete() ;
  ETC->Delete() ;
}
