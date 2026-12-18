/*=========================================================================

 Program: ALBA (Agile Library for Biomedical Applications)
 Module: albaDecl
 Authors: Silvano Imboden

 Copyright (c) BIC
 All rights reserved. See Copyright.txt or


 This software is distributed WITHOUT ANY WARRANTY; without even
 the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR
 PURPOSE.  See the above copyright notice for more information.

=========================================================================*/
#include "albaDefines.h"

#include "albaDecl.h"

#include <math.h>
#include <stdio.h>
#include <ctype.h>
#include <windows.h>
#include <shlobj.h>

#pragma comment(lib, "shell32.lib")

static albaString GLO_appDebugDir;
static albaAppNameProvider GLO_appNameProvider = NULL;

//----------------------------------------------------------------------------
void albaSetAppNameProvider(albaAppNameProvider provider)
{
	GLO_appNameProvider = provider;
}

//----------------------------------------------------------------------------
// Directory of the executable, without the last separator
static albaString albaGetExecutableDirectory()
{
	char exePath[MAX_PATH];
	DWORD len = GetModuleFileNameA(NULL, exePath, MAX_PATH);
	if (len == 0 || len >= MAX_PATH)
		return "";
	return albaPathOnly(exePath);
}

//----------------------------------------------------------------------------
albaString albaGetAppName()
{
	albaString name;
	if (GLO_appNameProvider)
		name = GLO_appNameProvider();
	if (name.IsEmpty())
	{
		char exePath[MAX_PATH];
		DWORD len = GetModuleFileNameA(NULL, exePath, MAX_PATH);
		if (len > 0 && len < MAX_PATH)
		{
			const char *base = albaString::BaseName(exePath);
			const char *dot = strrchr(base, '.');
			name.NCopy(base, dot ? (int)(dot - base) : (int)strlen(base));
		}
	}
	return name;
}

//----------------------------------------------------------------------------
// A known shell folder (CSIDL_xxx), "" if not available
static albaString albaGetShellFolder(int csidl)
{
	char path[MAX_PATH];
	if (FAILED(SHGetFolderPathA(NULL, csidl, NULL, SHGFP_TYPE_CURRENT, path)))
		return "";
	return path;
}

//----------------------------------------------------------------------------
albaString albaGetApplicationDirectory()
{
	if (!GLO_appDebugDir.IsEmpty())
		return GLO_appDebugDir;

	// parent of the executable directory
	albaString parent = albaGetExecutableDirectory();
	parent << "\\..";
	char fullPath[MAX_PATH];
	DWORD len = GetFullPathNameA(parent.GetCStr(), MAX_PATH, fullPath, NULL);
	if (len == 0 || len >= MAX_PATH)
		return "";
	return fullPath;
}

//----------------------------------------------------------------------------
albaString albaGetAppDataDirectory()
{
	//getting user app directory: <user application data>\<application name>
	albaString appData_dir = albaGetShellFolder(CSIDL_APPDATA);
	albaString appName = albaGetAppName();
	if (!appName.IsEmpty())
		appData_dir << "\\" << appName.GetCStr();
	return appData_dir;
}

//----------------------------------------------------------------------------
albaString albaGetDocumentsDirectory()
{
	//getting the Documents directory
	return albaGetShellFolder(CSIDL_PERSONAL);
}

//----------------------------------------------------------------------------
void albaSetAppDebugDir(const char *ddir)
{
	GLO_appDebugDir = ddir;
}

//----------------------------------------------------------------------------
albaString albaGetConfigDirectory()
{
	//getting the Config directory
	albaString config_dir = albaGetApplicationDirectory();

	//if the debug directory is set we need to add "Installer" to the PATH
	if (!GLO_appDebugDir.IsEmpty())
		config_dir << "\\Installer";

	config_dir << "\\Config";
	config_dir.Replace('/', '\\');

	return config_dir;
}

//----------------------------------------------------------------------------
bool albaFileExists(const char *filename)
{
	if (albaString::IsEmpty(filename))
		return false;
	DWORD attr = GetFileAttributesA(filename);
	return attr != INVALID_FILE_ATTRIBUTES && !(attr & FILE_ATTRIBUTE_DIRECTORY);
}

//----------------------------------------------------------------------------
bool albaDirExists(const char *dir)
{
	if (albaString::IsEmpty(dir))
		return false;
	DWORD attr = GetFileAttributesA(dir);
	return attr != INVALID_FILE_ATTRIBUTES && (attr & FILE_ATTRIBUTE_DIRECTORY);
}

//----------------------------------------------------------------------------
bool albaCreateDir(const char *dir)
{
	return !albaString::IsEmpty(dir) && CreateDirectoryA(dir, NULL) != 0;
}

//----------------------------------------------------------------------------
bool albaRemoveDir(const char *dir)
{
	return !albaString::IsEmpty(dir) && RemoveDirectoryA(dir) != 0;
}

