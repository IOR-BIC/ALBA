/*=========================================================================

Program: ALBA (Agile Library for Biomedical Applications)
Module: albaOpImporterScancoImageIO
Authors: Gianlugi Crimi

Copyright (c) BIC
All rights reserved. See Copyright.txt or


This software is distributed WITHOUT ANY WARRANTY; without even
the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR
PURPOSE.  See the above copyright notice for more information.

This file is an adaption to ALBA/VTK of https://github.com/InsightSoftwareConsortium/ITK/tree/main/Modules/IO/IOScanco/src
=========================================================================*/
/*=========================================================================
 *
 *  Copyright NumFOCUS
 *
 *  Licensed under the Apache License, Version 2.0 (the "License");
 *  you may not use this file except in compliance with the License.
 *  You may obtain a copy of the License at
 *
 *         https://www.apache.org/licenses/LICENSE-2.0.txt
 *
 *  Unless required by applicable law or agreed to in writing, software
 *  distributed under the License is distributed on an "AS IS" BASIS,
 *  WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 *  See the License for the specific language governing permissions and
 *  limitations under the License.
 *
 *=========================================================================*/
/*=========================================================================

  Program: DICOM for VTK

  Copyright (c) 2015 David Gobbi
  All rights reserved.
  See Copyright.txt or http://dgobbi.github.io/bsd3.txt for details.

     This software is distributed WITHOUT ANY WARRANTY; without even
     the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR
     PURPOSE.  See the above copyright notice for more information.

=========================================================================*/

#include "albaGUIDecl.h"
#include "albaOpImporterScancoImageIO.h"
#include "albaProgressBarHelper.h"
#include "vtkImageData.h"
#include "vtkPointData.h"
#include "vtkDataArray.h"
#include "albaTagArray.h"
#include "albaVMEVolumeGray.h"
#include "albaGUI.h"
#include "albaGUIWizardPageNew.h"
#include "albaGUILutPreset.h"
#include "albaToolDICOMImporter.h"
#include "albaPositionalEventRouter.h"
#include "albaViewVTK.h"
#include "albaRWI.h"
#include "vtkLookupTable.h"
#include "vtkPlaneSource.h"
#include "vtkPolyDataMapper.h"
#include "vtkTexture.h"
#include "vtkActor.h"
#include "vtkRenderer.h"
#include "wx\filename.h"

#define DIM_NUM 3

//----------------------------------------------------------------------------
albaCxxTypeMacro(albaOpImporterScancoImageIO);

//----------------------------------------------------------------------------
albaOpImporterScancoImageIO::albaOpImporterScancoImageIO(const albaString &label)
{
	m_OpType = OPTYPE_IMPORTER;
	m_Label = label;
	m_Canundo = true;
	m_EnableAccept = true;
	m_HeaderInitialized = false;
	m_HeaderSize = 0;
	m_RawHeader = NULL;
	m_TagArray = NULL;
  m_Origin[0] = m_Origin[1] = m_Origin[2] = 0;
	SetWildc("Scanco ISQ (*.isq)|*.isq|Scanco AIM (*.aim)|*.aim");

	m_CropEnabled = false;
	for (int i = 0; i < 6; i++)
		m_CropExtent[i] = m_SliceBounds[i] = 0;
	m_ZCropBounds[0] = m_ZCropBounds[1] = 0;
	m_CurrentSlice = 0;
	m_SliceRange[0] = m_SliceRange[1] = m_SliceSubRange[0] = m_SliceSubRange[1] = 0;

	m_Wizard = NULL;
	m_CropPage = NULL;
	m_CropGui = NULL;
	m_CropTool = NULL;
	m_OldSelectedView = NULL;

	m_SliceImage = NULL;
	m_SliceLookupTable = NULL;
	m_SlicePlane = NULL;
	m_SliceMapper = NULL;
	m_SliceTexture = NULL;
	m_SliceActor = NULL;
  m_PBHelper = NULL;
}

//----------------------------------------------------------------------------
albaOpImporterScancoImageIO::~albaOpImporterScancoImageIO()
{
	DeleteCropWizard();
  delete[] this->m_RawHeader;
}

//----------------------------------------------------------------------------
int albaOpImporterScancoImageIO::CheckVersion(const char header[16])
{
  int fileType = 0;

  if (strncmp(header, "CTDATA-HEADER_V1", 16) == 0)
  {
    fileType = 1;
  }
  else if (strcmp(header, "AIMDATA_V030   ") == 0)
  {
    fileType = 3;
  }
  else
  {
    int preHeaderSize = DecodeInt(header);
    int imageHeaderSize = DecodeInt(header + 4);
    if (preHeaderSize == 20 && imageHeaderSize == 140)
    {
      fileType = 2;
    }
  }

  return fileType;
}

//----------------------------------------------------------------------------
int albaOpImporterScancoImageIO::DecodeInt(const void * data)
{
  const auto * cp = static_cast<const unsigned char *>(data);
  return (cp[0] | (cp[1] << 8) | (cp[2] << 16) | (cp[3] << 24));
}

//----------------------------------------------------------------------------
void albaOpImporterScancoImageIO::EncodeInt(int data, void * target)
{
  auto * targetAsUnsignedChar = static_cast<unsigned char *>(target);
  targetAsUnsignedChar[0] = (unsigned char)(data);
  targetAsUnsignedChar[1] = (unsigned char)(data >> 8);
  targetAsUnsignedChar[2] = (unsigned char)(data >> 16);
  targetAsUnsignedChar[3] = (unsigned char)(data >> 24);
}

//----------------------------------------------------------------------------
float albaOpImporterScancoImageIO::DecodeFloat(const void * data)
{
  const auto * cp = static_cast<const unsigned char *>(data);
  // different ordering and exponent bias than IEEE 754 float
  union
  {
    float        f;
    unsigned int i;
  } v;
  v.i = (cp[0] << 16) | (cp[1] << 24) | cp[2] | (cp[3] << 8);
  return 0.25 * v.f;
}

//----------------------------------------------------------------------------
double albaOpImporterScancoImageIO::DecodeDouble(const void * data)
{
  // different ordering and exponent bias than IEEE 754 double
  const auto * cp = static_cast<const unsigned char *>(data);
  union
  {
    double   d;
    uint64_t l;
  } v;
  unsigned int l1, l2;
  l1 = (cp[0] << 16) | (cp[1] << 24) | cp[2] | (cp[3] << 8);
  l2 = (cp[4] << 16) | (cp[5] << 24) | cp[6] | (cp[7] << 8);
  v.l = (static_cast<uint64_t>(l1) << 32) | l2;
  return v.d * 0.25;
}

