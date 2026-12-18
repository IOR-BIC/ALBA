/*=========================================================================

 Program: ALBA (Agile Library for Biomedical Applications)
 Module: albaGUIDecl
 Authors: Silvano Imboden, Gianluigi Crimi

 Copyright (c) BIC
 All rights reserved. See Copyright.txt or


 This software is distributed WITHOUT ANY WARRANTY; without even
 the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR
 PURPOSE.  See the above copyright notice for more information.

=========================================================================*/
#ifndef __albaGUIDecl_H__
#define __albaGUIDecl_H__

#include "albaDefines.h"
#include "albaDecl.h"

#include <vector>

class albaColor;
class albaGUI;

/*
  albaGui and wxWidgets
  ---------------------
  albaGui is the only ALBA library that uses wxWidgets: a replacement of wxWidgets with another
  library must touch only albaGui. For this reason albaGui contains, besides the GUI classes,
  also classes and functions that are not graphical but are implemented with wxWidgets
  (e.g. albaZipArchive, the message handler and the application name installed in albaGUIDecl.cpp).
  Rules:
  - the other libraries use wxWidgets only through albaGui;
  - a wx functionality needed elsewhere is wrapped in an albaGui class or function implemented
    with wx, whose header exposes no wx type (alba types, opaque pointers, forward declarations);
  - the functions that do not need wx stay in albaDecl.h.
*/

/** Global functions that use the GUI library; the ones that do not need it are in albaDecl.h */

/**
return the application frame window.
to be used as parent of panels to be shown later. */
ALBA_EXPORT extern wxWindow* albaGetFrame();

/** to be used by albaGUIFrame and derived class only */
ALBA_EXPORT void albaSetFrame(wxWindow* frame);

/** process pending events. be careful not to call it recursively */
ALBA_EXPORT void albaYield();

/** Return the login name of the current user */
ALBA_EXPORT albaString albaGetUserName();

/** Return the folder for the local data of the application user (e.g. AppData\Local\<app>) */
ALBA_EXPORT albaString albaGetUserLocalDataDir();

/** process pending events. be careful not to call it recursively */
ALBA_EXPORT void albaEnableYielding(bool enable = true);

/** show the Dir Selection Dialog Box */
ALBA_EXPORT albaString  albaGetDirName(const char * initial, const char * title = "Select Directory", wxWindow *parent = NULL);

/** show the File Open Dialog Box */
ALBA_EXPORT albaString  albaGetOpenFile(const char * initial, const char * wildcard, const char * title = "Open File", wxWindow *parent = NULL);

/** show the File Open Dialog Box for multiple file selection */
ALBA_EXPORT void albaGetOpenMultiFiles(const char * path, const char * wildcard, std::vector<albaString> &files, const char * title = "Open Files", wxWindow *parent = NULL);

/** show the File Save Dialog Box */
ALBA_EXPORT albaString  albaGetSaveFile(const char * initial, const char * wildcard, const char * title = "Save File", wxWindow *parent = NULL, bool warnOverWrite = true);

/** Fill files with the files of dir matching fileSpec (e.g. "*.dcm", all if empty), also in the subfolders if recursive */
ALBA_EXPORT void albaGetAllFiles(const char *dir, std::vector<albaString> &files, const char *fileSpec = "", bool recursive = true);

/** Resets the Random Color Selection used for test repeatability */
ALBA_EXPORT void albaResetRandomColor();

/** return a random wxColour from a palette of 16 */
ALBA_EXPORT albaColor albaRandomColor();

/** Used to generate gray scale bitmap given a colored one.*/
ALBA_EXPORT wxBitmap albaWhiteFade(wxBitmap bmp, double level = 0.5);

/** Used to generate red scale bitmap to represent a VME with data not present.*/
ALBA_EXPORT wxBitmap albaBlueScale(wxBitmap bmp);

/** return the Last User directory */
ALBA_EXPORT albaString albaGetLastUserFolder();

/** Set the Last User directory */
ALBA_EXPORT void albaSetLastUserFolder(albaString folder);

/** Open the file whit the system default application*/
ALBA_EXPORT void albaOpenWithDefaultApp(const char *filename);

/** Open a document with the application associated to its type; return false on error */
ALBA_EXPORT bool albaLaunchDefaultApplication(const char *document);

/** Open a file with the application associated to its extension (without the dot); return the process id, or 0 if no application is found */
ALBA_EXPORT long albaOpenWithAssociatedApp(const char *filename, const char *ext);

/** Terminate the process with the given id */
ALBA_EXPORT void albaKillProcess(long pid);

/** Ask a question with Yes and No buttons; return true if the user answers Yes */
ALBA_EXPORT bool albaAskYesNo(const char *message, const char *title);

/** Answers of albaAskYesNoCancel */
enum albaAnswer { ALBA_ANSWER_YES, ALBA_ANSWER_NO, ALBA_ANSWER_CANCEL };

/** Ask a question with Yes, No and, if cancelEnabled, Cancel buttons; Yes is the default */
ALBA_EXPORT albaAnswer albaAskYesNoCancel(const char *message, const char *title, bool cancelEnabled = true);

/** Ask the user to enter a text; return an empty string if the user cancels */
ALBA_EXPORT albaString albaGetTextFromUser(const char *message, const char *title, const char *defaultValue = "");

/** Return the menu label without the mnemonic '&' and the shortcut after the tab */
ALBA_EXPORT albaString albaStripMenuCodes(const char *label);

/** Ask a text to the user, starting from value: return false if the dialog is cancelled, then value is not changed */
ALBA_EXPORT bool albaAskText(const char *message, const char *title, albaString &value);

/** Show the gui in a modal dialog with the given title; the gui is then given back to its previous parent */
ALBA_EXPORT void albaShowGuiDialog(albaGUI *gui, const char *title);

/** Return true if the Alt key is pressed now */
ALBA_EXPORT bool albaIsAltKeyDown();

/** Ask the user to choose one of n choices; return the index of the choice, -1 if the user cancels */
ALBA_EXPORT int albaGetSingleChoiceIndex(const char *message, const char *title, int n, const albaString choices[]);

/** Tries to open the files and ask the user for try again*/
ALBA_EXPORT FILE *albaTryOpenFile(const char *filename, const char *mode);

/** Open the url (or a local file) with the default browser of the system */
ALBA_EXPORT void albaShowWebSite(const char *url);

/** Show the image file as splash screen, centered on the screen for two seconds, with the message written at the given
position (a albaGUISplashScreen::SPLASH_SCREEN_POSITION value): return false if the image cannot be loaded */
ALBA_EXPORT bool albaShowSplashScreen(const char *imageFile, const char *message, int pos, const albaColor &color);

#endif
