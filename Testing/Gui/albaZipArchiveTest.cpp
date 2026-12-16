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

#include "albaDefines.h"
//----------------------------------------------------------------------------
// NOTE: Every CPP file in the ALBA must include "albaDefines.h" as first.
// This force to include Window,wxWidgets and VTK exactly in this order.
// Failing in doing this will result in a run-time error saying:
// "Failure#0: The value of ESP was not properly saved across a function call"
//----------------------------------------------------------------------------

#include <cppunit/config/SourcePrefix.h>
#include "albaZipArchiveTest.h"
#include "albaZipArchive.h"
#include "albaDecl.h"

#include <fstream>
#include <sstream>
#include <algorithm>

static const char *FIRST_TEXT = "First file content";
static const char *SECOND_TEXT = "Second file content, a bit longer than the first one";

//----------------------------------------------------------------------------
albaString albaZipArchiveTest::WriteArchive(const char *archiveName, const char **entryNames, const char **contents, int count)
{
	albaString archive = GET_TEST_DATA_DIR() + "\\" + archiveName;
	if (albaFileExists(archive))
		albaRemoveFile(archive);

	albaZipArchive zip;
	CPPUNIT_ASSERT(zip.Create(archive));
	for (int i = 0; i < count; i++)
		CPPUNIT_ASSERT(zip.AddEntry(entryNames[i], contents[i], (unsigned long)strlen(contents[i])));
	CPPUNIT_ASSERT(zip.Close());
	CPPUNIT_ASSERT(albaFileExists(archive));

	return archive;
}

//----------------------------------------------------------------------------
std::string albaZipArchiveTest::ReadFile(const char *filename)
{
	std::ifstream in(filename, std::ios_base::binary);
	if (!in)
		return "";
	std::ostringstream content;
	content << in.rdbuf();
	return content.str();
}

//----------------------------------------------------------------------------
void albaZipArchiveTest::TestDynamicAllocation()
{
	albaZipArchive *zip = new albaZipArchive();
	delete zip;
}

//----------------------------------------------------------------------------
void albaZipArchiveTest::TestWriteAndReadEntry()
{
	const char *names[] = { "first.txt", "dir/second.txt" };
	const char *contents[] = { FIRST_TEXT, SECOND_TEXT };
	albaString archive = WriteArchive("WriteRead.zip", names, contents, 2);

	const char *data = NULL;
	unsigned long size = 0;
	CPPUNIT_ASSERT(albaZipArchive::ReadEntry(archive, "first.txt", data, size) == ALBA_OK);
	CPPUNIT_ASSERT(data != NULL);
	CPPUNIT_ASSERT(std::string(data, size) == FIRST_TEXT);
	delete[] data;

	// the entry name is given in the local format: the backslash is converted
	data = NULL;
	size = 0;
	CPPUNIT_ASSERT(albaZipArchive::ReadEntry(archive, "dir\\second.txt", data, size) == ALBA_OK);
	CPPUNIT_ASSERT(data != NULL);
	CPPUNIT_ASSERT(std::string(data, size) == SECOND_TEXT);
	delete[] data;
}

//----------------------------------------------------------------------------
void albaZipArchiveTest::TestReadMissingEntry()
{
	const char *names[] = { "first.txt" };
	const char *contents[] = { FIRST_TEXT };
	albaString archive = WriteArchive("MissingEntry.zip", names, contents, 1);

	// a missing entry leaves data and size unchanged
	const char *data = NULL;
	unsigned long size = 123;
	CPPUNIT_ASSERT(albaZipArchive::ReadEntry(archive, "missing.txt", data, size) == ALBA_OK);
	CPPUNIT_ASSERT(data == NULL);
	CPPUNIT_ASSERT(size == 123);
}

//----------------------------------------------------------------------------
void albaZipArchiveTest::TestReadMissingArchive()
{
	albaString archive = GET_TEST_DATA_DIR() + "\\NotExisting.zip";
	if (albaFileExists(archive))
		albaRemoveFile(archive);

	const char *data = NULL;
	unsigned long size = 0;
	CPPUNIT_ASSERT(albaZipArchive::ReadEntry(archive, "first.txt", data, size) == ALBA_ERROR);
	CPPUNIT_ASSERT(data == NULL);
}

//----------------------------------------------------------------------------
void albaZipArchiveTest::TestWriteWithoutCreate()
{
	albaZipArchive zip;
	CPPUNIT_ASSERT(!zip.AddEntry("first.txt", FIRST_TEXT, (unsigned long)strlen(FIRST_TEXT)));
	CPPUNIT_ASSERT(!zip.Close());
}

//----------------------------------------------------------------------------
void albaZipArchiveTest::TestExtractAllFromFolder()
{
	// the entries are inside a folder with the archive name
	const char *names[] = { "FolderArchive/first.txt", "FolderArchive/second.txt" };
	const char *contents[] = { FIRST_TEXT, SECOND_TEXT };
	albaString archive = WriteArchive("FolderArchive.zip", names, contents, 2);

	albaString dir = GET_TEST_DATA_DIR();
	albaString first = dir + "\\first.txt";
	albaString second = dir + "\\second.txt";
	albaRemoveFile(first);
	albaRemoveFile(second);

	std::vector<albaString> extracted = albaZipArchive::ExtractAll(archive);

	// the files are extracted into the archive folder, their full names are returned
	CPPUNIT_ASSERT(extracted.size() == 2);
	CPPUNIT_ASSERT(std::find(extracted.begin(), extracted.end(), first) != extracted.end());
	CPPUNIT_ASSERT(std::find(extracted.begin(), extracted.end(), second) != extracted.end());
	CPPUNIT_ASSERT(ReadFile(first) == FIRST_TEXT);
	CPPUNIT_ASSERT(ReadFile(second) == SECOND_TEXT);

	albaRemoveFile(first);
	albaRemoveFile(second);
}

//----------------------------------------------------------------------------
void albaZipArchiveTest::TestExtractAllFromRoot()
{
	// no folder with the archive name: the entries in the archive root are extracted
	const char *names[] = { "rootFirst.txt", "rootSecond.txt" };
	const char *contents[] = { FIRST_TEXT, SECOND_TEXT };
	albaString archive = WriteArchive("RootArchive.zip", names, contents, 2);

	albaString dir = GET_TEST_DATA_DIR();
	albaString first = dir + "\\rootFirst.txt";
	albaString second = dir + "\\rootSecond.txt";
	albaRemoveFile(first);
	albaRemoveFile(second);

	std::vector<albaString> extracted = albaZipArchive::ExtractAll(archive);

	CPPUNIT_ASSERT(extracted.size() == 2);
	CPPUNIT_ASSERT(std::find(extracted.begin(), extracted.end(), first) != extracted.end());
	CPPUNIT_ASSERT(std::find(extracted.begin(), extracted.end(), second) != extracted.end());
	CPPUNIT_ASSERT(ReadFile(first) == FIRST_TEXT);
	CPPUNIT_ASSERT(ReadFile(second) == SECOND_TEXT);

	albaRemoveFile(first);
	albaRemoveFile(second);
}