//----------------------------------------------------------------------------
void albaOpImporterScancoImageIO::DecodeDate(const void * data, int &year, int &month, int &day, int &hour, int &minute, int &second, int &millis)
{
  // This is the offset between the astronomical "Julian day", which counts
  // days since January 1, 4713BC, and the "VMS epoch", which counts from
  // November 17, 1858:
  const uint64_t julianOffset = 2400001;
  const uint64_t millisPerSecond = 1000;
  const uint64_t millisPerMinute = 60 * 1000;
  const uint64_t millisPerHour = 3600 * 1000;
  const uint64_t millisPerDay = 3600 * 24 * 1000;

  // Read the date as a long integer with units of 1e-7 seconds
  int      d1 = DecodeInt(data);
  int      d2 = DecodeInt(static_cast<const char *>(data) + 4);
  uint64_t tVMS = d1 + (static_cast<uint64_t>(d2) << 32);
  uint64_t time = tVMS / 10000 + julianOffset * millisPerDay;

  int y, m, d;
  int julianDay = static_cast<int>(time / millisPerDay);
  time -= millisPerDay * julianDay;

  // Gregorian calendar starting from October 15, 1582
  // This algorithm is from Henry F. Fliegel and Thomas C. Van Flandern
  int ell, n, i, j;
  ell = julianDay + 68569;
  n = (4 * ell) / 146097;
  ell = ell - (146097 * n + 3) / 4;
  i = (4000 * (ell + 1)) / 1461001;
  ell = ell - (1461 * i) / 4 + 31;
  j = (80 * ell) / 2447;
  d = ell - (2447 * j) / 80;
  ell = j / 11;
  m = j + 2 - (12 * ell);
  y = 100 * (n - 49) + i + ell;

  // Return the result
  year = y;
  month = m;
  day = d;
  hour = static_cast<int>(time / millisPerHour);
  time -= hour * millisPerHour;
  minute = static_cast<int>(time / millisPerMinute);
  time -= minute * millisPerMinute;
  second = static_cast<int>(time / millisPerSecond);
  time -= second * millisPerSecond;
  millis = static_cast<int>(time);
}

//----------------------------------------------------------------------------
void albaOpImporterScancoImageIO::EncodeDate(void * target)
{
  time_t currentTimeUnix;
  std::time(&currentTimeUnix);
  const uint64_t currentTimeVMS = currentTimeUnix * 10000000 + 3506716800;

  const int d1 = (int)currentTimeVMS;
  const int d2 = (int)(currentTimeVMS >> 32);
  EncodeInt(d1, target);
  EncodeInt(d2, static_cast<char *>(target) + 4);
}

//----------------------------------------------------------------------------
albaOp* albaOpImporterScancoImageIO::Copy()
{
	albaOpImporterScancoImageIO *cp = new albaOpImporterScancoImageIO(m_Label);
	cp->m_FileName = m_FileName;
	return cp;
}

//----------------------------------------------------------------------------
void albaOpImporterScancoImageIO::OpRun()
{
	albaString f;
	if (m_FileName.IsEmpty())
	{
		f = albaGetOpenFile(albaGetLastUserFolder(), m_Wildc, _("Choose SCANCO file"));
		m_FileName = f;
	}

	int result = OP_RUN_CANCEL;
	if (!m_FileName.IsEmpty())
	{
		if (ReadImageInformation() == ALBA_ERROR)
		{
			if (!this->m_TestMode)
				albaMessage(_("Unsupported file format"), _("I/O Error"), wxICON_ERROR);
		}
		else
		{
			// only the uncompressed files can be read one slice at a time
			int wizardResult = OP_RUN_OK;
			if (m_Compression == 0 && !m_TestMode)
				wizardResult = RunCropWizard();

			if (wizardResult == OP_RUN_OK)
			{
				if (BuildVolume() == ALBA_OK)
					result = OP_RUN_OK;
				else if (!this->m_TestMode)
					albaMessage(_("Unable to read the file"), _("I/O Error"), wxICON_ERROR);
			}
		}
	}

	OpStop(result);
}

//----------------------------------------------------------------------------
void albaOpImporterScancoImageIO::SetCropExtent(int extent[6])
{
	for (int i = 0; i < 6; i++)
		m_CropExtent[i] = extent[i];
	m_CropEnabled = true;
}

//----------------------------------------------------------------------------
void albaOpImporterScancoImageIO::OnEvent(albaEventBase *alba_event)
{
	if (albaEvent *e = albaEvent::SafeDownCast(alba_event))
	{
		switch (e->GetId())
		{
			case ID_SCAN_SLICE:
				ShowSlice(m_CurrentSlice);
				break;
			case ID_RANGE_MODIFIED:
				OnZCropModified();
				break;
			case albaGUIWizard::ALBA_WIZARD_CHANGED_PAGE:
				CameraReset();
				break;
			case albaGUIWizard::ALBA_WIZARD_CHANGE_PAGE:
				break;
			default:
				Superclass::OnEvent(alba_event);
		}
	}
}

//----------------------------------------------------------------------------
int albaOpImporterScancoImageIO::RunCropWizard()
{
	m_Wizard = new albaGUIWizard(_("SCANCO Importer"));
	m_Wizard->SetListener(this);

	CreateSlicePipeline();

	m_CropPage = new albaGUIWizardPageNew(m_Wizard, albaWIZARDUSEGUI | albaWIZARDUSERWI, true);
	m_CropPage->SetListener(this);

	// the middle slice usually shows the sample better than the first one
	m_CurrentSlice = m_Dims[2] / 2;
	m_ZCropBounds[0] = 0;
	m_ZCropBounds[1] = m_Dims[2] - 1;

	m_CropGui = new albaGUI(this);
	m_CropGui->Slider(ID_SCAN_SLICE, _("Slice #"), &m_CurrentSlice, 0, m_Dims[2] - 1, "", true);
	m_CropGui->Enable(ID_SCAN_SLICE, m_Dims[2] > 1);
	m_CropPage->AddGuiLowerLeft(m_CropGui);

	// the view of the page is selected while it is shown: the mouse and the interaction work on it
	m_OldSelectedView = GetViewManager()->GetSelectedView();
	if (m_Input)
		m_CropPage->GetView()->VmeSelect(m_Input, true); // the view GUI, built by the side bar, needs the selected VME
	m_CropPage->GetRWI()->m_RenFront->AddActor(m_SliceActor);

	albaNEW(m_CropTool);
	m_CropTool->SetListener(this);
	m_CropTool->SetRenderer(m_CropPage->GetView()->GetFrontRenderer());
	m_CropTool->OperateOnlyOn(m_CropPage->GetView()->GetRWI());

	m_Wizard->SetFirstPage(m_CropPage);
	m_CropPage->SetZCropBounds(m_ZCropBounds[0], m_ZCropBounds[1]);

	ShowSlice(m_CurrentSlice);

	// the plane shows the slice from the origin, as the rectangle of the crop tool
	m_SlicePlane->SetOrigin(0, 0, 0);
	m_SlicePlane->SetPoint1(m_SliceBounds[1] - m_SliceBounds[0], 0, 0);
	m_SlicePlane->SetPoint2(0, m_SliceBounds[3] - m_SliceBounds[2], 0);
	m_CropTool->SetSliceBounds(m_SliceBounds);

	GetPositionalEventRouter()->PushTool(m_CropTool);
	
	// the first render happens before the wizard has its final size: render again once it is shown
	m_Wizard->CallAfter([this]() { CameraReset(); });

	int result = OP_RUN_CANCEL;
	if (m_Wizard->Run())
	{
		CalculateCropExtent();
		result = OP_RUN_OK;
	}

	DeleteCropWizard();

	return result;
}

//----------------------------------------------------------------------------
void albaOpImporterScancoImageIO::CreateSlicePipeline()
{
	vtkNEW(m_SliceImage);
	vtkNEW(m_SliceLookupTable);
	vtkNEW(m_SliceTexture);
	vtkNEW(m_SlicePlane);
	vtkNEW(m_SliceMapper);
	vtkNEW(m_SliceActor);

	// the slice has the size and the spacing of the file, its origin is 0 as the rectangle of the crop tool
	m_SliceImage->SetDimensions(m_Dims[0], m_Dims[1], 1);
	m_SliceImage->SetSpacing(m_Spacing[0], m_Spacing[1], 1);
	m_SliceImage->SetOrigin(0, 0, 0);
	m_SliceImage->AllocateScalars(m_ScalarsType, 1);
	m_SliceImage->GetBounds(m_SliceBounds);

	lutPreset(4, m_SliceLookupTable);

	m_SliceTexture->InterpolateOn();
	m_SliceTexture->SetInputData(m_SliceImage);
	m_SliceTexture->SetLookupTable(m_SliceLookupTable);
	m_SliceMapper->SetInputConnection(m_SlicePlane->GetOutputPort());
	m_SliceActor->SetMapper(m_SliceMapper);
	m_SliceActor->SetTexture(m_SliceTexture);
}

