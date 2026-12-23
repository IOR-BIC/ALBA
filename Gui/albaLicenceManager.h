/*=========================================================================
Program:   Multimod Application Framework
Module:    $RCSfile: albaLicenceManager.h,v $
Language:  C++
Date:      $Date: 2009-05-19 14:29:52 $
Version:   $Revision: 1.1 $
Authors:   Gianluigi Crimi, Nicola Vanella
==========================================================================
Copyright (c) 2001/2005 
CINECA - Interuniversity Consortium (www.cineca.it)
=========================================================================*/

#include "albaDefines.h"
#include "albaObserver.h"
#include "albaString.h"

#ifndef __albaLicenceManager_H__
#define __albaLicenceManager_H__

#include <vector>

class albaGUIDialog;
class albaLicenceManagerWidgets;

class ALBA_EXPORT albaLicenceManager : public albaObserver
{
public:

	albaLicenceManager(albaString appName);
	~albaLicenceManager();

	enum licenceStatuses {
		TRIAL_MODE,
		LICENSED_MODE,
		EXPIRED_MODE,
	};

	enum licenceModalities {
		TIME_LICENCE,
		BINARY_LICENCE,
	};

	enum licenceScope
	{
		USER_LICENCE,
		MACHINE_LICENCE,
	};

	enum addLicenceStatuses {
		LICENCE_ADDED,
		WRONG_LICENCE,
		BAD_DATE,
		ALREADY_REGISTERED,
	};

	enum CreateNewLicenceStatuses
	{
		WRONG_BASE_STRING,
		WRONG_FULL_STRING,
		WRONG_SECS_IN_MILLENNIUM,
		LICENCE_CREATED,
	};

	//----------------------------------------------------------------------------
	// Widgets ID's
	enum LicenceManagerEventId
	{
		ID_COPY_KEY = MINID,
		ID_VERIFY_KEY,
		ID_GENERATE_KEY,
		ID_NAME_FIELD,
		ID_SURNAME_FIELD,
		ID_AFFILIATION_FIELD,
		ID_INSTITUTIONAL_EMAIL_FIELD,
		ID_INTENDED_USE_FIELD,
		ID_GENERATE_REGISTRATION,
		ID_SELECT_PRODUCT
	};
	
	/** returns current registration status */
	licenceStatuses GetCurrentMode();

	/*Show Gui Dialog for Registration Licence*/
	void ShowRegistrationDialog();

	/*Hide Gui Dialog for Registration Licence*/
	void HideRegistrationDialog();

	/** Add a product to the generate licence dialog: when at least one is added, the dialog starts with a combo that
	chooses it, and choosing it sets app name, crypt key, scope and modality (the date is enabled only for TIME_LICENCE) */
	void AddGenerateLicenceProduct(const char *name, const char *cryptKey, licenceScope scope, licenceModalities modality);

	/** Show Gui Dialog for Generation Licence, with the given title */
	void ShowGenerateLicenceDialog(const char *title = "Generate Licence");

	/** on event function */
	virtual void OnEvent(albaEventBase *alba_event);

	/** Get the expire date (month from 1 to 12), return false if there is no expire date */
	bool GetExpireDate(int &day, int &month, int &year);

	/** Return true if a binary licence is registered */
	bool IsRegistred();

	/** Sets CryptKey, if not set the alba default key will be used for enc/decryption */
	void SetCryptKey(albaString cryptKey) { m_CryptKey = cryptKey; }

	/*Set mail to send the registration key. This is showed in RegistrationDialog*/
	void SetRegistrationMail(albaString mail) { m_RegMail = mail; };

	/*Set the image path. This is showed in RegistrationDialog*/
	void SetImagePath(albaString path) { m_RegImagePath = path; };


	/** Returns LicModality */
	albaLicenceManager::licenceModalities GetLicModality() const { return m_LicModality; }

	/** Sets LicModality */
	void SetLicModality(albaLicenceManager::licenceModalities licModality) { m_LicModality = licModality; }

	void SetLicScope(albaLicenceManager::licenceScope scope);

	/** Sets Read User Data, if true a */
	void SetReadUserData(bool val) { m_ReadUserData = val; }
protected:

	/** encrypts the input string */
	albaString EncryptStr(const char *plainStr);

	/** decrypts the input string, return empty string if the input is not correctly encrypted */
	albaString DecryptStr(const char *plainStr);



	/** Product that can be chosen in the generate licence dialog */
	struct licenceProduct
	{
		albaString Name;
		albaString CryptKey;
		licenceScope Scope;
		licenceModalities Modality;
	};

	/** Use name, crypt key, scope and modality of the product chosen in the generate licence dialog */
	void SelectProduct();

	/** creates a new licence string, that expires on the given date (month from 1 to 12) */
	CreateNewLicenceStatuses CreateNewTimeLicence(albaString regCode, int day, int month, int year, albaString &newLicence);

	/** creates a new licence string */
	CreateNewLicenceStatuses CreateNewBinaryLicence(albaString regCode, albaString &newLicence);
	
	/** check a new licence and add is to the current user */
	addLicenceStatuses CheckCreateLicence(albaString registrationString);

	/** returns the number of seconds from 1/1/2000 00:00 to now*/
	unsigned long SecondsInThisMillennium();

	/** license the software to the given date (month from 1 to 12) */
	void AddTimeLicence(int day, int month, int year);

	/** license the software without an expire date */
	void AddBinaryLicence();

	/** Enable the generate registration button only when all the fields of the user data are filled */
	void UpdateRegistrationButton();

	albaString m_AppName;
	albaString m_CryptKey;
	albaString m_RegistryBaseKey;
	albaString m_RegMail;
	albaString m_RegImagePath;

	//GUI

	bool m_RegistrationDialogIsOpened;

	albaString				m_FirstKey;
	albaString				m_SecondKey;

	bool m_ReadUserData;

	albaGUIDialog		*m_RegistrationDialog;
	albaGUIDialog		*m_GenerateLicenceDialog;

	albaLicenceManagerWidgets *m_Widgets; ///< widgets of the dialogs, defined in the cpp

	std::vector<licenceProduct> m_Products; ///< products of the generate licence dialog
	int m_SelectedProduct;

	licenceModalities m_LicModality;
};
#endif