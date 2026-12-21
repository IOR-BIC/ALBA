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
#include <vector>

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
  // open spline: "density" points for each of the 3 segments, plus the last point
  //printf("\n%d", in_data->GetNumberOfPoints());
  int data_num_points = in_data->GetNumberOfPoints();
  CPPUNIT_ASSERT(data_num_points == 4);
  polylineSpline->SplinePolyline(in_data);
  int polyline_coefficient = polylineSpline->GetSplineCoefficient();
  int result_points_number = (data_num_points - 1) * polyline_coefficient + 1;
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
// Largest relative deviation of the distance between consecutive points from their mean, closing segment included if closed
static double SpacingDeviation(vtkPolyData *data, bool closed)
{
	int n = data->GetNumberOfPoints();
	int numSteps = closed ? n : n - 1;
	std::vector<double> steps;
	for (int i = 0; i < numSteps; i++)
	{
		double p0[3], p1[3];
		data->GetPoint(i, p0);
		data->GetPoint((i + 1) % n, p1);
		steps.push_back(sqrt(vtkMath::Distance2BetweenPoints(p0, p1)));
	}

	double mean = 0;
	for (int i = 0; i < numSteps; i++)
		mean += steps[i] / numSteps;

	double deviation = 0;
	for (int i = 0; i < numSteps; i++)
		if (fabs(steps[i] - mean) / mean > deviation)
			deviation = fabs(steps[i] - mean) / mean;
	return deviation;
}

//----------------------------------------------------------------------------
void albaVMEPolylineSplineTest::TestSplineAttributes()
{
	vtkALBASmartPointer<vtkPolyData> data;
	CreatePolylineWithAttributes(data, 4);

	albaVMEPolylineSpline *polylineSpline;
	albaNEW(polylineSpline);

	polylineSpline->SplinePolyline(data);

	// "density" points for each of the 3 segments, plus the last point
	int numSplined = data->GetNumberOfPoints();
	CPPUNIT_ASSERT(numSplined == 3 * polylineSpline->GetSplineCoefficient() + 1);

	// a single polyline cell through all the points in order
	CPPUNIT_ASSERT(data->GetNumberOfCells() == 1);
	vtkIdType npts;
	const vtkIdType *pts;
	data->GetCellPoints(0, npts, pts);
	CPPUNIT_ASSERT(npts == numSplined);
	for (int i = 0; i < numSplined; i++)
		CPPUNIT_ASSERT(pts[i] == i);

	// from the first to the last source point, at a constant spacing
	double first[3] = { 0, 0, 0 }, last[3] = { -3, 0, 0 };
	CPPUNIT_ASSERT(vtkMath::Distance2BetweenPoints(data->GetPoint(0), first) < 1e-12);
	CPPUNIT_ASSERT(vtkMath::Distance2BetweenPoints(data->GetPoint(numSplined - 1), last) < 1e-12);
	CPPUNIT_ASSERT(SpacingDeviation(data, false) < 0.01);

	// the point value goes from 0 to 3 along the line
	vtkDataArray *pointScalars = data->GetPointData()->GetArray("pointValue");
	CPPUNIT_ASSERT(pointScalars && pointScalars->GetNumberOfTuples() == numSplined);
	CPPUNIT_ASSERT(pointScalars->GetTuple1(0) == 0 && fabs(pointScalars->GetTuple1(numSplined - 1) - 3) < 1e-9);
	for (int i = 1; i < numSplined; i++)
		CPPUNIT_ASSERT(pointScalars->GetTuple1(i) >= pointScalars->GetTuple1(i - 1));

	// the cell data of a source made of several cells do not match the single output cell
	CPPUNIT_ASSERT(data->GetCellData()->GetArray("cellValue") == NULL);

	// a source made of one cell keeps its cell data
	vtkALBASmartPointer<vtkPolyData> singleCell;
	CreatePolylineWithAttributes(singleCell, 4);
	vtkALBASmartPointer<vtkCellArray> line;
	vtkIdType lineIds[4] = { 0, 1, 2, 3 };
	line->InsertNextCell(4, lineIds);
	vtkALBASmartPointer<vtkDoubleArray> lineValue;
	lineValue->SetName("cellValue");
	lineValue->InsertNextValue(7);
	singleCell->SetLines(line);
	singleCell->GetCellData()->SetScalars(lineValue);

	polylineSpline->SplinePolyline(singleCell);
	vtkDataArray *cellScalars = singleCell->GetCellData()->GetArray("cellValue");
	CPPUNIT_ASSERT(singleCell->GetNumberOfCells() == 1);
	CPPUNIT_ASSERT(cellScalars && cellScalars->GetNumberOfTuples() == 1 && cellScalars->GetTuple1(0) == 7);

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

	// "density" points for each of the 4 segments, the first point is not repeated
	int numSplined = data->GetNumberOfPoints();
	CPPUNIT_ASSERT(numSplined == 4 * polylineSpline->GetSplineCoefficient());

	// a single polyline cell that ends back on the first point
	CPPUNIT_ASSERT(data->GetNumberOfCells() == 1);
	vtkIdType npts;
	const vtkIdType *pts;
	data->GetCellPoints(0, npts, pts);
	CPPUNIT_ASSERT(npts == numSplined + 1 && pts[numSplined - 1] == numSplined - 1 && pts[numSplined] == 0);

	// constant spacing all around, the closing segment included
	CPPUNIT_ASSERT(SpacingDeviation(data, true) < 0.01);

	// the spline starts on the first source point and passes near the others (within a spacing)
	CPPUNIT_ASSERT(vtkMath::Distance2BetweenPoints(data->GetPoint(0), square[0]) < 1e-12);
	double p0[3], p1[3];
	data->GetPoint(0, p0);
	data->GetPoint(1, p1);
	double spacing = sqrt(vtkMath::Distance2BetweenPoints(p0, p1));
	for (int k = 1; k < 4; k++)
	{
		double minDistance = VTK_DOUBLE_MAX;
		for (int i = 0; i < numSplined; i++)
			if (sqrt(vtkMath::Distance2BetweenPoints(data->GetPoint(i), square[k])) < minDistance)
				minDistance = sqrt(vtkMath::Distance2BetweenPoints(data->GetPoint(i), square[k]));
		CPPUNIT_ASSERT(minDistance < spacing);
	}

	// on the closing segment the point value goes from 3 back to 0
	vtkDataArray *splinedScalars = data->GetPointData()->GetArray("pointValue");
	CPPUNIT_ASSERT(splinedScalars->GetNumberOfTuples() == numSplined);
	double lastValue = splinedScalars->GetTuple1(numSplined - 1);
	CPPUNIT_ASSERT(lastValue > 0 && lastValue < 0.5);

	albaDEL(polylineSpline);
}