//----------------------------------------------------------------------------
void albaOpImporterScancoImageIO::DeleteCropWizard()
{
	if (m_CropTool)
		GetPositionalEventRouter()->PopTool(m_CropTool);

	// the previous view is selected again before the view of the page is deleted
	if (m_CropPage)
	{
		GetLogicManager()->SelectView(m_OldSelectedView);
		m_CropPage->GetRWI()->m_RenFront->RemoveActor(m_SliceActor);
	}

	albaDEL(m_CropTool);
	cppDEL(m_CropGui);
	cppDEL(m_CropPage);
	cppDEL(m_Wizard);

	vtkDEL(m_SliceImage);
	vtkDEL(m_SliceLookupTable);
	vtkDEL(m_SliceTexture);
	vtkDEL(m_SlicePlane);
	vtkDEL(m_SliceMapper);
	vtkDEL(m_SliceActor);
}

//----------------------------------------------------------------------------
int albaOpImporterScancoImageIO::ReadSlice(int slice)
{
	vtkDataArray *scalars = m_SliceImage->GetPointData()->GetScalars();
	int extent[6] = { 0, (int)m_Dims[0] - 1, 0, (int)m_Dims[1] - 1, slice, slice };
	int result = ReadUncompressed(scalars->GetVoidPointer(0), extent);

	// a slice that cannot be read is shown empty
	if (result == ALBA_ERROR)
		scalars->Fill(0);
	scalars->Modified();
	m_SliceImage->Modified();

	return result;
}

//----------------------------------------------------------------------------
void albaOpImporterScancoImageIO::ShowSlice(int slice)
{
	ReadSlice(slice);

	// the windowing chosen by the user is kept, the range grows with the slices shown
	double sliceRange[2];
	m_SliceImage->GetScalarRange(sliceRange);
	if (m_SliceRange[0] == m_SliceRange[1])
	{
		m_SliceRange[0] = m_SliceSubRange[0] = sliceRange[0];
		m_SliceRange[1] = m_SliceSubRange[1] = sliceRange[1];
	}
	else
	{
		m_CropPage->GetWindowing(m_SliceRange, m_SliceSubRange);
		m_SliceRange[0] = MIN(m_SliceRange[0], sliceRange[0]);
		m_SliceRange[1] = MAX(m_SliceRange[1], sliceRange[1]);
	}

	m_SliceLookupTable->SetTableRange(m_SliceSubRange);
	m_SliceLookupTable->Build();
	m_SliceTexture->Modified();

	m_CropPage->UpdateWindowing(m_SliceRange, m_SliceSubRange);
}

//----------------------------------------------------------------------------
void albaOpImporterScancoImageIO::OnZCropModified()
{
	double zBounds[2];
	m_CropPage->GetZCropBounds(zBounds);
	m_ZCropBounds[0] = round(zBounds[0]);
	m_ZCropBounds[1] = round(zBounds[1]);

	if (m_CurrentSlice < m_ZCropBounds[0] || m_CurrentSlice > m_ZCropBounds[1])
	{
		m_CurrentSlice = m_CurrentSlice < m_ZCropBounds[0] ? m_ZCropBounds[0] : m_ZCropBounds[1];
		m_CropGui->Update();
		ShowSlice(m_CurrentSlice);
	}
}

//----------------------------------------------------------------------------
void albaOpImporterScancoImageIO::CameraReset()
{
	if (m_CropPage)
	{
		m_CropPage->UpdateWindowing(m_SliceRange, m_SliceSubRange);
		m_CropPage->GetRWI()->CameraReset();
	}
}

//----------------------------------------------------------------------------
void albaOpImporterScancoImageIO::CalculateCropExtent()
{
	double cropBounds[6];
	m_CropTool->GetPlaneBounds(cropBounds);

	// the rectangle is aligned to the voxels and kept inside the slice
	for (int i = 0; i < 2; i++)
	{
		int maxId = m_Dims[i] - 1;
		int minExt = round(cropBounds[2 * i] / m_Spacing[i]);
		int maxExt = round(cropBounds[2 * i + 1] / m_Spacing[i]);
		m_CropExtent[2 * i] = MAX(0, MIN(minExt, maxId));
		m_CropExtent[2 * i + 1] = MAX(m_CropExtent[2 * i], MIN(maxExt, maxId));
	}
	m_CropExtent[4] = m_ZCropBounds[0];
	m_CropExtent[5] = MAX(m_ZCropBounds[0], m_ZCropBounds[1]);

	m_CropEnabled = false;
	for (int i = 0; i < 3; i++)
		if (m_CropExtent[2 * i] != 0 || m_CropExtent[2 * i + 1] != m_Dims[i] - 1)
			m_CropEnabled = true;
}

//----------------------------------------------------------------------------
bool albaOpImporterScancoImageIO::CanReadFile(const char * filename)
{
  try
  {
    std::ifstream infile;
    infile.open(filename, std::ios::binary);

    bool canRead = false;
    if (infile.good())
    {
      // header is a 512 byte block
      char buffer[512];
      infile.read(buffer, 512);
      if (!infile.bad())
      {
        int fileType = CheckVersion(buffer);
        canRead = (fileType > 0);
      }
    }

    infile.close();

    return canRead;
  }
  catch (...) // file cannot be opened, access denied etc.
  {
    return false;
  }
}

//----------------------------------------------------------------------------
void albaOpImporterScancoImageIO::InitializeHeader()
{
  memset(this->m_Version, 0, 18);
  memset(this->m_PatientName, 0, 42);
  this->m_PatientIndex = 0;
  this->m_ScannerID = 0;
  memset(this->m_CreationDate, 0, 32);
  memset(this->m_ModificationDate, 0, 32);
  this->ScanDimensionsPixels[0] = 0;
  this->ScanDimensionsPixels[1] = 0;
  this->ScanDimensionsPixels[2] = 0;
  this->ScanDimensionsPhysical[0] = 0;
  this->ScanDimensionsPhysical[1] = 0;
  this->ScanDimensionsPhysical[2] = 0;
  this->m_SliceThickness = 0;
  this->m_SliceIncrement = 0;
  this->m_StartPosition = 0;
  this->m_EndPosition = 0;
  this->m_ZPosition = 0;
  this->m_DataRange[0] = 0;
  this->m_DataRange[1] = 0;
  this->m_MuScaling = 1.0;
  this->m_NumberOfSamples = 0;
  this->m_NumberOfProjections = 0;
  this->m_ScanDistance = 0;
  this->m_SampleTime = 0;
  this->m_ScannerType = 0;
  this->m_MeasurementIndex = 0;
  this->m_Site = 0;
  this->m_ReconstructionAlg = 0;
  this->m_ReferenceLine = 0;
  this->m_Energy = 0;
  this->m_Intensity = 0;

  this->m_RescaleType = 0;
  memset(this->m_RescaleUnits, 0, 18);
  memset(this->m_CalibrationData, 0, 66);
  this->m_RescaleSlope = 1.0;
  this->m_RescaleIntercept = 0.0;
  this->m_MuWater = 0.70329999923706055;

  this->m_Compression = 0;
  this->m_HeaderInitialized = true;
}

