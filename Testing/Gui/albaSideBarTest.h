/*=========================================================================

 Program: ALBA (Agile Library for Biomedical Applications)
 Module: albaSideBarTest
 Authors: Gianluigi Crimi
 
 Copyright (c) BIC
 All rights reserved. See Copyright.txt or


 This software is distributed WITHOUT ANY WARRANTY; without even
 the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR
 PURPOSE.  See the above copyright notice for more information.

=========================================================================*/

#ifndef __CPP_UNIT_albaSideBarTest_H__
#define __CPP_UNIT_albaSideBarTest_H__

#include "albaTest.h"

class albaGUIMainFrame;
class albaSideBar;
class albaVMERoot;
class albaVMEGroup;

/** Test for albaSideBar: it uses only the wx-free API, as the applications do */
class albaSideBarTest : public albaTest
{
public:
	// Executed before each test
	void BeforeTest();

	// Executed after each test
	void AfterTest();

	CPPUNIT_TEST_SUITE(albaSideBarTest);
	CPPUNIT_TEST(TestNoTree);
	CPPUNIT_TEST(TestVmeEventsNoTree);
	CPPUNIT_TEST(TestGuiPages);
	CPPUNIT_TEST(TestLeftPane);
	CPPUNIT_TEST(TestToolbarItem);
	CPPUNIT_TEST_SUITE_END();

protected:
	void TestNoTree();
	void TestVmeEventsNoTree();
	void TestGuiPages();
	void TestLeftPane();
	void TestToolbarItem();

	albaGUIMainFrame *m_Win;
	albaVMERoot *m_Root;
	albaVMEGroup *m_Group;
};

#endif
