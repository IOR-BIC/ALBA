/*=========================================================================

 Program: ALBA (Agile Library for Biomedical Applications)
 Module: albaGUIImage
 Authors: Gianluigi Crimi

 Copyright (c) BIC
 All rights reserved. See Copyright.txt or


 This software is distributed WITHOUT ANY WARRANTY; without even
 the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR
 PURPOSE.  See the above copyright notice for more information.

=========================================================================*/

#include "albaDefines.h"
#include "albaIncludeWX.h"
#include "albaGUIImage.h"
#include "albaGUIWXDecl.h"
#include "albaGUI.h"
#include "wx/statbmp.h"
#include "wx/image.h"

//----------------------------------------------------------------------------
albaGUIImage::albaGUIImage(albaGUI *gui, wxStaticBitmap *bitmap)
{
	m_Gui = gui;
	m_StaticBitmap = bitmap;
}

//----------------------------------------------------------------------------
bool albaGUIImage::SetImage(const char *fileName, bool mirror)
{
	wxImage image;
	if (!wxFileExists(fileName) || !image.LoadFile(fileName, wxBITMAP_TYPE_ANY))
		return false;

	if (mirror)
		image = image.Mirror(true);

	m_StaticBitmap->SetBitmap(wxBitmap(image));
	m_StaticBitmap->SetMinSize(wxSize(image.GetWidth(), image.GetHeight()));
	albaGUIWindow(m_Gui)->Layout();
	return true;
}

//----------------------------------------------------------------------------
void albaGUIImage::Show(bool show)
{
	m_StaticBitmap->Show(show);
	albaGUIWindow(m_Gui)->Layout();
}