//----------------------------------------------------------------------------
void albaOpImporterScancoImageIO::StripString(char * dest, const char * source, size_t length)
{
  char * dp = dest;
  for (size_t i = 0; i < length && *source != '\0'; ++i)
  {
    *dp++ = *source++;
  }
  while (dp != dest && dp[-1] == ' ')
  {
    --dp;
  }
  *dp = '\0';
}

//----------------------------------------------------------------------------
void albaOpImporterScancoImageIO::PadString(char * dest, const char * source, size_t length)
{
  for (size_t i = 0; i < length && *source != '\0'; ++i)
  {
    *dest++ = *source++;
  }
  for (size_t i = 0; i < length; ++i)
  {
    *dest++ = ' ';
  }
}

//----------------------------------------------------------------------------
int albaOpImporterScancoImageIO::ReadISQHeader(std::ifstream * file, unsigned long bytesRead)
{
  if (bytesRead < 512)
  {
    return ALBA_ERROR;
  }

  char * h = this->m_RawHeader;
  StripString(this->m_Version, h, 16);
  h += 16;
  int dataType = DecodeInt(h);
  h += 4;
  const int numBytes = DecodeInt(h);
  h += 4;
  (void)numBytes;
  const int numBlocks = DecodeInt(h);
  h += 4;
  (void)numBlocks;
  this->m_PatientIndex = DecodeInt(h);
  h += 4;
  this->m_ScannerID = DecodeInt(h);
  h += 4;
  int year, month, day, hour, minute, second, milli;
  DecodeDate(h, year, month, day, hour, minute, second, milli);
  h += 8;
  int pixdim[3], physdim[3];
  pixdim[0] = DecodeInt(h);
  h += 4;
  pixdim[1] = DecodeInt(h);
  h += 4;
  pixdim[2] = DecodeInt(h);
  h += 4;
  physdim[0] = DecodeInt(h);
  h += 4;
  physdim[1] = DecodeInt(h);
  h += 4;
  physdim[2] = DecodeInt(h);
  h += 4;

  const bool isRAD = (dataType == 9 || physdim[2] == 0);

  if (isRAD) // RAD file
  {
    this->m_MeasurementIndex = DecodeInt(h);
    h += 4;
    this->m_DataRange[0] = DecodeInt(h);
    h += 4;
    this->m_DataRange[1] = DecodeInt(h);
    h += 4;
    this->m_MuScaling = DecodeInt(h);
    h += 4;
    StripString(this->m_PatientName, h, 40);
    h += 40;
    this->m_ZPosition = DecodeInt(h) * 1e-3;
    h += 4;
    /* unknown */ h += 4;
    this->m_SampleTime = DecodeInt(h) * 1e-3;
    h += 4;
    this->m_Energy = DecodeInt(h) * 1e-3;
    h += 4;
    this->m_Intensity = DecodeInt(h) * 1e-3;
    h += 4;
    this->m_ReferenceLine = DecodeInt(h) * 1e-3;
    h += 4;
    this->m_StartPosition = DecodeInt(h) * 1e-3;
    h += 4;
    this->m_EndPosition = DecodeInt(h) * 1e-3;
    h += 4;
    h += 88 * 4;
  }
  else // ISQ file or RSQ file
  {
    this->m_SliceThickness = DecodeInt(h) * 1e-3;
    h += 4;
    this->m_SliceIncrement = DecodeInt(h) * 1e-3;
    h += 4;
    this->m_StartPosition = DecodeInt(h) * 1e-3;
    h += 4;
    this->m_EndPosition = this->m_StartPosition + physdim[2] * 1e-3 * (pixdim[2] - 1) / pixdim[2];
    this->m_DataRange[0] = DecodeInt(h);
    h += 4;
    this->m_DataRange[1] = DecodeInt(h);
    h += 4;
    this->m_MuScaling = DecodeInt(h);
    h += 4;
    this->m_NumberOfSamples = DecodeInt(h);
    h += 4;
    this->m_NumberOfProjections = DecodeInt(h);
    h += 4;
    this->m_ScanDistance = DecodeInt(h) * 1e-3;
    h += 4;
    this->m_ScannerType = DecodeInt(h);
    h += 4;
    this->m_SampleTime = DecodeInt(h) * 1e-3;
    h += 4;
    this->m_MeasurementIndex = DecodeInt(h);
    h += 4;
    this->m_Site = DecodeInt(h);
    h += 4;
    this->m_ReferenceLine = DecodeInt(h) * 1e-3;
    h += 4;
    this->m_ReconstructionAlg = DecodeInt(h);
    h += 4;
    StripString(this->m_PatientName, h, 40);
    h += 40;
    this->m_Energy = DecodeInt(h) * 1e-3;
    h += 4;
    this->m_Intensity = DecodeInt(h) * 1e-3;
    h += 4;
    h += 83 * 4;
  }

  int dataOffset = DecodeInt(h);

  // fix m_SliceThickness and m_SliceIncrement if they were truncated
  if (physdim[2] != 0)
  {
    double computedSpacing = physdim[2] * 1e-3 / pixdim[2];
    if (fabs(computedSpacing - this->m_SliceThickness) < 1.1e-3)
    {
      this->m_SliceThickness = computedSpacing;
    }
    if (fabs(computedSpacing - this->m_SliceIncrement) < 1.1e-3)
    {
      this->m_SliceIncrement = computedSpacing;
    }
  }

  // Convert date information into a string
  month = ((month > 12 || month < 1) ? 0 : month);
  static const char * months[] = { "XXX", "JAN", "FEB", "MAR", "APR", "MAY", "JUN",
                                   "JUL", "AUG", "SEP", "OCT", "NOV", "DEC" };
  sprintf(this->m_CreationDate,
          "%d-%s-%d %02d:%02d:%02d.%03d",
          (day % 100),
          months[month],
          (year % 10000),
          (hour % 100),
          (minute % 100),
          (second % 100),
          (milli % 1000));
  sprintf(this->m_ModificationDate,
          "%d-%s-%d %02d:%02d:%02d.%03d",
          (day % 100),
          months[month],
          (year % 10000),
          (hour % 100),
          (minute % 100),
          (second % 100),
          (milli % 1000));

  // Perform a sanity check on the dimensions
  for (int i = 0; i < 3; ++i)
  {
    this->ScanDimensionsPixels[i] = pixdim[i];
    if (pixdim[i] < 1)
    {
      pixdim[i] = 1;
    }
    this->ScanDimensionsPhysical[i] = (isRAD ? physdim[i] * 1e-6 : physdim[i] * 1e-3);
    if (physdim[i] == 0)
    {
      physdim[i] = 1.0;
    }
  }

  for (unsigned int i = 0; i < DIM_NUM; ++i)
  {
    m_Dims[i]=pixdim[i];
		if (isRAD) // RAD file
		{
			if (i == 2)
				m_Spacing[i]= 1.0;
      else
				m_Spacing[i] = physdim[i] * 1e-6 / pixdim[i];
    }
    else
    {
			m_Spacing[i] = physdim[i] * 1e-3 / pixdim[i];
    }
    m_Origin[i] = 0.0;
  }

  //this->SetPixelType(VTK_SCALAR);
  m_ScalarsType=VTK_SHORT;

  // total header size
  const long headerSize = (dataOffset + 1) * 512;
  this->m_HeaderSize = headerSize;

  // read the rest of the header
  if (headerSize > bytesRead)
  {
    h = new char[headerSize];
    memcpy(h, this->m_RawHeader, bytesRead);
    delete[] this->m_RawHeader;
    this->m_RawHeader = h;
    file->read(h + bytesRead, headerSize - bytesRead);
    if (static_cast<unsigned long>(file->gcount()) < headerSize - bytesRead)
    {
      return ALBA_ERROR;
    }
  }

  // decode the extended header (lots of guesswork)
  if (headerSize >= 2048)
  {
    char * calHeader = nullptr;
    int    calHeaderSize = 0;
    h = this->m_RawHeader + 512;
    unsigned long hskip = 1;
    char *        headerName = h + 8;
    if (strncmp(headerName, "MultiHeader     ", 16) == 0)
    {
      h += 512;
      hskip += 1;
    }
    unsigned long hsize = 0;
    for (int i = 0; i < 4; ++i)
    {
      hsize = DecodeInt(h + i * 128 + 24);
      if ((1 + hskip + hsize) * 512 > headerSize)
      {
        break;
      }
      headerName = h + i * 128 + 8;
      if (strncmp(headerName, "Calibration     ", 16) == 0)
      {
        calHeader = this->m_RawHeader + (1 + hskip) * 512;
        calHeaderSize = hsize * 512;
      }
      hskip += hsize;
    }

    if (calHeader && calHeaderSize >= 1024)
    {
      h = calHeader;
      StripString(this->m_CalibrationData, h + 28, 64);
      // std::string calFile(h + 112, 256);
      // std::string s3(h + 376, 256);
      this->m_RescaleType = DecodeInt(h + 632);
      StripString(this->m_RescaleUnits, h + 648, 16);
      // std::string s5(h + 700, 16);
      // std::string calFilter(h + 772, 16);
      this->m_RescaleSlope = DecodeDouble(h + 664);
      this->m_RescaleIntercept = DecodeDouble(h + 672);
      this->m_MuWater = DecodeDouble(h + 688);
    }
  }

  // Include conversion to linear att coeff in the rescaling
  if (this->m_MuScaling > 1.0)
  {
    this->m_RescaleSlope /= this->m_MuScaling;
  }

  return ALBA_OK;
}

