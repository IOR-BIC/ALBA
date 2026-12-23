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
#include "albaDefines.h"
#include "albaIncludeWX.h"

#include "albaImageFile.h"

#include <wx/image.h>

//----------------------------------------------------------------------------
albaImageFile::albaImageFile()
{
	m_Image = new wxImage();
}

//----------------------------------------------------------------------------
albaImageFile::~albaImageFile()
{
	delete m_Image;
}

//----------------------------------------------------------------------------
bool albaImageFile::Load(const char *fileName)
{
	// add the handlers of all the image formats, the ones already present are not added again
	wxInitAllImageHandlers();

	if (m_Image->LoadFile(wxString(fileName, wxConvUTF8), wxBITMAP_TYPE_ANY) && m_Image->IsOk() && m_Image->GetData() != NULL)
		return true;

	m_Image->Destroy();
	return false;
}

//----------------------------------------------------------------------------
int albaImageFile::GetWidth()
{
	return m_Image->IsOk() ? m_Image->GetWidth() : 0;
}

//----------------------------------------------------------------------------
int albaImageFile::GetHeight()
{
	return m_Image->IsOk() ? m_Image->GetHeight() : 0;
}

//----------------------------------------------------------------------------
void albaImageFile::GetRGB(unsigned char *buffer)
{
	int rowSize = GetWidth() * 3;
	int height = GetHeight();
	unsigned char *data = m_Image->GetData();

	// wxImage rows start from the top-left corner: copy them from the last row of the buffer
	for (int y = 0; y < height; y++)
		memcpy(buffer + (height - 1 - y) * rowSize, data + y * rowSize, rowSize);
}
