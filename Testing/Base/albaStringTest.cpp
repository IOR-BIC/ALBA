/*=========================================================================

 Program: ALBA (Agile Library for Biomedical Applications)
 Module: albaStringTest
 Authors: Marco Petrone, Stefano Perticoni
 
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
#include "albaStringTest.h"
#include "albaString.h"
#include <iostream>

void albaStringTest::Test()
{
  // Test multiple string features with a single test 
  // instead of writing several test cases... this is more handy

  // create a text string and a numerical string
  albaString hello = "Hello World";
  albaString number(150.2567890123456); // 16 digits precision
  
  // streaming towards standard output
  std::cout<<hello.GetCStr()<<std::endl;
  std::cout<<number.GetCStr()<<std::endl;

  // test the contents and the length of the numerical string
  CPPUNIT_ASSERT(number=="150.2567890123456");
  CPPUNIT_ASSERT(hello.Length()==11);
  
  // try the concatenation of albaString's
  albaString italy = " and Italy";
  
  // this concatenates two strings to the 'tmp' string
  albaString tmp;
  tmp << hello << italy;
  CPPUNIT_ASSERT(tmp=="Hello World and Italy");

  // test query functions
  CPPUNIT_ASSERT(tmp.EndsWith("Italy"));
  CPPUNIT_ASSERT(tmp.StartsWith("Hello"));
  CPPUNIT_ASSERT(tmp.FindFirst("and")==12);

  // test concatenation of (const char *)
  albaString tmp2 = "Ciao";
  tmp2 << " Bel" << " Mondo!";

  CPPUNIT_ASSERT(tmp2 == "Ciao Bel Mondo!");

  albaString tmp3 = "Numbers = ";
  tmp3 << (long)10 << " " << (float).12345671 << " " << (double).12345678901234561;
  CPPUNIT_ASSERT(tmp3 == "Numbers = 10 0.1234567 0.1234567890123456");
  
  // test copy  feature
  albaString copy=tmp;

  CPPUNIT_ASSERT(tmp==copy);
  CPPUNIT_ASSERT(tmp.GetCStr()!=copy.GetCStr());
  
  //test ExtractPathName()
  albaString f = "C:\\dir1\\dir2\\file.ext";
  albaString path = "C:\\dir1\\dir2";
  f.ExtractPathName();
  CPPUNIT_ASSERT(f == path);

  // test erase feature
  tmp.Erase(6,15);
  CPPUNIT_ASSERT(tmp=="Hello Italy");

  tmp.Erase(5);
  CPPUNIT_ASSERT(tmp=="Hello");

  // test the FindLast function to find last occurrence of the "Hello" string.
  tmp<<" everybody";
  tmp<<italy;
  tmp<<". Hello!";
  
  CPPUNIT_ASSERT(tmp.FindLast("Hello")==(tmp.Length()-albaString::Length("Hello!")));
  
  // test single character accessor 
  CPPUNIT_ASSERT(tmp[tmp.FindLast("Hello")]=='H');

  // test += operator
  albaString red_box="The Red";
  red_box+=" Box";

  CPPUNIT_ASSERT(red_box=="The Red Box");

  // test alphabetical comparison
  albaString num5=5;
  albaString num1=1;
  albaString num10=10;

  CPPUNIT_ASSERT(num1<num5);
  CPPUNIT_ASSERT(num5>num1);
  CPPUNIT_ASSERT(num5>num10); // alphabetical order, not numerical!
  
  // some extra comparison. Notice the "a" string is not copied!
  albaCString achar="a";
  albaCString bchar="ab";
  CPPUNIT_ASSERT(achar<="a");
  CPPUNIT_ASSERT(achar>="a");
  CPPUNIT_ASSERT(achar<bchar);
  CPPUNIT_ASSERT(bchar>achar);

  // test the referencing mechansim of albaString. Notice albaCString is
  // equivalent to albaString::Set() 
  const char *char_str="const string";
  albaCString test_str(char_str);

  CPPUNIT_ASSERT(char_str==test_str.GetCStr()); // No memory copy!

  test_str << " not overwritten!"; 
  
  // trying to modify a const string makes the string to be automatically
  // copied and the final string memory is different.
  CPPUNIT_ASSERT(char_str!=test_str.GetCStr());
  CPPUNIT_ASSERT(test_str=="const string not overwritten!");

  // test with another kind of modification
  albaCString const_str(char_str);
  const_str.Erase(6,7);
  CPPUNIT_ASSERT(const_str.GetCStr()!=char_str);
  CPPUNIT_ASSERT(const_str=="const ring"); // test contents  
}

//----------------------------------------------------------------------------
void albaStringTest::TestToLower()
{
  albaString str = "Mixed CASE 12";
  str.ToLower();
  CPPUNIT_ASSERT(str == "mixed case 12");

  // a string referencing a constant is copied before the change
  const char *constStr = "CONST";
  albaCString cstr(constStr);
  cstr.ToLower();
  CPPUNIT_ASSERT(cstr == "const");
  CPPUNIT_ASSERT(strcmp(constStr, "CONST") == 0);

  albaString empty;
  empty.ToLower();
  CPPUNIT_ASSERT(empty.IsEmpty());
}
//----------------------------------------------------------------------------
void albaStringTest::TestTokenize()
{
  std::vector<albaString> tokens = albaString("a/bb/c").Tokenize("/");
  CPPUNIT_ASSERT(tokens.size() == 3);
  CPPUNIT_ASSERT(tokens[0] == "a" && tokens[1] == "bb" && tokens[2] == "c");

  // empty tokens are returned, except the one at the end
  tokens = albaString("/a//b/").Tokenize("/");
  CPPUNIT_ASSERT(tokens.size() == 4);
  CPPUNIT_ASSERT(tokens[0] == "" && tokens[1] == "a" && tokens[2] == "" && tokens[3] == "b");

  // more delimiters
  tokens = albaString("a,b;c").Tokenize(",;");
  CPPUNIT_ASSERT(tokens.size() == 3 && tokens[2] == "c");

  // only white space delimiters: empty tokens are skipped
  tokens = albaString("  a \t b  ").Tokenize(" \t");
  CPPUNIT_ASSERT(tokens.size() == 2);
  CPPUNIT_ASSERT(tokens[0] == "a" && tokens[1] == "b");

  CPPUNIT_ASSERT(albaString("").Tokenize("/").empty());
  CPPUNIT_ASSERT(albaString("abc").Tokenize("/").size() == 1);
}
//----------------------------------------------------------------------------
void albaStringTest::TestToUpper()
{
  albaString str = "Mixed case 12";
  str.ToUpper();
  CPPUNIT_ASSERT(str == "MIXED CASE 12");

  // a string referencing a constant is copied before the change
  const char *constStr = "const";
  albaCString cstr(constStr);
  cstr.ToUpper();
  CPPUNIT_ASSERT(cstr == "CONST");
  CPPUNIT_ASSERT(strcmp(constStr, "const") == 0);
}
//----------------------------------------------------------------------------
void albaStringTest::TestToDouble()
{
  double value = 7;
  CPPUNIT_ASSERT(albaString("-1.5e2").ToDouble(value) && value == -150);
  CPPUNIT_ASSERT(albaString("0003").ToDouble(value) && value == 3);

  // not a number: the value is not changed
  CPPUNIT_ASSERT(!albaString("1.5x").ToDouble(value) && value == 3);
  CPPUNIT_ASSERT(!albaString("").ToDouble(value) && value == 3);
}
//----------------------------------------------------------------------------
void albaStringTest::TestAfterAndBefore()
{
  albaString str = "slice_0012.raw";
  CPPUNIT_ASSERT(str.AfterFirst('_') == "0012.raw");
  CPPUNIT_ASSERT(str.AfterLast('.') == "raw");
  CPPUNIT_ASSERT(str.BeforeFirst('.') == "slice_0012");
  CPPUNIT_ASSERT(str.BeforeLast('_') == "slice");

  albaString path = "a.b.c";
  CPPUNIT_ASSERT(path.AfterFirst('.') == "b.c");
  CPPUNIT_ASSERT(path.AfterLast('.') == "c");
  CPPUNIT_ASSERT(path.BeforeFirst('.') == "a");
  CPPUNIT_ASSERT(path.BeforeLast('.') == "a.b");

  // character not found: the whole string after the last and before the first, an empty string otherwise
  CPPUNIT_ASSERT(path.AfterFirst('/') == "");
  CPPUNIT_ASSERT(path.AfterLast('/') == "a.b.c");
  CPPUNIT_ASSERT(path.BeforeFirst('/') == "a.b.c");
  CPPUNIT_ASSERT(path.BeforeLast('/') == "");

  // character at the ends
  CPPUNIT_ASSERT(albaString(".ab.").AfterLast('.') == "");
  CPPUNIT_ASSERT(albaString(".ab.").BeforeFirst('.') == "");
}
//----------------------------------------------------------------------------
void albaStringTest::TestReplaceSubstring()
{
  albaString str = "a b  c";
  str.Replace(" ", "\t");
  CPPUNIT_ASSERT(str == "a\tb\t\tc");

  str = "slice_0012.raw";
  str.Replace("0012", "100");
  CPPUNIT_ASSERT(str == "slice_100.raw");

  // longer replacement, more occurrences
  str = "xyx";
  str.Replace("x", "abc");
  CPPUNIT_ASSERT(str == "abcyabc");

  // not found, or empty strings: nothing changes
  str.Replace("z", "w");
  CPPUNIT_ASSERT(str == "abcyabc");
  str.Replace("", "w");
  CPPUNIT_ASSERT(str == "abcyabc");
  albaString empty;
  empty.Replace("a", "b");
  CPPUNIT_ASSERT(empty.IsEmpty());

  // removal
  str.Replace("abc", "");
  CPPUNIT_ASSERT(str == "y");
}
//----------------------------------------------------------------------------
void albaStringTest::TestFindChr()
{
  albaString str = "a/b/c";
  CPPUNIT_ASSERT(str.FindChr('/') == 1);
  CPPUNIT_ASSERT(str.FindLastChr('/') == 3);
  CPPUNIT_ASSERT(str.FindChr('a') == 0);
  CPPUNIT_ASSERT(str.FindLastChr('c') == 4);

  // not found, also in long strings at any address
  CPPUNIT_ASSERT(str.FindChr('\\') == -1);
  CPPUNIT_ASSERT(str.FindLastChr('\\') == -1);
  for (int i = 0; i < 100; i++)
  {
    albaString longStr = albaString::Format("C:/folder%d/subfolder/file%d.txt", i, i);
    CPPUNIT_ASSERT(longStr.FindChr('\\') == -1 && longStr.FindLastChr('\\') == -1);
  }

  CPPUNIT_ASSERT(albaString().FindChr('a') == -1);
  CPPUNIT_ASSERT(albaString().FindLastChr('a') == -1);
}
