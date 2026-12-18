/*=========================================================================

 Program: ALBA (Agile Library for Biomedical Applications)
 Module: albaOpImporterMSF
 Authors: Roberto Mucci
 
 Copyright (c) BIC
 All rights reserved. See Copyright.txt or


 This software is distributed WITHOUT ANY WARRANTY; without even
 the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR
 PURPOSE.  See the above copyright notice for more information.

=========================================================================*/

#include "albaDefines.h" 
#include "albaGUIDecl.h"
//----------------------------------------------------------------------------
// NOTE: Every CPP file in the ALBA must include "albaDefines.h" as first.
// This force to include Window,wxWidgets and VTK exactly in this order.
// Failing in doing this will result in a run-time error saying:
// "Failure#0: The value of ESP was not properly saved across a function call"
//----------------------------------------------------------------------------

#include "albaOpImporterMSF.h"

#include "albaZipArchive.h"
#include "albaDirectory.h"

#include "albaEvent.h"
#include "albaVMEStorage.h"
#include "albaVMERoot.h"
#include "albaVMEGroup.h"
#include "albaVMEGeneric.h"
#include "albaDataVector.h"
#include "albaAbsLogicManager.h"

#include "vtkALBASmartPointer.h"

//----------------------------------------------------------------------------
albaCxxTypeMacro(albaOpImporterMSF);
//----------------------------------------------------------------------------

