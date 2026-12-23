/*=========================================================================

 Program: ALBA (Agile Library for Biomedical Applications)
 Module: albaGUIDecl
 Authors: Silvano Imboden, Gianluigi Crimi

 Copyright (c) BIC
 All rights reserved. See Copyright.txt or


 This software is distributed WITHOUT ANY WARRANTY; without even
 the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR
 PURPOSE.  See the above copyright notice for more information.

=========================================================================*/
#include "albaDefines.h"
#include "albaIncludeWX.h"

#include "albaGUIDecl.h"
#include "albaView.h"
#include "albaGUIWXDecl.h"
#include "albaGUIBusyInfo.h"
#include "albaColor.h"
#include "albaGUI.h"
#include "albaGUIDialog.h"
#include <wx/textdlg.h>
#include <wx/clipbrd.h>

#include "wx/filename.h"
#include "wx/dir.h"
#include "wx/mimetype.h"
#include "wx/stdpaths.h"
#include "wx/confbase.h"
#include "wx/config.h"

//----------------------------------------------------------------------------
// Message handler and application name used by the functions of albaDefines.h
// and albaDecl.h: installed when this file is linked, that is whenever the
// application uses the frame or another function declared here.
//----------------------------------------------------------------------------
static void albaGUIMessageHandler(albaMessageType type, const char *message)
{
	if (type == ALBA_MSG_LOG)
	{
		wxString logStr = message;

		//The print macro removes the double %% so we need to reintroduce them before call wxLogMessage
		logStr.Replace("%", "%%");
		logStr << "\n";
		wxLogMessage(logStr);
		return;
	}

	albaGUIBusyInfo::HideAll();
	switch (type)
	{
		case ALBA_MSG_INFORMATION: wxMessageBox(message, "Information", wxOK | wxICON_INFORMATION); break;
		case ALBA_MSG_WARNING:     wxMessageBox(message, "Warning Message", wxOK | wxICON_WARNING); break;
		case ALBA_MSG_ERROR:       wxMessageBox(message, "Error Message", wxOK | wxICON_ERROR); break;
	}
	albaGUIBusyInfo::ShowAll();
}

//----------------------------------------------------------------------------
static albaString albaGUIAppName()
{
	if (wxTheApp)
		return albaFromWxString(wxTheApp->GetAppName());
	return "";
}

//----------------------------------------------------------------------------
static bool albaInstallGUIHandlers()
{
	albaSetMessageHandler(albaGUIMessageHandler);
	albaSetAppNameProvider(albaGUIAppName);
	return true;
}

static bool GLO_GUIHandlersInstalled = albaInstallGUIHandlers();

static wxWindow* TheFrame = NULL;
//----------------------------------------------------------------------------
wxWindow* albaGetFrame()
{
	return TheFrame;
}
//----------------------------------------------------------------------------
void albaSetFrame(wxWindow* frame)
{
	TheFrame = frame;
}

static long GLO_randCol = 117;
static bool GLO_yelding;
static bool GLO_yieldEnabled;

//----------------------------------------------------------------------------
void albaYield()
{
   if(GLO_yieldEnabled && !GLO_yelding)
   {
       GLO_yelding=true;
       wxYield();
       GLO_yelding=false;
   }
}

//----------------------------------------------------------------------------
albaString albaGetUserName()
{
	return albaString(wxGetUserName().ToAscii());
}

//----------------------------------------------------------------------------
albaString albaGetUserLocalDataDir()
{
	return albaString(wxStandardPaths::Get().GetUserLocalDataDir().ToAscii());
}

//----------------------------------------------------------------------------
ALBA_EXPORT void albaEnableYielding(bool enable/*=true*/)
{

}

