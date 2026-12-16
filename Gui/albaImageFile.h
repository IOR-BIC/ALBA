/*=========================================================================

 Program: ALBA (Agile Library for Biomedical Applications)
 Module: albaImageFile
 Authors: Gianluigi Crimi

 Copyright (c) BIC
 All rights reserved. See Copyright.txt or


 This software is distributed WITHOUT ANY WARRANTY; without even
 the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR
 PURPOSE.  See the above copyright notice for more information.

=========================================================================*/
#ifndef __albaImageFile_h
#define __albaImageFile_h

#include "albaDefines.h"

class wxImage;

/** albaImageFile - read image files (TIFF, PNG, JPEG, BMP, ...).
  Not a GUI class: it is in albaGui because it is implemented with wxWidgets,
  and its interface exposes no wx type (see albaGUIDecl.h).
  Load() the file, then allocate a buffer of GetWidth()*GetHeight()*3 bytes and fill it with GetRGB(). */
class ALBA_EXPORT albaImageFile
{
public:
  albaImageFile();
  ~albaImageFile();

  /** Load an image file; return false if the file cannot be read */
  bool Load(const char *fileName);

  /** Size of the loaded image, 0 if no image is loaded */
  int GetWidth();
  int GetHeight();

  /** Write into buffer the red, green and blue bytes of each pixel of the loaded image:
    GetWidth()*GetHeight()*3 bytes, row by row from the bottom row, as in VTK images */
  void GetRGB(unsigned char *buffer);

protected:
  wxImage *m_Image; ///< loaded image

private:
  albaImageFile(const albaImageFile&); // not implemented
  void operator=(const albaImageFile&); // not implemented
};

#endif
