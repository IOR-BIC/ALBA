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

#ifndef __CPP_UNIT_albaDeclTest_H__
#define __CPP_UNIT_albaDeclTest_H__

#include "albaTest.h"

/** Test of the file and folder functions of albaDecl */
class albaDeclTest : public albaTest
{
  CPPUNIT_TEST_SUITE( albaDeclTest );
  CPPUNIT_TEST( TestSplitFileName );
  CPPUNIT_TEST( TestWorkingDirectory );
  CPPUNIT_TEST_SUITE_END();

  protected:
    void TestSplitFileName();
    void TestWorkingDirectory();
};

#endif
