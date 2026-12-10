/*=========================================================================

 Program: ALBA (Agile Library for Biomedical Applications)
 Module: vtkALBAMeshCutter
 Authors: Gianluigi Crimi
 
 Copyright (c) BIC
 All rights reserved. See Copyright.txt or


 This software is distributed WITHOUT ANY WARRANTY; without even
 the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR
 PURPOSE.  See the above copyright notice for more information.

=========================================================================*/
#include "albaDefines.h"

#include "vtkALBAMeshCutter.h"
#include "vtkViewport.h"
#include "vtkObjectFactory.h"
#include "vtkPoints.h"
#include "vtkPolyData.h"
#include "vtkPointData.h"
#include "vtkDataSet.h"
#include "vtkInformation.h"
#include "vtkInformationVector.h"
#include "vtkLinearTransform.h"
#include "vtkMatrix4x4.h"
#include "vtkPlane.h"
#include "vtkFloatArray.h"
#include "vtkMath.h"
#include "albaGeometryUtils.h"

vtkStandardNewMacro(vtkALBAMeshCutter);

//----------------------------------------------------------------------------
vtkALBAMeshCutter::vtkALBAMeshCutter()
{
	ExternalPlane = NULL;
	InputTransform = NULL;
	vtkNEW(LocalPlane);
}
//----------------------------------------------------------------------------
vtkALBAMeshCutter::~vtkALBAMeshCutter()
{
	vtkDEL(LocalPlane);
}

//----------------------------------------------------------------------------
vtkMTimeType vtkALBAMeshCutter::GetMTime()
{
	vtkMTimeType mTime = Superclass::GetMTime();
	vtkMTimeType time;

	if (InputTransform != NULL)
	{
		time = InputTransform->GetMTime();
		mTime = (time > mTime ? time : mTime);
	}

	return mTime;
}

//----------------------------------------------------------------------------
void vtkALBAMeshCutter::SetPlane(vtkPlane *plane)
{
	vtk3DLinearGridPlaneCutter::SetPlane(plane);
	ExternalPlane =  plane;
}

//----------------------------------------------------------------------------
int vtkALBAMeshCutter::RequestData( vtkInformation *vtkNotUsed(request), vtkInformationVector **inputVector, vtkInformationVector *outputVector)
{
	// get the info objects
	vtkInformation *inInfo = inputVector[0]->GetInformationObject(0);
	vtkInformation *outInfo = outputVector->GetInformationObject(0);
  
	// Initialize some frequently used values.
	vtkPolyData  *input = vtkPolyData::SafeDownCast(inInfo->Get(vtkDataObject::DATA_OBJECT()));
	vtkPolyData *output = vtkPolyData::SafeDownCast(outInfo->Get(vtkDataObject::DATA_OBJECT()));

	if (!ExternalPlane)
		return 0;

	// LocalPlane is the cut plane in the input space; the external plane is never modified, it would change the MTime
	if (InputTransform)
		albaGeometryUtils::PlaneToInputSpace((vtkPlane * )ExternalPlane, InputTransform, LocalPlane);
	else
	{
		LocalPlane->SetOrigin(ExternalPlane->GetOrigin());
		LocalPlane->SetNormal(ExternalPlane->GetNormal());
	}

	double normal[3];
	LocalPlane->GetNormal(normal);
	vtkMath::Normalize(normal);

	// vtk3DLinearGridPlaneCutter winds the polygons opposite to the plane normal: cutting with the inverted normal
	// gives polygons that agree with the plane normal, as two sided lighting needs.
	// A mirrored transform (negative determinant) reverses the winding on screen and VTK does not compensate it:
	// then the polygons must be wound opposite to the normal in the input space, cutting with the plane normal
	double sign = InputTransform && InputTransform->GetMatrix()->Determinant() < 0 ? 1 : -1;
	LocalPlane->SetNormal(sign * normal[0], sign * normal[1], sign * normal[2]);
	Plane = LocalPlane;

	vtk3DLinearGridPlaneCutter::RequestData( NULL,  inputVector, outputVector);

	// the cut lies on the plane: every point gets the plane normal, so the visual pipes need no normals filter
	if (output && output->GetNumberOfPoints() > 0)
	{
		vtkFloatArray *normals = vtkFloatArray::New();
		normals->SetName("Normals");
		normals->SetNumberOfComponents(3);
		normals->SetNumberOfTuples(output->GetNumberOfPoints());
		for (int c = 0; c < 3; c++)
			normals->FillComponent(c, normal[c]);
		output->GetPointData()->SetNormals(normals);
		normals->Delete();
	}

	Plane = ExternalPlane;

	return 1;
}
