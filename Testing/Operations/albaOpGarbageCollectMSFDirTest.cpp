/*=========================================================================

 Program: ALBA (Agile Library for Biomedical Applications)
 Module: albaOpGarbageCollectMSFDirTest
 Authors: Stefano Perticoni
 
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
#include "albaOpGarbageCollectMSFDirTest.h"
#include "albaOpGarbageCollectMSFDir.h"

#include "albaVME.h"
#include "albaVMERoot.h"
#include "albaVMEStorage.h"
#include "albaVMEFactory.h"
#include "albaVMESurface.h"
#include "albaVMEVolume.h"
#include "albaDataVector.h"
#include "albaVMEItem.h"
#include "vtkObject.h"

//---------------------------------------------------------
void albaOpGarbageCollectMSFDirTest::TestOpRun()
//---------------------------------------------------------
{
  // Create useless files to be removed by the garbage collector
  albaString sourceFile1 = albaString(ALBA_DATA_ROOT) + "\\Test_GarbageCollectMSFDir\\TestMSF\\TestMSF.6.vtk";
  CPPUNIT_ASSERT(albaFileExists(sourceFile1));

  albaString targetFakeFile1 = albaString(ALBA_DATA_ROOT) + "\\Test_GarbageCollectMSFDir\\TestMSF\\Alien.vtk";
  albaCopyFile(sourceFile1, targetFakeFile1);
  CPPUNIT_ASSERT(albaFileExists(targetFakeFile1));

  albaString sourceFile2 = albaString(ALBA_DATA_ROOT) + "\\Test_GarbageCollectMSFDir\\TestMSF\\TestMSF.54.vtk";
  CPPUNIT_ASSERT(albaFileExists(sourceFile2));

  albaString targetFakeFile2 = albaString(ALBA_DATA_ROOT) + "\\Test_GarbageCollectMSFDir\\TestMSF\\Klingon.VTK";
  albaCopyFile(sourceFile2, targetFakeFile2);
  CPPUNIT_ASSERT(albaFileExists(targetFakeFile2));

  vtkObject::GlobalWarningDisplayOff();

  albaVMEStorage *storageImport;
  storageImport = albaVMEStorage::New();
  // in order to create VME from storage I need the factory to be initialized
  albaVMEFactory::Initialize();
  storageImport->GetRoot()->SetName("root");
  storageImport->GetRoot()->Initialize();

  //Restore the MSF exported
  albaString msfFileNameOut = ALBA_DATA_ROOT;
  msfFileNameOut<<"\\Test_GarbageCollectMSFDir\\TestMSF\\TestMSF.msf";

  msfFileNameOut.Replace('/', '\\');
  storageImport->SetURL(msfFileNameOut);
  CPPUNIT_ASSERT ( storageImport->Restore() == ALBA_OK );

  albaOpGarbageCollectMSFDir *op = new albaOpGarbageCollectMSFDir();
  op->TestModeOn();
  op->SetInput(storageImport->GetRoot());
  op->OpRun();

  albaDEL(op);
  albaDEL(storageImport);

  CPPUNIT_ASSERT(albaFileExists(sourceFile1));
  CPPUNIT_ASSERT(albaFileExists(sourceFile2));
  CPPUNIT_ASSERT(!albaFileExists(targetFakeFile1));
  CPPUNIT_ASSERT(!albaFileExists(targetFakeFile2));
}

//---------------------------------------------------------
void albaOpGarbageCollectMSFDirTest::TestGarbageCollect()
//---------------------------------------------------------
{
  // Create useless files to be removed by the garbage collector
  albaString sourceFile1 = albaString(ALBA_DATA_ROOT) + "\\Test_GarbageCollectMSFDir\\TestMSF\\TestMSF.6.vtk";
  CPPUNIT_ASSERT(albaFileExists(sourceFile1));

  albaString targetFakeFile1 = albaString(ALBA_DATA_ROOT) + "\\Test_GarbageCollectMSFDir\\TestMSF\\Alien.vtk";
  albaCopyFile(sourceFile1, targetFakeFile1);
  CPPUNIT_ASSERT(albaFileExists(targetFakeFile1));

  albaString sourceFile2 = albaString(ALBA_DATA_ROOT) + "\\Test_GarbageCollectMSFDir\\TestMSF\\TestMSF.54.vtk";
  CPPUNIT_ASSERT(albaFileExists(sourceFile2));

  albaString targetFakeFile2 = albaString(ALBA_DATA_ROOT) + "\\Test_GarbageCollectMSFDir\\TestMSF\\Klingon.VTK";
  albaCopyFile(sourceFile2, targetFakeFile2);
  CPPUNIT_ASSERT(albaFileExists(targetFakeFile2));

  //To Eliminate VTK warning window
  vtkObject::GlobalWarningDisplayOff();

  albaVMEStorage *storageImport;
  storageImport = albaVMEStorage::New();
  // in order to create VME from storage I need the factory to be initialized
  albaVMEFactory::Initialize();
  storageImport->GetRoot()->SetName("root");
  storageImport->GetRoot()->Initialize();

  //Restore the MSF exported
  albaString msfFileNameOut = ALBA_DATA_ROOT;
  msfFileNameOut<<"\\Test_GarbageCollectMSFDir\\TestMSF\\TestMSF.msf";

  CPPUNIT_ASSERT(albaFileExists(msfFileNameOut));

  msfFileNameOut.Replace('/', '\\');
  storageImport->SetURL(msfFileNameOut);
  CPPUNIT_ASSERT ( storageImport->Restore() == ALBA_OK );

  albaOpGarbageCollectMSFDir *op = new albaOpGarbageCollectMSFDir();
  op->TestModeOn();
  op->SetInput(storageImport->GetRoot());
  int result = op->GarbageCollect();
  
  CPPUNIT_ASSERT(result == ALBA_OK);

  CPPUNIT_ASSERT(albaFileExists(sourceFile1));
  CPPUNIT_ASSERT(albaFileExists(sourceFile2));
  CPPUNIT_ASSERT(!albaFileExists(targetFakeFile1));
  CPPUNIT_ASSERT(!albaFileExists(targetFakeFile2));

  albaDEL(op);
  albaDEL(storageImport);
}