//----------------------------------------------------------------------------
int albaOpImporterScancoImageIO::ReadAIMHeader(std::ifstream * file, unsigned long bytesRead)
{
  if (bytesRead < 160)
  {
    return ALBA_ERROR;
  }

  char *        h = this->m_RawHeader;
  int           intSize = 0;
  unsigned long headerSize = 0;

  // True for AIM v030, False for AIM v020
  bool versionV030 = !strcmp(h, "AIMDATA_V030   ");

  if (versionV030)
  {
    // All header data is saved as 64-bit ints (8 bytes), except for the datatype which is a 32-bit int
    // AIMDATA_V030 data has 16-bits (2 bytes) extra at the front of the header for a string containing "AIMDATA_V030"
    intSize = 8;
    strcpy(this->m_Version, h);
    headerSize = 16;
    h += headerSize;
  }
  else
  {
    // All header data is saved as 32-bit ints (4 bytes), except for element size which is saved as a float
    intSize = 4;
    strcpy(this->m_Version, "AIMDATA_V020   ");
  }

  // Read the pre-header
  // AIM header is divided into 3 sections: a preheader, a struct containing volume info, and a processing log
  char * preheader = h;
  int    preheaderSize = DecodeInt(h);
  h += intSize;
  int structSize = DecodeInt(h);
  h += intSize;
  int logSize = DecodeInt(h);
  h += intSize;

  // read the rest of the header
  headerSize += preheaderSize + structSize + logSize;
  this->m_HeaderSize = headerSize;

  if (headerSize > bytesRead)
  {
    h = new char[headerSize];
    memcpy(h, this->m_RawHeader, bytesRead);
    preheader = h + (preheader - this->m_RawHeader);
    delete[] this->m_RawHeader;
    this->m_RawHeader = h;
    file->read(h + bytesRead, headerSize - bytesRead);
    if (static_cast<unsigned long>(file->gcount()) < headerSize - bytesRead)
    {
      return ALBA_ERROR;
    }
  }

  // decode the struct header
  h = preheader + preheaderSize;

  // The datatype value is stored as a 4 byte block for both AIM v020 and v030.
  // There are some extra bytes before the datatype:
  // 3 4-byte blocks for AIMDATA_V030
  // 5 4-byte blocks for AIMDATA_V020
  if (versionV030)
  {
    h += 12;
  }
  else
  {
    h += 20;
  }

  int dataType = DecodeInt(h);
  h += 4;

  // The struct contains the following data:
  // structValues[0] to structValues[2] = image position
  // structValues[3] to structValues[5] = image dimensions
  // structValues[6] to structValues[21] = 15 blocks of zeros
  int structValues[21];
  for (int & structValue : structValues)
  {
    structValue = DecodeInt(h);
    h += intSize;
  }

  // Element Size is float in AIMDATA_V020, but 64-bit int in AIMDATA_V030
  float elementSize[3];
  if (versionV030)
  {
    // AIMDATA_V030
    for (float & i : elementSize)
    {
      i = 1e-6 * DecodeInt(h);
      if (i == 0)
      {
        i = 1.0;
      }
      h += intSize;
    }
  }
  else
  {
    // AIMDATA_V020
    for (float & i : elementSize)
    {
      i = DecodeFloat(h);
      if (i == 0)
      {
        i = 1.0;
      }
      h += intSize;
    }
  }

  // number of components per pixel is 1 by default
  //this->SetPixelType(VTK_SCALAR);
  this->m_Compression = 0;

  // a limited selection of data types are supported
  // (only 0x00010001 (char) and 0x00020002 (short) are fully tested)
  switch (dataType)
  {
    case 0x00160001:
      m_ScalarsType=VTK_UNSIGNED_CHAR;
      break;
    case 0x000d0001:
			m_ScalarsType = VTK_UNSIGNED_CHAR;
      break;
    case 0x00120003:
      m_ScalarsType=VTK_UNSIGNED_CHAR;
      //this->SetPixelType(IOPixelEnum::VECTOR);
			albaLogMessage("Warning: VECTOR NOT MANAGED");
      break;
    case 0x00010001:
      m_ScalarsType=VTK_CHAR;
      break;
    case 0x00060003:
      m_ScalarsType=VTK_CHAR;
      //this->SetPixelType(IOPixelEnum::VECTOR);
			albaLogMessage("Warning: VECTOR NOT MANAGED");
      break;
    case 0x00170002:
      m_ScalarsType=VTK_UNSIGNED_SHORT;
      break;
    case 0x00020002:
      m_ScalarsType=VTK_SHORT;
      break;
    case 0x00030004:
      m_ScalarsType=VTK_INT;
      break;
    case 0x001a0004:
      m_ScalarsType=VTK_FLOAT;
      break;
    case 0x00150001:
      this->m_Compression = 0x00b2; // run-length compressed bits
      m_ScalarsType=VTK_CHAR;
      break;
    case 0x00080002:
      this->m_Compression = 0x00c2; // run-length compressed signed char
      m_ScalarsType=VTK_CHAR;
      break;
    case 0x00060001:
      this->m_Compression = 0x00b1; // packed bits
      m_ScalarsType=VTK_CHAR;
      break;
    default:
      albaErrorMacro("Unrecognized data type in AIM file: " << dataType);
  }

  for (unsigned int i = 0; i < DIM_NUM; ++i)
  {
    m_Dims[i]=structValues[3 + i];
    m_Spacing[i]= elementSize[i];
    // the origin will reflect the cropping of the data
    m_Origin[i] = elementSize[i] * structValues[i];
  }

  // decode the processing log
  h = preheader + preheaderSize + structSize;
  char * logEnd = h + logSize;

  while (h != logEnd && *h != '\0')
  {
    // skip newline and go to next line
    if (*h == '\n')
    {
      ++h;
    }

    // search for the end of this line
    char * lineEnd = h;
    while (lineEnd != logEnd && *lineEnd != '\n' && *lineEnd != '\0')
    {
      ++lineEnd;
    }

    // if not a comment, search for keys
    if (h != lineEnd && *h != '!' && (*lineEnd == '\n' || *lineEnd == '\0'))
    {
      // key and value are separated by multiple spaces
      char * key = h;
      while (h + 1 != lineEnd && (h[0] != ' ' || h[1] != ' '))
      {
        ++h;
      }
      // this gives the length of the key
      size_t keylen = h - key;
      // skip to the end of the spaces
      while (h != lineEnd && *h == ' ')
      {
        ++h;
      }
      // this is where the value starts
      char * value = h;
      size_t valuelen = lineEnd - value;
      // look for trailing spaces
      while (valuelen > 0 && (h[valuelen - 1] == ' ' || h[valuelen - 1] == '\r'))
      {
        --valuelen;
      }

      // convert into a std::string for convenience
      std::string skey(key, keylen);

      // check for known keys
      if (skey == "Time")
      {
        valuelen = (valuelen > 31 ? 31 : valuelen);
        strncpy(this->m_ModificationDate, value, valuelen);
        this->m_ModificationDate[valuelen] = '\0';
      }
      else if (skey == "Original Creation-Date")
      {
        valuelen = (valuelen > 31 ? 31 : valuelen);
        strncpy(this->m_CreationDate, value, valuelen);
        this->m_CreationDate[valuelen] = '\0';
      }
      else if (skey == "Orig-ISQ-Dim-p")
      {
        for (int & ScanDimensionsPixel : this->ScanDimensionsPixels)
        {
          ScanDimensionsPixel = strtol(value, &value, 10);
        }
      }
      else if (skey == "Orig-ISQ-Dim-um")
      {
        for (double & i : this->ScanDimensionsPhysical)
        {
          i = strtod(value, &value) * 1e-3;
        }
      }
      else if (skey == "Patient Name")
      {
        valuelen = (valuelen > 41 ? 41 : valuelen);
        strncpy(this->m_PatientName, value, valuelen);
        this->m_PatientName[valuelen] = '\0';
      }
      else if (skey == "Index Patient")
      {
        this->m_PatientIndex = strtol(value, nullptr, 10);
      }
      else if (skey == "Index Measurement")
      {
        this->m_MeasurementIndex = strtol(value, nullptr, 10);
      }
      else if (skey == "Site")
      {
        this->m_Site = strtol(value, nullptr, 10);
      }
      else if (skey == "Scanner ID")
      {
        this->m_ScannerID = strtol(value, nullptr, 10);
      }
      else if (skey == "Scanner type")
      {
        this->m_ScannerType = strtol(value, nullptr, 10);
      }
      else if (skey == "Position Slice 1 [um]")
      {
        this->m_StartPosition = strtod(value, nullptr) * 1e-3;
        this->m_EndPosition = this->m_StartPosition + elementSize[2] * (structValues[5] - 1);
      }
      else if (skey == "No. samples")
      {
        this->m_NumberOfSamples = strtol(value, nullptr, 10);
      }
      else if (skey == "No. projections per 180")
      {
        this->m_NumberOfProjections = strtol(value, nullptr, 10);
      }
      else if (skey == "Scan Distance [um]")
      {
        this->m_ScanDistance = strtod(value, nullptr) * 1e-3;
      }
      else if (skey == "Integration time [us]")
      {
        this->m_SampleTime = strtod(value, nullptr) * 1e-3;
      }
      else if (skey == "Reference line [um]")
      {
        this->m_ReferenceLine = strtod(value, nullptr) * 1e-3;
      }
      else if (skey == "Reconstruction-Alg.")
      {
        this->m_ReconstructionAlg = strtol(value, nullptr, 10);
      }
      else if (skey == "Energy [V]")
      {
        this->m_Energy = strtod(value, nullptr) * 1e-3;
      }
      else if (skey == "Intensity [uA]")
      {
        this->m_Intensity = strtod(value, nullptr) * 1e-3;
      }
      else if (skey == "Mu_Scaling")
      {
        this->m_MuScaling = strtol(value, nullptr, 10);
      }
      else if (skey == "Minimum data value")
      {
        this->m_DataRange[0] = strtod(value, nullptr);
      }
      else if (skey == "Maximum data value")
      {
        this->m_DataRange[1] = strtod(value, nullptr);
      }
      else if (skey == "Calib. default unit type")
      {
        this->m_RescaleType = strtol(value, nullptr, 10);
      }
      else if (skey == "Calibration Data")
      {
        valuelen = (valuelen > 64 ? 64 : valuelen);
        strncpy(this->m_CalibrationData, value, valuelen);
        this->m_CalibrationData[valuelen] = '\0';
      }
      else if (skey == "Density: unit")
      {
        valuelen = (valuelen > 16 ? 16 : valuelen);
        strncpy(this->m_RescaleUnits, value, valuelen);
        this->m_RescaleUnits[valuelen] = '\0';
      }
      else if (skey == "Density: slope")
      {
        this->m_RescaleSlope = strtod(value, nullptr);
      }
      else if (skey == "Density: intercept")
      {
        this->m_RescaleIntercept = strtod(value, nullptr);
      }
      else if (skey == "HU: mu water")
      {
        this->m_MuWater = strtod(value, nullptr);
      }
    }
    // skip to the end of the line
    h = lineEnd;
  }

  // Include conversion to linear att coeff in the rescaling
  if (this->m_MuScaling > 1.0)
  {
    this->m_RescaleSlope /= this->m_MuScaling;
  }

  // these items are not in the processing log
  this->m_SliceThickness = elementSize[2];
  this->m_SliceIncrement = elementSize[2];

  return ALBA_OK;
}

