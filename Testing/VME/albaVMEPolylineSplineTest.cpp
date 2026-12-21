/*=========================================================================

 Program: ALBA (Agile Library for Biomedical Applications)
 Module: albaVMEPolylineSplineTest
 Authors: Daniele Giunchi - Matteo Giacomoni
 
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
#include "albaVMEPolylineSplineTest.h"


#include "vtkALBASmartPointer.h"
#include "albaVMEPolyline.h"
#include "albaVMEPolylineSpline.h"
#include "albaVMEOutputPolyline.h"
#include "vtkPoints.h"
#include "vtkCellArray.h"
#include "vtkPolyData.h"
#include "vtkMath.h"
#include "vtkCellArrayIterator.h"
#include "vtkSmartPointer.h"
#include "vtkPointData.h"
#include "vtkCellData.h"
#include "vtkDoubleArray.h"

#include <iostream>


//----------------------------------------------------------------------------
void albaVMEPolylineSplineTest::TestSetData()
//----------------------------------------------------------------------------
{

  vtkALBASmartPointer<vtkPolyData> in_data;
	vtkALBASmartPointer<vtkPoints> in_points;
	vtkALBASmartPointer<vtkCellArray> in_cells;
  
  double point[3];
  // point 1
  point[0] = 0.0;
  point[1] = 0.0;
  point[2] = 0.0;
  in_points->InsertNextPoint(point);
  
  // point 2
  point[0] = 1.0;
  point[1] = 0.0;
  point[2] = 0.0;
  in_points->InsertNextPoint(point);

  // point 3
  point[0] = 1.0;
  point[1] = 1.0;
  point[2] = 0.0;
  in_points->InsertNextPoint(point);

  // point 4
  point[0] = 1.0;
  point[1] = 1.0;
  point[2] = 1.0;

  //in_points->InsertPoint(5,point);
  /* When Generate an array of points if you use InsertPoint instead of InsertNextPoint
  skipping one or more point from the last inserted, VTK insert these new points for you
  and initialize them with a value*/

  in_points->InsertNextPoint(point);

  
  in_points->Modified();
  
  /*
  Cell order is not important for points order.
  This create a reversal order cellarray. in this test we must prove that the OrderPolyline
  method affects the cellarray, with the reorder of the cells based on the points sequence.
  */
	vtkIdType pointId[2];
	for(int i = in_points->GetNumberOfPoints()-1; i>=0 ;i--)
	{
		if (i < in_points->GetNumberOfPoints()-1)
		{             
			pointId[0] = i+1;
			pointId[1] = i;
			in_cells->InsertNextCell(2 , pointId);  
		}
	}

	in_data->SetPoints(in_points);
	in_data->SetLines(in_cells);
  in_data->Modified();

  vtkCellArray *cellArrayOLD = in_data->GetLines();
  albaVMEPolylineSpline *polylineSpline;
  albaNEW(polylineSpline);

  //order test
  polylineSpline->OrderPolyline(in_data);
  vtkCellArray *cellArray = in_data->GetLines();
  int num;
  vtkSmartPointer<vtkCellArrayIterator> it = vtk::TakeSmartPointer(cellArray->NewIterator());

  for (it->GoToFirstCell(); !it->IsDoneWithTraversal(); it->GoToNextCell())
  {
    vtkIdType npts;
    const vtkIdType* pts = nullptr;

    it->GetCurrentCell(npts, pts);

    if (npts > 0) {
      printf("\t%lld\n", static_cast<long long>(pts[0]));  // stampo il primo punto della cella
    }
  }
  
  // spline test
  // base value 5 (Spline Coefficient) so point must increment from 4 to 20
  //printf("\n%d", in_data->GetNumberOfPoints());
  int data_num_points = in_data->GetNumberOfPoints();
  CPPUNIT_ASSERT(data_num_points == 4);
  polylineSpline->SplinePolyline(in_data);
  int polyline_coefficient = polylineSpline->GetSplineCoefficient();
  int result_points_number = data_num_points * polyline_coefficient;
  CPPUNIT_ASSERT(in_data->GetNumberOfPoints() == result_points_number);
 
	/*We use this emulation of albaVMEPolylineOutput function (calculate length) because of
	there is problem using vme set Data. The problem consist in the failure of retrieving vtk data from the vme
	after setting it with set data method. It occurs only in test class.*/
	double length = CalculateLengthSubstitute(in_data);

	CPPUNIT_ASSERT(length >= 3.0 && length <= 3.5);
	
	albaDEL(polylineSpline);
}
//----------------------------------------------------------------------------
double albaVMEPolylineSplineTest::CalculateLengthSubstitute(vtkPolyData *data)
//----------------------------------------------------------------------------
{
	double sum = 0;
	vtkPoints *pts = data->GetPoints();
	if(pts == NULL) return 0.0;
	for(int i=0; i< pts->GetNumberOfPoints(); i++)
	{ 
		if (i > 0)
		{
			double pos1[3], pos2[3];
			pts->GetPoint(i, pos1);
			pts->GetPoint(i-1, pos2);

			sum += sqrt(vtkMath::Distance2BetweenPoints(pos1, pos2));
		}
	}
	return sum;
}

