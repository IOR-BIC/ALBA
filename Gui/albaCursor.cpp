/*=========================================================================

 Program: ALBA (Agile Library for Biomedical Applications)
 Authors: Gianluigi Crimi

 Copyright (c) BIC
 All rights reserved. See Copyright.txt or


 This software is distributed WITHOUT ANY WARRANTY; without even
 the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR
 PURPOSE.  See the above copyright notice for more information.

=========================================================================*/

#include "albaDefines.h" // must be first in ALBA source files
#include "albaIncludeWX.h"
#include "albaCursor.h"
#include "albaGUIWXDecl.h"
#include "wx/cursor.h"
#include "wx/app.h"
#include "wx/image.h"
#include <map>

bool GLO_cursorIniialized = false;
std::vector<wxCursor *> GLO_Cursors; // Store custom cursor instances.
std::map<const char *const *, wxCursor *> GLO_ImageCursors; // cursors made from xpm images, by image


void albaCursor::SetCursor(albaRWIBase *rwi, albaCursorType cursor)
{
	wxWindow *window = albaGUIWindow(rwi);
	if (!GLO_cursorIniialized)
    InitCursors();

	if (window && cursor > ALBA_CURSOR_NONE && cursor < ALBA_CURSOR_COUNT)
	{
		window->SetCursor(*GLO_Cursors[cursor - 1]);
		window->Update();
	}
}

//----------------------------------------------------------------------------
void albaCursor::SetCursor(albaRWIBase *rwi, const char *const *xpm, int hotSpotX, int hotSpotY)
{
	wxWindow *window = albaGUIWindow(rwi);
	if (!window || !xpm)
		return;

	wxCursor *&imageCursor = GLO_ImageCursors[xpm];
	if (imageCursor == NULL)
	{
		wxImage image(xpm);
		image.SetOption(wxIMAGE_OPTION_CUR_HOTSPOT_X, hotSpotX);
		image.SetOption(wxIMAGE_OPTION_CUR_HOTSPOT_Y, hotSpotY);
		imageCursor = new wxCursor(image);
	}
	window->SetCursor(*imageCursor);
}

//----------------------------------------------------------------------------
void albaCursor::InitCursors()
{
	DeleteCursors();

	// Stock cursors, in the order of albaCursorType (ALBA_CURSOR_NONE excluded)
	wxStockCursor stockCursors[] = { wxCURSOR_ARROW, wxCURSOR_HAND, wxCURSOR_PENCIL, wxCURSOR_SIZING, wxCURSOR_SIZENS, wxCURSOR_SIZEWE, wxCURSOR_SIZENWSE, wxCURSOR_SIZENESW };
	for (int i = 0; i < sizeof(stockCursors) / sizeof(stockCursors[0]); i++)
		GLO_Cursors.push_back(new wxCursor(stockCursors[i]));

	static char *rotation_xpm[] = {
	"24 24 33 1",
	" 	c None",
	".	c #000000",
	"+	c #C3C3C3",
	"@	c #FFFFFF",
	"#	c #B1B1B1",
	"$	c #F5F5F5",
	"%	c #7E7E7E",
	"&	c #F9F9F9",
	"*	c #DDDDDD",
	"=	c #E6E6E6",
	"-	c #E3E3E3",
	";	c #CACACA",
	">	c #DFDDDD",
	",	c #F3F3F3",
	"'	c #888888",
	")	c #CFCFCF",
	"!	c #666666",
	"~	c #B4B4B4",
	"{	c #E8E8E8",
	"]	c #DBDBDB",
	"^	c #EAEAEA",
	"/	c #ACACAC",
	"(	c #F7F9F9",
	"_	c #817E81",
	":	c #B6B6B6",
	"<	c #F7F7F7",
	"[	c #C5C5C5",
	"}	c #F7F3F3",
	"|	c #D4D4D4",
	"1	c #A9A9A9",
	"2	c #B9B9B9",
	"3	c #575757",
	"4	c #575752",
	"                        ",
	"                  ..    ",
	"                 .+.    ",
	"                ..@#.   ",
	"                .$@@..  ",
	"               .%@@@&.  ",
	"              ..*=@$-%. ",
	"               . .;.... ",
	"                 .>.    ",
	"                 .,.    ",
	"                 .=.    ",
	"                .').    ",
	"                .=.     ",
	"               .!~.     ",
	"       .      ..{.      ",
	"     ...     ..$..      ",
	"    ..].   ..!^..       ",
	"  ../@(...._=:..        ",
	" ..<@@@^[}{|..          ",
	" ..1@@@23....           ",
	"   .4@&.                ",
	"    ..).                ",
	"      ..                ",
	"                        " };

	wxImage rotation_img(rotation_xpm);
	rotation_img.SetOption(wxIMAGE_OPTION_CUR_HOTSPOT_Y,12);
	rotation_img.SetOption(wxIMAGE_OPTION_CUR_HOTSPOT_X, 15);


	// Custom cursors, after the stock ones: ALBA_CURSOR_ROTATE
	GLO_Cursors.push_back(new wxCursor(rotation_img));
	GLO_cursorIniialized = true;
}

//----------------------------------------------------------------------------
void albaCursor::DeleteCursors()
{
	for (int i = 0; i < GLO_Cursors.size(); i++)
	{
		delete GLO_Cursors[i];
	}
	GLO_Cursors.clear();
	for (auto &imageCursor : GLO_ImageCursors)
		delete imageCursor.second;
	GLO_ImageCursors.clear();
	GLO_cursorIniialized = false;
}
