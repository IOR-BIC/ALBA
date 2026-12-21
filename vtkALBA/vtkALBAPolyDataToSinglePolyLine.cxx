/*=========================================================================

 Program: ALBA (Agile Library for Biomedical Applications)
 Module: vtkALBAPolyDataToSinglePolyLine
 Authors: Alessandro Chiarini
 
 Copyright (c) BIC
 All rights reserved. See Copyright.txt or


 This software is distributed WITHOUT ANY WARRANTY; without even
 the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR
 PURPOSE.  See the above copyright notice for more information.

=========================================================================*/

#include "vtkALBAPolyDataToSinglePolyLine.h"
#include "vtkPoints.h"
#include "vtkDataSet.h"
#include "vtkMath.h"
#include "vtkLine.h"
#include "vtkFloatArray.h"
#include "vtkCellArray.h"
#include "vtkCellData.h"
#include "vtkFloatArray.h"
#include "vtkMath.h"
#include "vtkObjectFactory.h"
#include "vtkPointData.h"
#include "vtkPolyData.h"
#include "vtkPolyLine.h"
#include "vtkSplineFilter.h"
#include "vtkCardinalSpline.h"
#include "vtkInformation.h"
#include "vtkInformationVector.h"
vtkStandardNewMacro(vtkALBAPolyDataToSinglePolyLine);

//----------------------------------------------------------------------------
vtkALBAPolyDataToSinglePolyLine::vtkALBAPolyDataToSinglePolyLine() : vtkPolyDataAlgorithm()
//----------------------------------------------------------------------------
{
}
//----------------------------------------------------------------------------
vtkALBAPolyDataToSinglePolyLine::~vtkALBAPolyDataToSinglePolyLine()
//----------------------------------------------------------------------------
{
}
//----------------------------------------------------------------------------
int vtkALBAPolyDataToSinglePolyLine::RequestData( vtkInformation *vtkNotUsed(request), vtkInformationVector **inputVector, vtkInformationVector *outputVector)
//----------------------------------------------------------------------------
{
	// get the info objects
	vtkInformation *inInfo = inputVector[0]->GetInformationObject(0);
	vtkInformation *outInfo = outputVector->GetInformationObject(0);

	// Initialize some frequently used values.
	vtkPolyData  *input = vtkPolyData::SafeDownCast(inInfo->Get(vtkDataObject::DATA_OBJECT()));
	vtkPolyData *output = vtkPolyData::SafeDownCast(outInfo->Get(vtkDataObject::DATA_OBJECT()));


	vtkPoints* InPts = input->GetPoints();
	

	int numLines = input->GetNumberOfLines();
  if(numLines == 0) return 1;

	// the points are taken in index order; the lines may be segments or polyline cells:
	// a closed loop has as many edges as points and repeats the first point at the end
	vtkIdType numEdges = 0;
	vtkIdType npts;
	const vtkIdType *pts;
	vtkCellArray *inLines = input->GetLines();
	for (inLines->InitTraversal(); inLines->GetNextCell(npts, pts);)
		numEdges += npts > 1 ? npts - 1 : 0;

	int numInPts = InPts->GetNumberOfPoints();
	bool closed = numInPts > 2 && numEdges >= numInPts;
	int numPts = closed ? numInPts + 1 : numInPts;
	numLines = numPts - 1;
	double /*x[3],*/ tc[3]/*, v[3]*/;
	int i/*, j*/;

	vtkPoints *newPoints; 
	vtkFloatArray *newTCoords; 
	vtkCellArray *newLines;
	

	vtkDebugMacro(<<"Creating line");

	newPoints = vtkPoints::New();
	newPoints->Allocate(numPts);
	newTCoords = vtkFloatArray::New();
	newTCoords->SetNumberOfComponents(2);
	newTCoords->Allocate(2*numPts);

	newLines = vtkCellArray::New();
	newLines->Allocate(newLines->EstimateSize(numLines,2));
	//
	// Generate points and texture coordinates
	//

	tc[1] = 0.0;
	tc[2] = 0.0;

	for (i=0; i<numPts; i++) 
	{
		double Point1[3];
		InPts->GetPoint(i % numInPts,Point1);
		tc[0] = ((double)i/numLines);//this may be wrong...
		newPoints->InsertPoint(i,Point1);
		newTCoords->InsertTuple(i,tc);
	}

	//
	//  Generate lines
	//
	newLines->InsertNextCell(numPts);
	for (i=0; i < numPts; i++) 
	{
		newLines->InsertCellPoint (i);
	}
	//
	// Update ourselves and release memory
	//
	output->SetPoints(newPoints);
	newPoints->Delete();

	output->GetPointData()->SetTCoords(newTCoords);
	newTCoords->Delete();

	output->SetLines(newLines);
	newLines->Delete();

  if(output->GetPointData()->GetScalars())
    output->GetPointData()->SetScalars(vtkFloatArray::New());

	return 1;
}
