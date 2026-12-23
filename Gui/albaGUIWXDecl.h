/*=========================================================================

 Program: ALBA (Agile Library for Biomedical Applications)
 Module: albaGUIWXDecl
 Authors: Silvano Imboden, Gianluigi Crimi

 Copyright (c) BIC
 All rights reserved. See Copyright.txt or


 This software is distributed WITHOUT ANY WARRANTY; without even
 the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR
 PURPOSE.  See the above copyright notice for more information.

=========================================================================*/
#ifndef __albaGUIWXDecl_H__
#define __albaGUIWXDecl_H__

/**
  Functions with wxWidgets types used by the implementation of albaGui.
  This header is included only by the cpp files of albaGui: the public headers of albaGui have no wxWidgets types.
*/

#include "albaDefines.h"
#include "albaIncludeWX.h"
#include "albaColor.h"
#include "albaString.h"
#include <wx/bitmap.h>
#include <wx/icon.h>
#include <wx/colour.h>

/** Conversion between albaColor and wxColour (the alpha is not converted) */
ALBA_EXPORT wxColour albaToWxColour(const albaColor &color);
ALBA_EXPORT albaColor albaFromWxColour(const wxColour &colour);

/** Conversion from wxString; in the other direction use GetCStr() */
ALBA_EXPORT albaString albaFromWxString(const wxString &str);

/** Used to generate gray scale bitmap given a colored one.*/
ALBA_EXPORT wxBitmap albaWhiteFade(wxBitmap bmp, double level = 0.5);

/** Used to generate red scale bitmap to represent a VME with data not present.*/
ALBA_EXPORT wxBitmap albaBlueScale(wxBitmap bmp);

/** Return the picture of the picture factory with the given id, a null bitmap if not found */
ALBA_EXPORT wxBitmap albaGetBitmap(const char *id);

/** Return the picture of the picture factory with the given id as an icon, a null icon if not found */
ALBA_EXPORT wxIcon albaGetIcon(const char *id);

/** Return the picture of the VME type (its class name), a null bitmap if not found */
ALBA_EXPORT wxBitmap albaGetVmeBitmap(const char *vmeType);

class wxMenu;
class wxFont;
class wxSizer;
class albaGUI;
class albaGUIFloatSlider;
class albaGUILutSlider;
class albaRWIBase;
class albaView;
class albaGUIDialog;
class albaGUIMainFrame;
class wxDialog;
class wxFrame;

// The wx part of the wrappers of albaGui, for the classes of albaGui: each wrapper declares these functions as friends

/** The wx window of a wrapper, to place it in a sizer or use it as a parent; NULL for a NULL wrapper */
ALBA_EXPORT wxWindow *albaGUIWindow(albaGUI *gui);
ALBA_EXPORT wxWindow *albaGUIWindow(albaGUIFloatSlider *slider);
ALBA_EXPORT wxWindow *albaGUIWindow(albaGUILutSlider *slider);
ALBA_EXPORT wxWindow *albaGUIWindow(albaRWIBase *rwi);
ALBA_EXPORT wxWindow *albaGUIWindow(albaView *view);
ALBA_EXPORT wxDialog *albaGUIWindow(albaGUIDialog *dialog);
ALBA_EXPORT wxFrame *albaGUIWindow(albaGUIMainFrame *frame);

/** Set the page that shows the view in the view area (albaGUIViewPage) */
ALBA_EXPORT void albaGUISetViewFrame(albaView *view, wxWindow *frame);

/**
return the application frame window.
to be used as parent of panels to be shown later. */
ALBA_EXPORT extern wxWindow* albaGetFrame();

/** to be used by albaGUIMainFrame only */
ALBA_EXPORT void albaSetFrame(wxWindow* frame);

/** Create a render window interactor with its window, child of parent; destroy it with Delete() */
ALBA_EXPORT albaRWIBase *albaGUINewRWIBase(wxWindow *parent);

/** Add a wx window to the current row or line of a gui: it is reparented on the gui and shown */
ALBA_EXPORT void albaGUIAddWindow(albaGUI *gui, wxWindow *window, int proportion = 0, int flag = wxEXPAND, int border = 0);

/** Add a wx sizer to the current row or line of a gui */
ALBA_EXPORT void albaGUIAddSizer(albaGUI *gui, wxSizer *sizer, int proportion = 0, int flag = wxEXPAND, int border = 0);

/** Add a wx window or sizer to the contents of a dialog, under the contents already added */
ALBA_EXPORT void albaGUIAddWindow(albaGUIDialog *dialog, wxWindow *window, int proportion = 0, int flag = wxEXPAND, int border = 0);
ALBA_EXPORT void albaGUIAddSizer(albaGUIDialog *dialog, wxSizer *sizer, int proportion = 0, int flag = wxEXPAND, int border = 0);

/** Add the window of a view or render window to a dialog, taking the free space, with the guis under it and at its right */
ALBA_EXPORT void albaGUIAddRenderWindow(albaGUIDialog *dialog, wxWindow *window, albaGUI *under, albaGUI *sidePanel);

/** Remove a wx window from a gui: it is hidden, not deleted. Return false if it was not in the gui. */
ALBA_EXPORT bool albaGUIRemoveWindow(albaGUI *gui, wxWindow *window);

/** Place a gui on a parent window, fit and show it */
ALBA_EXPORT void albaGUIReparent(albaGUI *gui, wxWindow *parent);

/** The fonts of the labels of a gui */
ALBA_EXPORT wxFont &albaGUIFont(albaGUI *gui);
ALBA_EXPORT wxFont &albaGUIBoldFont(albaGUI *gui);

/** The gui whose wx panel is the given window, NULL for other windows */
ALBA_EXPORT albaGUI *albaGUIFromWindow(wxWindow *window);

/** Append to a menu an item with an optional icon */
ALBA_EXPORT void albaAddMenuItem(wxMenu *menu, int id, const char *label, char **icon = NULL);

#endif