//----------------------------------------------------------------------------
albaString  albaGetDirName(const char * initial, const char * title)
{
  wxDirDialog dialog(albaGetFrame(), title, initial, wxDD_DEFAULT_STYLE | wxDD_NEW_DIR_BUTTON);

  albaGUIBusyInfo::HideAll();
  dialog.SetReturnCode(wxID_OK);
  int result = dialog.ShowModal();
  albaYield(); // wait for the dialog to disappear
  albaGUIBusyInfo::ShowAll();

  albaString newPath = (result == wxID_OK) ? albaFromWxString(dialog.GetPath()) : "";
  albaSetLastUserFolder(newPath);
  return newPath;
}

//----------------------------------------------------------------------------
albaString albaGetOpenFile(const char *initial, const char * wild, const char * title)
{
  wxString path, name, ext;
	if (wxDirExists(initial))
		path = initial;
	else
		wxFileName::SplitPath(initial,&path,&name,&ext);

	if (name != "" && ext != "") 
		name = name + "." + ext;

  wxString wildcard=wild;
  wildcard+="|All Files (*.*)|*.*";
 
	wxFileDialog dialog(albaGetFrame(), title, path, "", wildcard, wxFD_OPEN|wxFD_FILE_MUST_EXIST);

  albaGUIBusyInfo::HideAll();
  dialog.SetReturnCode(wxID_OK);
	int result = dialog.ShowModal();
  albaYield(); // wait for the dialog to disappear
  albaGUIBusyInfo::ShowAll();

  albaString newPath = (result == wxID_OK) ? albaFromWxString(dialog.GetPath()) : "";
  albaSetLastUserFolder(newPath);
  return newPath;
}

//----------------------------------------------------------------------------
void albaGetOpenMultiFiles(const char * path, const char * wild, std::vector<albaString> &files, const char * title)
{  
  wxString wildcard = wild;
  wildcard += "|All Files (*.*)|*.*";
 
	wxFileDialog dialog(albaGetFrame(), title, path, "", wildcard, wxFD_OPEN|wxFD_FILE_MUST_EXIST|wxFD_MULTIPLE);

  albaGUIBusyInfo::HideAll();
  dialog.SetReturnCode(wxID_OK);
	int result = dialog.ShowModal();
  albaYield(); // wait for the dialog to disappear
  albaGUIBusyInfo::ShowAll();
  wxArrayString wxfiles;
	(result == wxID_OK) ? dialog.GetPaths(wxfiles) : wxfiles.Empty();
	for (int i=0;i<wxfiles.GetCount();i++)
	  files.push_back((char *)wxfiles[i].ToAscii());
	if (wxfiles.GetCount() > 0)
	{
		wxString newPath, name, ext;
		wxFileName::SplitPath(wxfiles[0], &newPath, &name, &ext);
		albaSetLastUserFolder(albaFromWxString(newPath));
	}
}
//----------------------------------------------------------------------------
albaString albaGetSaveFile(const char * initial, const char * wild, const char * title, bool warnOverWrite)
{
  wxString path, name, ext;
	wxString defaultname = "";
	wxFileName::SplitPath(initial,&path,&name,&ext);
	if (name != "" && ext != "")
	{
		name = name + "." + ext;
		defaultname = name;
	}
  
	wxString wildcard = wild;

  wildcard += "|All Files (*.*)|*.*";
  
	long style = wxFD_SAVE;

	if (warnOverWrite)
		style = style | wxFD_OVERWRITE_PROMPT;
	
	wxFileDialog dialog(albaGetFrame(),title, initial, defaultname, wildcard, style);
	
	albaGUIBusyInfo::HideAll();
	dialog.SetReturnCode(wxID_OK);
	int result = dialog.ShowModal();
  albaYield(); // wait for the dialog to disappear
  albaGUIBusyInfo::ShowAll();

  albaString newPath = (result == wxID_OK) ? albaFromWxString(dialog.GetPath()) : "";
  albaSetLastUserFolder(newPath);
  return newPath;
}
//----------------------------------------------------------------------------
void albaGetAllFiles(const char *dir, std::vector<albaString> &files, const char *fileSpec, bool recursive)
{
	wxArrayString wxFiles;
	wxDir::GetAllFiles(dir, &wxFiles, fileSpec, recursive ? wxDIR_FILES | wxDIR_DIRS : wxDIR_FILES);
	for (int i = 0; i < wxFiles.size(); i++)
		files.push_back(wxFiles[i].ToAscii());
}
//----------------------------------------------------------------------------
albaString albaGetLastUserFolder()
{  
  wxString lastUserFolder;

	wxConfigBase* config = new wxConfig(wxEmptyString);

  // Return last User Folder if exists, else Documents folder
  if(!config->Read("LastUserFolder", &lastUserFolder))
    lastUserFolder = albaGetDocumentsDirectory().GetCStr();

  return lastUserFolder.ToAscii();

	cppDEL(config);
}


