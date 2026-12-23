/*=========================================================================
 Program: ALBA (Agile Library for Biomedical Applications)
 Module: albaWizardWaitOpTest
 Authors: Gianluigi Crimi
 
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

#include "albaGuiTests.h"
#include "albaAttachCameraTest.h"
#include "albaGUISettingsAdvancedTest.h"
#include "albaGUIDicomSettingsTest.h"
#include "albaGUIWizardTest.h"
#include "albaGUIWizardPageTest.h"
#include "albaZipArchiveTest.h"
#include "albaProgressBarHelperTest.h"
#include "albaSideBarTest.h"
#include "albaLicenceManagerTest.h"
#include "albaFakeLogicForTest.h"
#include "albaFakeViewManagerForTest.h"
#include "albaServiceLocator.h"
#include "albaPositionalEventRouter.h"

#include <cppunit/BriefTestProgressListener.h>
#include <cppunit/CompilerOutputter.h>
#include <cppunit/extensions/TestFactoryRegistry.h>
#include <cppunit/TestResultCollector.h>
#include <cppunit/TestRunner.h>
#include "vtkFileOutputWindow.h"
#include "vtkALBASmartPointer.h"

//Main Test Executor
int main( int argc, char* argv[] )
{
	// Create log of VTK error messages
	vtkALBASmartPointer<vtkFileOutputWindow> log;
	vtkOutputWindow::SetInstance(log);
	albaString logPath = albaGetWorkingDirectory();
	logPath << "\\vtkLog.txt";
	log->SetFileName(logPath);

	// Create the event manager and test controller
	CPPUNIT_NS::TestResult controller;

	// Add a listener that collects test result
	CPPUNIT_NS::TestResultCollector result;
	controller.addListener( &result );        

	// Add a listener that print dots as test run.
	CPPUNIT_NS::BriefTestProgressListener progress;
	controller.addListener( &progress );      
	
	albaFakeLogicForTest *logic = new albaFakeLogicForTest();
	albaServiceLocator::SetLogicManager(logic);
	albaPositionalEventRouter *per = albaPositionalEventRouter::New(); // the router of the mouse events used by the render windows and the operations
	albaServiceLocator::SetPositionalEventRouter(per);
	albaFakeViewManagerForTest *viewManager = new albaFakeViewManagerForTest();
	albaServiceLocator::SetViewManager(viewManager);
	
	// Add the top suite to the test runner
	CPPUNIT_NS::TestRunner runner;

	runner.addTest(albaGUIWizardTest::suite());
	runner.addTest(albaAttachCameraTest::suite());
	runner.addTest(albaGUISettingsAdvancedTest::suite());
	runner.addTest(albaGUIDicomSettingsTest::suite());
	runner.addTest(albaGUIWizardPageTest::suite());
	runner.addTest(albaZipArchiveTest::suite());
	runner.addTest(albaProgressBarHelperTest::suite());
	runner.addTest(albaSideBarTest::suite());
	runner.addTest(albaLicenceManagerTest::suite());

	runner.run( controller );

	// Print test in a compiler compatible format.
	CPPUNIT_NS::CompilerOutputter outputter( &result, CPPUNIT_NS::stdCOut() );
	outputter.write(); 

	albaServiceLocator::SetPositionalEventRouter(NULL);
	per->Delete();
	cppDEL(logic);
	cppDEL(viewManager);

	albaTest::PauseBeforeExit();

	return result.wasSuccessful() ? 0 : 1;
}