/*=========================================================================

 Program: ALBA (Agile Library for Biomedical Applications)
 Module: albaVMEItemVTK
 Authors: Marco Petrone
 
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


#include "albaVMEItemVTK.h"

#include "albaVMEStorage.h"
#include "albaIndent.h"
#include "albaStorage.h"
#include "albaStorageElement.h"
#include "albaCrypt.h"
#include "albaTagArray.h"

#include "vtkALBASmartPointer.h"
#include "vtkDataSet.h"
#include "vtkPolyData.h"
#include "vtkPolyDataReader.h"
#include "vtkRectilinearGrid.h"
#include "vtkRectilinearGridReader.h"
#include "vtkStructuredGrid.h"
#include "vtkStructuredGridReader.h"
#include "vtkImageData.h"
#include "vtkUnstructuredGrid.h"
#include "vtkUnstructuredGridReader.h"
#include "vtkDataSetReader.h"
#include "vtkDataSetWriter.h"
#include "vtkCharArray.h"
#include "vtkDataObjectTypes.h"
#include "vtkXMLDataObjectWriter.h"
#include "vtkXMLWriter.h"
#include "vtkXMLImageDataReader.h"
#include "vtkXMLPolyDataReader.h"
#include "vtkXMLUnstructuredGridReader.h"
#include "vtkXMLStructuredGridReader.h"
#include "vtkXMLRectilinearGridReader.h"

#include <assert.h>

int glo_VtkFileVersion = 0;



//-------------------------------------------------------------------------
albaCxxTypeMacro(albaVMEItemVTK)
//-------------------------------------------------------------------------

//-------------------------------------------------------------------------
albaVMEItemVTK::albaVMEItemVTK()
//-------------------------------------------------------------------------
{
  m_IOStatus    = ALBA_OK;
  m_Data        = NULL;
  m_DataReader  = NULL;
}

//-------------------------------------------------------------------------
albaVMEItemVTK::~albaVMEItemVTK()
//-------------------------------------------------------------------------
{
  vtkDEL(m_DataReader);
}

//-------------------------------------------------------------------------
void albaVMEItemVTK::DeepCopy(albaVMEItem *a)
//-------------------------------------------------------------------------
{
  albaVMEItemVTK *vtk_item=albaVMEItemVTK::SafeDownCast(a);
  assert(vtk_item);
  Superclass::DeepCopy(vtk_item);
  if (vtk_item->GetData())
  {
    m_Data = vtk_item->GetData()->NewInstance();
    m_Data->Delete(); // decrease reference count since VTK set it to 1 by default
    m_Data->DeepCopy(vtk_item->GetData());
  }
  else
  {
    m_Data = NULL;
  }
  
}

//-------------------------------------------------------------------------
void albaVMEItemVTK::ShallowCopy(albaVMEItem *a)
//-------------------------------------------------------------------------
{
  Superclass::ShallowCopy(a); // Added by Losi 09.24.09 ShallowCopy must copy timestamp too
  albaVMEItemVTK *vtk_item=albaVMEItemVTK::SafeDownCast(a);
  assert(vtk_item);
  m_Data=vtk_item->GetData();
}

//-------------------------------------------------------------------------
bool albaVMEItemVTK::Equals(albaVMEItem *a)
//-------------------------------------------------------------------------
{
  if (!Superclass::Equals(a))
    return false;

  if ((*GetGlobalCompareDataFlag()))
  {
    albaVMEItemVTK *item=(albaVMEItemVTK *)a;

    vtkDataSet *data1=GetData();
    vtkDataSet *data2=item->GetData();

    if (data1&&data2)
    {
      // We test for equivalence of data types. It could happen that the written 
      // dataset is inherited from a standard dataset type, thus when we read it 
      // back the data type is changed but data is the same. E.g. vtkImageData
      // are always written as vtkImageData by vtkDataSetWriter, thus when 
      // read back it becomes a vtkImageData with the same data.
      if (data1->SafeDownCast(data2)==NULL&&data2->SafeDownCast(data1)==NULL)
        return false;

      int pnt1=data1->GetNumberOfPoints();
      int pnt2=data2->GetNumberOfPoints();
      int cell1=data1->GetNumberOfCells();
      int cell2=data2->GetNumberOfCells();

      if (pnt1!=pnt2 || cell1!=cell2)
        return false;
      
      data1->ComputeBounds();
      data2->ComputeBounds();

      double bounds1[6],bounds2[6];
      data1->GetBounds(bounds1);
      data2->GetBounds(bounds2);

      if (bounds1[0]!=bounds2[0]||bounds1[1]!=bounds2[1]||bounds1[2]!=bounds2[2]|| \
        bounds1[3]!=bounds2[3]||bounds1[4]!=bounds2[4]||bounds1[5]!=bounds2[5])
      {
        return false;
      }

      double range1[2],range2[2];
      data1->GetScalarRange(range1);
      data2->GetScalarRange(range2);

      if (range1[0]!=range2[0]||range1[1]!=range2[1])
      {
        return false;
      }
    }
    else
    {
      if (data1!=data2)
      {
        return false;
      }
    }
  }

  return true;
}


//-------------------------------------------------------------------------
vtkDataSet *albaVMEItemVTK::GetData()
//-------------------------------------------------------------------------
{
  UpdateData();
  return m_Data.GetPointer();
}

//-------------------------------------------------------------------------
void albaVMEItemVTK::SetData(vtkDataSet *data)
//-------------------------------------------------------------------------
{
  if (m_Data!=data)
  {
    if (data)
    {
      //m_DataType=data->GetClassName();
      this->SetDataType(data->GetClassName());

      double bounds[6];
      data->ComputeBounds();
      data->GetBounds(bounds);
      m_Bounds.DeepCopy(bounds);
    }
    else
    {
      //m_DataType="";
      this->SetDataType("");
      m_Bounds.Reset();
    }

    m_Data=data;

    m_UpdateTime.Modified();  //modified by Marco. 3-2-2004

    Modified();

    if (!m_IsLoadingData)
      SetDataModified(true);
  }
}

//-------------------------------------------------------------------------
// Update the internally stored dataset.
void albaVMEItemVTK::UpdateData()
//-------------------------------------------------------------------------
{
  // If the data has been externally modified, and is not NULL ask the
  // pipeline to update.
  if (IsDataModified()&&m_Data.GetPointer())
  {
    //this->UpdateBounds();
    return;
  }
   
  // At present... if data is already present, simply return
  // otherwise make it be read from disk. Notice that when read
  // from this SetData() is called: Bounds are updated but we need 
  // to reset the DataModified flag.
  if (m_Data.GetPointer()==NULL)
  {
    if (RestoreData() == ALBA_OK)
    {
    }
  }
}


//-------------------------------------------------------------------------
void albaVMEItemVTK::UpdateBounds()
//-------------------------------------------------------------------------
{
  if (m_Data.GetPointer())
  {
    if (GetMTime()>m_Bounds.GetMTime() || \
      m_Data->GetMTime()>m_Bounds.GetMTime() || \
      !m_Bounds.IsValid())
    {
      double bounds[6];

      //m_Data->Modified();
      m_Data->GetBounds(bounds);

      m_Bounds.DeepCopy(bounds);
    }
  }
  else
  {
    if (!m_Bounds.IsValid())
    {
      // If no data is present and bounds are not valid call UpdateData()
      // to force reading the data. 
      UpdateData();
      
      if (m_Data.GetPointer())
        this->UpdateBounds(); // if new data loaded try to update bounds
    }
  }
}

//-------------------------------------------------------------------------
const char * albaVMEItemVTK::GetDataFileExtension()
//-------------------------------------------------------------------------
{
  // a VTK file version is set only to save files in legacy format for old applications
  if (glo_VtkFileVersion != 0)
    return "vtk";

  // the data type, not the data, so the extension does not change when the data is loaded
  int typeId = vtkDataObjectTypes::GetTypeIdFromClassName(m_DataType.GetCStr());

  // image data and its subclasses, also the ones of old files
  if (vtkDataObjectTypes::TypeIdIsA(typeId, VTK_IMAGE_DATA))
    return "vti";

  switch (typeId)
  {
    case VTK_POLY_DATA:
      return "vtp";
    case VTK_UNSTRUCTURED_GRID:
      return "vtu";
    case VTK_STRUCTURED_GRID:
      return "vts";
    case VTK_RECTILINEAR_GRID:
      return "vtr";
    default:
      return "vtk";
  }
}

//-------------------------------------------------------------------------
bool albaVMEItemVTK::IsLegacyFile(const char *url)
{
  const char *ext = url ? strrchr(url, '.') : NULL;
  return ext == NULL || _stricmp(ext, ".vtk") == 0;
}

//-------------------------------------------------------------------------
vtkXMLReader *albaVMEItemVTK::NewXMLReader(const char *url)
{
  const char *ext = url ? strrchr(url, '.') : NULL;
  if (ext == NULL)
    return NULL;
  if (_stricmp(ext, ".vti") == 0)
    return vtkXMLImageDataReader::New();
  if (_stricmp(ext, ".vtp") == 0)
    return vtkXMLPolyDataReader::New();
  if (_stricmp(ext, ".vtu") == 0)
    return vtkXMLUnstructuredGridReader::New();
  if (_stricmp(ext, ".vts") == 0)
    return vtkXMLStructuredGridReader::New();
  if (_stricmp(ext, ".vtr") == 0)
    return vtkXMLRectilinearGridReader::New();
  return NULL;
}

//-------------------------------------------------------------------------
int albaVMEItemVTK::InternalRestoreData()
//-------------------------------------------------------------------------
{
  if (!IsDataPresent())
  {
    if (m_URL.IsEmpty())
    {
      return ALBA_NO_IO;
    }
    
    albaStorage *storage = GetStorage();
    
		if (!storage)
			return ALBA_NO_IO;
    
    int resolvedURL = ALBA_OK;
    albaString filename;
    if (m_IOMode != MEMORY)
    {
      resolvedURL = storage->ResolveInputURL(m_URL, filename);
    }
    else
    {
      resolvedURL = storage->ResolveInputURL(m_ArchiveFileName, filename);
    }
    if (resolvedURL == ALBA_WAIT)
    {
      return ALBA_WAIT;
    }
    return ReadData(filename, resolvedURL);
  }
  return ALBA_NO_IO;
}
//-------------------------------------------------------------------------
int albaVMEItemVTK::ReadData(albaString &filename, int resolvedURL)
//-------------------------------------------------------------------------
{
  vtkDataSet *data;
  vtkDataReader *reader;

  albaCString datatype = GetDataType();

  if (resolvedURL == ALBA_OK)
  {
    m_DecryptedFileString.clear();
    if (GetCrypting() && m_IOMode != MEMORY)
    {
#ifdef ALBA_USE_CRYPTO
      albaDefaultDecryptFileInMemory(filename, m_DecryptedFileString);
#else
      albaErrorMacro("Encrypted data not supported: ALBA not linked to Crypto library.");
      return ALBA_ERROR;
#endif
    }

    // the extension of the url tells the file format: the legacy one for .vtk files, the XML one otherwise
    if (!IsLegacyFile(m_URL))
    {
      vtkXMLReader *xmlReader = NewXMLReader(m_URL);
      if (xmlReader == NULL)
      {
        albaErrorMacro("Unknown data file format: " << m_URL);
        return ALBA_ERROR;
      }

      int res = UpdateXMLReader(xmlReader, filename);
      vtkDataSet *xmlData = xmlReader->GetOutputAsDataSet();
      if (res != ALBA_OK || xmlData == NULL || xmlReader->GetErrorCode() != 0)
      {
        albaErrorMacro("Cannot read data file " << filename);
        xmlReader->Delete();
        return ALBA_ERROR;
      }

      SetData(xmlData);
      m_IsLoadingData = false;
      xmlReader->Delete();
      return ALBA_OK;
    }

    // Workaround for double read bug of the vtkDataSetReader class
    // Read immediately the data and destroy the reader to close the input file
    if (datatype == "vtkPolyData")
    {
      reader = vtkPolyDataReader::New();
      UpdateReader(reader, filename);
      data = ((vtkPolyDataReader *)reader)->GetOutput();
    }
    else if (datatype == "vtkStructuredGrid")
    {
      reader = vtkStructuredGridReader::New();
      UpdateReader(reader, filename);
      data = ((vtkStructuredGridReader *)reader)->GetOutput();
    }
    else if (datatype == "vtkRectilinearGrid")
    {
      reader = vtkRectilinearGridReader::New();
      UpdateReader(reader, filename);
      data = ((vtkRectilinearGridReader *)reader)->GetOutput();
    }
    else if (datatype == "vtkUnstructuredGrid")
    {
      reader = vtkUnstructuredGridReader::New();
      UpdateReader(reader, filename);
      data = ((vtkUnstructuredGridReader *)reader)->GetOutput();
    }
    else
    {
      // generic vtkDataSet reader, also used for the legacy image data
      reader = vtkDataSetReader::New();
      UpdateReader(reader, filename);
      data = ((vtkDataSetReader *)reader)->GetOutput();
    }

    //BES: 23.5.2008 - m_DataReader is apparently not necessary, however,
    //it may consume lot of memory (especially, if the data is loaded from memory)
    //we do not need it => the following code is commented

    //m_DataReader = reader;
    //m_DataReader->Register(NULL);

    unsigned long err = reader->GetErrorCode();

    if (data == NULL || err == VTK_ERROR)
    {
      albaErrorMacro("Cannot read data file " << filename);
      reader->Delete(); //BES: 23.5.2008 - added to avoid memory leaks
      return ALBA_ERROR;
    }
    else
    {
      // the legacy reader returns image data as a subclass of vtkImageData: copy it into a vtkImageData
      vtkALBASmartPointer<vtkImageData> image;
      if (data->IsA("vtkImageData") && strcmp(data->GetClassName(), "vtkImageData") != 0)
      {
        image->ShallowCopy(data);
        data = image;
      }

      //BES: 23.5.2008 - detach data from its reader, so we can destroy the reader
      SetData(data);
      m_IsLoadingData = false;
    }
    reader->Delete();
  }
  else if (resolvedURL == ALBA_ERROR)
  {
    return ALBA_NO_IO;
  }
  return ALBA_OK;
}

//-------------------------------------------------------------------------
int albaVMEItemVTK::UpdateReader(vtkDataReader *reader, albaString &filename)
//-------------------------------------------------------------------------
{
  // Progressbar removed to improve vector data loading speed
  // reader->SetProgressText("Loading data...");
  if (m_IOMode != MEMORY)
  {
    if (GetCrypting())
    {
#ifdef ALBA_USE_CRYPTO
      reader->ReadFromInputStringOn();
      reader->SetInputString(m_DecryptedFileString.c_str(),m_DecryptedFileString.size());
#else
      albaErrorMacro("Encrypted data not supported: ALBA not linked to Crypto library.");
      reader->Delete();
      return ALBA_ERROR;
#endif
    }
    else
    {
      reader->SetFileName(filename);
    }
    reader->Update();
  }
  else
  {
    // Extract the file from the archive before passing the string to the reader and get the VTK dataset.
    int res = ExtractFileFromArchive(filename, m_URL);
    if (res != ALBA_OK)
    {
      albaErrorMacro("Error extracting item from the archive!");
      return ALBA_ERROR;
    }

    //BES: 14.5.2008 - SetInputString creates a copy of m_InputMemory    
    reader->ReadFromInputStringOn();
    //reader->SetInputString(m_InputMemory, m_InputMemorySize);
    vtkALBASmartPointer<vtkCharArray> pCharArray;
    pCharArray->SetArray(const_cast<char*>(m_InputMemory), m_InputMemorySize, 0);
    reader->SetInputArray(pCharArray);
    reader->Update();
    //delete m_InputMemory;
    //reader->SetInputArray(NULL);  //Paolo 19.05.2008: commented because otherwise the data is lost before
                                    //it is passed to the item.
    m_InputMemory = NULL;
    m_InputMemorySize = 0;
  }
  return ALBA_OK;
}

//-------------------------------------------------------------------------
int albaVMEItemVTK::UpdateXMLReader(vtkXMLReader *reader, albaString &filename)
{
  if (m_IOMode != MEMORY)
  {
    if (GetCrypting())
    {
#ifdef ALBA_USE_CRYPTO
      reader->ReadFromInputStringOn();
      reader->SetInputString(m_DecryptedFileString);
      std::string().swap(m_DecryptedFileString); // the reader keeps its own copy
#else
      albaErrorMacro("Encrypted data not supported: ALBA not linked to Crypto library.");
      return ALBA_ERROR;
#endif
    }
    else
      reader->SetFileName(filename);
  }
  else
  {
    // Extract the file from the archive before passing the string to the reader
    if (ExtractFileFromArchive(filename, m_URL) != ALBA_OK)
    {
      albaErrorMacro("Error extracting item from the archive!");
      return ALBA_ERROR;
    }

    reader->ReadFromInputStringOn();
    reader->SetInputString(m_InputMemory, m_InputMemorySize);
    delete[] m_InputMemory; // the reader keeps its own copy
    m_InputMemory = NULL;
    m_InputMemorySize = 0;
  }

  reader->Update();
  return ALBA_OK;
}
//-------------------------------------------------------------------------
int albaVMEItemVTK::InternalStoreData(const char *url)
//-------------------------------------------------------------------------
{
  if (GetData())
  {
    bool found = false;
    albaString filename;
          
    albaStorage *storage = GetStorage();
    assert(storage);

    switch (m_IOMode)
    {
      case MEMORY:
        found = false;
      break;
      case TMP_FILE:
        found = false;
        filename = url; // use directly the url as a tmp file
        albaErrorMacro("Unsupported I/O Mode");
      return ALBA_ERROR;
      case DEFAULT:
        if (albaString::IsEmpty(url))
        {
          albaWarningMacro("No filename specified: cannot write data to disk");
          return ALBA_ERROR;
        }

        found=storage->IsFileInDirectory(url);
        storage->GetTmpFile(filename);
      break;
      default:
        albaErrorMacro("Unsupported I/O Mode");
      return ALBA_ERROR;
    };

    /*********************************
    // Possible cases for writing DATA
    // Updated = Non-NULL Data is present in memory
    // Found = Data file for specified VME-Item found on disk
    // Modified = Data associated to VME Item has been changed by means of SetData()
    // Write = Whether the data file has to be written on disk
    Updated	Found	Modified	Write	ResetFilename   Type
    0	      0	    0	        1		  1               No Data (e.g.SaveAs)
    0	      0	    1	        0	    1               Data Removed
    0       1	    0	        0		  0               Missing Data (not yet loaded) 
    0	      1	    1	        0     1               Data Removed (should also delete file)
    1	      0	    0	        1	    0               Missing File (e.g. SaveAs)
    1	      0	    1	        1	    0               Modified Data & Missing File (Save with new data)
    1	      1	    0	        0		  0               No Changes
    1	      1	    1	        1		  0               Modified Data (save data changes)

    **********************************/

    m_IOStatus=0;
    int ret = ALBA_OK; // value returned by StoreToURL() function at the end of saving to file
    if ((IsDataPresent()&&(!found||(m_URL!=url)))||((IsDataPresent()==found)&&(found==IsDataModified())))
    {       
      //if (!item->IsDataModified()&&found)
      //  return;

      vtkDataSet *data = GetData();

      // problems retrieving data... (e.g. when a file has been erroneously deleted or corrupted...)
      if (data == NULL)
      {
        albaLogMessage(_("problems retrieving data... (e.g. when a file has been erroneously deleted or corrupted...)"));
        return ALBA_ERROR;
      }

      // force release old output memory if present
      ReleaseOutputMemory();

      if (m_IOMode == MEMORY || GetCrypting())
      {
        if (WriteData(data, NULL) != ALBA_OK)
          return ALBA_ERROR;
      }

      if (m_IOMode == MEMORY)
      {
        if (GetCrypting())
        {
#ifdef ALBA_USE_CRYPTO
          std::string encrypted_output;
          albaDefaultEncryptFromMemory(m_OutputString.c_str(), encrypted_output);
          // the encrypted data must stay in a member until ReleaseOutputMemory(), it is written into the archive by StoreToArchive():
          // swap moves it into m_OutputString without a copy, the local string gets the plain data and frees it when going out of scope
          m_OutputString.swap(encrypted_output);
          m_OutputMemory = m_OutputString.c_str();
          m_OutputMemorySize = m_OutputString.size();
#else
          albaErrorMacro("Encrypted data is not supported: Crypto library not linked to ALBA!");
          return ALBA_ERROR;
#endif
        }
        return ALBA_OK;
      }
      else
      {
        if (GetCrypting())
        {
#ifdef ALBA_USE_CRYPTO
          albaDefaultEncryptFileFromMemory(m_OutputMemory, m_OutputMemorySize, filename);
          ReleaseOutputMemory();
#else
          albaErrorMacro("Encrypted data is not supported: Crypto library not linked to ALBA!");
          return ALBA_ERROR;
#endif
        }
        else if (WriteData(data, filename) != ALBA_OK)
          return ALBA_ERROR;
      }
      //writer->RemoveObserver(tag);

      if (m_IOMode == DEFAULT)
      {
        SetURL(url);
        ret = storage->StoreToURL(filename, m_URL);
      }
    }
    else
    {
      // if data has been set to NULL reset the filename
      if ((!IsDataPresent() && !found) || (!IsDataPresent() && found && IsDataModified()))
      {
        if (found)
          storage->ReleaseURL(m_URL); // delete the file from the storage

        SetURL(""); // if data has been set to NULL reset the filename
      }
      UpdateBounds(); // force updating the bounds
    }

    if (m_IOStatus != ALBA_OK)
      return ALBA_ERROR;

    // reset modified data flag
    SetDataModified(false);
    return ret;
  }
  return ALBA_NO_IO;
}
//-------------------------------------------------------------------------
int albaVMEItemVTK::WriteData(vtkDataSet *data, const char *filename)
{
  if (strcmp(GetDataFileExtension(), "vtk") == 0)
  {
    // VTK legacy format, to save files readable by old applications
    vtkALBASmartPointer<vtkDataSetWriter> writer;
    writer->SetInputData(data);
    writer->SetFileTypeToBinary();
    if (glo_VtkFileVersion != 0)
      writer->SetFileVersion(glo_VtkFileVersion);
    writer->SetHeader("# ALBA data file - albaVMEItemVTK output\n");
    if (filename)
      writer->SetFileName(filename);
    else
      writer->WriteToOutputStringOn();

    if (!writer->Write() || writer->GetErrorCode())
      return ALBA_ERROR;
    if (filename == NULL)
      m_OutputString.assign(writer->GetOutputString(), writer->GetOutputStringLength());
  }
  else
  {
    // VTK XML format: raw appended data with LZ4 compression, the fastest to write and read, and 64 bit headers for data over 4GB
    vtkXMLWriter *writer = vtkXMLDataObjectWriter::NewWriter(data->GetDataObjectType());
    writer->SetInputData(data);
    writer->SetDataModeToAppended();
    writer->EncodeAppendedDataOff();
    writer->SetHeaderTypeToUInt64();
    writer->SetCompressorTypeToLZ4();
    if (filename)
      writer->SetFileName(filename);
    else
      writer->WriteToOutputStringOn();

    int res = writer->Write() && !writer->GetErrorCode();
    if (res && filename == NULL)
      m_OutputString = writer->GetOutputString();
    writer->Delete();
    if (!res)
      return ALBA_ERROR;
  }

  m_OutputMemory = m_OutputString.c_str();
  m_OutputMemorySize = m_OutputString.size();
  return ALBA_OK;
}

