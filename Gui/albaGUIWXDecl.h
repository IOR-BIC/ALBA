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
#include "albaColor.h"
#include <wx/bitmap.h>
#include <wx/icon.h>
#include <wx/colour.h>

/** Conversion between albaColor and wxColour (the alpha is not converted) */
ALBA_EXPORT wxColour albaToWxColour(const albaColor &color);
ALBA_EXPORT albaColor albaFromWxColour(const wxColour &colour);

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

#endif
