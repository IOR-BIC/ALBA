/*=========================================================================

 Program: ALBA (Agile Library for Biomedical Applications)
 Module: vtkALBATIFFReader
 Authors: Gianluigi Crimi

 Copyright (c) BIC
 All rights reserved. See Copyright.txt or


 This software is distributed WITHOUT ANY WARRANTY; without even
 the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR
 PURPOSE.  See the above copyright notice for more information.

=========================================================================*/
#include "albaConfigure.h"
#include "albaDefines.h"

#include "vtkALBATIFFReader.h"
#include "vtkObjectFactory.h"
#include "vtkImageData.h"

#include "albaImageFile.h"


vtkStandardNewMacro(vtkALBATIFFReader);

//----------------------------------------------------------------------------
// This function reads data from a TIFF file with albaImageFile when the standard
// VTK reader does not provide valid scalar data.
void vtkALBATIFFReader::ExecuteDataWithInformation(
	vtkDataObject *out,
	vtkInformation *outInfo)
{
	Superclass::ExecuteDataWithInformation(out, outInfo);

	vtkImageData *outputImg = GetOutput();
	if (outputImg == NULL)
	{
		return;
	}

	double scalarRange[2];
	outputImg->GetScalarRange(scalarRange);

	if (scalarRange[0] != 0.0 || scalarRange[1] != 0.0)
	{
		return;
	}

	albaImageFile image;
	if (!image.Load(FileName))
	{
		albaErrorMacro("Cannot read TIFF file:" << FileName);
		return;
	}

	int width = image.GetWidth();
	int height = image.GetHeight();
	if (width <= 0 || height <= 0)
	{
		albaErrorMacro("TIFF image has invalid dimensions: " << FileName);
		return;
	}

	outputImg->SetExtent(0, width - 1, 0, height - 1, 0, 0);
	outputImg->AllocateScalars(VTK_UNSIGNED_CHAR, 3);

	// the RGB pixels are written directly into the scalars, from the bottom row as VTK expects
	image.GetRGB((unsigned char *)outputImg->GetScalarPointer());
}

//----------------------------------------------------------------------------
vtkALBATIFFReader::vtkALBATIFFReader()
{
}

//----------------------------------------------------------------------------
vtkALBATIFFReader::~vtkALBATIFFReader()
{
}
