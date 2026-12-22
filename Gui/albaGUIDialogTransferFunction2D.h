/*=========================================================================

 Program: ALBA (Agile Library for Biomedical Applications)
 Module: albaGUIDialogTransferFunction2D
 Authors: Alexander Savenko
 
 Copyright (c) BIC
 All rights reserved. See Copyright.txt or


 This software is distributed WITHOUT ANY WARRANTY; without even
 the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR
 PURPOSE.  See the above copyright notice for more information.

=========================================================================*/

#ifndef __albaGUIDialogTransferFunction2D_H__
#define __albaGUIDialogTransferFunction2D_H__

#include "albaDefines.h"

//----------------------------------------------------------------------------
// forward references :
//----------------------------------------------------------------------------
class albaVME;
class albaGUIDialogTransferFunction2DWX;

/** This dialog is used to define a 2D transfer function to make a volume Ray Cast.*/
class ALBA_EXPORT albaGUIDialogTransferFunction2D
{
public:
	albaGUIDialogTransferFunction2D();  // reads materials from file
	~albaGUIDialogTransferFunction2D(); // store materials to file

	/** Show the dialog for the given volume and wait until it is closed */
	void ShowModal(albaVME *vme);

protected:
	albaGUIDialogTransferFunction2DWX *m_Dialog;
};
#endif
