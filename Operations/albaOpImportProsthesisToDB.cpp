/*=========================================================================
Program:   AssemblerPro
Module:    albaOpImportProsthesisToDB.cpp
Language:  C++
Date:      $Date: 2021-01-01 12:00:00 $
Version:   $Revision: 1.0.0.0 $
Authors:   Nicola Vanella
==========================================================================
Copyright (c) BIC-IOR 2021 (https://github.com/IOR-BIC)

This software is distributed WITHOUT ANY WARRANTY; without even
the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR
PURPOSE. See the above copyright notice for more information.
=========================================================================*/

#include "albaDefines.h" 
#include "albaGUIDecl.h"
//----------------------------------------------------------------------------
// NOTE: Every CPP file in the APP must include "appDefines.h" as first.
// This force to include Window, wxWidgets and VTK exactly in this order.
//----------------------------------------------------------------------------

#include "albaOpImportProsthesisToDB.h"
#include "albaGUI.h"

#include "albaGUI.h"
#include "albaProsthesesDBManager.h"
#include "albaVME.h"

#include "albaZipArchive.h"
#include <albaGUIBusyInfo.h>
#include <fstream>
#include <iosfwd>
#include <xmemory>
#include "albaLogicWithManagers.h"

//----------------------------------------------------------------------------
albaCxxTypeMacro(albaOpImportProsthesisToDB);

//----------------------------------------------------------------------------
albaOpImportProsthesisToDB::albaOpImportProsthesisToDB(albaString label) :albaOp(label)
{
	m_OpType = OPTYPE_IMPORTER;
	m_Canundo = true;

	m_ProsthesesDBManager = NULL;
	m_AuxProsthesesDBManager = NULL;
}
//----------------------------------------------------------------------------
albaOpImportProsthesisToDB::~albaOpImportProsthesisToDB()
{
	delete m_AuxProsthesesDBManager;
}

//----------------------------------------------------------------------------
bool albaOpImportProsthesisToDB::InternalAccept(albaVME *node)
{
	return true;
}

//----------------------------------------------------------------------------
char** albaOpImportProsthesisToDB::GetIcon()
{
#include "pic/MENU_OP_IMPORT_PROSTHESIS.xpm"
	return MENU_OP_IMPORT_PROSTHESIS_xpm;
}

//----------------------------------------------------------------------------
albaOp* albaOpImportProsthesisToDB::Copy()
{
	albaOpImportProsthesisToDB *cp = new albaOpImportProsthesisToDB(m_Label);
	return cp;
}
//----------------------------------------------------------------------------
void albaOpImportProsthesisToDB::OpRun()
{
	
	int nProsthesis = m_ProsthesesDBManager->GetProstheses().size();
	int nProducer = m_ProsthesesDBManager->GetProducers().size();
	int nType = m_ProsthesesDBManager->GetTypes().size();
	m_UpdatedProthesesNum = 0;

	// Select File
	albaString wildc = "ZIP file (*.zip)|*.zip|XML file (*.xml)|*.xml";
	albaString prosthesisFile = albaGetOpenFile(albaGetLastUserFolder(), wildc, "Select file").GetCStr();

	int result = ImportDB(prosthesisFile);

	if (result == OP_RUN_OK)
	{
		nProsthesis = m_ProsthesesDBManager->GetProstheses().size() - nProsthesis;
		nProducer = m_ProsthesesDBManager->GetProducers().size() - nProducer;
		nType = m_ProsthesesDBManager->GetTypes().size() - nType;

		albaString message = albaString::Format("Added %d Prostheses, %d Producers, %d Types\nUpdated %d Prostheses", nProsthesis, nProducer, nType, m_UpdatedProthesesNum);
		albaMessage(message);
	}

	OpStop(result);
}
//----------------------------------------------------------------------------
void albaOpImportProsthesisToDB::OpDo()
{
}

//----------------------------------------------------------------------------
int albaOpImportProsthesisToDB::ImportDB(albaString dbFile)
{
	int result = OP_RUN_CANCEL;

	if (albaFileExists(dbFile))
	{
		albaString path, name, ext;
		albaSplitFileName(dbFile, path, name, ext);

		if (ext == "zip")
		{
			result = ImportDBFromZip(dbFile);
		}
		else if (ext == "xml")
		{
			result = ImportDBFromXml(dbFile);
		}
	}

	return result;
}

//----------------------------------------------------------------------------
albaProsthesesDBManager * albaOpImportProsthesisToDB::GetProsthesesDBManager() 
{
	if (m_ProsthesesDBManager == NULL)
		m_ProsthesesDBManager = GetLogicManager()->GetProsthesesDBManager();

	return m_ProsthesesDBManager;
}

