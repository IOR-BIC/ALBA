/*=========================================================================

 Program: ALBA (Agile Library for Biomedical Applications)
 Module: albaGUIWizardPageTest
 Authors: Matteo Giacomoni
 
 Copyright (c) BIC
 All rights reserved. See Copyright.txt or


 This software is distributed WITHOUT ANY WARRANTY; without even
 the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR
 PURPOSE.  See the above copyright notice for more information.

=========================================================================*/

#include "albaDefines.h"
#include "albaDecl.h"
#include "albaGUIDecl.h"
//----------------------------------------------------------------------------
// NOTE: Every CPP file in the ALBA must include "albaDefines.h" as first.
// This force to include Window,wxWidgets and VTK exactly in this order.
// Failing in doing this will result in a run-time error saying:
// "Failure#0: The value of ESP was not properly saved across a function call"
//----------------------------------------------------------------------------

#include <cppunit/config/SourcePrefix.h>
#include "albaTest.h"

#include "vtkWindowToImageFilter.h"
#include "vtkImageMathematics.h"
#include "vtkDataSet.h"
#include "vtkDataSetAttributes.h"
#include "vtkDataArray.h"
#include "vtkImageData.h"
#include "vtkJPEGWriter.h"
#include "vtkJPEGReader.h"
#include "vtkPNGWriter.h"
#include "vtkPNGReader.h"
#include "vtkBMPReader.h"
#include "vtkBMPWriter.h"
#include "vtkALBASmartPointer.h"
#include "vtkImageCast.h"
#include "vtkCamera.h"
#include "vtkRenderWindow.h"
#include "vtkRenderer.h"
#include "vtkSMPTools.h"
#include "vtkRenderWindowInteractor.h"
#include "vtkPointData.h"
#include "vtkDataSetMapper.h"
#include "vtkTimerLog.h"

#include "vtkActor2D.h"
#include "vtkRendererCollection.h"



IMPLEMENT_APP(TestApp)

//----------------------------------------------------------------------------
albaTest::albaTest()
{
	m_Renderer = NULL;
	m_RenderWindowInteractor = NULL;
	m_RenderWindow = NULL;
}

//--------------------------------------------------------------------------------
bool TestApp::OnInit()
{
	return true;
}

//--------------------------------------------------------------------------------
int TestApp::OnExit()
{
	wxApp::CleanUp();
	return 0;
}

//--------------------------------------------------------------------------------
bool TestApp::Yield(bool onlyIfNeeded){
	return true;
};

//----------------------------------------------------------------------------
void albaTest::setUp()
{
	m_App = new TestApp();  // Instantiate the application class
	m_App->argc = 0;        // set the number of input argument to 0
	m_App->argv = NULL;     // set to NULL the input argument's parameters
	wxTheApp->SetAppName("albaUserTest"); // Set the name for the application

	// Direct wx logging to stdout
	static wxLogStream logStream(&std::cout);
	wxLog::SetActiveTarget(&logStream);

	//NOTE, wxLog produces some memory leaks, set false during test
	wxLog::EnableLogging(true);
	

	//add return line to avoid wrong log info
	printf("\n");

	//Reset Random Color for test repeatability
	albaResetRandomColor();

	//Reset C random number generator for test repeatability
	// Use a fixed seed to ensure deterministic behavior across test runs.
	// Choose an explicit constant (change if a different sequence is desired).
	srand(12345);

	//Run VTK filters on a single thread for test repeatability: threads change the order of the output cells and of the floating point sums.
	//Tests of multithreaded classes can enable it again in BeforeTest with vtkSMPTools::Initialize(0)
	vtkSMPTools::Initialize(1);

	//Run Test Specific Stuff
	BeforeTest();
}
//----------------------------------------------------------------------------
void albaTest::tearDown()
{
	//Clean Test Specific Stuff
	AfterTest();
		
	// Remove props from renderer to avoid references during delete
	if (m_Renderer)
		m_Renderer->RemoveAllViewProps();

	// Safely stop and detach interactor
	if (m_RenderWindowInteractor)
	{
		// Stop any running interactor loop (no-op if not running)
		m_RenderWindowInteractor->TerminateApp();

		// Detach interactor from the render window to prevent callbacks during delete
		m_RenderWindowInteractor->SetRenderWindow(NULL);
	}

	// Clean up render window and release graphics resources
	if (m_RenderWindow)
	{
		// Detach interactor pointer from render window if still set
		m_RenderWindow->SetInteractor(NULL);
	}

	// 5) Delete VTK objects
	vtkDEL(m_Renderer);
	vtkDEL(m_RenderWindow);
	vtkDEL(m_RenderWindowInteractor);

	// 6) Cleanup VTK timer log
	vtkTimerLog::ResetLog();
	vtkTimerLog::CleanupLog();

	// 7) Destroy the application and reset wx app instance
	cppDEL(m_App);  // Destroy the application
	wxAppConsole::SetInstance(NULL);	
}

//----------------------------------------------------------------------------
void albaTest::PauseBeforeExit()
{
	int x;
	scanf("%d", &x);
	return;
}

//----------------------------------------------------------------------------
void albaTest::CompareImage(albaString suiteName, albaString imageName, int index)
{
	CPPUNIT_ASSERT(m_RenderWindow);

	vtkWindowToImageFilter *windowToImage;
	vtkNEW(windowToImage);
	windowToImage->SetInput(m_RenderWindow);
	windowToImage->Update();
	vtkImageData *imDataComp = windowToImage->GetOutput();
	CompareVTKImage(imDataComp, suiteName, imageName, index);
	vtkDEL(windowToImage);
}

