/*=========================================================================

 Program: ALBA (Agile Library for Biomedical Applications)
 Module: vtkALBAMeshCutterTest
 Authors: Gianluigi Crimi
 
 Copyright (c) BIC
 All rights reserved. See Copyright.txt or


 This software is distributed WITHOUT ANY WARRANTY; without even
 the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR
 PURPOSE.  See the above copyright notice for more information.

=========================================================================*/

#include "albaDefines.h" 
#include <cppunit/config/SourcePrefix.h>
#include "vtkALBAMeshCutterTest.h"
#include "vtkALBAMeshCutter.h"
#include "vtkALBASmartPointer.h"
#include "vtkUnstructuredGrid.h"
#include "vtkPoints.h"
#include "vtkPlane.h"
#include "vtkTransform.h"
#include "vtkPolyData.h"
#include "vtkCellArray.h"
#include "vtkCellType.h"
#include "vtkMath.h"

//------------------------------------------------------------------------------
// Cuts a unit hexahedron in the middle with a plane given in world space, the hexahedron is placed by the transform:
// returns the dot product between the plane normal and the normal given by the winding of the first polygon in world space
static double CutWindingDotNormal(vtkTransform *transform)
{
	vtkALBASmartPointer<vtkPoints> points;
	for (int i = 0; i < 8; i++)
		points->InsertNextPoint(i & 1 ? 1 : 0, i & 2 ? 1 : 0, i & 4 ? 1 : 0);
	vtkIdType ids[8] = {0, 1, 3, 2, 4, 5, 7, 6};
	vtkALBASmartPointer<vtkUnstructuredGrid> grid;
	grid->SetPoints(points);
	grid->InsertNextCell(VTK_HEXAHEDRON, 8, ids);

	double origin[3] = {0.5, 0.5, 0.5};
	transform->TransformPoint(origin, origin);
	vtkALBASmartPointer<vtkPlane> plane;
	plane->SetOrigin(origin);
	plane->SetNormal(0, 0, 1);

	vtkALBASmartPointer<vtkALBAMeshCutter> cutter;
	cutter->SetInputData(grid);
	cutter->SetPlane(plane);
	cutter->SetInputTransform(transform);
	cutter->Update();

	vtkPolyData *cut = vtkPolyData::SafeDownCast(cutter->GetOutput());
	CPPUNIT_ASSERT(cut);
	CPPUNIT_ASSERT(cut->GetNumberOfPolys() > 0);
	vtkIdType npts;
	const vtkIdType *pts;
	cut->GetPolys()->InitTraversal();
	cut->GetPolys()->GetNextCell(npts, pts);

	double p[3][3], e1[3], e2[3], winding[3];
	for (int i = 0; i < 3; i++)
		transform->TransformPoint(cut->GetPoint(pts[i]), p[i]);
	vtkMath::Subtract(p[1], p[0], e1);
	vtkMath::Subtract(p[2], p[0], e2);
	vtkMath::Cross(e1, e2, winding);
	return vtkMath::Dot(winding, plane->GetNormal());
}



//------------------------------------------------------------------------------ 
void vtkALBAMeshCutterTest::TestFixture()
{
	vtkALBAMeshCutter *meshCutter = vtkALBAMeshCutter::New();

	vtkDEL(meshCutter);
}

//------------------------------------------------------------------------------
void vtkALBAMeshCutterTest::TestCutWinding()
{
	vtkALBASmartPointer<vtkTransform> transform;
	CPPUNIT_ASSERT(CutWindingDotNormal(transform) > 0);

	// a mirror reverses the winding on screen: the cutter must compensate it
	transform->Scale(-1, 1, 1);
	CPPUNIT_ASSERT(CutWindingDotNormal(transform) > 0);
}

