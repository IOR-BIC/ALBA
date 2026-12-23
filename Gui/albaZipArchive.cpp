/*=========================================================================

 Program: ALBA (Agile Library for Biomedical Applications)
 Module: albaZipArchive
 Authors: Matteo Giacomoni, Gianluigi Crimi

 Copyright (c) BIC
 All rights reserved. See Copyright.txt or


 This software is distributed WITHOUT ANY WARRANTY; without even
 the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR
 PURPOSE.  See the above copyright notice for more information.

=========================================================================*/
#include "albaDefines.h"
#include "albaIncludeWX.h"

#include "albaZipArchive.h"

#include <wx/zipstrm.h>
#include <wx/wfstream.h>
#include <wx/filename.h>

#include <fstream>

//----------------------------------------------------------------------------
// wx streams of an archive being written
class albaZipArchiveWriter
{
public:
	albaZipArchiveWriter(const char *filename) : m_Out(filename), m_Zip(m_Out) {}

	wxFileOutputStream m_Out;
	wxZipOutputStream m_Zip;
};

//----------------------------------------------------------------------------
albaZipArchive::albaZipArchive()
{
	m_Writer = NULL;
}

//----------------------------------------------------------------------------
albaZipArchive::~albaZipArchive()
{
	delete m_Writer;
}

//----------------------------------------------------------------------------
bool albaZipArchive::Create(const char *filename)
{
	delete m_Writer;
	m_Writer = new albaZipArchiveWriter(filename);
	if (!m_Writer->m_Out || !m_Writer->m_Zip)
	{
		delete m_Writer;
		m_Writer = NULL;
		return false;
	}
	return true;
}

//----------------------------------------------------------------------------
bool albaZipArchive::AddEntry(const char *entryName, const void *data, unsigned long size)
{
	if (m_Writer == NULL)
		return false;
	wxZipOutputStream &zip = m_Writer->m_Zip;
	if (!zip.PutNextEntry(entryName, wxDateTime::Now(), size) || !zip.Write(data, size))
		return false;
	return zip.LastWrite() == size;
}

//----------------------------------------------------------------------------
bool albaZipArchive::Close()
{
	if (m_Writer == NULL)
		return false;
	bool res = m_Writer->m_Zip.Close() && m_Writer->m_Out.Close();
	delete m_Writer;
	m_Writer = NULL;
	return res;
}

//----------------------------------------------------------------------------
int albaZipArchive::ReadEntry(const char *archive, const char *entryName, const char *&data, unsigned long &size)
{
  wxFileInputStream in(archive);
  wxZipInputStream zip(in);
  if (!in || !zip)
    return ALBA_ERROR;
  wxZipEntry *entry = NULL;
  // convert the local name we are looking for into the internal format
  wxString name = wxZipEntry::GetInternalName(entryName);

  // call GetNextEntry() until the required internal name is found
  // to be re-factored for efficiency reasons.
  do 
  {
    if (entry)
    {
      delete entry;
      entry = NULL;
    }
    entry = zip.GetNextEntry();
  } while(entry != NULL && entry->GetInternalName() != name);

  if (entry != NULL) 
  {
    // read the entry's data...
    size = entry->GetSize();
    char *buffer = new char[size];
    zip.Read(buffer, size);
    data = buffer;
    delete entry;
    entry = NULL;
  }
  
  return ALBA_OK;
}

//----------------------------------------------------------------------------
std::vector<albaString> albaZipArchive::ExtractAll(albaString file, albaString outDir)
//----------------------------------------------------------------------------
{
	std::vector<albaString> filesCreated;

	wxString dir, archiveName;
	wxFileName::SplitPath(file.GetCStr(), &dir, &archiveName, NULL);
	if (!outDir.IsEmpty())
		dir = outDir.GetCStr();
	if (dir.IsEmpty())
		return filesCreated;

	// the files inside the folder with the archive name are extracted, or else the files in the archive root
	bool inFolder = false;
	{
		wxFileInputStream in(file.GetCStr());
		wxZipInputStream zip(in);
		if (!in || !zip)
			return filesCreated;
		wxZipEntry *entry;
		while (!inFolder && (entry = zip.GetNextEntry()) != NULL)
		{
			wxFileName entryName(entry->GetName());
			inFolder = !entry->IsDir() && entryName.GetDirCount() == 1 && entryName.GetDirs()[0].IsSameAs(archiveName, false);
			delete entry;
		}
	}

	wxFileInputStream in(file.GetCStr());
	wxZipInputStream zip(in);
	if (!in || !zip)
		return filesCreated;

	wxZipEntry *entry;
	while ((entry = zip.GetNextEntry()) != NULL)
	{
		wxFileName entryName(entry->GetName());
		bool extract;
		if (inFolder)
			extract = entryName.GetDirCount() == 1 && entryName.GetDirs()[0].IsSameAs(archiveName, false);
		else
			extract = entryName.GetDirCount() == 0;

		if (extract && !entry->IsDir())
		{
			// read the entry's data and write it into the archive folder
			wxString outFile = dir + "\\" + entryName.GetFullName();
			std::ofstream out(outFile.ToAscii(), std::ios_base::binary);
			char buffer[4096];
			while (zip.CanRead())
			{
				zip.Read(buffer, sizeof(buffer));
				out.write(buffer, zip.LastRead());
			}
			out.close();
			filesCreated.push_back(outFile.ToAscii());
		}
		delete entry;
	}

	return filesCreated;
}