//----------------------------------------------------------------------------
void albaTest::CompareVTKImage(vtkImageData *imDataComp, albaString suiteName, albaString imageName, int index)
{
	vtkImageData *imgToComp;
	vtkALBASmartPointer<vtkImageCast> vtkImageToUChar;

	if (imDataComp->GetScalarType() != VTK_UNSIGNED_CHAR)
	{
		albaLogMessage("Converting image tho unsigned short in order to save it as PNG format");
		vtkImageToUChar->SetOutputScalarTypeToUnsignedChar();
		vtkImageToUChar->SetInputData(imDataComp);
		vtkImageToUChar->Modified();
		vtkImageToUChar->Update();
		imgToComp = vtkImageToUChar->GetOutput();
	}
	else
		imgToComp = imDataComp;

	albaString imageFolder = GetTestDataDir(suiteName);
	albaString imageFileBase;
	if (index >= 0)
		imageFileBase.Printf("%s\\%s%d", imageFolder.GetCStr(), imageName.GetCStr(), index);
	else
		imageFileBase.Printf("%s\\%s", imageFolder.GetCStr(), imageName.GetCStr());

	albaString ext = ".png";
	vtkPNGWriter *imageWriter;
	vtkNEW(imageWriter);

	// Write comparing image
	albaString imageFileStored = imageFileBase + ext;

	if (albaFileExists(imageFileStored))
	{
		// Read original Image
		vtkPNGReader *imageReader;
		vtkNEW(imageReader);
		imageReader->SetFileName(imageFileStored);
		imageReader->Update();
		vtkImageData *imDataOrig = imageReader->GetOutput();


		// Compare
		vtkImageMathematics *imageMath = vtkImageMathematics::New();
		imageMath->SetInput1Data(imDataOrig);
		imageMath->SetInput2Data(imgToComp);
		imageMath->SetOperationToSubtract();
		imageMath->Update();

		double srR[2] = { -1,1 };
		imageMath->GetOutput()->GetPointData()->GetScalars()->GetRange(srR);

		bool result = srR[0] == 0.0 && srR[1] == 0.0;

		albaString imageFileDiff = imageFileBase + "_DIFF" + ext;
		albaString imageFileNew = imageFileBase + "_NEW" + ext;

		if (albaFileExists(imageFileDiff))
			albaRemoveFile(imageFileDiff);
		if (albaFileExists(imageFileNew))
			albaRemoveFile(imageFileNew);

		if (!result)
		{
			imageWriter->SetInputData(imageMath->GetOutput());
			imageWriter->SetFileName(imageFileDiff);
			imageWriter->Write();
			imageWriter->SetInputData(imgToComp);
			imageWriter->SetFileName(imageFileNew);
			imageWriter->Write();

			albaLogMessage("CompareImages has found differences. File %s stored.", imageFileNew.GetCStr());
		}


		// End visualization control
		vtkDEL(imageMath);
		vtkDEL(imageReader);
		albaString assertionMessage;
		assertionMessage.Printf("Image comparison failed:\n %s", imageFileStored.GetCStr());
		CPPUNIT_ASSERT_MESSAGE(assertionMessage.GetCStr(), result);
	}
	else
	{
		//First run storing file
		imageWriter->SetInputData(imgToComp);
		imageWriter->SetFileName(imageFileStored);
		imageWriter->Write();
	}

	vtkDEL(imageWriter);
}

//----------------------------------------------------------------------------
void albaTest::InitializeRenderWindow()
{
	vtkNEW(m_Renderer);
	vtkNEW(m_RenderWindow);
	vtkNEW(m_RenderWindowInteractor);

	m_Renderer->SetBackground(0.1, 0.1, 0.1);

	// Disable every kind of antialiasing.
	m_Renderer->UseFXAAOff();

	// Disable order-independent transparency.
	m_Renderer->UseDepthPeelingOff();

	m_RenderWindow->AddRenderer(m_Renderer);
	m_RenderWindow->SetSize(800, 600);
	m_RenderWindow->SetMultiSamples(0);

	// Render offscreen, so running the tests does not show any window.
	m_RenderWindow->OffScreenRenderingOn();

	m_RenderWindowInteractor->SetRenderWindow(m_RenderWindow);

	// Ensure an OpenGL context is created before rendering
	m_RenderWindow->Render();
}

//----------------------------------------------------------------------------
void albaTest::RenderData(vtkDataSet *data)
{
	vtkDataSetMapper *mapper = vtkDataSetMapper::New();
	mapper->ScalarVisibilityOn();
	mapper->SetInputData(data);

	vtkActor *actor = vtkActor::New();
	actor->SetMapper(mapper);

	m_Renderer->AddActor(actor);
	m_Renderer->ResetCamera();

	m_RenderWindow->Render();

	mapper->Delete();
	actor->Delete();
}

//----------------------------------------------------------------------------
albaString albaTest::GetTestDataDir(albaString suiteName)
{
	// <build dir>\Testing\<module>\<suite>, where <module> is the name of the test executable
	// without the "alba" prefix and the "Tests" suffix (albaGuiTests -> Gui, vtkALBATests -> vtkALBA)
	char exePath[MAX_PATH];
	GetModuleFileNameA(NULL, exePath, MAX_PATH);
	albaString module = albaString::BaseName(exePath);
	module.Erase(module.FindLastChr('.'));
	if (module.EndsWith("Tests"))
		module.Erase(module.Length() - 5);
	if (module.StartsWith("alba"))
		module.Erase(0, 3);

	albaString testDataFolder = albaString(ALBA_BUILD_DIR) + "/Testing/" + module + "/" + suiteName;
	testDataFolder.Replace('/', '\\');

	if (!albaDirExists(testDataFolder))
		albaCreateDir(testDataFolder);

	return testDataFolder;
}
