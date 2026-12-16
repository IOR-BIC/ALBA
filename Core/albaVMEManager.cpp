/*=========================================================================

 Program: ALBA (Agile Library for Biomedical Applications)
 Module: albaVMEManager
 Authors: Silvano Imboden
 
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


#include "albaVMEManager.h"
#include "albaGUIMainFrame.h"
#include "albaServiceLocator.h"
#include "albaAbsLogicManager.h"

#include <albaGUIBusyInfo.h>
#include "albaGUIFileHistory.h"
#include "albaZipArchive.h"
#include "albaDirectory.h"
#include <sys/stat.h>
#include <ctime>

#include "albaDecl.h"
#include "albaGUIDecl.h"
#include "albaVME.h"
#include "albaVMEStorage.h"

#include "albaVMEIterator.h"
#include "albaTagArray.h"

#include <fstream>
#include "albaVMEItemVTK.h"
#include "vtkDataWriter.h"

//----------------------------------------------------------------------------
// Split a file name in folder, name without extension and extension
static void SplitFileName(const char *fileName, albaString &path, albaString &name, albaString &ext)
{
	std::string file = fileName;
	size_t slash = file.find_last_of("/\\");
	path = slash == std::string::npos ? "" : file.substr(0, slash).c_str();
	std::string fullName = slash == std::string::npos ? file : file.substr(slash + 1);
	size_t dot = fullName.find_last_of('.');
	name = fullName.substr(0, dot).c_str();
	ext = dot == std::string::npos ? "" : fullName.substr(dot + 1).c_str();
}
//----------------------------------------------------------------------------
// Return the current date and time as dd/mm/yyyy hh:mm:ss
static albaString GetDateAndTime()
{
	time_t now = time(NULL);
	tm *t = localtime(&now);
	albaString dateAndTime;
	dateAndTime.Printf("%02d/%02d/%02d %02d:%02d:%02d", t->tm_mday, t->tm_mon + 1, t->tm_year + 1900, t->tm_hour, t->tm_min, t->tm_sec);
	return dateAndTime;
}

//----------------------------------------------------------------------------
albaVMEManager::albaVMEManager()
{
  m_Modified    = false;
	m_MakeBakFile = true;
	m_Storage     = NULL;
  m_Crypting    = false;
  m_LoadingFlag = false;
  m_FileHistoryIdx = -1;

	m_MSFDir   = albaGetLastUserFolder();
	m_MSFFile  = "";
	m_ZipFile  = "";
  m_TmpDir   = "";
  m_MsfFileExtension = "msf";

	m_FileHistory = new albaGUIFileHistory;

	m_IgnoreAppStamp = false;
  
	m_TestMode = false;
}
//----------------------------------------------------------------------------
albaVMEManager::~albaVMEManager()
{
  m_LoadingFlag = true; // the VMEs detached while the tree is destroyed are not notified
  if(m_Storage) 
    NotifyRemove( m_Storage->GetRoot() ); // //SIL. 11-4-2005:  - cast root to node -- maybe to be removed

  m_AppStamp.clear();
  
  albaDEL(m_Storage);
  cppDEL(m_FileHistory);
}
//----------------------------------------------------------------------------
void albaVMEManager::VmeAttached(albaVME *vme)
{
	if (!m_LoadingFlag && GetRoot() && vme->GetRoot() == GetRoot())
	{
		NotifyAdd(vme);
		MSFModified(true);
	}
}
//----------------------------------------------------------------------------
void albaVMEManager::VmeDetaching(albaVME *vme)
{
	if (!m_LoadingFlag && GetRoot() && vme->GetRoot() == GetRoot())
	{
		NotifyRemove(vme);
		MSFModified(true);
	}
}

//----------------------------------------------------------------------------
albaVMERoot *albaVMEManager::GetRoot()
{
  return (m_Storage?m_Storage->GetRoot():NULL);
}
//----------------------------------------------------------------------------
albaVMEStorage *albaVMEManager::GetStorage()
{
  return m_Storage;
}
//----------------------------------------------------------------------------
void albaVMEManager::SetApplicationStamp(albaString &appstamp)
{
  // Add a single application stamp; this is done automatically while creating the application with the application name
  m_AppStamp.push_back(appstamp);
}
//----------------------------------------------------------------------------
void albaVMEManager::SetApplicationStamp(std::vector<albaString> appstamp)
{
  // Add a vector of time stamps; this can be done manually for adding compatibility with other applications. 
  // The application name itself must not be included since it was already added with the other call (see function above).
  for (int i=0; i<appstamp.size();i++)
  {
    m_AppStamp.push_back(appstamp.at(i));
  }
}

//----------------------------------------------------------------------------
void albaVMEManager::RemoveTempDirectory()
{
  if (m_TmpDir != "")
  {
    albaSetWorkingDirectory(albaGetAppDataDirectory());
    if (albaDirExists(m_TmpDir)) //remove tmp directory due to zip extraction or compression
    {
      albaDirectory dir;
      dir.Load(m_TmpDir);
      for (int i = 0; i < dir.GetNumberOfFiles(); i++)
        albaRemoveFile(m_TmpDir + "/" + dir.GetFile(i));
      albaRmdir(m_TmpDir);
    }
    m_TmpDir = "";
  }
}
//----------------------------------------------------------------------------
void albaVMEManager::MSFNew()
{
  if (m_Storage)
  {
    m_Storage->GetRoot()->CleanTree();
    if (albaServiceLocator::GetOpManager())
      albaServiceLocator::GetOpManager()->ClearUndoStack();
  }

  RemoveTempDirectory(); // remove the temporary directory

  m_Modified = false;

  m_LoadingFlag = true; // set the loading flag to prevent the manager
                        // notify the VMEs attached and detached while the tree is loaded

  if (m_Storage)
    NotifyRemove(m_Storage->GetRoot());
  m_Storage = albaServiceLocator::GetLogicManager()->CreateStorage(m_Storage); // the logic deletes the old storage and creates the new one
  m_Storage->GetRoot()->Initialize();
  m_LoadingFlag = false;
	  
	//Add the application stamps
	albaTagItem tag_appstamp;
	tag_appstamp.SetName("APP_STAMP");
	tag_appstamp.SetValue(this->m_AppStamp.at(0).GetCStr());
	m_Storage->GetRoot()->GetTagArray()->SetTag(tag_appstamp); // set the appstamp tag for the root
  AddCreationDate(m_Storage->GetRoot());
	albaServiceLocator::GetLogicManager()->VmeAdded(m_Storage->GetRoot());
	albaServiceLocator::GetLogicManager()->VmeSelected(m_Storage->GetRoot());

  m_MSFFile = ""; //next MSFSave will ask for a filename
  m_ZipFile = ""; 
}

//----------------------------------------------------------------------------
void albaVMEManager::AddCreationDate(albaVME *vme)
{
  albaString dateAndTime = GetDateAndTime();
 
  albaTagItem tag_creationDate;
  tag_creationDate.SetName("Creation_Date");
  tag_creationDate.SetValue(dateAndTime);
  vme->GetTagArray()->SetTag(tag_creationDate); // set creation date tag for the specified vme
}

//----------------------------------------------------------------------------
bool albaVMEManager::CheckFileUpdated(const char *filePath, time_t previousModTime)
{
	struct stat fileStat;
	if (stat(filePath, &fileStat) != 0)
	{
		albaErrorMessage("Error Saving, file does not exist: %s", filePath);
		return false;
	}

	// the times have a precision of one second
	if (fileStat.st_mtime >= previousModTime)
	{
		albaLogMessage("File was successfully updated.");
		return true;
	}
	else
	{
		albaErrorMessage("File was not updated, try to save to a differnt location");
		return false;
	}
}

//----------------------------------------------------------------------------
int  albaVMEManager::MSFOpen(int file_id)
{
  m_FileHistoryIdx = albaGUIFileHistory::GetIndexFromMenuId(file_id);
	albaString file = m_FileHistory->GetHistoryFile(m_FileHistoryIdx); // get the filename from history
	return MSFOpen(file);
}
//----------------------------------------------------------------------------
int albaVMEManager::MSFOpen(albaString filename)
{
  albaGUIBusyInfo wait("Loading Project: Please wait", m_TestMode);
   
  // open a local msf
  if(!albaFileExists(filename))
	{
		albaString msg;
    msg = "File ";
		msg << filename;
		msg << " not found!";
		albaWarningMessage(msg, "Warning");
    if(m_FileHistoryIdx != -1)
    {
      m_FileHistory->RemoveFileFromHistory(m_FileHistoryIdx); // remove filename to history
      m_FileHistory->Save(); // Save file history to registry
      m_FileHistoryIdx = -1;
    }

		return ALBA_ERROR; 
	}

  MSFNew(); // insert and select the root - reset m_MSFFile - delete the old storage and create a new one
  
  albaString unixname = filename;
  
  albaString path, name, ext;
  SplitFileName(filename, path, name, ext);
  ext.ToLower();

	if(ext == "z" + m_MsfFileExtension) 
  {
    unixname = ZIPOpen(filename); // open the zmsf archive and extract it to the temporary directory
    if(unixname.IsEmpty())
    {
    	albaMessage(("Bad or corrupted z" + m_MsfFileExtension + " file!").GetCStr());
      m_Modified = false;
      m_Storage->Delete();
      m_Storage = NULL;
      MSFNew();
      return ALBA_ERROR;
    }
    albaSetWorkingDirectory(m_TmpDir);
  }
  
  // convert to unix format
  albaString sub_unixname;
  if (unixname.StartsWith("\\\\"))
  {
    // prevent to revert the remote mounted disk back slash characters.
    sub_unixname = unixname;
    sub_unixname.Erase(0,1);
    sub_unixname.ParsePathName();
    unixname = "\\\\";
    unixname += sub_unixname;
  }
  else
    unixname.ParsePathName();

  m_MSFFile = unixname; 
  m_Storage->SetURL(m_MSFFile.GetCStr());
 
  m_LoadingFlag = true; // set m_LoadingFlag to prevent the manager
                        // notify the VMEs attached and detached while the tree is loaded
  int res = m_Storage->Restore(); // restore the tree
  if (res != ALBA_OK)
  {
    albaErrorMessage("Errors during file parsing! Look the log area for error messages."); // if some problems occurred during import give feedback to the user
  }
  m_LoadingFlag = false;

  albaTimeStamp b[2];
  albaVMERoot *root_node = m_Storage->GetRoot();
  root_node->GetOutput()->GetTimeBounds(b);
  root_node->SetTreeTime(b[0]); // Set tree time to the starting time
  
	////////////////////////////////  Application Stamp managing ////////////////////
	if(!root_node->GetTagArray()->IsTagPresent("APP_STAMP"))
	{
		//update the old data files to support Application Stamp
		albaTagItem tag_appstamp;
		tag_appstamp.SetName("APP_STAMP");
		tag_appstamp.SetValue(this->m_AppStamp.at(0).GetCStr());
		root_node->GetTagArray()->SetTag(tag_appstamp); // set appstamp tag of the root
	}

	albaString app_stamp;
  app_stamp << root_node->GetTagArray()->GetTag("APP_STAMP")->GetValue();
  // First check for compatibility with all stored App stamps
  bool stamp_found = false;
  for (int k=0; k<m_AppStamp.size(); k++)
  {
    // Check with the Application name
    if (app_stamp.Equals(m_AppStamp.at(k).GetCStr()))
    {
      stamp_found = true;
    }
   
  }
	if((app_stamp.Equals("INVALID") || !stamp_found) && !m_IgnoreAppStamp) 
	{
		if (!albaAskYesNo("This file was not created under this application\nYou can lose data.\n\nAre you sure to open this file?", "Confirm"))
		{
			//Application stamp not valid
			m_Modified = false;
    
			MSFNew();
			return ALBA_ERROR;
		}
	}
	///////////////////////////////////////////////////////////////////////////////// 
  NotifyAdd(root_node); // add the storage root (the tree) with events notification

	albaServiceLocator::GetLogicManager()->VmeSelected(root_node);
  if (albaServiceLocator::GetViewManager())
    albaServiceLocator::GetViewManager()->CameraReset();

	if (m_TmpDir != "")
	{
    m_FileHistory->AddFileToHistory(m_ZipFile.GetCStr()); // add the zmsf file to the history
	}
  else
  {
    m_FileHistory->AddFileToHistory(m_MSFFile.GetCStr()); // add the msf file to the history
  }

	m_FileHistory->Save(); // save file history to registry
  m_FileHistoryIdx = -1;

  return res;
}
//----------------------------------------------------------------------------
const char *albaVMEManager::ZIPOpen(albaString filename)
{
  m_ZipFile = filename;
  albaString zip_cache = albaPathOnly(filename); // get the directory
  if (zip_cache.IsEmpty())
    zip_cache = m_Storage->GetTmpFolder();

  // a new temporary directory in which extract the archive
  albaString base = zip_cache + "/albaZip";
  for (int i = 0; albaDirExists(zip_cache = albaString::Format("%s%d", base.GetCStr(), i)); i++);
  zip_cache.ParsePathName();
  albaMkdir(zip_cache);
  m_TmpDir = zip_cache;

  std::vector<albaString> files = albaZipArchive::ExtractAll(m_ZipFile, m_TmpDir);
  if (files.empty())
  {
    // no files found inside the archive
    RemoveTempDirectory();
    return "";
  }

  for (int i = 0; i < files.size(); i++)
  {
    albaString path, name, ext;
    SplitFileName(files[i], path, name, ext);
    ext.ToLower();
    if (ext == m_MsfFileExtension)
      m_MSFFile = files[i]; // the extracted msf
  }

  if (m_MSFFile == "") // msf file not extracted
  {
    albaMessage(("compressed archive is not a valid " + m_MsfFileExtension + " file!").GetCStr(), "Error");
    return "";
  }

  // return the extracted msf filename
  return m_MSFFile.GetCStr();
}
//----------------------------------------------------------------------------
void albaVMEManager::ZIPSave(albaString filename)
{
  m_ZipFile = filename.IsEmpty() ? "" : filename;

  if (m_ZipFile.IsEmpty())
  {
    return;
  }

  // all the files of the temporary directory
  std::vector<albaString> files;
  albaDirectory dir;
  dir.Load(m_TmpDir);
  for (int i = 0; i < dir.GetNumberOfFiles(); i++)
  {
    albaString file = m_TmpDir + "/" + dir.GetFile(i);
    if (albaFileExists(file))
      files.push_back(file);
  }

  if (!MakeZip(m_ZipFile, files))
  {
    albaMessage("Failed to create compressed archive!","Error");
  }
}
//----------------------------------------------------------------------------
bool albaVMEManager::MakeZip(const albaString &zipname, std::vector<albaString> &files)
{
  albaZipArchive zip;
  if (!zip.Create(zipname))
    return false;

  for (int i = 0; i < files.size(); i++)
  {
    std::ifstream in(files[i].GetCStr(), std::ios_base::binary);
    if (!in)
      continue;
    std::vector<char> data((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());

    albaString path, name, ext;
    SplitFileName(files[i], path, name, ext);
    albaString entryName = name + "." + ext;
    if (!zip.AddEntry(entryName, data.data(), (unsigned long)data.size())) // put the file inside the archive
      return false;
  }

  return zip.Close();
}
//----------------------------------------------------------------------------
int albaVMEManager::MSFSave(int legacy_mode)
{
  int ret=ALBA_OK;

	bool fromDifferentApp = false;
	if (m_Storage)
	{
		albaVMERoot *root_node = m_Storage->GetRoot();
		albaString app_stamp;
		app_stamp << root_node->GetTagArray()->GetTag("APP_STAMP")->GetValue();
		fromDifferentApp = !app_stamp.Equals(m_AppStamp.at(0).GetCStr());
	}

  if(m_MSFFile.IsEmpty() || fromDifferentApp) 
  {
    // ask for the new file name.
    albaString wildc = ("Project file (*."+ m_MsfFileExtension +")|*."
		              + m_MsfFileExtension +"|Compressed file (*.z"+ m_MsfFileExtension +")|*.z" + m_MsfFileExtension + "");
    albaString file = albaGetSaveFile(m_MSFDir, wildc);
    if(file.IsEmpty())
      return ALBA_ERROR;
   
    albaString path, name, ext, file_dir;
    SplitFileName(file, path, name, ext);

		if (!albaFileExists(file))
		{
			file_dir = path + "/" + name;  //Put the file in a folder with the same name
			if (!albaDirExists(file_dir))
				albaMkdir(file_dir);

			albaString lowerExt = ext;
			lowerExt.ToLower();
			if (lowerExt == "z" + m_MsfFileExtension)
			{
				m_ZipFile = file;
				m_TmpDir = path + "/" + name;
				//ext = "msf";
				ext = m_MsfFileExtension;
			}
			file = file_dir + "/" + name + "." + ext;
		}

    // convert to unix format
    albaString sub_unixname;
    if (file.StartsWith("\\\\"))
    {
      // prevent to revert the remote mounted disk back slash characters.
      sub_unixname = file;
      sub_unixname.Erase(0,1);
      sub_unixname.ParsePathName();
      file = "\\\\";
      file += sub_unixname;
    }
    else
      file.ParsePathName();

    m_MSFFile = file.GetCStr();
  }

  if(albaFileExists(m_MSFFile) && m_MakeBakFile) // an msf with the same name exists
	{
    albaString bak_filename = m_MSFFile + ".bak";                // create the backup for the saved msf
    albaRenameFile(m_MSFFile, bak_filename);  // renaming the founded one
	}
	
  albaGUIBusyInfo wait("Saving Project: Please wait",m_TestMode);
  
	//Update the application stamps
	albaTagItem tag_appstamp;
	tag_appstamp.SetName("APP_STAMP");
	tag_appstamp.SetValue(this->m_AppStamp.at(0).GetCStr());
	m_Storage->GetRoot()->GetTagArray()->SetTag(tag_appstamp); // set the appstamp tag for the root
	AddCreationDate(m_Storage->GetRoot());

  m_Storage->SetURL(m_MSFFile.GetCStr());

	time_t beforeSaveTime = time(NULL); // Assume now if it doesn't exist yet

	albaString currentVersion = m_Storage->GetVersion();
	int currentVTKFilesVersion = albaVMEItemVTK::GetVTKFileVersion();

  if(legacy_mode)
  {
    m_Storage->SetVersion("2.2");
		albaVMEItemVTK::SetVTKFileVersion(vtkDataWriter::VTK_LEGACY_READER_VERSION_4_2);
  }

	int res = m_Storage->Store(); // store the tree

	m_Storage->SetVersion(currentVersion); // restore the current version
	albaVMEItemVTK::SetVTKFileVersion(currentVTKFilesVersion); // restore the current VTK file version

  if (res != ALBA_OK) // store the tree
  {
    albaErrorMessage("Error during saving, try to save to another location");
		return false;
  }

	if (!CheckFileUpdated(m_MSFFile, beforeSaveTime))
		return false;

  // add the msf (or zmsf) to the history
  if (!m_ZipFile.IsEmpty())
  {
    ZIPSave(m_ZipFile);
    m_FileHistory->AddFileToHistory(m_ZipFile.GetCStr()); // add the zmsf to the file history
  }
  else
  {
    m_FileHistory->AddFileToHistory(m_MSFFile.GetCStr()); // add the msf to the file history
  }
	m_FileHistory->Save();
  m_Modified = false;


  return ret;
}
//----------------------------------------------------------------------------
int albaVMEManager::MSFSaveAs(int legacy_mode)
{
  int retValue;
  albaString oldFileName;
  oldFileName=m_MSFFile;
  m_MSFFile = ""; // set filenames to empty so the MSFSave method will ask for them
  m_ZipFile = "";
  m_MakeBakFile = false;
  retValue=MSFSave(legacy_mode);
  //if the user cancel save operation the name will be empty 
  if (m_MSFFile=="")
    m_MSFFile=oldFileName;
  
  return retValue;
}

//----------------------------------------------------------------------------
void albaVMEManager::VmeAdd(albaVME *vme)
{
  if(vme != NULL)
  {
    // check the node's parent
    albaVME *vp = vme->GetParent();  
    assert( vp == NULL || m_Storage->GetRoot()->IsInTree(vp) );
    if(vp == NULL) 
			vme->ReparentTo(m_Storage->GetRoot()); // reparent the node to the root

    m_Modified = true;
  }
}
//----------------------------------------------------------------------------
void albaVMEManager::VmeRemove(albaVME *vme)
{
  if(vme != NULL && m_Storage->GetRoot() /*&& m_Storage->GetRoot()->IsInTree(n)*/) 
  {
    assert(m_Storage->GetRoot()->IsInTree(vme));
    vme->ReparentTo(NULL);
    m_Modified = true;
  }
}
//----------------------------------------------------------------------------
void albaVMEManager::TimeSet(double time)
{
  if(m_Storage->GetRoot()) m_Storage->GetRoot()->SetTreeTime(time); // set the tree time
}
//----------------------------------------------------------------------------
void albaVMEManager::TimeGetBounds(double *min, double *max)
{
  albaTimeStamp b[2];
  if(m_Storage->GetRoot()) 
  {
    m_Storage->GetRoot()->GetOutput()->GetTimeBounds(b); // get the root's time bounds
    *min = b[0];
    *max = b[1];
  }
  else
  {
    // no msf
    *min = 0;
    *max = 0;
  }
}
//----------------------------------------------------------------------------
void albaVMEManager::NotifyRemove(albaVME *vme)
{
  albaVMEIterator *iter = vme->NewIterator();
  iter->IgnoreVisibleToTraverse(true); // ignore visible to traverse flag and visits all nodes
  iter->SetTraversalModeToPostOrder(); // traverse is: first the subtree left to right, then the root
  for (albaVME *node = iter->GetFirstNode(); node; node = iter->GetNextNode())
		albaServiceLocator::GetLogicManager()->VmeRemoving(node);
  iter->Delete();
}
//----------------------------------------------------------------------------
void albaVMEManager::NotifyAdd(albaVME *vme)
{
  albaVMEIterator *iter = vme->NewIterator();
  iter->IgnoreVisibleToTraverse(true); // ignore visible to traverse flag and visits all nodes
  for (albaVME *node = iter->GetFirstNode(); node; node = iter->GetNextNode())
  {
    albaVMERoot *root = GetRoot();
    if (root != NULL)
    {
      if (node)
      {
        // Update the new VME added to the tree with the current time-stamp
        // present in the tree.
        node->SetTimeStamp(root->GetTimeStamp());
      }
    }

    albaServiceLocator::GetLogicManager()->VmeAdded(node);
  }
  iter->Delete();
  m_Modified = true;
}
//----------------------------------------------------------------------------
void albaVMEManager::SetFileHistoryMenu(albaGUIMainFrame *frame, const char *path)
{
	if (frame)
		frame->SetFileHistoryMenu(m_FileHistory, path);
	m_FileHistory->Load(); // Loads file history from registry
}
//----------------------------------------------------------------------------
bool albaVMEManager::AskConfirmAndSave()
{
  bool go = true;
	if (m_Modified) // check if the msf has been modified
	{
		albaAnswer answer = albaAskYesNoCancel("Your work is modified, would you like to save it?", "Confirm"); // ask user if will save msf before closing
		if (answer == ALBA_ANSWER_CANCEL) go = false;
		if (answer == ALBA_ANSWER_YES) MSFSave();
	}
	return go;
}