//----------------------------------------------------------------------------
int albaOpImporterScancoImageIO::ReadImageInformation()
{
  this->InitializeHeader();

  if (this->m_FileName.IsEmpty())
  {
    albaErrorMacro("FileName has not been set.");
		return ALBA_ERROR;
  }

  std::ifstream infile;
	infile.open(m_FileName.GetCStr(), std::ios::binary);

  // header is a 512 byte block
  this->m_RawHeader = new char[512];
  infile.read(this->m_RawHeader, 512);
  int           fileType = 0;
  unsigned long bytesRead = 0;
  if (!infile.bad())
  {
    bytesRead = static_cast<unsigned long>(infile.gcount());
    fileType = CheckVersion(this->m_RawHeader);
  }

  if (fileType == 0)
  {
    infile.close();
    albaErrorMacro("Unrecognized header in: " << m_FileName);
		return ALBA_ERROR;
  }

  if (fileType == 1)
  {
		if (this->ReadISQHeader(&infile, bytesRead) == ALBA_ERROR)
		{
			infile.close();
			return ALBA_ERROR;
		}
  }
  else
  {
		if (this->ReadAIMHeader(&infile, bytesRead) == ALBA_ERROR)
		{
			infile.close();
			return ALBA_ERROR;
		}
  }

  infile.close();

  // This code causes rescaling to Hounsfield units
  if (this->m_MuScaling > 1.0 && this->m_MuWater > 0)
  {
    // mu(voxel) = intensity(voxel) / m_MuScaling
    // HU(voxel) = mu(voxel) * 1000/m_MuWater - 1000
    // Or, HU(voxel) = intensity(voxel) * (1000 / m_MuWater * m_MuScaling) - 1000
    this->m_RescaleSlope = 1000.0 / (this->m_MuWater * this->m_MuScaling);
    this->m_RescaleIntercept = -1000.0;
  }

  this->PopulateMetaDataDictionary();

	return ALBA_OK;
}

