/*=========================================================================

 Program: ALBA (Agile Library for Biomedical Applications)
 Module: albaOpImporterScancoImageIOTest
 Authors: Gianluigi Crimi

 Copyright (c) BIC
 All rights reserved. See Copyright.txt or


 This software is distributed WITHOUT ANY WARRANTY; without even
 the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR
 PURPOSE.  See the above copyright notice for more information.

=========================================================================*/

#ifndef CPP_UNIT_albaOpImporterScancoImageIOTest_H
#define CPP_UNIT_albaOpImporterScancoImageIOTest_H

#include "albaTest.h"

class vtkImageData;

/** Test for albaOpImporterScancoImageIO: the ISQ files are written by the test */
class albaOpImporterScancoImageIOTest : public albaTest
{
public:
  CPPUNIT_TEST_SUITE( albaOpImporterScancoImageIOTest );
  CPPUNIT_TEST( TestImportISQ );
  CPPUNIT_TEST( TestImportISQToHU );
  CPPUNIT_TEST( TestImportTruncatedISQ );
  CPPUNIT_TEST( TestImportCroppedISQ );
  CPPUNIT_TEST( TestImportCroppedISQWholeRows );
  CPPUNIT_TEST_SUITE_END();

protected:
  /** dimensions, spacing and values of an uncompressed ISQ file */
  void TestImportISQ();

  /** with a mu scaling the values are converted in HU, the whole volume */
  void TestImportISQToHU();

  /** a truncated file gives an error and no volume */
  void TestImportTruncatedISQ();
  /** a crop extent with a part of the rows reads only those voxels and moves the origin */
  void TestImportCroppedISQ();
  /** a crop extent with whole rows reads them directly, the values are converted in HU */
  void TestImportCroppedISQWholeRows();

  /** writes a 4x3x2 ISQ file with the values i*10, only the first numValues of them */
  void WriteISQ(const char *fileName, int muScaling, int numValues);

  /** imports the file under a group, cropped if cropExtent is given, returns the result of the import and the imported data or NULL */
  int Import(const char *fileName, vtkImageData *&data, int *cropExtent = NULL);
};

#endif