//----------------------------------------------------------------------------
ALBA_EXPORT void albaOpenWithDefaultApp(const char *filename)
{
	// Open Report File
	wxString url = "file:///";
	url = url + filename;
	url.Replace("\\", "/");
	albaLogMessage("Opening %f", url.ToAscii());
	wxString command = "rundll32.exe url.dll,FileProtocolHandler ";
	command = command + url;
	wxExecute(command);
}

//----------------------------------------------------------------------------
bool albaLaunchDefaultApplication(const char *document)
{
	return wxLaunchDefaultApplication(document);
}

//----------------------------------------------------------------------------
long albaOpenWithAssociatedApp(const char *filename, const char *ext)
{
	wxFileType *fileType = wxTheMimeTypesManager->GetFileTypeFromExtension(ext);
	if (fileType == NULL)
		return 0;

	wxString mime, command;
	fileType->GetMimeType(&mime);
	bool found = fileType->GetOpenCommand(&command, wxFileType::MessageParameters(filename, mime));
	delete fileType;
	if (!found)
		return 0;

	command.Replace("/", "\\");
	albaLogMessage("Executing command: '%s'", command.ToAscii());
	return wxExecute(command);
}

//----------------------------------------------------------------------------
void albaKillProcess(long pid)
{
	wxKill(pid);
}

//----------------------------------------------------------------------------
bool albaAskYesNo(const char *message, const char *title)
{
	albaGUIBusyInfo::HideAll();
	int answer = wxMessageBox(message, title, wxYES_NO | wxICON_QUESTION);
	albaGUIBusyInfo::ShowAll();
	return answer == wxYES;
}

//----------------------------------------------------------------------------
albaAnswer albaAskYesNoCancel(const char *message, const char *title, bool cancelEnabled)
{
	long style = wxYES_NO | wxYES_DEFAULT | wxICON_QUESTION | wxCENTRE | wxSTAY_ON_TOP;
	if (cancelEnabled)
		style |= wxCANCEL;

	albaGUIBusyInfo::HideAll();
	int answer = wxMessageBox(message, title, style);
	albaGUIBusyInfo::ShowAll();
	if (answer == wxYES)
		return ALBA_ANSWER_YES;
	return answer == wxNO ? ALBA_ANSWER_NO : ALBA_ANSWER_CANCEL;
}