//----------------------------------------------------------------------------
void albaOpImporterScancoImageIO::PopulateMetaDataDictionary()
{
	albaNEW(m_TagArray);
	 
	m_TagArray->SetTag("Version", this->m_Version);
	m_TagArray->SetTag("PatientName", this->m_PatientName);
	m_TagArray->SetTag("PatientIndex", this->m_PatientIndex);
	m_TagArray->SetTag("ScannerID", this->m_ScannerID);
	m_TagArray->SetTag("CreationDate", this->m_CreationDate);
	m_TagArray->SetTag("ModificationDate", this->m_ModificationDate);
	m_TagArray->SetTag("SliceThickness", this->m_SliceThickness);
	m_TagArray->SetTag("SliceIncrement", this->m_SliceIncrement);
  m_TagArray->SetTag(albaTagItem("DataRange", m_DataRange,2));
	m_TagArray->SetTag("MuScaling", this->m_MuScaling);
	m_TagArray->SetTag("NumberOfSamples", this->m_NumberOfSamples);
	m_TagArray->SetTag("NumberOfProjections", this->m_NumberOfProjections);
	m_TagArray->SetTag("ScanDistance", this->m_ScanDistance);
	m_TagArray->SetTag("SampleTime", this->m_SampleTime);
	m_TagArray->SetTag("ScannerType", this->m_ScannerType);
	m_TagArray->SetTag("MeasurementIndex", this->m_MeasurementIndex);
	m_TagArray->SetTag("Site", this->m_Site);
	m_TagArray->SetTag("ReconstructionAlg", this->m_ReconstructionAlg);
	m_TagArray->SetTag("ReferenceLine", this->m_ReferenceLine);
	m_TagArray->SetTag("Energy", this->m_Energy);
	m_TagArray->SetTag("Intensity", this->m_Intensity);
	m_TagArray->SetTag("RescaleType", this->m_RescaleType);
	m_TagArray->SetTag("RescaleUnits", this->m_RescaleUnits);
	m_TagArray->SetTag("CalibrationData", this->m_CalibrationData);
	m_TagArray->SetTag("RescaleSlope", this->m_RescaleSlope);
	m_TagArray->SetTag("RescaleIntercept", this->m_RescaleIntercept);
	m_TagArray->SetTag("MuWater", this->m_MuWater);
}

//----------------------------------------------------------------------------
size_t albaOpImporterScancoImageIO::GetScalarSize()
{
	switch (m_ScalarsType)
	{
		case VTK_CHAR:
		case VTK_SIGNED_CHAR:
			return sizeof(char);
			break;
		case VTK_UNSIGNED_CHAR:
			return sizeof(unsigned char);
			break;
		case VTK_SHORT:
			return sizeof(short);
			break;
		case VTK_UNSIGNED_SHORT:
			return sizeof(unsigned short);
			break;
		case VTK_INT:
			return sizeof(int);
			break;
		case VTK_UNSIGNED_INT:
			return sizeof(unsigned int);
			break;
		case VTK_FLOAT:
			return sizeof(float);
			break;
		default:
			albaLogMessage("Unrecognized data type in file: %d", m_ScalarsType);
			return sizeof(char);
			break;

	}
}

//----------------------------------------------------------------------------
int albaOpImporterScancoImageIO::ImportFile()
{
	if (ReadImageInformation() == ALBA_ERROR)
		return ALBA_ERROR;

	return BuildVolume();
}

//----------------------------------------------------------------------------
int albaOpImporterScancoImageIO::BuildVolume()
{
	m_PBHelper = new albaProgressBarHelper();
	m_PBHelper->SetTextMode(m_TestMode);
	m_PBHelper->InitProgressBar("Reading File...");
	m_PBHelper->UpdateProgressBar(10);

	vtkImageData *data;
	vtkNEW(data);

	// only the uncompressed files are cropped: the compressed ones are read as a whole
	bool crop = m_CropEnabled && m_Compression == 0;
	int extent[6] = { 0, (int)m_Dims[0] - 1, 0, (int)m_Dims[1] - 1, 0, (int)m_Dims[2] - 1 };
	if (crop)
		for (int i = 0; i < 6; i++)
			extent[i] = m_CropExtent[i];

	double origin[3];
	for (int i = 0; i < 3; i++)
		origin[i] = m_Origin[i] + extent[2 * i] * m_Spacing[i];

	data->SetDimensions(extent[1] - extent[0] + 1, extent[3] - extent[2] + 1, extent[5] - extent[4] + 1);
	data->SetOrigin(origin);
	data->SetSpacing(m_Spacing);

	data->AllocateScalars(m_ScalarsType,1);
	data->GetPointData()->GetScalars()->SetName("Scalars");

	void *buffer = data->GetPointData()->GetScalars()->GetVoidPointer(0);
	int readResult = (m_Compression == 0) ? ReadUncompressed(buffer, extent) : Read(buffer);
	if (readResult == ALBA_ERROR)
	{
		vtkDEL(data);
		albaDEL(m_TagArray);
		cppDEL(m_PBHelper);
		return ALBA_ERROR;
	}

	albaVMEVolumeGray *volume;
	albaNEW(volume);

	wxString path, name, ext;
	wxFileName::SplitPath(m_FileName.GetCStr(), &path, &name, &ext);
	
	volume->SetName(name.c_str());
	// the volume is owned only by this function: no copy, micro CT volumes can take several GB
	volume->SetDataByDetaching(data, 0);
	volume->GetTagArray()->DeepCopy(m_TagArray);
	volume->ReparentTo(m_Input);

	vtkDEL(data);
	albaDEL(volume);
	albaDEL(m_TagArray);
	cppDEL(m_PBHelper);
	return ALBA_OK;
}

//----------------------------------------------------------------------------
template <typename TBufferType> void albaOpImporterScancoImageIO::RescaleToHU(TBufferType * buffer, size_t size, double slope, double intercept)
{
  for (size_t i = 0; i < size; i++)
  {
    float bufferValue = static_cast<float>(buffer[i]);
    bufferValue = bufferValue * slope + intercept;
    buffer[i] = static_cast<TBufferType>(bufferValue);
  }
}

//----------------------------------------------------------------------------
void albaOpImporterScancoImageIO::RescaleBuffer(void *buffer, size_t size)
{
  // Convert the image to HU.
  // Only SHORT images have been tested.
  // Only the uncompressed images are densities: the compressed ones are binary or segmented images and are not converted
  if (this->m_RescaleSlope == 1.0 && this->m_RescaleIntercept == 0.0)
    return;

  switch (m_ScalarsType)
  {
    case VTK_CHAR:
    case VTK_SIGNED_CHAR:
      RescaleToHU(reinterpret_cast<char *>(buffer), size, this->m_RescaleSlope, this->m_RescaleIntercept);
      break;
    case VTK_UNSIGNED_CHAR:
      RescaleToHU(reinterpret_cast<unsigned char *>(buffer), size, this->m_RescaleSlope, this->m_RescaleIntercept);
      break;
    case VTK_SHORT:
      RescaleToHU(reinterpret_cast<short *>(buffer), size, this->m_RescaleSlope, this->m_RescaleIntercept);
      break;
    case VTK_UNSIGNED_SHORT:
      RescaleToHU(reinterpret_cast<unsigned short *>(buffer), size, this->m_RescaleSlope, this->m_RescaleIntercept);
      break;
    case VTK_INT:
      RescaleToHU(reinterpret_cast<int *>(buffer), size, this->m_RescaleSlope, this->m_RescaleIntercept);
      break;
    case VTK_UNSIGNED_INT:
      RescaleToHU(reinterpret_cast<unsigned int *>(buffer), size, this->m_RescaleSlope, this->m_RescaleIntercept);
      break;
    case VTK_FLOAT:
      RescaleToHU(reinterpret_cast<float *>(buffer), size, this->m_RescaleSlope, this->m_RescaleIntercept);
      break;
    default:
      albaLogMessage("Unrecognized data type in file: %d", m_ScalarsType);
  }
}

