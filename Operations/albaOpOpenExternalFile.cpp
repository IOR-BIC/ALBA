/*=========================================================================

 Program: ALBA (Agile Library for Biomedical Applications)
 Module: albaOpOpenExternalFile
 Authors: Stefano Perticoni   Roberto Mucci
 
 Copyright (c) BIC
 All rights reserved. See Copyright.txt or


 This software is distributed WITHOUT ANY WARRANTY; without even
 the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR
 PURPOSE.  See the above copyright notice for more information.

=========================================================================*/

#include "albaDefines.h" 
//----------------------------------------------------------------------------
// NOTE: Every CPP file in the ALBA must include "albaDefines.h" as first.
// This force to include Window, wxWidgets and VTK exactly in this order.
// Failing in doing this will result in a run-time error saying:
// "Failure#0: The value of ESP was not properly saved across a function call"
//----------------------------------------------------------------------------

#include "albaOpOpenExternalFile.h"

#include "albaGUIDecl.h"

#include "albaDecl.h"
#include "albaEvent.h"

#include "albaVMEExternalData.h"

//----------------------------------------------------------------------------
albaCxxTypeMacro(albaOpOpenExternalFile);
//----------------------------------------------------------------------------

//----------------------------------------------------------------------------
albaOpOpenExternalFile::albaOpOpenExternalFile(const albaString &label) :
albaOp(label)
//----------------------------------------------------------------------------
{
  m_OpType	= OPTYPE_OP;
  m_Canundo = false;
  m_Input		= NULL; 
}
//----------------------------------------------------------------------------
albaOpOpenExternalFile::~albaOpOpenExternalFile( ) 
//----------------------------------------------------------------------------
{
}
//----------------------------------------------------------------------------
albaOp* albaOpOpenExternalFile::Copy()   
//----------------------------------------------------------------------------
{
  return (new albaOpOpenExternalFile(m_Label));
}

//----------------------------------------------------------------------------
bool albaOpOpenExternalFile::InternalAccept(albaVME*node)
//----------------------------------------------------------------------------
{
  return (node != NULL && node->IsALBAType(albaVMEExternalData));
}
//----------------------------------------------------------------------------
void albaOpOpenExternalFile::OpRun()   
//----------------------------------------------------------------------------
{
	albaString file = ((albaVMEExternalData *)(this->m_Input))->GetAbsoluteFileName();
	albaString ext = ((albaVMEExternalData *)(this->m_Input))->GetExtension();

	m_Pid = albaOpenWithAssociatedApp(file, ext);
	if (m_Pid == 0)
	{
		albaMessage("Don't know how to handle this type of file");
		NotifyOpEnd(OP_RUN_CANCEL);
	}
	else
		NotifyOpEnd(OP_RUN_OK);
}
//----------------------------------------------------------------------------
long albaOpOpenExternalFile::GetPid()   
//----------------------------------------------------------------------------
{
  return m_Pid;
}
