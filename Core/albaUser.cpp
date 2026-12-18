/*=========================================================================

 Program: ALBA (Agile Library for Biomedical Applications)
 Module: albaUser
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

#include "albaUser.h"
#include "albaGUIDecl.h"
#include <sstream>
#include "albaCrypt.h"
#include "albaDecl.h"
#include "albaGUIDialogLogin.h"

#include <fstream>

//----------------------------------------------------------------------------
albaUser::albaUser()
//----------------------------------------------------------------------------
{
  m_Username = "";
  m_Password = "";
  m_UserHome = "";
  m_ProxyHost = "";
  m_ProxyPort = 0;
  m_ProxyFlag = 0;
  m_UserInfoFile = "/.usrInfo";
  m_Initialized = false;
  m_RememberCredentials = false;
}
//----------------------------------------------------------------------------
albaUser::~albaUser()
//----------------------------------------------------------------------------
{
}
//----------------------------------------------------------------------------
bool albaUser::ShowLoginDialog()
//----------------------------------------------------------------------------
{
  if (!m_Initialized)
  {
    InitializeUserInformations();
  }
  albaGUIDialogLogin login_dialog("User authentication");
  login_dialog.SetUserCredentials(m_Username, m_Password, m_ProxyFlag, m_ProxyHost, m_ProxyPort, m_RememberCredentials);
  int result = login_dialog.ShowModal();
  if(result != albaDIALOG_OK) return false;
  m_Username = login_dialog.GetUser();
  m_Password = login_dialog.GetPwd();
  m_ProxyFlag = login_dialog.GetProxyFlag();
  m_ProxyHost = login_dialog.GetProxyHost();
  m_ProxyPort = login_dialog.GetProxyPort();
  m_RememberCredentials = login_dialog.GetRememberUserCredentials();
  UpdateUserCredentialsFile();
  return true;
}
//----------------------------------------------------------------------------
bool albaUser::CheckUserCredentials()
//----------------------------------------------------------------------------
{
  if (!m_Initialized)
  {
    InitializeUserInformations();
  }
  bool res = true;
  if (m_Username.IsEmpty() && m_Password.IsEmpty())
  {
    res = ShowLoginDialog();
  }
  // Check only username and not password.
  // This can be valid for anonymous (or guest) user without password
  res = !m_Username.IsEmpty() && res;
  return res;
}
//----------------------------------------------------------------------------
bool albaUser::IsAuthenticated()
//----------------------------------------------------------------------------
{
  return false;
}

//----------------------------------------------------------------------------
void albaUser::InitializeUserInformations()
//----------------------------------------------------------------------------
{
  // if not initialized, m_UserHome will be initialized to the LocalSettings user folder.
  InitUserInfoHome();

  albaString credentials = "";
  if (albaFileExists(m_UserInfoFile))
  {
#ifdef ALBA_USE_CRYPTO
    bool decrypt_success = false;
    std::string decrypt_credentials;
    decrypt_credentials.clear();
    decrypt_success = albaDefaultDecryptFileInMemory(m_UserInfoFile.GetCStr(), decrypt_credentials);
    if (!decrypt_success)

    {
      albaLogMessage("Error on Decryption!!");
      return;
    }
    credentials = decrypt_credentials.c_str();
#else
    std::ifstream f_in(m_UserInfoFile.GetCStr());
    std::stringstream content;
    content << f_in.rdbuf();
    credentials = content.str().c_str();
#endif
  }

  if (credentials.Length() > 0)
  {
    albaString usr;
    albaString pwd;
    albaString proxyHost;
    albaString proxyPort;
    albaString useProxy;
    
    std::vector<albaString> lines = credentials.Tokenize("\n");
    if (lines.size() > 0)
      usr = lines[0];
    if (lines.size() > 1)
      pwd = lines[1];
    if (lines.size() > 2)
      proxyHost = lines[2];
    if (lines.size() > 3)
      proxyPort = lines[3];
    if (lines.size() > 4)
      useProxy = lines[4];

    m_Username = usr;
    m_Password = pwd;
    m_ProxyHost = proxyHost;
    m_ProxyPort = atoi(proxyPort.GetCStr());
    m_ProxyFlag = atoi(useProxy.GetCStr());
    m_RememberCredentials = 1;
  }
  else
  {
    m_Username = albaGetUserName();
    m_Password = "";
    m_RememberCredentials = 0;
  }

  m_Initialized = true;
}
//----------------------------------------------------------------------------
bool albaUser::SetCredentials(albaString &name, albaString &pwd, int &proxyFlag,  albaString &proxyHost, albaString &proxyPort, int &remember_me)
//----------------------------------------------------------------------------
{
  m_Username = name;
  m_Password = pwd;
  m_RememberCredentials = remember_me;
  m_ProxyFlag = proxyFlag;
  m_ProxyHost = proxyHost;
  m_ProxyPort = atoi(proxyPort);
  
  // empty username is not accepted!!
  m_Initialized = !m_Username.IsEmpty();
  if (m_Initialized) 
  {
    if (m_UserHome.IsEmpty())
    {
      InitUserInfoHome();
    }
    UpdateUserCredentialsFile();
  }
  return m_Initialized;
}
//----------------------------------------------------------------------------
albaString &albaUser::GetName()
//----------------------------------------------------------------------------
{
  if (!m_Initialized)
  {
    InitializeUserInformations();
  }
  return m_Username;
}
//----------------------------------------------------------------------------
albaString &albaUser::GetPwd()
//----------------------------------------------------------------------------
{
  if (!m_Initialized)
  {
    InitializeUserInformations();
  }
  return m_Password;
}

//----------------------------------------------------------------------------
albaString &albaUser::GetProxyHost()
//----------------------------------------------------------------------------
{
  if (!m_Initialized)
  {
    InitializeUserInformations();
  }
  return m_ProxyHost;
}

//----------------------------------------------------------------------------
int &albaUser::GetProxyPort()
//----------------------------------------------------------------------------
{
  if (!m_Initialized)
  {
    InitializeUserInformations();
  }
  return m_ProxyPort;
}

//----------------------------------------------------------------------------
int &albaUser::GetProxyFlag()
//----------------------------------------------------------------------------
{
  if (!m_Initialized)
  {
    InitializeUserInformations();
  }
  return m_ProxyFlag;
}

//----------------------------------------------------------------------------
int albaUser::GetRememberUserCredentials()
//----------------------------------------------------------------------------
{
  if (!m_Initialized)
  {
    InitializeUserInformations();
  }
  return m_RememberCredentials;
}
//----------------------------------------------------------------------------
void albaUser::UpdateUserCredentialsFile()
//----------------------------------------------------------------------------
{
  if (m_RememberCredentials != 0)
  {
    albaString credentials;
    credentials = m_Username;
    credentials << "\n";
    credentials << m_Password;
    credentials << "\n";
    credentials << m_ProxyHost;
    credentials << "\n";
    credentials << m_ProxyPort;
    credentials << "\n";
    credentials << m_ProxyFlag;
#ifdef ALBA_USE_CRYPTO
    bool encrypt_success = false;
    encrypt_success = albaDefaultEncryptFileFromMemory(credentials.GetCStr(), credentials.Length(), m_UserInfoFile.GetCStr());
    if (!encrypt_success)
    {
      albaLogMessage("Error on Encryption!!");
    }
#else
    std::ofstream f_out(m_UserInfoFile.GetCStr());
    f_out << credentials.GetCStr();
#endif
  }
  else
  {
    albaRemoveFile(m_UserInfoFile);
  }
}
//----------------------------------------------------------------------------
void albaUser::InitUserInfoHome()
//----------------------------------------------------------------------------
{
  
  m_UserHome = albaGetUserLocalDataDir();
  if (!albaDirExists(m_UserHome))
  {
    albaCreateDir(m_UserHome);
  }
  m_UserInfoFile = m_UserHome;
  m_UserInfoFile << "/.usrInfo";
}