//----------------------------------------------------------------------------
int albaOpImporterScancoImageIO::ReadUncompressed(void *buffer, int extent[6])
{
	std::ifstream infile;
	infile.open(m_FileName.GetCStr(), std::ios::binary);
	if (!infile.good())
		return ALBA_ERROR;

	// the voxels are stored x first, then y, then z: each slice of the extent is a block of rows, read with one jump in the file
	size_t scalarSize = GetScalarSize();
	size_t rowSize = m_Dims[0] * scalarSize;
	size_t sliceSize = rowSize * m_Dims[1];
	size_t outRowSize = (extent[1] - extent[0] + 1) * scalarSize;
	size_t numRows = extent[3] - extent[2] + 1;
	size_t blockSize = rowSize * numRows;
	size_t outSliceVoxels = (extent[1] - extent[0] + 1) * numRows;
	int numSlices = extent[5] - extent[4] + 1;

	// with whole rows the block is read directly in the output
	bool wholeRows = (extent[0] == 0 && extent[1] == m_Dims[0] - 1);
	char *block = wholeRows ? NULL : new char[blockSize];
	char *outPtr = reinterpret_cast<char *>(buffer);

  //Progress bar helper is null the crop phase
	if (m_PBHelper)
		m_PBHelper->SetBarText("Reading slices...");

	for (int z = extent[4]; z <= extent[5]; z++)
	{
		std::streamoff offset = (std::streamoff)m_HeaderSize + (std::streamoff)z * sliceSize + (std::streamoff)extent[2] * rowSize;
		infile.seekg(offset);
		char *dest = wholeRows ? outPtr : block;
		infile.read(dest, blockSize);

		size_t shortread = blockSize - infile.gcount();
		if (shortread != 0)
		{
			infile.close();
			delete[] block;
			albaErrorMacro("File is truncated at slice " << z << ", " << shortread << " bytes are missing");
			return ALBA_ERROR;
		}

		if (!wholeRows)
			for (size_t r = 0; r < numRows; r++)
				memcpy(outPtr + r * outRowSize, block + r * rowSize + extent[0] * scalarSize, outRowSize);

		RescaleBuffer(outPtr, outSliceVoxels);
		outPtr += outSliceVoxels * scalarSize;

		if (m_PBHelper)
			m_PBHelper->UpdateProgressBar(10 + 90 * (z - extent[4] + 1) / numSlices);
	}

	infile.close();
	delete[] block;

	return ALBA_OK;
}

//----------------------------------------------------------------------------
int albaOpImporterScancoImageIO::Read(void * buffer)
{
  std::ifstream infile;
	infile.open(m_FileName.GetCStr(), std::ios::binary);
	if (!infile.good())
		return ALBA_ERROR;


  // seek to the data
  infile.seekg(this->m_HeaderSize);

  // get the size of the compressed data
  int intSize = 4;
  if (strcmp(this->m_Version, "AIMDATA_V030   ") == 0)
  {
    // header uses 64-bit ints (8 bytes)
    intSize = 8;
  }

  // Dimensions of the data
	size_t outSize = m_Dims[0] * m_Dims[1] * m_Dims[2] * GetScalarSize();

  // For the input (compressed) data
  char * input = nullptr;
  size_t size = 0;

  if (this->m_Compression == 0x00b1)
  {
    // Compute the size of the binary packed data
    size_t xinc = (m_Dims[0] + 1) / 2;
    size_t yinc = (m_Dims[1] + 1) / 2;
    size_t zinc = (m_Dims[2] + 1) / 2;
    size = xinc * yinc * zinc + 1;
    input = new char[size];
    infile.read(input, size);
  }
  else if (this->m_Compression == 0x00b2 || this->m_Compression == 0x00c2)
  {
    // Get the size of the compressed data
    char head[8];
    infile.read(head, intSize);
    size = static_cast<unsigned int>(DecodeInt(head));
    if (intSize == 8)
    {
      // Read the high word of a 64-bit int
      unsigned int high = DecodeInt(head + 4);
      size += (static_cast<uint64_t>(high) << 32);
    }
    input = new char[size - intSize];
    size -= intSize;
    infile.read(input, size);
  }

  // confirm that enough data was read
  size_t shortread = size - infile.gcount();
  if (shortread != 0)
  {
		infile.close();
		delete[] input;
		albaErrorMacro("File is truncated, " << shortread << " bytes are missing");
		return ALBA_ERROR;
  }

  // Close the file
  infile.close();

	m_PBHelper->UpdateProgressBar(60);

  auto * dataPtr = reinterpret_cast<unsigned char *>(buffer);

  if (this->m_Compression == 0x00b1)
  {
    // Unpack binary data, each byte becomes a 2x2x2 block of voxels
    size_t        xinc = (m_Dims[0] + 1) / 2;
    size_t        yinc = (m_Dims[1] + 1) / 2;
    unsigned char v = input[size - 1];
    v = (v == 0 ? 0x7f : v);
    unsigned char bit = 0;
    for (int i = 0; i < m_Dims[2]; i++)
    {
      bit ^= (bit & 2);
      for (int j = 0; j < m_Dims[1]; j++)
      {
        char * inPtr = input + (i * yinc + j) * xinc;
        bit ^= (bit & 1);
        for (int k = 0; k < m_Dims[0]; k++)
        {
          unsigned char c = *inPtr;
          *dataPtr++ = ((c >> bit) & 1) * v;
          inPtr += (bit & 1);
          bit ^= 1;
        }
        bit ^= 2;
      }
      bit ^= 4;
    }
  }
  else if (this->m_Compression == 0x00b2)
  {
    // Decompress binary run-lengths
    bool          flip = false;
    unsigned char v = input[flip];
    char *        inPtr = input + 2;
    size -= 2;
    if (size > 0)
    {
      do
      {
        unsigned char l = *inPtr++;
        if (l == 255)
        {
          l = 254;
          flip = !flip;
        }
        if (l > outSize)
        {
          l = static_cast<unsigned char>(outSize);
        }
        outSize -= l;
        if (l > 0)
        {
          do
          {
            *dataPtr++ = v;
          } while (--l);
        }
        flip = !flip;
        v = input[flip];
      } while (--size != 0 && outSize != 0);
    }
  }
  else if (this->m_Compression == 0x00c2)
  {
    // Decompress 8-bit run-lengths
    char * inPtr = input;
    size /= 2;
    if (size > 0)
    {
      do
      {
        unsigned char v = inPtr[0];
        unsigned char l = inPtr[1];
        inPtr += 2;
        if (l > outSize)
        {
          l = static_cast<unsigned char>(outSize);
        }
        outSize -= l;
        if (l > 0)
        {
          do
          {
            *dataPtr++ = v;
          } while (--l);
        }
      } while (--size != 0 && outSize != 0);
    }
  }

  delete[] input;

  // no HU rescaling here: the compressed files are binary or segmented images, not densities
  return ALBA_OK;
}

