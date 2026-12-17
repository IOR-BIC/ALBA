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

#ifndef __albaGUIImage_H__
#define __albaGUIImage_H__

#include "albaDefines.h"

class albaGUI;
class wxStaticBitmap;

/**
  An image read from a file, shown in an albaGUI: albaGUI::Image creates it and deletes it with the gui.
  The image can be replaced at run time with SetImage.
*/
class ALBA_EXPORT albaGUIImage
{
public:
  /** Show the image of fileName, mirrored left to right if mirror is true.
    If the file cannot be read the current image is kept and false is returned */
  bool SetImage(const char *fileName, bool mirror = false);

  /** Show or hide the image */
  void Show(bool show);

protected:
  friend class albaGUI;
  albaGUIImage(albaGUI *gui, wxStaticBitmap *bitmap);

  albaGUI *m_Gui;                  ///< gui that contains the image
  wxStaticBitmap *m_StaticBitmap;  ///< window that shows the image, owned by the gui
};
#endif
