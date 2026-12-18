/*=========================================================================

 Program: ALBA (Agile Library for Biomedical Applications)
 Module: albaOpGarbageCollectMSFDir
 Authors: Stefano Perticoni
 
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


#include "albaOpGarbageCollectMSFDir.h"
#include "albaDecl.h"
#include "albaGUIDecl.h"
#include "albaEvent.h"
#include "albaGUI.h"

#include "albaVMEStorage.h"
#include "albaDataVector.h"
#include "albaVMEItem.h"
#include "albaVMEGenericAbstract.h"
#include "albaVMERoot.h"
#include "albaVMEIterator.h"
#include "albaVMEExternalData.h"
#include "vtkDirectory.h"
#include <algorithm>
#include <iterator> 
#include "albaOpValidateTree.h"

//----------------------------------------------------------------------------
// Constants :
//----------------------------------------------------------------------------

//----------------------------------------------------------------------------
albaCxxTypeMacro(albaOpGarbageCollectMSFDir);
//----------------------------------------------------------------------------

//----------------------------------------------------------------------------
albaOpGarbageCollectMSFDir::albaOpGarbageCollectMSFDir(const albaString &label) :
albaOp(label)
//----------------------------------------------------------------------------
{
  m_OpType	= OPTYPE_OP;
  m_Canundo = false;
}
//----------------------------------------------------------------------------
albaOpGarbageCollectMSFDir::~albaOpGarbageCollectMSFDir()
//----------------------------------------------------------------------------
{
}
//----------------------------------------------------------------------------
albaOp* albaOpGarbageCollectMSFDir::Copy()   
//----------------------------------------------------------------------------
{
	return new albaOpGarbageCollectMSFDir(m_Label);
}
//----------------------------------------------------------------------------
void albaOpGarbageCollectMSFDir::OpRun()
//----------------------------------------------------------------------------
{
  albaString msg = "This operation will remove garbage data from your msf dir and \
clear the Undo stack. \
 \
Before continuing please make sure you have a working msf backup. \
Removed files will be written to Log Area. \
Proceed?";

  if (m_TestMode == false)
  {
    if (!albaAskYesNo(msg, "Confirm"))
    {
      NotifyOpEnd(OP_RUN_CANCEL);
      return;
    }
  }
 
  this->GarbageCollect();

  NotifyOpEnd(OP_RUN_OK);
}

int albaOpGarbageCollectMSFDir::GetFilesToRemove( set<albaString> &filesToRemoveSet )
{
  assert(m_Input);
  albaOpValidateTree* validateTree = new albaOpValidateTree();
  validateTree->SetInput(m_Input);

  // the input msf must be valid
  int result = validateTree->ValidateTree();
  
  if (result == albaOpValidateTree::VALIDATE_SUCCESS)
  {
    // continue
  } 
  else
  {
    albaString msg = "MSF Tree is invalid, exiting";

    if (!m_TestMode)
    {
      albaMessage("%s", msg.GetCStr());
    }
    albaLogMessage("MSF Tree is invalid, exiting");
    return ALBA_ERROR;
  }
  
  set<albaString> msfTreeFiles;
  result = validateTree->GetMSFTreeABSFileNamesSet(msfTreeFiles);

  if (result == ALBA_OK)
  {
    set<albaString> msfDirFiles = this->GetMSFDirABSFileNamesSet();

    // add the msf file name:
    albaString msfXMLFileABSFileName = GetMSFXMLFileAbsFileName(m_Input);

    assert(albaFileExists(msfXMLFileABSFileName));
    msfTreeFiles.insert(msfXMLFileABSFileName.GetCStr());

    // add the backup file if present:
    albaString msfXMLBackupFile = msfXMLFileABSFileName.Append(".bak");
    msfXMLBackupFile.Replace("/","\\");

    if (albaFileExists(msfXMLBackupFile.GetCStr()))
    {
      msfTreeFiles.insert(msfXMLBackupFile.GetCStr());
    }

    filesToRemoveSet = SetDifference(msfDirFiles, msfTreeFiles);

    PrintSet(filesToRemoveSet);
  }
  else
  {
    return ALBA_ERROR;
  }

  cppDEL(validateTree);
  return ALBA_OK;
}

void albaOpGarbageCollectMSFDir::PrintSet( set<albaString> inputSet )
{
  set<albaString>::iterator iter;
  iter = inputSet.begin();

  ostringstream stringStream;
  stringStream << endl;

  while( iter != inputSet.end() ) 
  {
    stringStream << *iter << endl << endl;
    ++iter;
  }

  albaLogMessage(stringStream.str().c_str());
}

set<albaString> albaOpGarbageCollectMSFDir::GetMSFDirABSFileNamesSet()
{
  assert(m_Input);
  albaString msfABSPath = GetMSFDirAbsPath(m_Input);
  
  assert(msfABSPath.IsEmpty() == false);
  assert(albaDirExists(msfABSPath.GetCStr()));

  m_MSFDirABSFileNamesSet.clear();

  vtkDirectory *directoryReader = vtkDirectory::New();
  directoryReader->Open(msfABSPath);
  for (int i=0; i < directoryReader->GetNumberOfFiles(); i++) // skipping "." and ".." dir
  {
    albaString localFileName = directoryReader->GetFile(i);

    albaString absFileName;
    absFileName << msfABSPath;
    absFileName << "/";
    absFileName << localFileName;

    absFileName.Replace("/","\\");

    if ((strcmp(localFileName,".") == 0) || \
      (strcmp(localFileName,"..") == 0)) 
    {
      continue;
    }
    else if (albaFileExists(absFileName.GetCStr()))
    {     
      m_MSFDirABSFileNamesSet.insert(absFileName.GetCStr());
    }
  }
  
  vtkDEL(directoryReader);
  return m_MSFDirABSFileNamesSet;
}

set<albaString> albaOpGarbageCollectMSFDir::SetDifference( set<albaString> &s1, set<albaString> &s2 )
{
  set<albaString> result;
  set_difference(s1.begin(), s1.end(), \
    s2.begin(), s2.end(),
    inserter(result, result.end()));

  return result;
}

albaString albaOpGarbageCollectMSFDir::GetMSFDirAbsPath(albaVME *anyTreeNode)
{
  albaVMERoot* root = albaVMERoot::SafeDownCast(anyTreeNode->GetRoot());
  assert(root);

  albaVMEStorage *storage = root->GetStorage();
  assert(storage);

  albaString msfABSPath = ""; // empty by default
 
  if (storage != NULL)
  {  
    msfABSPath = storage->GetURL();
    msfABSPath.ExtractPathName();
  }

  albaString tmp = msfABSPath.GetCStr();
  tmp.Replace("/","\\");

  return tmp;
}

albaString albaOpGarbageCollectMSFDir::GetMSFXMLFileAbsFileName(albaVME *anyTreeNode)
{
  albaVMERoot* root = albaVMERoot::SafeDownCast(anyTreeNode->GetRoot());
  assert(root);

	albaVMEStorage *storage = root->GetStorage();
  assert(storage);

  albaString msfXMLFileAbsFileName = ""; // empty by default

  if (storage != NULL)
  {  
    msfXMLFileAbsFileName = storage->GetURL();
  }

  msfXMLFileAbsFileName.Replace("/","\\");

  return msfXMLFileAbsFileName;
}

int albaOpGarbageCollectMSFDir::GarbageCollect()
{
  set<albaString> filesToRemove;
  int errorCode = GetFilesToRemove(filesToRemove);
  
  set<albaString>::iterator iter;
  iter = filesToRemove.begin();

  ostringstream stringStream;
  stringStream << endl;

  while( iter != filesToRemove.end() ) 
  {
    string fileToRemove = *iter;
    stringStream << "Deleting: " << fileToRemove << endl;
    
    bool result = albaRemoveFile(albaString(fileToRemove.c_str()));
    
    if (result == false)
    {
      return ALBA_ERROR;  
    }
      
    stringStream << "OK" << endl;
    albaLogMessage(stringStream.str().c_str());
    
    ++iter;
  }
 
  // Clear UnDo stack if successful
  if (GetOpManager())
    GetOpManager()->ClearUndoStack();

  return ALBA_OK;
}