/*=========================================================================

 Program: ALBA (Agile Library for Biomedical Applications)
 Module: albaVMEPolylineSplineTest
 Authors: Daniele Giunchi & Matteo Giacomoni
 
 Copyright (c) BIC
 All rights reserved. See Copyright.txt or


 This software is distributed WITHOUT ANY WARRANTY; without even
 the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR
 PURPOSE.  See the above copyright notice for more information.

=========================================================================*/

#ifndef __CPP_UNIT_albaVMEPolylineSplineTest_H__
#define __CPP_UNIT_albaVMEPolylineSplineTest_H__

#include "albaTest.h"

class vtkPolyData;

class albaVMEPolylineSplineTest : public albaTest
{
	CPPUNIT_TEST_SUITE( albaVMEPolylineSplineTest );
	CPPUNIT_TEST( TestSetData );
	CPPUNIT_TEST( TestSplineAttributes );
	CPPUNIT_TEST( TestOrderByAxisAttributes );
	CPPUNIT_TEST( TestClosedSpline );
	CPPUNIT_TEST( TestSplineTension );
	CPPUNIT_TEST_SUITE_END();

protected:
	void TestSetData();
	void TestSplineAttributes();
	void TestOrderByAxisAttributes();
	void TestClosedSpline();
	void TestSplineTension();

	/** Straight polyline of numPoints points along -X, with a point scalar equal to the point id and a cell scalar equal to 10 * cell id */
	void CreatePolylineWithAttributes(vtkPolyData *data, int numPoints);
	double CalculateLengthSubstitute(vtkPolyData *data);
};

#endif
