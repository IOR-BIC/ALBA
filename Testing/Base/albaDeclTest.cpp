/*=========================================================================

 Program: ALBA (Agile Library for Biomedical Applications)
 Module: albaDeclTest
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

#include <cppunit/config/SourcePrefix.h>
#include "albaDeclTest.h"
#include "albaDecl.h"

//----------------------------------------------------------------------------
void albaDeclTest::TestSplitFileName()
{
  albaString path, name, ext;

  albaSplitFileName("C:\\data\\study.v1\\image.tiff", path, name, ext);
  CPPUNIT_ASSERT(path == "C:\\data\\study.v1" && name == "image" && ext == "tiff");

  // forward slashes, and only the last dot separates the extension
  albaSplitFileName("C:/data/archive.tar.gz", path, name, ext);
  CPPUNIT_ASSERT(path == "C:/data" && name == "archive.tar" && ext == "gz");

  // a path with only forward slashes and a long one with only backslashes
  albaSplitFileName("C:/Alba/ALBA/Testing/unittestData/Image/imageTest.jpg", path, name, ext);
  CPPUNIT_ASSERT(path == "C:/Alba/ALBA/Testing/unittestData/Image" && name == "imageTest" && ext == "jpg");
  albaSplitFileName("C:\\Alba\\ALBA\\Testing\\unittestData\\Image\\imageTest.jpg", path, name, ext);
  CPPUNIT_ASSERT(path == "C:\\Alba\\ALBA\\Testing\\unittestData\\Image" && name == "imageTest" && ext == "jpg");

  // no folder, no extension
  albaSplitFileName("readme", path, name, ext);
  CPPUNIT_ASSERT(path == "" && name == "readme" && ext == "");

  // only a folder
  albaSplitFileName("C:\\data\\", path, name, ext);
  CPPUNIT_ASSERT(path == "C:\\data" && name == "" && ext == "");

  // the output strings can be the input one
  albaString file = "C:\\data\\image.tiff";
  albaSplitFileName(file, path, file, ext);
  CPPUNIT_ASSERT(path == "C:\\data" && file == "image" && ext == "tiff");
}
//----------------------------------------------------------------------------
void albaDeclTest::TestWorkingDirectory()
{
  albaString previousDir = albaGetWorkingDirectory();
  CPPUNIT_ASSERT(!previousDir.IsEmpty());

  albaString testDir = GET_TEST_DATA_DIR();
  CPPUNIT_ASSERT(albaSetWorkingDirectory(testDir));

  albaString currentDir = albaGetWorkingDirectory();
  currentDir.ToLower();
  testDir.Replace('/', '\\');
  if (testDir.EndsWith("\\"))
    testDir.Erase(testDir.Length() - 1);
  testDir.ToLower();
  CPPUNIT_ASSERT(currentDir == testDir);

  CPPUNIT_ASSERT(albaSetWorkingDirectory(previousDir));
  CPPUNIT_ASSERT(albaGetWorkingDirectory() == previousDir);
}