//-------------------------------------------------------------------------
void albaVMEItemVTK::ReleaseData()
//-------------------------------------------------------------------------
{
  vtkDEL(m_DataReader); // destroy reader
  m_Data = NULL;        // unregister dataset
}

/*
//-------------------------------------------------------------------------
void albaVMEItemVTK::ErrorHandler(void *ptr)
//-------------------------------------------------------------------------
{
  albaVMEItemVTK *self=(albaVMEItemVTK *)ptr;
  self->m_IOStatus = ALBA_ERROR;
}
*/

//-------------------------------------------------------------------------
void albaVMEItemVTK::GetOutputMemory(const char *&out_str, int &size)
//-------------------------------------------------------------------------
{
  out_str = m_OutputMemory;
  size = m_OutputMemorySize;
}
//-------------------------------------------------------------------------
bool albaVMEItemVTK::StoreToArchive(wxZipOutputStream &zip)
//-------------------------------------------------------------------------
{
  if (!zip.PutNextEntry(m_URL.GetCStr(), wxDateTime::Now(), m_OutputMemorySize) || !zip.Write(m_OutputMemory, m_OutputMemorySize))
    return false;
  bool write_res = zip.LastWrite() == m_OutputMemorySize;
  return write_res;
}

//----------------------------------------------------------------------------
int albaVMEItemVTK::GetVTKFileVersion()
{
	return glo_VtkFileVersion;
}

//----------------------------------------------------------------------------
void albaVMEItemVTK::SetVTKFileVersion(int version)
{
	glo_VtkFileVersion = version;
}

//-------------------------------------------------------------------------
void albaVMEItemVTK::ReleaseOutputMemory()
//-------------------------------------------------------------------------
{
  vtkDEL(m_DataReader);

  std::string().swap(m_OutputString);
  m_OutputMemory = NULL;
  m_OutputMemorySize = 0;
}
//-------------------------------------------------------------------------
void albaVMEItemVTK::Print(std::ostream& os, const int tabs) const
//-------------------------------------------------------------------------
{
  
}