//----------------------------------------------------------------------------
void albaVMEPolylineSplineTest::TestSplineTension()
{
	// zig-zag polyline, splined with the default parameters and with tension 1
	vtkALBASmartPointer<vtkPolyData> defaultData;
	vtkALBASmartPointer<vtkPolyData> tenseData;
	vtkALBASmartPointer<vtkPoints> points;
	double zigZag[4][3] = { { 0, 0, 0 }, { 10, 10, 0 }, { 20, 0, 0 }, { 30, 10, 0 } };
	for (int i = 0; i < 4; i++)
		points->InsertNextPoint(zigZag[i]);
	defaultData->SetPoints(points);
	tenseData->DeepCopy(defaultData);

	albaVMEPolylineSpline *polylineSpline;
	albaNEW(polylineSpline);
	polylineSpline->SplinePolyline(defaultData);

	polylineSpline->SetSplineTension(1);
	CPPUNIT_ASSERT(polylineSpline->GetSplineTension() == 1);
	polylineSpline->SplinePolyline(tenseData);

	// same number of points and same end points, different curve in between
	int numSplined = defaultData->GetNumberOfPoints();
	CPPUNIT_ASSERT(tenseData->GetNumberOfPoints() == numSplined);
	CPPUNIT_ASSERT(vtkMath::Distance2BetweenPoints(tenseData->GetPoint(0), zigZag[0]) < 1e-12);
	CPPUNIT_ASSERT(vtkMath::Distance2BetweenPoints(tenseData->GetPoint(numSplined - 1), zigZag[3]) < 1e-12);

	bool differs = false;
	for (int i = 0; i < numSplined; i++)
		if (vtkMath::Distance2BetweenPoints(defaultData->GetPoint(i), tenseData->GetPoint(i)) > 1e-6)
			differs = true;
	CPPUNIT_ASSERT(differs);

	// the tension is copied with the VME
	albaVMEPolylineSpline *copy;
	albaNEW(copy);
	copy->DeepCopy(polylineSpline);
	CPPUNIT_ASSERT(copy->GetSplineTension() == 1);

	albaDEL(copy);
	albaDEL(polylineSpline);
}