//----------------------------------------------------------------------------
bool albaSetWorkingDirectory(const char *dir)
{
	return !albaString::IsEmpty(dir) && SetCurrentDirectoryA(dir) != 0;
}

//----------------------------------------------------------------------------
albaString albaGetWorkingDirectory()
{
	char dir[MAX_PATH];
	return GetCurrentDirectoryA(MAX_PATH, dir) > 0 ? dir : "";
}

//----------------------------------------------------------------------------
bool albaRemoveFile(const char *filename)
{
	return !albaString::IsEmpty(filename) && remove(filename) == 0;
}

//----------------------------------------------------------------------------
bool albaRenameFile(const char *oldName, const char *newName)
{
	if (albaString::IsEmpty(oldName) || albaString::IsEmpty(newName))
		return false;
	return MoveFileExA(oldName, newName, MOVEFILE_REPLACE_EXISTING | MOVEFILE_COPY_ALLOWED) != 0;
}

//----------------------------------------------------------------------------
bool albaCopyFile(const char *source, const char *destination)
{
	if (albaString::IsEmpty(source) || albaString::IsEmpty(destination))
		return false;
	return CopyFileA(source, destination, FALSE) != 0;
}

//----------------------------------------------------------------------------
void albaSplitFileName(const char *fileName, albaString &path, albaString &name, albaString &ext)
{
	albaString file = fileName;
	int slash = file.FindLastChr('/');
	if (file.FindLastChr('\\') > slash)
		slash = file.FindLastChr('\\');
	albaString fullName = file.SubString(slash + 1, file.Length() - 1);
	int dot = fullName.FindLastChr('.');
	path = file.SubString(0, slash - 1);
	name = dot < 0 ? fullName : fullName.SubString(0, dot - 1);
	ext = dot < 0 ? albaString() : fullName.SubString(dot + 1, fullName.Length() - 1);
}

//----------------------------------------------------------------------------
albaString albaPathOnly(const char *filename)
{
	// Same rules as wxPathOnly: the part before the last separator, "/" or "\" for a file
	// in the root, and "A:." for a name with only a drive specifier ("A:junk")
	if (albaString::IsEmpty(filename))
		return "";

	albaString path = filename;
	int i = (int)strlen(filename) - 1;
	while (i > -1)
	{
		if (filename[i] == '/' || filename[i] == '\\')
		{
			if (i == 0)
				i++;
			path.NCopy(filename, i);
			return path;
		}
		i--;
	}

	if (isalpha((unsigned char)filename[0]) && filename[1] == ':')
	{
		path.NCopy(filename, 2);
		path << ".";
		return path;
	}

	return "";
}

