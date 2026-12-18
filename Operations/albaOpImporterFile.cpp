/*=========================================================================

 Program: ALBA (Agile Library for Biomedical Applications)
 Module: albaOpImporter
 Authors: Gianluigi Crimi
 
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

#include "albaOpImporterFile.h"

//----------------------------------------------------------------------------
albaCxxTypeMacro(albaOpImporterFile);


//----------------------------------------------------------------------------
albaOpImporterFile::albaOpImporterFile(const albaString &label) :
albaOp(label)
{
	m_OpType = OPTYPE_IMPORTER;
	m_Canundo = true;
	m_FileName = "";
}

//----------------------------------------------------------------------------
albaOpImporterFile::~albaOpImporterFile()
{
}

//----------------------------------------------------------------------------
void albaOpImporterFile::SetFileName(albaString fileName)
{
	m_FileName = fileName;
}

//----------------------------------------------------------------------------
int albaOpImporterFile::AcceptFile(albaString fileName)
{
		albaString file(fileName.GetCStr());
		albaString ext = "." + file.AfterLast('.');

		ext.ToLower();
					
		albaString wildcards(m_Wildc.GetCStr());
		
		return wildcards.FindFirst(ext) >= 0;
}

//----------------------------------------------------------------------------
void albaOpImporterFile::SetWildc(albaString wildc)
{
	m_Wildc = wildc;
}

