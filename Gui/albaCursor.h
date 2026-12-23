/*=========================================================================

 Program: ALBA (Agile Library for Biomedical Applications)
 Authors: Gianluigi Crimi

 Copyright (c) BIC
 All rights reserved. See Copyright.txt or


 This software is distributed WITHOUT ANY WARRANTY; without even
 the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR
 PURPOSE.  See the above copyright notice for more information.

=========================================================================*/

#ifndef __albaCursor_H__
#define __albaCursor_H__

#include "albaDefines.h"

class albaRWIBase;

/** Mouse cursors that can be set on a window */
enum albaCursorType
{
  ALBA_CURSOR_NONE = 0,
  ALBA_CURSOR_ARROW,
  ALBA_CURSOR_HAND,
  ALBA_CURSOR_PENCIL,
  ALBA_CURSOR_SIZING,
  ALBA_CURSOR_SIZENS,
  ALBA_CURSOR_SIZEWE,
  ALBA_CURSOR_SIZENWSE,
  ALBA_CURSOR_SIZENESW,
  ALBA_CURSOR_ROTATE,
  ALBA_CURSOR_COUNT,
};

/**
  Helper class in the albaGUI module to set the mouse cursor of a window.
  The class is non-instantiable and exposes only static methods.
*/
class ALBA_EXPORT albaCursor
{
public:
  /** Set the cursor of the window; ALBA_CURSOR_NONE leaves the cursor unchanged */
  static void SetCursor(albaRWIBase *rwi, albaCursorType cursor);

  /** Set as cursor of the window the xpm image, with its hot spot at (hotSpotX, hotSpotY) */
  static void SetCursor(albaRWIBase *rwi, const char *const *xpm, int hotSpotX, int hotSpotY);

  /** Call this before application exit to avoid memory leaks */
  static void DeleteCursors();

private:
  /** Creates the cursors, if needed */
  static void InitCursors();

  // Non-instantiable
  albaCursor() = delete;
  ~albaCursor() = delete;
};

#endif // __albaCursor_H__
