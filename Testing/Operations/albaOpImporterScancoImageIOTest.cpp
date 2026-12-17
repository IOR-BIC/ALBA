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

#include "albaDefines.h"
//----------------------------------------------------------------------------
// NOTE: Every CPP file in the ALBA must include "albaDefines.h" as first.
// This force to include Window,wxWidgets and VTK exactly in this order.
// Failing in doing this will result in a run-time error saying:
// "Failure#0: The value of ESP was not properly saved across a function call"
//----------------------------------------------------------------------------

#include <cppunit/config/SourcePrefix.h>
#include "albaOpImporterScancoImageIOTest.h"

#include "albaOpImporterScancoImageIO.h"
#include "albaVMEGroup.h"
#include "albaVMEVolumeGray.h"
#include "albaVMEOutput.h"

#include "vtkImageData.h"
#include "vtkPointData.h"
#include "vtkDataArray.h"

#include <fstream>

#define NUM_VALUES 24

//----------------------------------------------------------------------------
static void EncodeInt(char *dest, int value)
{
	for (int i = 0; i < 4; i++)
		dest[i] = (value >> (8 * i)) & 0xff;
}

//----------------------------------------------------------------------------
void albaOpImporterScancoImageIOTest::WriteISQ(const char *fileName, int muScaling, int numValues)
{
	char header[512];
	memset(header, 0, 512);
	memcpy(header, "CTDATA-HEADER_V1", 16);
	EncodeInt(header + 16, 3);					// data type
	int pixDim[3] = {4, 3, 2}, physDim[3] = {4000, 6000, 10000};	// physical dimensions in micron: spacing 1, 2, 5 mm
	for (int i = 0; i < 3; i++)
	{
		EncodeInt(header + 44 + 4 * i, pixDim[i]);
		EncodeInt(header + 56 + 4 * i, physDim[i]);
	}
	EncodeInt(header + 88, muScaling);
	EncodeInt(header + 508, 0);					// data offset: the data follow the 512 bytes header

	short values[NUM_VALUES];
	for (int i = 0; i < NUM_VALUES; i++)
		values[i] = i * 10;

	std::ofstream file(fileName, std::ios::binary);
	file.write(header, 512);
	file.write((char *)values, numValues * sizeof(short));
	file.close();
}

//----------------------------------------------------------------------------
int albaOpImporterScancoImageIOTest::Import(const char *fileName, vtkImageData *&data, int *cropExtent)
{
	albaVMEGroup *group;
	albaNEW(group);

	albaOpImporterScancoImageIO *importer = new albaOpImporterScancoImageIO();
	importer->TestModeOn();
	importer->SetInput(group);
	importer->SetFileName(fileName);
	if (cropExtent)
		importer->SetCropExtent(cropExtent);
	int result = importer->ImportFile();

	data = NULL;
	albaVMEVolumeGray *volume = group->GetNumberOfChildren() == 1 ? albaVMEVolumeGray::SafeDownCast(group->GetChild(0)) : NULL;
	if (volume)
	{
		volume->Update();
		data = vtkImageData::SafeDownCast(volume->GetOutput()->GetVTKData());
		data->Register(NULL);
	}

	cppDEL(importer);
	albaDEL(group);
	return result;
}

//----------------------------------------------------------------------------
void albaOpImporterScancoImageIOTest::TestImportISQ()
{
	albaString fileName = GET_TEST_DATA_DIR();
	fileName << "\\volume.isq";
	WriteISQ(fileName, 1, NUM_VALUES);

	vtkImageData *data;
	CPPUNIT_ASSERT(Import(fileName, data) == ALBA_OK);
	CPPUNIT_ASSERT(data);

	int dims[3];
	double spacing[3];
	data->GetDimensions(dims);
	data->GetSpacing(spacing);
	CPPUNIT_ASSERT(dims[0] == 4 && dims[1] == 3 && dims[2] == 2);
	CPPUNIT_ASSERT(spacing[0] == 1 && spacing[1] == 2 && spacing[2] == 5);

	vtkDataArray *scalars = data->GetPointData()->GetScalars();
	CPPUNIT_ASSERT(scalars->GetDataType() == VTK_SHORT);
	for (int i = 0; i < NUM_VALUES; i++)
		CPPUNIT_ASSERT(scalars->GetTuple1(i) == i * 10);

	data->Delete();
}

