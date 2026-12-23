/*=========================================================================

 Program: ALBA (Agile Library for Biomedical Applications)
 Module: albaLicenceManagerTest
 Authors: Gianluigi Crimi
 
 Copyright (c) BIC
 All rights reserved. See Copyright.txt or


 This software is distributed WITHOUT ANY WARRANTY; without even
 the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR
 PURPOSE.  See the above copyright notice for more information.

=========================================================================*/

#ifndef __CPP_UNIT_albaLicenceManagerTest_H__
#define __CPP_UNIT_albaLicenceManagerTest_H__

#include "albaTest.h"


/** Test for albaLicenceManager: it uses only the wx-free API, as the applications do */
class albaLicenceManagerTest : public albaTest
{
public:
	// Executed before each test
	void BeforeTest();

	// Executed after each test
	void AfterTest();

	CPPUNIT_TEST_SUITE(albaLicenceManagerTest);
	CPPUNIT_TEST(TestTimeLicence);
	CPPUNIT_TEST(TestBinaryLicence);
	CPPUNIT_TEST(TestProducts);
	CPPUNIT_TEST_SUITE_END();

protected:
	void TestTimeLicence();
	void TestBinaryLicence();
	void TestProducts();
};

#endif
