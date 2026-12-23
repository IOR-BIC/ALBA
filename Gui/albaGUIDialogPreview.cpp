/*=========================================================================

 Program: ALBA (Agile Library for Biomedical Applications)
 Module: albaGUIDialogPreview
 Authors: Paolo Quadrani
 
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

#include "albaGUIDialogPreview.h"
#include "albaDecl.h"
#include "albaRWI.h"

//----------------------------------------------------------------------------
albaGUIDialogPreview::albaGUIDialogPreview(const albaString &title,long style)
: albaGUIDialog(title, style)
{
  m_Rwi = NULL;
  m_Gui = NULL;

  if( style & albaUSEGUI )
  {
    m_Gui = new albaGUI(NULL);
    m_Gui->SetListener(this);
  }
  if( style & albaUSERWI )
  {
    m_Rwi = new albaRWI();
    m_Rwi->SetSize(0,0,500,500);
    AddRWI(m_Rwi, NULL, m_Gui); // the gui at the right of the render window
  }
  else if (m_Gui)
    Add(m_Gui, 1);
}
//----------------------------------------------------------------------------
albaGUIDialogPreview::~albaGUIDialogPreview()
//----------------------------------------------------------------------------
{
  // this is the right place where to delete rwi.
  // the rest of the dialog is destructed by inherited 
  // destructor that execute after this.  //SIL. 20-4-2005: 
  cppDEL(m_Rwi);
}