//----------------------------------------------------------------------------
albaOpImporterMSF::albaOpImporterMSF(const albaString &label) :
albaOp(label)
//----------------------------------------------------------------------------
{
  m_OpType  = OPTYPE_IMPORTER;
  m_Canundo = true;
  m_File    = "";
  m_Group   = NULL;
}
//----------------------------------------------------------------------------
albaOpImporterMSF::~albaOpImporterMSF()
//----------------------------------------------------------------------------
{
  albaDEL(m_Group);
  RemoveTempDirectory();
}
//----------------------------------------------------------------------------
albaOp* albaOpImporterMSF::Copy()   
//----------------------------------------------------------------------------
{
  albaOpImporterMSF *cp = new albaOpImporterMSF(m_Label);
  cp->m_File			= m_File;
  return cp;
}
//----------------------------------------------------------------------------
void albaOpImporterMSF::OpRun()   
//----------------------------------------------------------------------------
{
  if (!m_TestMode)
  {
    albaString fileDir = albaGetLastUserFolder();
		
		albaString wildc;
		const	char *ext = GetLogicManager()->GetMsfFileExtension();

		wildc = albaString::Format("All Supported File (*.%s;*.z%s;msf;zmsf)|*.%s;*.%s;*.msf;*.zmsf", ext, ext, ext, ext);
		wildc += albaString::Format("|Alba Project File (*.%s)|*.%s", ext, ext);
		wildc += albaString::Format("|Alba Compressed File (*.z%s)|*.z%s", ext, ext);
		wildc += albaString::Format("|MAF Project File (*.msf)|*.msf");
		wildc += albaString::Format("|MAF Compressed File (*.zmsf)|*.zmsf", ext, ext);

    m_File = albaGetOpenFile(fileDir, wildc, "Choose Project file");
  }

  int result = OP_RUN_CANCEL;
  if(!m_File.IsEmpty()) 
  {
    if (ImportMSF() == ALBA_OK)
    {
      result = OP_RUN_OK;
    }
  }
  NotifyOpEnd(result);
}
//----------------------------------------------------------------------------
int albaOpImporterMSF::ImportMSF()
//----------------------------------------------------------------------------
{
  albaString unixname = m_File;
  albaString path, name, ext;
  albaSplitFileName(m_File.GetCStr(), path, name, ext);

	albaString zippedExt;
	const char *archExt = GetLogicManager()->GetMsfFileExtension();
	zippedExt.Printf("z%s", archExt);

  if(ext == zippedExt.GetCStr())
  {
    unixname = ZIPOpen(m_File);
    if(unixname.IsEmpty())
    {
      if (!m_TestMode)
        albaMessage("Bad or corrupted file!");
      return ALBA_ERROR;
    }
    albaSetWorkingDirectory(m_TmpDir.GetCStr());
  }

  albaString sub_unixname;
  if (unixname.StartsWith("\\\\"))
  {
    sub_unixname = unixname;
    sub_unixname.Erase(0,1);
    sub_unixname.ParsePathName();
    unixname = "\\\\";
    unixname += sub_unixname;
  }
  else
    unixname.ParsePathName(); // convert to unix format

  m_MSFFile = unixname; 
  albaVMEStorage *storage;
  storage = albaVMEStorage::New();
  storage->SetURL(m_MSFFile.GetCStr());
  albaVMERoot *root;
  root = storage->GetRoot();
  root->Initialize();
  root->SetName("RootB");

  int res = storage->Restore();
  if (res != ALBA_OK)
  {
    // if some problems occurred during import give feedback to the user
    if (!m_TestMode)
      albaErrorMessage("Errors during file parsing! Look the log area for error messages.");
    //return ALBA_ERROR;
  }
      
  albaString group_name = albaString::Format("imported from %s.%s",name.GetCStr(),ext.GetCStr());
 
  albaNEW(m_Group);
  m_Group->SetName(group_name);
  m_Group->ReparentTo(m_Input);
  
  while (albaVME *node = root->GetFirstChild())
  {
    node->ReparentTo(m_Group);

    // Losi 03/16/2010 Bug #2049 fix
    albaVMEGeneric *vme = albaVMEGeneric::SafeDownCast(node);
    if(vme)
    {
      // Update data vector id to avoid duplicates
      albaDataVector *dataVector = vme->GetDataVector();
      if(dataVector)
      {
        dataVector->UpdateVectorId();
      }
    }
  }
  m_Group->Update();
  m_Output = m_Group;

  albaDEL(storage);
  return ALBA_OK;
}
//----------------------------------------------------------------------------
const char *albaOpImporterMSF::ZIPOpen(albaString m_File)
//----------------------------------------------------------------------------
{
  albaString ZipFile;
  ZipFile = m_File;
  albaString zip_cache = albaPathOnly(m_File.GetCStr());
  if (zip_cache.IsEmpty())
  {
    zip_cache = albaGetAppDataDirectory();
  }
  zip_cache = zip_cache + "\\~TmpData";
  if (!albaDirExists(zip_cache.GetCStr()))
    albaCreateDir(zip_cache.GetCStr());
  m_TmpDir = zip_cache;

  std::vector<albaString> files = albaZipArchive::ExtractAll(ZipFile, m_TmpDir);
  if (files.empty())
  {
    RemoveTempDirectory();
    return "";
  }

  for (int i = 0; i < files.size(); i++)
  {
    albaString path, name, ext;
    albaSplitFileName(files[i], path, name, ext);
    if (ext == "msf")
      m_MSFFile = files[i]; // the extracted msf
  }

  if (m_MSFFile == "")
  {
    if (!m_TestMode)
      albaErrorMessage("compressed archive is not a valid msf file!");
    return "";
  }

  return m_MSFFile.GetCStr();
}
//----------------------------------------------------------------------------
void albaOpImporterMSF::RemoveTempDirectory()
//----------------------------------------------------------------------------
{
  if (m_TmpDir != "")
  {
    albaSetWorkingDirectory(albaGetAppDataDirectory());
    //remove tmp directory due to zip extraction or compression
    if (albaDirExists(m_TmpDir))
    {
      albaDirectory dir;
      dir.Load(m_TmpDir);
      for (int i = 0; i < dir.GetNumberOfFiles(); i++)
        albaRemoveFile(m_TmpDir + "/" + dir.GetFile(i));
      albaRemoveDir(m_TmpDir);
    }
    m_TmpDir = "";
  }
}

//----------------------------------------------------------------------------
char ** albaOpImporterMSF::GetIcon()
{
#include "pic/MENU_IMPORT_ALBA.xpm"
	return MENU_IMPORT_ALBA_xpm;
}