//----------------------------------------------------------------------------
albaString albaGetTextFromUser(const char *message, const char *title, const char *defaultValue)
{
	albaGUIBusyInfo::HideAll();
	albaString text = wxGetTextFromUser(message, title, defaultValue).ToAscii();
	albaGUIBusyInfo::ShowAll();
	return text;
}
//----------------------------------------------------------------------------
albaString albaStripMenuCodes(const char *label)
{
	return wxStripMenuCodes(label).ToAscii();
}
//----------------------------------------------------------------------------
bool albaAskText(const char *message, const char *title, albaString &value)
{
	wxTextEntryDialog dlg(albaGetFrame(), message, title, value.GetCStr());
	albaGUIBusyInfo::HideAll();
	int result = dlg.ShowModal();
	albaGUIBusyInfo::ShowAll();
	if (result != wxID_OK)
		return false;
	value = dlg.GetValue().ToAscii();
	return true;
}
//----------------------------------------------------------------------------
void albaShowGuiDialog(albaGUI *gui, const char *title)
{
	albaGUIDialog dlg(title, albaCLOSEWINDOW);
	wxWindow *oldParent = albaGUIWindow(gui)->GetParent();
	dlg.Add(gui, 1);
	dlg.ShowModal();
	if (oldParent == albaGetFrame())
		gui->Show(false); // hidden before going back to the frame, not to appear on it
	albaGUIReparent(gui, oldParent);
}

//----------------------------------------------------------------------------
int albaGetSingleChoiceIndex(const char *message, const char *title, int n, const albaString choices[])
{
	wxArrayString wxChoices;
	for (int i = 0; i < n; i++)
		wxChoices.Add(choices[i].GetCStr());
	albaGUIBusyInfo::HideAll();
	int index = wxGetSingleChoiceIndex(message, title, wxChoices);
	albaGUIBusyInfo::ShowAll();
	return index;
}

//----------------------------------------------------------------------------
void albaSetLastUserFolder(albaString folder)
{
  if(folder!="")
  {
    wxString appName = wxApp::GetInstance()->GetAppName();
		wxConfigBase* config = new wxConfig(wxEmptyString);
		

		if (!wxDirExists(folder.GetCStr()))
		{
			wxString path, name, ext;
			wxFileName::SplitPath(folder.GetCStr(), &path, &name, &ext);
			if (wxDirExists(path))
				folder = albaFromWxString(path);
			else
				return;
		}

    config->Write("LastUserFolder", folder.GetCStr());
    
		cppDEL(config);
  }
}
//----------------------------------------------------------------------------
wxBitmap albaWhiteFade(wxBitmap bmp,double level)
{
  wxImage img = bmp.ConvertToImage();
  unsigned char *p = img.GetData();
  unsigned char *max = p + img.GetWidth() * img.GetHeight() * 3;
  unsigned char *r, *g, *b;
  unsigned int gray ;
  while( p < max )
  {
    r = p++;
    g = p++;
    b = p++;
		*r = (255-(255-*r)*level);
		*g = (255-(255-*g)*level);
		*b = (255-(255-*b)*level);
  }
  return wxBitmap(img);
}
//----------------------------------------------------------------------------
wxBitmap albaBlueScale(wxBitmap bmp)
{
  wxImage img = bmp.ConvertToImage();
  unsigned char *p = img.GetData();
  unsigned char *max = p + img.GetWidth() * img.GetHeight() * 3;
  unsigned char *r, *g, *b;
	int h,s,l;
	int ir,ig,ib; 
  while( p < max )
  {
    r = p++;
    g = p++;
    b = p++;

		if(*r!=255 && *b!= 255 && *g!=255)
		{
			albaColor::RGBToHSL(*r, *g, *b, &h, &s, &l);
			h=210;
			s=255/2;
			albaColor::HSLToRGB(h, s, l, &ir, &ig, &ib);

			*r=ir;
			*g=ig;
			*b=ib;
		}
  }
  return wxBitmap(img);
}

