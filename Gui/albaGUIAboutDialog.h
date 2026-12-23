/*=========================================================================

 Program: ALBA (Agile Library for Biomedical Applications)
 Module: albaGUIAboutDialog
 Authors: Nicola Vanella
 
 Copyright (c) BIC
 All rights reserved. See Copyright.txt or


 This software is distributed WITHOUT ANY WARRANTY; without even
 the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR
 PURPOSE.  See the above copyright notice for more information.

=========================================================================*/

#ifndef __albaGUIAboutDialog_H__
#define __albaGUIAboutDialog_H__

//----------------------------------------------------------------------------
// Include:
//----------------------------------------------------------------------------
#include "albaEvent.h"
#include "albaObserver.h"

//----------------------------------------------------------------------------
// forward declarations :
//----------------------------------------------------------------------------

class albaGUI;
class albaGUIHolder;
class albaGUIBitmaps;
class albaGUIDialog;
class wxImage;
class wxStaticText;
class wxString;

/** 
  class name: albaGUIAboutDialog.
  Represent the About dialog. It shows AppImage, Build version, Info, Buttons to webSite and License.
 */  
class ALBA_EXPORT albaGUIAboutDialog : public albaObserver
{

public:
	/** constructor */
	albaGUIAboutDialog(albaString dialog_title = "About Dialog");

	void CreateDialog();

	/** destructor */
	~albaGUIAboutDialog();

	/** Answer to the messages coming from interface. */
	void OnEvent(albaEventBase *alba_event);

	void SetImagePath(albaString imagePath) { m_ImagePath = imagePath; };
	void SetTitle(albaString title) { m_Title = title; };
	void SetAlbaBuildNum(albaString revision);
	void SetAppBuildNum(albaString revision);
	void SetWebSite(albaString webSite);
	void SetLicenseURL(albaString licenseURL);
	void SetExtraMessage(albaString message);

	/** Show the Settings Dialog. */
	bool ShowModal();

	/** Get the link to the citation Paper */
	albaString GetCitationPaper() const { return m_CitationPaper; }
	/** Set the link to the citation Paper */
	void SetCitationPaper(albaString val) { m_CitationPaper = val; }

protected:
	wxStaticText* AddText(albaGUIDialog * dialog, const wxString &text, int Width, int align);

	albaString GetBuildDate();

	albaGUIDialog	*m_AboutDialog;
	wxImage				*m_PreviewImage;

	albaString			m_Title;
	albaString			m_AlbaBuildNum;
	albaString			m_AppBuildNum;
	albaString			m_BuildDate;
	albaString			m_ImagePath;
	albaString			m_WebSiteURL;
	albaString			m_LicenseURL;
	albaString			m_ExtraMessage;
	albaString			m_CitationPaper;
};
#endif // _albaGUIAboutDialog_H_
