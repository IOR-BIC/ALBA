/*=========================================================================

 Program: ALBA (Agile Library for Biomedical Applications)
 Module: albaVMEItemVTKTest
 Authors: mgiacom
 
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
#include "albaVMEItemVTKTest.h"

#include <wx/zipstrm.h>
#include <wx/zstream.h>
#include <wx/sstream.h>
#include <wx/wfstream.h>
#include <wx/fs_zip.h>

#include "albaVMEItemVTK.h"
#include "albaString.h"
#include "albaVMEStorage.h"
#include "albaVMERoot.h"
#include "albaVMEGeneric.h"
#include "albaDataVector.h"

#include "vtkSphereSource.h"
#include "vtkPolyData.h"
#include "vtkDataSet.h"
#include "vtkCubeSource.h"
#include "vtkDataWriter.h"


#define TEST_RESULT CPPUNIT_ASSERT(result);

//----------------------------------------------------------------------------
void albaVMEItemVTKTest::TestFixture()
//----------------------------------------------------------------------------
{
}
//----------------------------------------------------------------------------
void albaVMEItemVTKTest::TestSetData()
//----------------------------------------------------------------------------
{
  albaVMEItemVTK *item;
  albaNEW(item);

  vtkSphereSource *sphere;
  vtkNEW(sphere);
	sphere->Update();

  item->SetData(vtkDataSet::SafeDownCast(sphere->GetOutput()));

  result = item->GetData()==vtkDataSet::SafeDownCast(sphere->GetOutput()) ? true : false;

  TEST_RESULT;

  double bItem[6],bSphere[6];
  item->GetBounds(bItem);

  sphere->GetOutput()->GetBounds(bSphere);

  result=true;
  for (int i=0;i<6;i++)
  {
    result = (bItem[i] == bSphere[i]) && result;
  }

  TEST_RESULT

  vtkDEL(sphere);
  albaDEL(item);
}
//----------------------------------------------------------------------------
void albaVMEItemVTKTest::TestEquals()
//----------------------------------------------------------------------------
{
  albaVMEItemVTK *itemSphere;
  albaNEW(itemSphere);

  vtkSphereSource *sphere;
  vtkNEW(sphere);
	sphere->Update();

  itemSphere->SetData(vtkDataSet::SafeDownCast(sphere->GetOutput()));

  albaVMEItemVTK *itemCube;
  albaNEW(itemCube);

  vtkCubeSource *cube;
  vtkNEW(cube);
	cube->Update();

  itemCube->SetData(vtkDataSet::SafeDownCast(cube->GetOutput()));

  // Two items VTK with a different vtk data should be equals
  result = !itemSphere->Equals(itemCube);

  TEST_RESULT;

  albaVMEItemVTK *itemSphereToCompare;
  albaNEW(itemSphereToCompare);

  vtkSphereSource *sphereToCompare;
  vtkNEW(sphereToCompare);
	sphereToCompare->Update();

  itemSphereToCompare->SetData(vtkDataSet::SafeDownCast(sphereToCompare->GetOutput()));

  // Two items VTK with an equal vtk data should be equals
  result = itemSphere->Equals(itemSphereToCompare);

  TEST_RESULT;

  vtkDEL(sphereToCompare);
  albaDEL(itemSphereToCompare);

  vtkDEL(cube);
  albaDEL(itemCube);

  vtkDEL(sphere);
  albaDEL(itemSphere);
}
//----------------------------------------------------------------------------
void albaVMEItemVTKTest::TestIsDataPresent()
//----------------------------------------------------------------------------
{
  albaVMEItemVTK *itemSphere;
  albaNEW(itemSphere);

  vtkSphereSource *sphere;
  vtkNEW(sphere);
	sphere->Update();

  result = !itemSphere->IsDataPresent();
  TEST_RESULT;

  itemSphere->SetData(vtkDataSet::SafeDownCast(sphere->GetOutput()));

  result = itemSphere->IsDataPresent();
  TEST_RESULT;

  itemSphere->ReleaseData();

  result = !itemSphere->IsDataPresent();
  TEST_RESULT;

  vtkDEL(sphere);
  albaDEL(itemSphere);
}
//----------------------------------------------------------------------------
void albaVMEItemVTKTest::TestGetDataFileExtension()
//----------------------------------------------------------------------------
{
  albaVMEItemVTK *item;
  albaNEW(item);

  // no data: legacy extension
  CPPUNIT_ASSERT(strcmp(item->GetDataFileExtension(), "vtk") == 0);

  // the VTK XML extension of the data type
  item->SetDataType("vtkPolyData");
  CPPUNIT_ASSERT(strcmp(item->GetDataFileExtension(), "vtp") == 0);
  item->SetDataType("vtkImageData");
  CPPUNIT_ASSERT(strcmp(item->GetDataFileExtension(), "vti") == 0);
  item->SetDataType("vtkStructuredPoints");
  CPPUNIT_ASSERT(strcmp(item->GetDataFileExtension(), "vti") == 0);
  item->SetDataType("vtkUnstructuredGrid");
  CPPUNIT_ASSERT(strcmp(item->GetDataFileExtension(), "vtu") == 0);
  item->SetDataType("vtkRectilinearGrid");
  CPPUNIT_ASSERT(strcmp(item->GetDataFileExtension(), "vtr") == 0);
  item->SetDataType("vtkStructuredGrid");
  CPPUNIT_ASSERT(strcmp(item->GetDataFileExtension(), "vts") == 0);

  // legacy file format
  albaVMEItemVTK::SetVTKFileVersion(vtkDataWriter::VTK_LEGACY_READER_VERSION_4_2);
  CPPUNIT_ASSERT(strcmp(item->GetDataFileExtension(), "vtk") == 0);
  albaVMEItemVTK::SetVTKFileVersion(0);

  albaDEL(item);
}
//----------------------------------------------------------------------------
void albaVMEItemVTKTest::TestDeepCopy()
//----------------------------------------------------------------------------
{
  albaVMEItemVTK *item1;
  albaNEW(item1);

  vtkSphereSource *sphere;
  vtkNEW(sphere);
	sphere->Update();

  item1->SetData(vtkDataSet::SafeDownCast(sphere->GetOutput()));

  albaVMEItemVTK *item2;
  albaNEW(item2);

  item2->DeepCopy(item1);

  vtkPolyData *item1Data = vtkPolyData::SafeDownCast(item1->GetData());
  vtkPolyData *item2Data = vtkPolyData::SafeDownCast(item2->GetData());

  result = item1Data->GetNumberOfPoints() == item2Data->GetNumberOfPoints();
  TEST_RESULT;

  result = item1Data->GetNumberOfCells() == item2Data->GetNumberOfCells();
  TEST_RESULT;
  
  double b1[6],b2[6];
  item1Data->GetBounds(b1);
  item2Data->GetBounds(b2);

  result=true;
  for (int i=0;i<6;i++)
  {
    result = (b1[i] == b2[i]) && result;
  }
  TEST_RESULT;

  albaDEL(item2);
  vtkDEL(sphere);
  albaDEL(item1);
}
//----------------------------------------------------------------------------
void albaVMEItemVTKTest::TestShallowCopy()
//----------------------------------------------------------------------------
{
  albaVMEItemVTK *item1;
  albaNEW(item1);

  vtkSphereSource *sphere;
  vtkNEW(sphere);
	sphere->Update();

  item1->SetData(vtkDataSet::SafeDownCast(sphere->GetOutput()));

  albaVMEItemVTK *item2;
  albaNEW(item2);

  item2->ShallowCopy(item1);

  vtkPolyData *item1Data = vtkPolyData::SafeDownCast(item1->GetData());
  vtkPolyData *item2Data = vtkPolyData::SafeDownCast(item2->GetData());

  result = item1Data == item2Data;
  TEST_RESULT;

  albaDEL(item2);
  vtkDEL(sphere);
  albaDEL(item1);
}
//----------------------------------------------------------------------------
void albaVMEItemVTKTest::TestReadData()
//----------------------------------------------------------------------------
{
  albaVMEItemVTK *item;
  albaNEW(item);

  albaString filename = ALBA_DATA_ROOT;
  filename<<"/ItemVTK/Polyline.vtk";

  item->SetDataType("vtkPolyData");
  item->ReadData(filename);
  result = item->IsDataPresent();

  TEST_RESULT;

  vtkPolyData *itemData = vtkPolyData::SafeDownCast(item->GetData());
  result = itemData->GetNumberOfPoints() == 5;
  TEST_RESULT;

  result = itemData->GetNumberOfCells() == 4;
  TEST_RESULT;

  result = itemData->GetNumberOfLines() == 4;
  TEST_RESULT;

  albaDEL(item);
}
//----------------------------------------------------------------------------
void albaVMEItemVTKTest::TestInternalStoreData()
//----------------------------------------------------------------------------
{
  // the item reaches the storage through its VME: storage -> root -> vme -> data vector -> item
  albaVMEStorage *storage = albaVMEStorage::New();
  albaVMEGeneric *vme;
  albaNEW(vme);
  vme->ReparentTo(storage->GetRoot());

  albaVMEItemVTK *item;
  albaNEW(item);
  vme->GetDataVector()->AppendItem(item);

  vtkSphereSource *sphere;
  vtkNEW(sphere);
	sphere->Update();

  item->SetData(vtkDataSet::SafeDownCast(sphere->GetOutput()));

  // legacy file, XML file and encrypted XML file
  const char *names[3] = { "/item.vtk", "/item.vtp", "/item_crypted.vtp" };
  for (int f = 0; f < 3; f++)
  {
    item->SetCrypting(f == 2);
    albaVMEItemVTK::SetVTKFileVersion(f == 0 ? vtkDataWriter::VTK_LEGACY_READER_VERSION_4_2 : 0);
    albaString filename = GET_TEST_DATA_DIR();
    filename<<names[f];
    result = item->StoreData(filename.GetCStr()) == ALBA_OK;
    albaVMEItemVTK::SetVTKFileVersion(0);

    TEST_RESULT;

    // the XML file starts with the VTKFile element, the encrypted one does not
    FILE *file = fopen(filename.GetCStr(), "rb");
    CPPUNIT_ASSERT(file);
    char header[9] = {0};
    fread(header, 1, 8, file);
    fclose(file);
    CPPUNIT_ASSERT((strcmp(header, "<VTKFile") == 0) == (f == 1));

    albaVMEItemVTK *itemRead;
    albaNEW(itemRead);

    itemRead->SetURL(filename);
    itemRead->SetCrypting(f == 2);
    itemRead->SetDataType("vtkPolyData");
    itemRead->ReadData(filename);

    vtkPolyData *itemReadData = vtkPolyData::SafeDownCast(itemRead->GetData());
    vtkPolyData *itemData = vtkPolyData::SafeDownCast(item->GetData());

    result = itemReadData->GetNumberOfPoints() == itemData->GetNumberOfPoints();
    TEST_RESULT;

    result = itemReadData->GetNumberOfCells() == itemData->GetNumberOfCells();
    TEST_RESULT;

    double b1[6],b2[6];
    itemReadData->GetBounds(b1);
    item->GetBounds(b2);

    result=true;
    for (int i=0;i<6;i++)
    {
      result = (b1[i] == b2[i]) && result;
    }
    TEST_RESULT;

    albaDEL(itemRead);
  }
  vtkDEL(sphere);
  albaDEL(item);
  albaDEL(vme);
  albaDEL(storage);
}
//----------------------------------------------------------------------------
void albaVMEItemVTKTest::TestStoreToArchive()
//----------------------------------------------------------------------------
{
  // the item reaches the storage through its VME: storage -> root -> vme -> data vector -> item
  albaVMEStorage *storage = albaVMEStorage::New();
  albaVMEGeneric *vme;
  albaNEW(vme);
  vme->ReparentTo(storage->GetRoot());

  albaVMEItemVTK *item;
  albaNEW(item);
  vme->GetDataVector()->AppendItem(item);

  vtkSphereSource *sphere;
  vtkNEW(sphere);
	sphere->Update();

  item->SetData(vtkDataSet::SafeDownCast(sphere->GetOutput()));

  albaString filename = ALBA_DATA_ROOT;
  filename<<"/ItemVTK/item.vtk";

  albaString filenameZip = GET_TEST_DATA_DIR();
  filenameZip<<"/item.zvtp";
  
  albaString workDir = ALBA_DATA_ROOT;
  workDir<<"/ItemVTK";
  wxSetWorkingDirectory(workDir.GetCStr());

  albaString tmp_archive;
  storage->GetTmpFile(tmp_archive);

  wxFileOutputStream out(tmp_archive.GetCStr());
  wxZipOutputStream zip(out);

  item->SetIOModeToMemory();
  CPPUNIT_ASSERT(strcmp(item->GetDataFileExtension(), "vtp") == 0);
  item->StoreData(NULL);
  item->SetURL("item.vtp");
  item->ReleaseOldFileOn();
  item->SetArchiveFileName(filenameZip);

  result = item->StoreToArchive(zip);

  if (!zip.Close() || !out.Close())
  {
    result = false;
  }

  TEST_RESULT;

  result = storage->StoreToURL(tmp_archive, filenameZip) == ALBA_OK;

  TEST_RESULT;

  albaVMEItemVTK *itemRead;
  albaNEW(itemRead);

  itemRead->SetURL("item.vtp");
  itemRead->SetDataType("vtkPolyData");
  itemRead->SetIOModeToMemory();
  itemRead->ReadData(filenameZip);

  vtkPolyData *itemReadData = vtkPolyData::SafeDownCast(itemRead->GetData());
  vtkPolyData *itemData = vtkPolyData::SafeDownCast(item->GetData());

  result = itemReadData->GetNumberOfPoints() == itemData->GetNumberOfPoints();
  TEST_RESULT;

  result = itemReadData->GetNumberOfCells() == itemData->GetNumberOfCells();
  TEST_RESULT;

  double b1[6],b2[6];
  itemReadData->GetBounds(b1);
  item->GetBounds(b2);

  result=true;
  for (int i=0;i<6;i++)
  {
    result = (b1[i] == b2[i]) && result;
  }
  TEST_RESULT;

  albaDEL(itemRead);

  vtkDEL(sphere);
  albaDEL(item);
  albaDEL(vme);
  albaDEL(storage);
}