//----------------------------------------------------------------------------
void albaVMEPolylineSplineTest::CreatePolylineWithAttributes(vtkPolyData *data, int numPoints)
{
	vtkALBASmartPointer<vtkPoints> points;
	vtkALBASmartPointer<vtkCellArray> cells;
	vtkALBASmartPointer<vtkDoubleArray> pointScalars;
	vtkALBASmartPointer<vtkDoubleArray> cellScalars;
	pointScalars->SetName("pointValue");
	cellScalars->SetName("cellValue");

	for (int i = 0; i < numPoints; i++)
	{
		points->InsertNextPoint(-i, 0, 0);
		pointScalars->InsertNextValue(i);

		if (i > 0)
		{
			vtkIdType pointId[2] = { i - 1, i };
			cells->InsertNextCell(2, pointId);
			cellScalars->InsertNextValue(10 * (i - 1));
		}
	}

	data->SetPoints(points);
	data->SetLines(cells);
	data->GetPointData()->SetScalars(pointScalars);
	data->GetCellData()->SetScalars(cellScalars);
}

//----------------------------------------------------------------------------
void albaVMEPolylineSplineTest::TestSplineAttributes()
{
	vtkALBASmartPointer<vtkPolyData> data;
	CreatePolylineWithAttributes(data, 4);

	albaVMEPolylineSpline *polylineSpline;
	albaNEW(polylineSpline);

	polylineSpline->SplinePolyline(data);
	polylineSpline->OrderPolyline(data);

	int numSplined = data->GetNumberOfPoints();
	CPPUNIT_ASSERT(numSplined == 4 * polylineSpline->GetSplineCoefficient());

	vtkDataArray *pointScalars = data->GetPointData()->GetArray("pointValue");
	vtkDataArray *cellScalars = data->GetCellData()->GetArray("cellValue");
	CPPUNIT_ASSERT(pointScalars && pointScalars->GetNumberOfTuples() == numSplined);
	CPPUNIT_ASSERT(cellScalars && cellScalars->GetNumberOfTuples() == data->GetNumberOfCells());
	CPPUNIT_ASSERT(data->GetNumberOfCells() == numSplined - 1);

	// the point value is linear with the spline parameter, the cell value is the one of the source segment
	for (int i = 0; i < numSplined; i++)
	{
		double t = 3.0 / (numSplined - 1.0) * i;
		CPPUNIT_ASSERT(fabs(pointScalars->GetTuple1(i) - t) < 1e-6);

		if (i < numSplined - 1)
		{
			int segment = (int)(3.0 / (numSplined - 1.0) * (i + 0.5));
			CPPUNIT_ASSERT(cellScalars->GetTuple1(i) == 10 * segment);
		}
	}

	albaDEL(polylineSpline);
}