//----------------------------------------------------------------------------
void albaOpImporterScancoImageIOTest::TestImportISQToHU()
{
	albaString fileName = GET_TEST_DATA_DIR();
	fileName << "\\volumeHU.isq";
	int muScaling = 4096;
	WriteISQ(fileName, muScaling, NUM_VALUES);

	vtkImageData *data;
	CPPUNIT_ASSERT(Import(fileName, data) == ALBA_OK);
	CPPUNIT_ASSERT(data);

	// HU = value * 1000 / (MuWater * MuScaling) - 1000, MuWater is the default of the importer
	double slope = 1000.0 / (0.70329999923706055 * muScaling);
	vtkDataArray *scalars = data->GetPointData()->GetScalars();
	for (int i = 0; i < NUM_VALUES; i++)
		CPPUNIT_ASSERT(scalars->GetTuple1(i) == (short)(float)(i * 10 * slope - 1000));

	data->Delete();
}

//----------------------------------------------------------------------------
void albaOpImporterScancoImageIOTest::TestImportTruncatedISQ()
{
	albaString fileName = GET_TEST_DATA_DIR();
	fileName << "\\truncated.isq";
	WriteISQ(fileName, 1, NUM_VALUES / 2);

	vtkImageData *data;
	CPPUNIT_ASSERT(Import(fileName, data) == ALBA_ERROR);
	CPPUNIT_ASSERT(data == NULL);
}

//----------------------------------------------------------------------------
void albaOpImporterScancoImageIOTest::TestImportCroppedISQ()
{
	albaString fileName = GET_TEST_DATA_DIR();
	fileName << "\\cropped.isq";
	WriteISQ(fileName, 1, NUM_VALUES);

	// x 1-2, y 1-2, z 1 of the 4x3x2 volume
	int extent[6] = { 1, 2, 1, 2, 1, 1 };
	vtkImageData *data;
	CPPUNIT_ASSERT(Import(fileName, data, extent) == ALBA_OK);
	CPPUNIT_ASSERT(data);

	int dims[3];
	double origin[3];
	data->GetDimensions(dims);
	data->GetOrigin(origin);
	CPPUNIT_ASSERT(dims[0] == 2 && dims[1] == 2 && dims[2] == 1);
	// spacing 1, 2, 5 mm
	CPPUNIT_ASSERT(origin[0] == 1 && origin[1] == 2 && origin[2] == 5);

	// the value of the voxel x,y,z of the file is (z*12 + y*4 + x) * 10
	vtkDataArray *scalars = data->GetPointData()->GetScalars();
	int expected[4] = { 170, 180, 210, 220 };
	for (int i = 0; i < 4; i++)
		CPPUNIT_ASSERT(scalars->GetTuple1(i) == expected[i]);

	data->Delete();
}

//----------------------------------------------------------------------------
void albaOpImporterScancoImageIOTest::TestImportCroppedISQWholeRows()
{
	albaString fileName = GET_TEST_DATA_DIR();
	fileName << "\\croppedRows.isq";
	int muScaling = 4096;
	WriteISQ(fileName, muScaling, NUM_VALUES);

	// whole rows, y 1-2, both slices
	int extent[6] = { 0, 3, 1, 2, 0, 1 };
	vtkImageData *data;
	CPPUNIT_ASSERT(Import(fileName, data, extent) == ALBA_OK);
	CPPUNIT_ASSERT(data);

	int dims[3];
	data->GetDimensions(dims);
	CPPUNIT_ASSERT(dims[0] == 4 && dims[1] == 2 && dims[2] == 2);

	double slope = 1000.0 / (0.70329999923706055 * muScaling);
	vtkDataArray *scalars = data->GetPointData()->GetScalars();
	for (int z = 0, id = 0; z < 2; z++)
		for (int y = 1; y < 3; y++)
			for (int x = 0; x < 4; x++, id++)
				CPPUNIT_ASSERT(scalars->GetTuple1(id) == (short)(float)((z * 12 + y * 4 + x) * 10 * slope - 1000));

	data->Delete();
}