//----------------------------------------------------------------------------
albaProsthesesDBManager * albaOpImportProsthesisToDB::GetAuxProsthesesDBManager() 
{
	if(m_AuxProsthesesDBManager == NULL)
		m_AuxProsthesesDBManager = new albaProsthesesDBManager();

	return m_AuxProsthesesDBManager;
}

//----------------------------------------------------------------------------
int albaOpImportProsthesisToDB::ImportDBFromZip(albaString &dbZipFile)
{
	albaString dest = GetProsthesesDBManager()->GetDBDir().GetCStr();
	
	// Open the zip file to read the prosthesis information
	std::vector<albaString> filesVect = albaZipArchive::ExtractAll(dbZipFile, dest);
	if (filesVect.size() == 0)
	{
		albaMessage("Error Open DB!");
		return OP_RUN_CANCEL;
	}

	// Import xml Files
	int result = OP_RUN_OK;
	
	for (int i = 0; i < filesVect.size(); i++)
	{
		albaString path, name, ext;
		albaSplitFileName(filesVect[i].GetCStr(), path, name, ext);

		if (ext == "xml")
		{
			albaString xmlFile = filesVect[i].GetCStr();
			result = ImportDBFromXml(xmlFile);

			// Destroy xml file
			albaRemoveFile(xmlFile);
		}
	}

	return result;
}
//----------------------------------------------------------------------------
int albaOpImportProsthesisToDB::ImportDBFromXml(albaString &dbXmlFile)
{	
	GetAuxProsthesesDBManager()->SetDBDir(GetProsthesesDBManager()->GetDBDir());
	GetAuxProsthesesDBManager()->LoadDBFromFile(dbXmlFile);

	// Producers
	for (int p =0; p < GetAuxProsthesesDBManager()->GetProducers().size(); p++)
	{
		albaProDBProducer *producer = GetAuxProsthesesDBManager()->GetProducers()[p];

		if (!IsInDB(producer))
			GetProsthesesDBManager()->AddProducer(producer);
	}

	// Types
	for (int t = 0; t < GetAuxProsthesesDBManager()->GetTypes().size(); t++)
	{
		albaProDBType *type = GetAuxProsthesesDBManager()->GetTypes()[t];

		if (!IsInDB(type))
			GetProsthesesDBManager()->AddType(type);
	}

	// Prosthesis
	for (int p = 0; p < GetAuxProsthesesDBManager()->GetProstheses().size(); p++)
	{
		albaProDBProsthesis *prosthesis = GetAuxProsthesesDBManager()->GetProstheses()[p];

		//if the prosthesis is already on the DB we need to delete it in order to update the model
		if (IsInDB(prosthesis))
		{
			GetProsthesesDBManager()->DeleteProsthesis(prosthesis->GetName(), prosthesis->GetSide());
			m_UpdatedProthesesNum++;
		}

		GetProsthesesDBManager()->AddProsthesis(prosthesis);

	}

	GetProsthesesDBManager()->SaveDB();

	return OP_RUN_OK;
}
// Utilities
//----------------------------------------------------------------------------
bool albaOpImportProsthesisToDB::IsInDB(albaProDBProducer *producer)
{
	for (int p = 0; p < GetProsthesesDBManager()->GetProducers().size(); p++)
	{
		albaProDBProducer *pro = GetProsthesesDBManager()->GetProducers()[p];

		if (producer->GetName() == pro->GetName() /*|| producer->GetWebSite() == pro->GetWebSite() || producer->GetImgFileName() == pro->GetImgFileName()*/)
			return true;
	}

	return false;
}
//----------------------------------------------------------------------------
bool albaOpImportProsthesisToDB::IsInDB(albaProDBType *type)
{
	for (int t = 0; t < GetProsthesesDBManager()->GetTypes().size(); t++)
	{
		albaProDBType *typ = GetProsthesesDBManager()->GetTypes()[t];

		if (type->GetName() == typ->GetName())
			return true;
	}

	return false;
}
//----------------------------------------------------------------------------
bool albaOpImportProsthesisToDB::IsInDB(albaProDBProsthesis *prosthesis)
{
	for (int p = 0; p < GetProsthesesDBManager()->GetProstheses().size(); p++)
	{
		albaProDBProsthesis *pro = GetProsthesesDBManager()->GetProstheses()[p];

		//return true also if one of the two prosthesis is bilateral (useful on update prosthesis when a prosthesis scheme changes)

		if (prosthesis->GetName() == pro->GetName() && (prosthesis->GetSide() == albaProDBProsthesis::PRO_BOTH 
			|| pro->GetSide() == albaProDBProsthesis::PRO_BOTH || prosthesis->GetSide() == pro->GetSide()))
			return true;
	}

	return false;
}