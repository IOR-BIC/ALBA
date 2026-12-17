/*=========================================================================

 Program: ALBA (Agile Library for Biomedical Applications)
 Module: albaZipArchiveTest
 Authors: Gianluigi Crimi

 Copyright (c) BIC
 All rights reserved. See Copyright.txt or


 This software is distributed WITHOUT ANY WARRANTY; without even
 the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR
 PURPOSE.  See the above copyright notice for more information.

=========================================================================*/

#ifndef __CPP_UNIT_albaZipArchiveTest_H__
#define __CPP_UNIT_albaZipArchiveTest_H__

#include "albaTest.h"

#include <string>

class albaZipArchiveTest : public albaTest
{
public:
  CPPUNIT_TEST_SUITE( albaZipArchiveTest );
  CPPUNIT_TEST( TestDynamicAllocation );
  CPPUNIT_TEST( TestWriteAndReadEntry );
  CPPUNIT_TEST( TestReadMissingEntry );
  CPPUNIT_TEST( TestReadMissingArchive );
  CPPUNIT_TEST( TestWriteWithoutCreate );
  CPPUNIT_TEST( TestExtractAllFromFolder );
  CPPUNIT_TEST( TestExtractAllFromRoot );
  CPPUNIT_TEST_SUITE_END();

protected:
  void TestDynamicAllocation();
  void TestWriteAndReadEntry();
  void TestReadMissingEntry();
  void TestReadMissingArchive();
  void TestWriteWithoutCreate();
  void TestExtractAllFromFolder();
  void TestExtractAllFromRoot();

  /** Write an archive with the given entries (name and text content) into the test data folder, return its full name */
  albaString WriteArchive(const char *archiveName, const char **entryNames, const char **contents, int count);

  /** Return the content of a file, "" if it cannot be read */
  std::string ReadFile(const char *filename);
};

#endif
