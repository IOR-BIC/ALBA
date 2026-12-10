/*=========================================================================

 Program: ALBA (Agile Library for Biomedical Applications)
 Module: albaVMEManagerTest
 Authors: Alberto Losi
 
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
#include "albaCoreTests.h"
#include "albaVMEManager.h"
#include "albaVMEManagerTest.h"
#include "albaSmartPointer.h"
#include "albaServiceLocator.h"
#include "albaFakeLogicForTest.h"
#include "albaVME.h"
#include "albaVMEStorage.h"
#include "albaVMESurfaceParametric.h"
#include "albaVMEFactory.h"
#include "albaDataVector.h"
#include <wx/zipstrm.h>
#include <wx/zstream.h>
#include <wx/ffile.h>
#include <wx/wfstream.h>
#include <wx/fs_zip.h>
#include <wx/dir.h>
#include <wx/filename.h>
#include "albaVMESurface.h"
#include "albaVMEVolumeGray.h"
#include "vtkALBASmartPointer.h"
#include "vtkSphereSource.h"
#include "vtkPolyData.h"
#include "vtkImageData.h"
#include "vtkPointData.h"
#include "vtkDataArray.h"

//----------------------------------------------------------------------------
// Count the files of dir with the extension ext
static int CountFiles(const albaString &dir, const char *ext)
{
  wxArrayString files;
  wxString spec = wxString("*.") + ext;
  return wxDir::GetAllFiles(dir.GetCStr(), &files, spec, wxDIR_FILES);
}

//----------------------------------------------------------------------------
// Return true if the msf file stores the given version
static bool HasVersion(const albaString &msfFile, const char *version)
{
  wxFFile file(msfFile.GetCStr(), "rb");
  wxString content;
  file.ReadAll(&content);
  return content.Find(wxString("<MSF Version=\"") + version + "\"") != wxNOT_FOUND;
}

//----------------------------------------------------------------------------
class albaVMEManagerTestLogic : public albaFakeLogicForTest // counts the notifications of the VME manager
//----------------------------------------------------------------------------
{
public:
	virtual void VmeAttached(albaVME *vme) override { if (*m_Manager) (*m_Manager)->VmeAttached(vme); } // as albaLogicWithManagers
	virtual void VmeDetaching(albaVME *vme) override { if (*m_Manager) (*m_Manager)->VmeDetaching(vme); }
	virtual void VmeAdded(albaVME *vme) override { m_VmeAddedCalls++; }
	virtual void VmeRemoving(albaVME *vme) override { m_VmeRemovingCalls++; }
	int m_VmeAddedCalls = 0;
	int m_VmeRemovingCalls = 0;
	albaVMEManager **m_Manager = NULL; ///< the manager of the running test
};

//----------------------------------------------------------------------------
void albaVMEManagerTest::TestFixture()
//----------------------------------------------------------------------------
{
  cppDEL(m_Config); // remove leaks (here the manager is not instantiated and m_Config was not destroyed)
}
//----------------------------------------------------------------------------
void albaVMEManagerTest::BeforeTest()
//----------------------------------------------------------------------------
{
  // create a wxConfig
  m_Config = new wxFileConfig("albaVMEManagerTest");
  wxConfigBase::Set(m_Config);

  int result = albaVMEFactory::Initialize();

  m_OldLogic = albaServiceLocator::GetLogicManager();
  m_Logic = new albaVMEManagerTestLogic();
  m_Manager = NULL;
  m_Logic->m_Manager = &m_Manager;
  albaServiceLocator::SetLogicManager(m_Logic);
}
//----------------------------------------------------------------------------
void albaVMEManagerTest::AfterTest()
//----------------------------------------------------------------------------
{
  albaServiceLocator::SetLogicManager(m_OldLogic);
  cppDEL(m_Logic);
}

//----------------------------------------------------------------------------
void albaVMEManagerTest::TestDynamicAllocation()
//----------------------------------------------------------------------------
{
  albaVMEManager* manager = new albaVMEManager();
  cppDEL(manager);
}
//----------------------------------------------------------------------------
void albaVMEManagerTest::TestStaticAllocation()
//----------------------------------------------------------------------------
{
  albaVMEManager manager;
}
//----------------------------------------------------------------------------
void albaVMEManagerTest::MSFNewTest()
//----------------------------------------------------------------------------
{
  m_Manager = new albaVMEManager();
  m_Manager->SetApplicationStamp(albaString("albaVMEManagerTest"));
  m_Manager->SetTestMode(true);

  m_Manager->MSFNew();
  
  // OnEvent check events raised by the manager

  CPPUNIT_ASSERT(NULL != m_Manager->GetRoot()); // root must not be null

  cppDEL(m_Manager);
}
//----------------------------------------------------------------------------
void albaVMEManagerTest::MSFOpenTest()
//----------------------------------------------------------------------------
{
  // test compatibility with other app stamps
  std::vector<albaString> stamps_v;
  stamps_v.push_back("albaVMEManagerTest");
   
  m_Manager = new albaVMEManager();
  m_Manager->SetApplicationStamp(stamps_v);
  m_Manager->SetTestMode(true);

  m_Manager->MSFNew();

  albaString filename = ALBA_DATA_ROOT;
  filename << "\\Test_VMEManager\\test.msf";

  // test open with file name
  // Beware: Error message are not handled so this method must be completed successfully
  m_Manager->MSFOpen(filename);

  // check added vme
  albaVMERoot *root = m_Manager->GetRoot();

  CPPUNIT_ASSERT(NULL != root);
  CPPUNIT_ASSERT(albaString("root").Equals(root->GetName()));
  
  CPPUNIT_ASSERT(NULL != root->GetChild(0)->IsA("albaVMESurface"));
  CPPUNIT_ASSERT(albaString("Surface").Equals(root->GetChild(0)->GetName()));

  CPPUNIT_ASSERT(NULL != root->GetChild(1)->IsA("albaVMEMesh"));
  CPPUNIT_ASSERT(albaString("Mesh").Equals(root->GetChild(1)->GetName()));

  CPPUNIT_ASSERT(NULL != root->GetChild(2)->IsA("albaVMESurface"));
  CPPUNIT_ASSERT(albaString("Surface_2").Equals(root->GetChild(2)->GetName()));

  CPPUNIT_ASSERT(NULL != root->GetChild(3)->IsA("albaVMEPolyline"));
  CPPUNIT_ASSERT(albaString("Polyline").Equals(root->GetChild(3)->GetName()));

  CPPUNIT_ASSERT(NULL != root->GetChild(4)->IsA("albaVMEPolyline"));
  CPPUNIT_ASSERT(albaString("Polyline_2").Equals(root->GetChild(4)->GetName()));

  cppDEL(m_Manager);
}
//----------------------------------------------------------------------------
void albaVMEManagerTest::ZIPOpenTest()
//----------------------------------------------------------------------------
{
  // test compatibility with this app stamp
  m_Manager = new albaVMEManager();
  m_Manager->SetApplicationStamp(albaString("albaVMEManagerTest"));
  m_Manager->SetTestMode(true);

  m_Manager->MSFNew();

  albaString filename = ALBA_DATA_ROOT;
  filename << "\\Test_VMEManager\\test.zmsf";

  if(m_Manager->m_FileSystem == NULL)
  {
    m_Manager->m_FileSystem  = new wxFileSystem();
  }
  m_Manager->m_FileSystem->AddHandler(new wxLocalFSHandler());

  // test open with file name
  // Beware: Error message are not handled so this method must be completed successfully
  albaString msfFile = albaString(m_Manager->ZIPOpen(filename));

  wxString path,name,ext;

	wxFileName::SplitPath(msfFile.GetCStr(),&path,&name,&ext);
  
  m_Manager->m_TmpDir = ""; // workaround

  m_Manager->MSFOpen(msfFile);

  m_Manager->m_TmpDir = albaString(path);

  // check added vme
  albaVMERoot *root = m_Manager->GetRoot();

  CPPUNIT_ASSERT(NULL != root);
  CPPUNIT_ASSERT(albaString("root").Equals(root->GetName()));

  CPPUNIT_ASSERT(NULL != root->GetChild(0)->IsA("albaVMESurface"));
  CPPUNIT_ASSERT(albaString("Surface").Equals(root->GetChild(0)->GetName()));

  CPPUNIT_ASSERT(NULL != root->GetChild(1)->IsA("albaVMEMesh"));
  CPPUNIT_ASSERT(albaString("Mesh").Equals(root->GetChild(1)->GetName()));

  CPPUNIT_ASSERT(NULL != root->GetChild(2)->IsA("albaVMESurface"));
  CPPUNIT_ASSERT(albaString("Surface_2").Equals(root->GetChild(2)->GetName()));

  CPPUNIT_ASSERT(NULL != root->GetChild(3)->IsA("albaVMEPolyline"));
  CPPUNIT_ASSERT(albaString("Polyline").Equals(root->GetChild(3)->GetName()));

  CPPUNIT_ASSERT(NULL != root->GetChild(4)->IsA("albaVMEPolyline"));
  CPPUNIT_ASSERT(albaString("Polyline_2").Equals(root->GetChild(4)->GetName()));

  m_Manager->RemoveTempDirectory();

  cppDEL(m_Manager);
}
//----------------------------------------------------------------------------
void albaVMEManagerTest::MSFSaveTest()
//----------------------------------------------------------------------------
{
  m_Manager = new albaVMEManager();
  m_Manager->SetApplicationStamp(albaString("albaVMEManagerTest"));
  m_Manager->SetTestMode(true);

  albaVMESurfaceParametric *sphere;
  albaVMESurfaceParametric *cube;

  albaNEW(sphere);
  albaNEW(cube);

  sphere->SetGeometryType(0);
  cube->SetGeometryType(3);

  // create a new msf

  m_Manager->MSFNew(); // do not notify root creation

  // add some vme
  m_Manager->VmeAdd(sphere);
  m_Manager->VmeAdd(cube);

  // set file name
  albaString filename = ALBA_DATA_ROOT;
  filename << "\\Test_VMEManager\\test_save.msf";

  m_Manager->SetFileName(filename);
  m_Manager->MSFSave(); // save the msf in test data directory

  CPPUNIT_ASSERT(wxFileExists(_T(filename.GetCStr()))); // msf exists?

  // delete it for future test
  bool result = false;
  while(result == false)
  {
    result = wxRemoveFile(_T(filename.GetCStr()));
  }
  // do not raise particular events

  albaDEL(sphere);
  albaDEL(cube);

  cppDEL(m_Manager);
}
//----------------------------------------------------------------------------
void albaVMEManagerTest::ZIPSaveTest()
//----------------------------------------------------------------------------
{
  m_Manager = new albaVMEManager();
  m_Manager->SetApplicationStamp(albaString("albaVMEManagerTest"));
  m_Manager->SetTestMode(true);

  // set file name
  albaString filename = ALBA_DATA_ROOT;
  filename << "\\Test_VMEManager\\test_save.zmsf";

  albaString dirname = ALBA_DATA_ROOT;
  dirname << "\\Test_VMEManager\\";

  m_Manager->m_TmpDir = dirname;

  m_Manager->ZIPSave(filename);  

  CPPUNIT_ASSERT(wxFileExists(_T(filename.GetCStr()))); // zmsf exists?

  // delete it for future test
 bool result = false;
  while(result == false)
  {
    result = wxRemoveFile(_T(filename.GetCStr()));
  }
  // do not raise particular events

  cppDEL(m_Manager);
}
//----------------------------------------------------------------------------
void albaVMEManagerTest::MSFIsModifiedTest()
//----------------------------------------------------------------------------
{
  m_Manager = new albaVMEManager();
  m_Manager->SetApplicationStamp(albaString("albaVMEManagerTest"));
  m_Manager->SetTestMode(true);

  CPPUNIT_ASSERT(m_Manager->MSFIsModified() == false);

  m_Manager->MSFModified(true);

  CPPUNIT_ASSERT(m_Manager->MSFIsModified() == true);

  cppDEL(m_Manager);
}
//----------------------------------------------------------------------------
void albaVMEManagerTest::VmeAddRemoveTest()
//----------------------------------------------------------------------------
{
  m_Manager = new albaVMEManager();
  m_Manager->SetApplicationStamp(albaString("albaVMEManagerTest"));
  m_Manager->SetTestMode(true);

  m_Manager->MSFNew();

  // test vme add
  albaVMESurfaceParametric *sphere;
  albaNEW(sphere);

  m_Manager->VmeAdd(sphere);

  albaVMERoot* root = m_Manager->GetRoot();
  // the surface must be the first root's child
  CPPUNIT_ASSERT(root->GetFirstChild()==sphere);

  // test vme remove
  m_Manager->VmeRemove(sphere);
  CPPUNIT_ASSERT(root->GetFirstChild()==NULL);

  albaDEL(sphere);

  cppDEL(m_Manager);
}
//----------------------------------------------------------------------------
void albaVMEManagerTest::TimeGetBoundsTest()
//----------------------------------------------------------------------------
{
  m_Manager = new albaVMEManager();
  m_Manager->SetApplicationStamp(albaString("albaVMEManagerTest"));
  m_Manager->SetTestMode(true);

  m_Manager->MSFNew();
  
  double min,max;

  m_Manager->TimeGetBounds(&min,&max);

  CPPUNIT_ASSERT(min == 0 && max == 0);

  //load a time-varying vme

  // set file name
  albaString filename = ALBA_DATA_ROOT;
  filename << "\\Test_VMEManager\\test_tv.msf";
  m_Manager->MSFOpen(filename);

  m_Manager->TimeGetBounds(&min,&max);

  CPPUNIT_ASSERT(min == 0 && max == 1);

  cppDEL(m_Manager);
}
//----------------------------------------------------------------------------
void albaVMEManagerTest::TimeSetTest()
//----------------------------------------------------------------------------
{
  m_Manager = new albaVMEManager();
  m_Manager->SetApplicationStamp(albaString("albaVMEManagerTest"));
  m_Manager->SetTestMode(true);

  m_Manager->MSFNew();
  m_Manager->TimeSet(1);

  CPPUNIT_ASSERT(m_Manager->GetRoot()->GetTimeStamp() == 1);

  cppDEL(m_Manager);
}
//----------------------------------------------------------------------------
void albaVMEManagerTest::NotifyAddRemoveTest()
//----------------------------------------------------------------------------
{
  m_Manager = new albaVMEManager();
  m_Manager->SetApplicationStamp(albaString("albaVMEManagerTest"));
  m_Manager->SetTestMode(true);

  m_Manager->MSFNew();
  
  // test vme add
  albaVMESurfaceParametric *sphere;
  albaNEW(sphere);

  m_Logic->m_VmeAddedCalls = 0;

  m_Manager->VmeAdd(sphere);

  CPPUNIT_ASSERT(m_Logic->m_VmeAddedCalls == 1); // the logic was told of the added vme

  albaVMERoot* root = m_Manager->GetRoot();
  // the surface must be the first root's child
  CPPUNIT_ASSERT(root->GetFirstChild()==sphere);

  m_Logic->m_VmeRemovingCalls = 0;

  // test vme remove
  m_Manager->VmeRemove(sphere);
  
  CPPUNIT_ASSERT(m_Logic->m_VmeRemovingCalls == 1); // the logic was told of the removed vme
  
  CPPUNIT_ASSERT(root->GetFirstChild()==NULL);

  albaDEL(sphere);
  
  cppDEL(m_Manager);
}
//----------------------------------------------------------------------------
void albaVMEManagerTest::SetGetFileNameTest()
//----------------------------------------------------------------------------
{

  m_Manager = new albaVMEManager();
  m_Manager->SetApplicationStamp(albaString("albaVMEManagerTest"));
  m_Manager->SetTestMode(true);

  m_Manager->SetFileName(albaString("filename.msf"));

  CPPUNIT_ASSERT(m_Manager->GetFileName().Equals("filename.msf"));

  cppDEL(m_Manager);
}
//----------------------------------------------------------------------------
void albaVMEManagerTest::GetRootTest()
//----------------------------------------------------------------------------
{
  m_Manager = new albaVMEManager();
  m_Manager->SetApplicationStamp(albaString("albaVMEManagerTest"));
  m_Manager->SetTestMode(true);

  CPPUNIT_ASSERT(NULL == m_Manager->GetRoot());

  m_Manager->MSFNew();

  CPPUNIT_ASSERT(m_Manager->GetStorage()->GetRoot() == m_Manager->GetRoot());

  cppDEL(m_Manager);
}
//----------------------------------------------------------------------------
void albaVMEManagerTest::GetStorageTest()
//----------------------------------------------------------------------------
{
  m_Manager = new albaVMEManager();
  m_Manager->SetApplicationStamp(albaString("albaVMEManagerTest"));
  m_Manager->SetTestMode(true);

  CPPUNIT_ASSERT(NULL == m_Manager->GetStorage());

  m_Manager->MSFNew();

  // On event check on storage
  CPPUNIT_ASSERT(NULL != m_Manager->GetStorage());

  cppDEL(m_Manager);
}
//----------------------------------------------------------------------------
void albaVMEManagerTest::MakeBakFileOnSaveTest()
//----------------------------------------------------------------------------
{
  m_Manager = new albaVMEManager();
  m_Manager->SetApplicationStamp(albaString("albaVMEManagerTest"));
  m_Manager->SetTestMode(true);

  m_Manager->MakeBakFileOnSave(true);
  albaVMESurfaceParametric *sphere;
  albaVMESurfaceParametric *cube;

  albaNEW(sphere);
  albaNEW(cube);

  sphere->SetGeometryType(0);
  cube->SetGeometryType(3);

  // create a new msf

 m_Manager->MSFNew(); // do not notify root creation

  // add some vme
  m_Manager->VmeAdd(sphere);
  m_Manager->VmeAdd(cube);

  // set file name
  albaString filename = ALBA_DATA_ROOT;
  filename << "\\Test_VMEManager\\test_save.msf";

  m_Manager->SetFileName(filename);
  m_Manager->MSFSave(); // save the msf in test data directory

  m_Manager->MSFSave(); // save twice to create the bak file!

  albaString bakfilename = ALBA_DATA_ROOT;

  bakfilename << "\\Test_VMEManager\\test_save.msf.bak";
  CPPUNIT_ASSERT(wxFileExists(_T(bakfilename.GetCStr()))); // bak exists?

  // delete it for future test
  bool result = false;
  while(result == false)
  {
    result = wxRemoveFile(_T(filename.GetCStr()));
  }
  result = false;
  while(result == false)
  {
    result = wxRemoveFile(_T(bakfilename.GetCStr()));
  }

  // do not raise particular events

  albaDEL(sphere);
  albaDEL(cube);

  cppDEL(m_Manager);
}
//----------------------------------------------------------------------------
void albaVMEManagerTest::SetDirNameTest()
//----------------------------------------------------------------------------
{
  m_Manager = new albaVMEManager();
  m_Manager->SetApplicationStamp(albaString("albaVMEManagerTest"));
  m_Manager->SetTestMode(true);

  m_Manager->SetDirName(ALBA_DATA_ROOT);

  CPPUNIT_ASSERT(m_Manager->m_MSFDir == ALBA_DATA_ROOT);

  cppDEL(m_Manager);
}
//----------------------------------------------------------------------------
void albaVMEManagerTest::MSFSaveFormatTest()
//----------------------------------------------------------------------------
{
  albaString xmlDir = GET_TEST_DATA_DIR();
  xmlDir << "\\SaveFormatXML";
  albaString legacyDir = GET_TEST_DATA_DIR();
  legacyDir << "\\SaveFormatLegacy";
  wxFileName::Rmdir(xmlDir.GetCStr(), wxPATH_RMDIR_RECURSIVE);
  wxFileName::Rmdir(legacyDir.GetCStr(), wxPATH_RMDIR_RECURSIVE);
  wxFileName::Mkdir(xmlDir.GetCStr(), wxS_DIR_DEFAULT, wxPATH_MKDIR_FULL);
  wxFileName::Mkdir(legacyDir.GetCStr(), wxS_DIR_DEFAULT, wxPATH_MKDIR_FULL);
  albaString xmlFile = xmlDir;
  xmlFile << "\\save_format.msf";
  albaString legacyFile = legacyDir;
  legacyFile << "\\save_format.msf";

  // a surface and a volume
  vtkALBASmartPointer<vtkSphereSource> sphere;
  sphere->Update();
  int numPoints = sphere->GetOutput()->GetNumberOfPoints();

  vtkALBASmartPointer<vtkImageData> image;
  image->SetDimensions(5, 6, 7);
  image->SetSpacing(1, 2, 3);
  image->AllocateScalars(VTK_SHORT, 1);
  for (int i = 0; i < image->GetNumberOfPoints(); i++)
    image->GetPointData()->GetScalars()->SetTuple1(i, i - 100);

  m_Manager = new albaVMEManager();
  m_Manager->SetApplicationStamp(albaString("albaVMEManagerTest"));
  m_Manager->SetTestMode(true);
  m_Manager->MSFNew();

  albaVMESurface *surface;
  albaNEW(surface);
  surface->SetName("Surface");
  CPPUNIT_ASSERT(surface->SetData(sphere->GetOutput(), 0) == ALBA_OK);
  albaVMEVolumeGray *volume;
  albaNEW(volume);
  volume->SetName("Volume");
  CPPUNIT_ASSERT(volume->SetData(image, 0) == ALBA_OK);
  m_Manager->VmeAdd(surface);
  m_Manager->VmeAdd(volume);
  albaDEL(surface);
  albaDEL(volume);

  // default save: version 4.0 and VTK XML data files
  m_Manager->SetFileName(xmlFile);
  m_Manager->MSFSave();
  CPPUNIT_ASSERT(HasVersion(xmlFile, "4.0"));
  CPPUNIT_ASSERT(CountFiles(xmlDir, "vtp") == 1 && CountFiles(xmlDir, "vti") == 1 && CountFiles(xmlDir, "vtk") == 0);

  // legacy save as: version 2.2 and VTK legacy data files, as before the XML format
  m_Manager->SetFileName(legacyFile);
  m_Manager->MSFSave(true);
  CPPUNIT_ASSERT(HasVersion(legacyFile, "2.2"));
  CPPUNIT_ASSERT(CountFiles(legacyDir, "vtk") == 2 && CountFiles(legacyDir, "vtp") == 0 && CountFiles(legacyDir, "vti") == 0);
  // the save as leaves the files of the first save
  CPPUNIT_ASSERT(CountFiles(xmlDir, "vtp") == 1 && CountFiles(xmlDir, "vti") == 1);
  cppDEL(m_Manager);

  // both files are read back, the legacy one is then saved again in the new format
  albaString files[2] = { xmlFile, legacyFile };
  for (int f = 0; f < 2; f++)
  {
    m_Manager = new albaVMEManager();
    m_Manager->SetApplicationStamp(albaString("albaVMEManagerTest"));
    m_Manager->SetTestMode(true);
    m_Manager->MSFNew();
    m_Manager->MSFOpen(files[f]);

    for (int pass = 0; pass < 2; pass++)
    {
      albaVME *readSurface = m_Manager->GetRoot()->FindInTreeByName("Surface");
      albaVME *readVolume = m_Manager->GetRoot()->FindInTreeByName("Volume");
      CPPUNIT_ASSERT(readSurface && readVolume);

      readSurface->GetOutput()->Update();
      vtkPolyData *poly = vtkPolyData::SafeDownCast(readSurface->GetOutput()->GetVTKData());
      CPPUNIT_ASSERT(poly && poly->GetNumberOfPoints() == numPoints);

      readVolume->GetOutput()->Update();
      vtkImageData *readImage = vtkImageData::SafeDownCast(readVolume->GetOutput()->GetVTKData());
      CPPUNIT_ASSERT(readImage);
      int dims[3];
      double spacing[3];
      readImage->GetDimensions(dims);
      readImage->GetSpacing(spacing);
      CPPUNIT_ASSERT(dims[0] == 5 && dims[1] == 6 && dims[2] == 7);
      CPPUNIT_ASSERT(spacing[0] == 1 && spacing[1] == 2 && spacing[2] == 3);
      CPPUNIT_ASSERT(readImage->GetPointData()->GetScalars()->GetDataType() == VTK_SHORT);
      CPPUNIT_ASSERT(readImage->GetPointData()->GetScalars()->GetTuple1(150) == 50);

      if (pass == 0 && f == 1)
      {
        // saving a legacy file in the new format updates the version, the unchanged data files are not rewritten and are still read as legacy files
        m_Manager->MSFSave();
        CPPUNIT_ASSERT(HasVersion(legacyFile, "4.0"));
        CPPUNIT_ASSERT(CountFiles(legacyDir, "vtk") == 2 && CountFiles(legacyDir, "vtp") == 0 && CountFiles(legacyDir, "vti") == 0);

        // modified data is rewritten in the new format and its legacy file removed
        CPPUNIT_ASSERT(albaVMESurface::SafeDownCast(readSurface)->SetData(sphere->GetOutput(), 0) == ALBA_OK);
        m_Manager->MSFSave();
        CPPUNIT_ASSERT(CountFiles(legacyDir, "vtk") == 1 && CountFiles(legacyDir, "vtp") == 1);

        cppDEL(m_Manager);
        m_Manager = new albaVMEManager();
        m_Manager->SetApplicationStamp(albaString("albaVMEManagerTest"));
        m_Manager->SetTestMode(true);
        m_Manager->MSFNew();
        m_Manager->MSFOpen(legacyFile);
      }
      else if (pass == 0)
        break;
    }
    cppDEL(m_Manager);
  }
}