//----------------------------------------------------------------------------
void albaVMEPolylineSplineTest::TestOrderByAxisAttributes()
{
	vtkALBASmartPointer<vtkPolyData> data;
	CreatePolylineWithAttributes(data, 4);

	albaVMEPolylineSpline *polylineSpline;
	albaNEW(polylineSpline);

	// the polyline runs along -X, ordering by X reverses points and attributes
	polylineSpline->OrderPolylineByAxis(data, albaVMEPolylineSpline::AXIS_X);

	vtkDataArray *pointScalars = data->GetPointData()->GetArray("pointValue");
	vtkDataArray *cellScalars = data->GetCellData()->GetArray("cellValue");
	CPPUNIT_ASSERT(data->GetNumberOfPoints() == 4 && data->GetNumberOfCells() == 3);

	for (int i = 0; i < 4; i++)
	{
		CPPUNIT_ASSERT(data->GetPoint(i)[0] == i - 3);
		CPPUNIT_ASSERT(pointScalars->GetTuple1(i) == 3 - i);
	}

	for (int i = 0; i < 3; i++)
		CPPUNIT_ASSERT(cellScalars->GetTuple1(i) == 10 * (2 - i));

	// already ordered: nothing changes
	polylineSpline->OrderPolylineByAxis(data, albaVMEPolylineSpline::AXIS_X);
	CPPUNIT_ASSERT(pointScalars->GetTuple1(0) == 3);

	albaDEL(polylineSpline);
}

//----------------------------------------------------------------------------
void albaVMEPolylineSplineTest::TestClosedSpline()
{
	// square with a point scalar equal to the point id, not closed in the source
	vtkALBASmartPointer<vtkPolyData> data;
	vtkALBASmartPointer<vtkPoints> points;
	vtkALBASmartPointer<vtkCellArray> cells;
	vtkALBASmartPointer<vtkDoubleArray> pointScalars;
	pointScalars->SetName("pointValue");
	double square[4][3] = { { 0, 0, 0 }, { 10, 0, 0 }, { 10, 10, 0 }, { 0, 10, 0 } };

	for (int i = 0; i < 4; i++)
	{
		points->InsertNextPoint(square[i]);
		pointScalars->InsertNextValue(i);

		if (i > 0)
		{
			vtkIdType pointId[2] = { i - 1, i };
			cells->InsertNextCell(2, pointId);
		}
	}

	data->SetPoints(points);
	data->SetLines(cells);
	data->GetPointData()->SetScalars(pointScalars);

	albaVMEPolylineSpline *polylineSpline;
	albaNEW(polylineSpline);
	polylineSpline->SetClosePolyline(true);

	polylineSpline->SplinePolyline(data);
	polylineSpline->OrderPolyline(data);

	int coefficient = polylineSpline->GetSplineCoefficient();
	int numSplined = data->GetNumberOfPoints();
	CPPUNIT_ASSERT(numSplined == 4 * coefficient);

	// one segment per point, the last one back to the first point
	CPPUNIT_ASSERT(data->GetNumberOfCells() == numSplined);
	vtkIdType npts;
	const vtkIdType *pts;
	data->GetCellPoints(numSplined - 1, npts, pts);
	CPPUNIT_ASSERT(npts == 2 && pts[0] == numSplined - 1 && pts[1] == 0);

	// the spline passes through the source points, the first one is not repeated
	for (int i = 0; i < 4; i++)
	{
		double *p = data->GetPoint(i * coefficient);
		CPPUNIT_ASSERT(vtkMath::Distance2BetweenPoints(p, square[i]) < 1e-12);
	}
	CPPUNIT_ASSERT(vtkMath::Distance2BetweenPoints(data->GetPoint(numSplined - 1), square[0]) > 1e-6);

	// on the closing segment the point value goes from 3 back to 0
	vtkDataArray *splinedScalars = data->GetPointData()->GetArray("pointValue");
	CPPUNIT_ASSERT(splinedScalars->GetNumberOfTuples() == numSplined);
	double t = 4.0 / numSplined * (numSplined - 1);
	CPPUNIT_ASSERT(fabs(splinedScalars->GetTuple1(numSplined - 1) - 3 * (4 - t)) < 1e-6);

	albaDEL(polylineSpline);
}
