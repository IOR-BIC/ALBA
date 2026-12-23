#include "albaLicenceManager.h" // the first include: it must be self-contained
/*=========================================================================

 Program: ALBA (Agile Library for Biomedical Applications)
 Module: albaLicenceManagerTest
 Authors: Gianluigi Crimi
 
 Copyright (c) BIC
 All rights reserved. See Copyright.txt or


 This software is distributed WITHOUT ANY WARRANTY; without even
 the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR
 PURPOSE.  See the above copyright notice for more information.

=========================================================================*/

#include "albaDefines.h"
#include "albaLicenceManagerTest.h"

/** Licence manager of an application: it only creates licences, it does not write the registry */
class albaLicenceManagerForTest : public albaLicenceManager
{
public:
	albaLicenceManagerForTest() : albaLicenceManager("TestApp") { SetCryptKey("test-crypt-key"); }

	albaString GetPersonalKey(const char *appName) { return EncryptStr(albaString::Format("%s-code:1000", appName).GetCStr()); }
	albaString Decrypt(const albaString &text) { return DecryptStr(text.GetCStr()); }

	int CreateTime(albaString key, int day, int month, int year, albaString &licence) { return CreateNewTimeLicence(key, day, month, year, licence); }
	int CreateBinary(albaString key, albaString &licence) { return CreateNewBinaryLicence(key, licence); }

	void Select(int product) { m_SelectedProduct = product; SelectProduct(); }
	albaString GetAppName() { return m_AppName; }
	albaString GetRegistryKey() { return m_RegistryBaseKey; }
};

//----------------------------------------------------------------------------
void albaLicenceManagerTest::BeforeTest()
{
}
//----------------------------------------------------------------------------
void albaLicenceManagerTest::AfterTest()
{
}
//----------------------------------------------------------------------------
void albaLicenceManagerTest::TestTimeLicence()
{
	albaLicenceManagerForTest manager;
	albaString licence;

	CPPUNIT_ASSERT(manager.CreateTime(manager.GetPersonalKey("TestApp"), 5, 1, 2031, licence) == albaLicenceManager::LICENCE_CREATED);
	CPPUNIT_ASSERT(manager.Decrypt(licence).Equals("TestApp-code:1000|2031-01-05"));

	CPPUNIT_ASSERT(manager.CreateTime(manager.GetPersonalKey("OtherApp"), 5, 1, 2031, licence) == albaLicenceManager::WRONG_BASE_STRING);
}
//----------------------------------------------------------------------------
void albaLicenceManagerTest::TestBinaryLicence()
{
	albaLicenceManagerForTest manager;
	albaString licence;

	CPPUNIT_ASSERT(manager.CreateBinary(manager.GetPersonalKey("TestApp"), licence) == albaLicenceManager::LICENCE_CREATED);
	CPPUNIT_ASSERT(manager.Decrypt(licence).Equals("TestApp-code:1000|REGISTERED"));
}
//----------------------------------------------------------------------------
void albaLicenceManagerTest::TestProducts()
{
	albaLicenceManagerForTest manager;
	manager.AddGenerateLicenceProduct("UserApp", "user-key", albaLicenceManager::USER_LICENCE, albaLicenceManager::TIME_LICENCE);
	manager.AddGenerateLicenceProduct("MachineApp", "machine-key", albaLicenceManager::MACHINE_LICENCE, albaLicenceManager::BINARY_LICENCE);

	manager.Select(1);
	CPPUNIT_ASSERT(manager.GetAppName().Equals("MachineApp"));
	CPPUNIT_ASSERT(manager.GetLicModality() == albaLicenceManager::BINARY_LICENCE);
	CPPUNIT_ASSERT(manager.GetRegistryKey().Equals("HKEY_LOCAL_MACHINE\\Software\\"));

	manager.Select(0);
	CPPUNIT_ASSERT(manager.GetAppName().Equals("UserApp"));
	CPPUNIT_ASSERT(manager.GetLicModality() == albaLicenceManager::TIME_LICENCE);
	CPPUNIT_ASSERT(manager.GetRegistryKey().Equals("HKEY_CURRENT_USER\\Software\\"));
}