void albaResetRandomColor()
{
	GLO_randCol = 117;
}
//----------------------------------------------------------------------------
albaColor albaRandomColor()
{
	GLO_randCol = (GLO_randCol*13)%16+1;
  switch( GLO_randCol )
  {
    case 1:  return albaColor(229,166,215); break;
    case 2:  return albaColor(224,86 ,86 ); break;
    case 3:  return albaColor(224,143,87 ); break;
    case 4:  return albaColor(224,198,87 ); break;
    case 5:  return albaColor(198,224,87 ); break;
    case 6:  return albaColor(143,224,87 ); break;
    case 7:  return albaColor(87 ,224,87 ); break;
    case 8:  return albaColor(87 ,224,143); break;
    case 9:  return albaColor(87 ,224,198); break;
    case 10: return albaColor(88 ,199,195); break;
    case 11: return albaColor(87 ,224,198); break;
    case 12: return albaColor(88 ,88 ,225); break;
    case 13: return albaColor(140,88 ,225); break;
    case 14: return albaColor(196,88 ,225); break;
    case 15: return albaColor(225,188,199); break;
    default: return albaColor(224,87 ,143); break;
  };
}
//----------------------------------------------------------------------------
FILE *albaTryOpenFile(const char *filename, const char *mode)
{
	FILE * pFile = NULL;

	if (albaString("filename").IsEmpty())
		return NULL;

	if ((albaString("r") == mode || albaString("r+") == mode) && !wxFileExists(filename))
		return NULL;

	while (pFile == NULL)
	{
		pFile = fopen(filename, mode);
		if (pFile == NULL)
		{
			albaString message;
			albaString fileStr = filename;
			albaString path = filename;
			path.ExtractPathName();
			
			message.Printf("File: %s\nIn: %s\n\nThe file can be opened in another application.\n\nTry Again ?",fileStr.BaseName(),path.GetCStr());
			wxMessageDialog dialog(albaGetFrame(),message.GetCStr(), "File opening failed.", wxYES_NO | wxYES_DEFAULT);
			albaGUIBusyInfo::HideAll();
			int showModal = dialog.ShowModal();
			albaGUIBusyInfo::ShowAll();
			if (showModal != wxID_YES)
				break;
		}
	}
	return pFile;
}

//----------------------------------------------------------------------------
bool albaIsAltKeyDown()
{
	return wxGetKeyState(WXK_ALT);
}
//----------------------------------------------------------------------------
bool albaSetClipboardText(const char *text)
{
	if (!wxTheClipboard->Open())
		return false;

	bool result = wxTheClipboard->SetData(new wxTextDataObject(text));
	wxTheClipboard->Close();
	wxTheClipboard->Flush(); // otherwise the text is lost when the application is closed
	return result;
}
//----------------------------------------------------------------------------
void albaShowWebSite(const char *url)
{
	albaLogMessage("Opening %s", url);
	albaString target = url;

	// the system handler does not manage the urls that contain an anchor:
	// open a temporary page that redirects to the url
	if (strchr(url, '#'))
	{
		target = albaGetAppDataDirectory();
		target << "/loadPage.html";

		FILE *tmpHtmlFile = fopen(target.GetCStr(), "w");
		fprintf(tmpHtmlFile, "<html>\n");
		fprintf(tmpHtmlFile, "<head>\n");
		fprintf(tmpHtmlFile, "	<meta http-equiv=\"Content-Type\" content=\"text/html; charset=ISO-8859-1\" />\n");
		fprintf(tmpHtmlFile, "	<meta http-equiv=\"refresh\" content=\"1;url=%s\" />\n", url);
		fprintf(tmpHtmlFile, "<title></title>\n");
		fprintf(tmpHtmlFile, "</head>\n");
		fprintf(tmpHtmlFile, "<body/>\n");
		fprintf(tmpHtmlFile, "</html>\n");
		fclose(tmpHtmlFile);
	}

	albaString command = "rundll32.exe url.dll,FileProtocolHandler \"";
	command << target << "\"";
	wxExecute(command.GetCStr());
}
//----------------------------------------------------------------------------
// defined here and not in albaView.cpp: who uses them does not need the whole view (e.g. the dialogs)
wxWindow *albaGUIWindow(albaView *view)
{
	return view ? view->m_Win : NULL;
}
//----------------------------------------------------------------------------
void albaGUISetViewFrame(albaView *view, wxWindow *frame)
{
	view->m_Frame = frame;
}
