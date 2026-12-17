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
#ifndef __albaZipArchive_h
#define __albaZipArchive_h

#include "albaDefines.h"
#include "albaString.h"

#include <vector>

class albaZipArchiveWriter;

/** albaZipArchive - read and write zip archives.
  Not a GUI class: it is in albaGui because it is implemented with wxWidgets,
  and its interface exposes no wx type (see albaGUIDecl.h).
  Writing: Create() the archive, AddEntry() for each file, Close().
  Reading: the static ReadEntry() and ExtractAll(). */
class ALBA_EXPORT albaZipArchive
{
public:
  albaZipArchive();
  ~albaZipArchive();

  /** Create a new archive file, to be written with AddEntry(); return false on error */
  bool Create(const char *filename);

  /** Write an entry with the given name and data into the archive created with Create(); return false on error */
  bool AddEntry(const char *entryName, const void *data, unsigned long size);

  /** Complete and close the archive; return false on error */
  bool Close();

  /** Read the entry with the given name (local file name format) from an archive.
    If the entry is found, data is allocated with new[] (to be deleted by the caller) and size is set,
    otherwise data and size are not changed. Return ALBA_ERROR if the archive cannot be opened, else ALBA_OK. */
  static int ReadEntry(const char *archive, const char *entryName, const char *&data, unsigned long &size);

  /** Extract the files of an archive into outDir (the archive folder if empty). The files are searched
    inside the folder with the archive name, or else in the archive root. Return the full names of the
    extracted files. */
  static std::vector<albaString> ExtractAll(albaString zipFile, albaString outDir = "");

protected:
  albaZipArchiveWriter *m_Writer; ///< wx streams of the archive being written

private:
  albaZipArchive(const albaZipArchive&); // not implemented
  void operator=(const albaZipArchive&); // not implemented
};

#endif