//----------------------------------------------------------------------------
albaString albaIdString(int id)
{
    albaString s;
    switch(id)
    {
     case MENU_START:           s="MENU_START"; break; 
     case MENU_FILE_NEW:        s="MENU_FILE_NEW"; break; 
     case MENU_FILE_OPEN:       s="MENU_FILE_OPEN"; break; 
     case MENU_FILE_SAVE:       s="MENU_FILE_SAVE"; break; 
     case MENU_FILE_SAVEAS:     s="MENU_FILE_SAVEAS"; break;
     case MENU_FILE_PRINT:      s="MENU_FILE_PRINT"; break;
     case MENU_FILE_PRINT_PREVIEW:s="MENU_FILE_PRINT_PREVIEW"; break;
     case MENU_FILE_PRINT_SETUP:s="MENU_FILE_PRINT_SETUP"; break;
     case MENU_FILE_PRINT_PAGE_SETUP:s="MENU_FILE_PRINT_PAGE_SETUP"; break;
     case MENU_FILE_QUIT:       s="MENU_FILE_QUIT"; break; 
     case MENU_OP:              s="MENU_OP"; break; 
     //case MENU_EDIT_UNDO:	      s="MENU_EDIT_UNDO"; break; 
     //case MENU_EDIT_REDO:	      s="MENU_EDIT_REDO"; break; 
     //case MENU_EDIT_DELETE:	    s="MENU_EDIT_DELETE"; break; 
     //case MENU_EDIT_CUT:	      s="MENU_EDIT_CUT"; break; 
     //case MENU_EDIT_COPY:	      s="MENU_EDIT_COPY"; break; 
     //case MENU_EDIT_PASTE:	    s="MENU_EDIT_PASTE"; break; 
     case MENU_EDIT_FIND_VME:   s="MENU_EDIT_FIND_VME"; break; 

     case SASH_START:	          s="SASH_START"; break; 
     case MENU_VIEW_TOOLBAR:	  s="MENU_VIEW_TOOLBAR"; break; 
     case MENU_VIEW_LOGBAR:	    s="MENU_VIEW_LOGBAR"; break; 
     case MENU_VIEW_SIDEBAR:	  s="MENU_VIEW_SIDEBAR"; break; 
     case MENU_VIEW_TIMEBAR:	  s="MENU_VIEW_TIMEBAR"; break; 
     case SASH_END:	            s="SASH_END"; break; 

     case ID_APP_SETTINGS:	    s="ID_APP_SETTINGS"; break; 

     case VME_SELECTED:	        s="VME_SELECTED"; break;
     case VME_PICKED:	          s="VME_PICKED"; break; 
     case VME_PICKING:	        s="VME_PICKING"; break; 


     case VIEW_CREATE:          s="VIEW_CREATE"; break; 
     case VIEW_CLICKED:         s="VIEW_CLICKED"; break; 
     case VIEW_AREA_CHANGED:    s="VIEW_AREA_CHANGED"; break; 

     case CAMERA_RESET:	        s="CAMERA_RESET"; break; 
		 case CAMERA_FIT:						s="CAMERA_FIT"; break; 
		 case CAMERA_FLYTO:					s="CAMERA_FLYTO"; break; 


     case MENU_END:	            s="MENU_END"; break; 


     case OP_START:							s="OP_START"; break; 
     case OP_UNDO:							s="OP_UNDO"; break; 
     case OP_REDO:							s="OP_REDO"; break; 
     case OP_DELETE:						s="OP_DELETE"; break; 
     case OP_CUT:								s="OP_CUT"; break; 
     case OP_COPY:							s="OP_COPY"; break; 
     case OP_PASTE:							s="OP_PASTE"; break; 
	 case OP_RENAME:						s = "OP_RENAME"; break;
     case OP_END:								s="OP_END"; break; 

     case WIDGETS_START:	      s="WIDGETS_START"; break; 
     case ID_LAYOUT:	          s="ID_LAYOUT"; break; 
     case ID_CLOSE_SASH:	      s="ID_CLOSE_SASH"; break; 

     case IMPORT_FILE:          s="IMPORT_FILE"; break;

     case WIDGETS_END:	        s="WIDGETS_END"; break; 
     case PIC_START:	          s="PIC_START"; break; 
     case TIME_PLAY:	          s="TIME_PLAY"; break; 
     case TIME_STOP:	          s="TIME_STOP"; break; 
     case TIME_PREV:	          s="TIME_PREV"; break; 
     case TIME_NEXT:	          s="TIME_NEXT"; break; 
     case TIME_BEGIN:	          s="TIME_BEGIN"; break; 
     case TIME_END:	            s="TIME_END"; break; 
     case MOVIE_RECORD:         s="MOVIE_RECORD"; break; 
        

     case NODE_DETACHED_FROM_TREE:  s="NODE_DETACHED_FROM_TREE"; break;
     case NODE_ATTACHED_TO_TREE:    s="NODE_ATTACHED_TO_TREE"; break;
     case NODE_DESTROYED:           s="NODE_DESTROYED"; break;
     case VME_TIME_SET:             s="VME_TIME_SET"; break;
     case VME_OUTPUT_DATA_UPDATE:   s="VME_OUTPUT_DATA_UPDATE"; break;
     case VME_ITEM_DATA_MODIFIED:   s="VME_ITEM_DATA_MODIFIED"; break;
     case KEY_PRESSED:              s="KEY_PRESSED"; break;
     case KEY_RELEASED:             s="KEY_RELEASED"; break;



// const used by albaGUI and albaGUIValidator
     case MINID:	              s="MINID"; break; 
     case MAXID:	              s="MAXID"; break; 
     default:
      s << id;
     break;
    }
    return s;
}
//----------------------------------------------------------------------------
float RoundValue(float f_in, int decimal_digits)
{
  float f_tmp = f_in * pow((double)10,(double)decimal_digits);
  int b = ( f_tmp >= 0 ) ? static_cast<int>( f_tmp + .5):static_cast<int>( f_tmp - .5);
  return b / pow((double)10,(double)decimal_digits);
}
//----------------------------------------------------------------------------
double RoundValue(double d_in, int decimal_digits)
{
  double d_tmp = d_in * pow((double)10,(double)decimal_digits);
  int b = ( d_tmp >= 0 ) ? static_cast<int>( d_tmp + .5):static_cast<int>( d_tmp - .5);
  return b / pow((double)10,(double)decimal_digits);
}
//----------------------------------------------------------------------------
void albaFormatDataSize( long long size, albaString& szOut )
{
  const char* SZUN[] = {"B", "KB", "MB", "GB", NULL};
  const int LIMITS[] = { 16384, 4096, 1024, INT_MAX};

  int idx = 0;
  double nsize = (double)size;
  while (SZUN[idx] != NULL)
  {
    if (nsize < LIMITS[idx])
      break;

    nsize /= 1024;
    idx++;
  }

  szOut = albaString::Format("%g %s", RoundValue(nsize), SZUN[idx]);
}
//----------------------------------------------------------------------------
int* GetALBAExpertMode()
{
  static int ALBAExpertMode = true;
  return &ALBAExpertMode;
}
