/*=========================================================================

Program: ALBA (Agile Library for Biomedical Applications)
Module: albaDecl
Authors: Silvano Imboden, Gianluigi Crimi

Copyright (c) BIC
All rights reserved. See Copyright.txt or


This software is distributed WITHOUT ANY WARRANTY; without even
the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR
PURPOSE.  See the above copyright notice for more information.

=========================================================================*/
#ifndef __albaDecl_H__
#define __albaDecl_H__
// !!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!
// be careful in changing this file
// because force most of the ALBA to be rebuilt
// !!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!
#include "albaDefines.h"

#include "albaString.h"

#include <vector>

/**
@mainpage
<B>ALBA: Agile Library for Biomedical Applications</B>

ALBA is a versatile library designed to facilitate the rapid development of specialised applications for the management, visualization, and manipulation of biomedical data. Specifically designed for biomedical/biomechanical applications, ALBA smoothly handles various data types, including medical images (CT scans, X-rays, MRIs, etc.), surfaces, and finite element meshes among others.

Written in C++, based on VTK, DCDM, wxWidget and Xerces libraries.

<B>Key Features:</B>

<B>Diverse Data Support:</B>
ALBA offers reliable support for a range of biomedical data formats, making it a practical solution for researchers and healthcare professionals dealing with different types of data. From intricate 3D meshes to detailed medical images, ALBA streamlines the management of diverse data types.

<B>Efficient Data Handling:</B>
ALBA simplifies the manipulation of biomedical data, allowing users to perform tasks like segmentation, registration, and spatial transformation with ease.

<B>Interactive Visualization:</B>
The library provides interactive visualization tools for exploring 3D structures, making it easier for users to analyse and visually interpret their data.

<B>Scalability and Performance:</B>
Engineered for efficiency, ALBA meets the demands of both small-scale research projects and larger biomedical applications, ensuring swift data processing and analysis.

<B>Open Source Collaboration:</B>
ALBA is an open-source initiative that encourages collaboration within the biomedical community. Researchers and developers can contribute to its development, ensuring continuous improvement and adaptation to evolving biomedical challenges.
Whether you are involved in medical research, diagnostic imaging, or clinical applications, ALBA serves as a flexible and practical solution for advancing biomedical data management and analysis.

Explore the capabilities of ALBA today to enhance your biomedical applications effectively.

*/

//----------------------------------------------------------------------------
// constant
//----------------------------------------------------------------------------
// MAX number of widgets that albaGUI can hold - used also by albaGUIValidator
//const int MAXWIDGET = 200; 
const int MAXWIDGET = 4096;
const int MAXOP = 200;
const int MAXVIEW = 200;
const int MAXWIZARD = 50;

// extern ALBA_EXPORT int ALBAExpertMode; ///< Flag to turn On/Off detailed debug information or GUI widgets

/** conventional device button values */
enum ALBA_EXPORT DEVICE_BUTTONS
{
	ALBA_ANY_BUTTON = -1,
	ALBA_LEFT_BUTTON = 0,
	ALBA_MIDDLE_BUTTON,
	ALBA_RIGHT_BUTTON
};

/** conventional key modifiers values */
enum ALBA_EXPORT DEVICE_MODIFIERS
{
	ALBA_SHIFT_KEY = 0,
	ALBA_CTRL_KEY,
	ALBA_ALT_KEY
};

/** Codes of the keys without a character; the other keys use the code of their (upper case) character */
enum ALBA_EXPORT ALBA_KEY_CODES
{
	ALBA_KEY_UNKNOWN = 0,
	ALBA_KEY_SHIFT = 1000, // over the character codes
	ALBA_KEY_CTRL,
	ALBA_KEY_ALT,
	ALBA_KEY_PAGEUP,
	ALBA_KEY_PAGEDOWN,
	ALBA_KEY_HOME,
	ALBA_KEY_END,
	ALBA_KEY_LEFT,
	ALBA_KEY_UP,
	ALBA_KEY_RIGHT,
	ALBA_KEY_DOWN,
};

/** @ingroup Events */
/** @{ */
/**
Most of the constants used in ALBA are declared here.
These constants must be non-overlapping.
Constants are grouped by bracket xx_START, xx_END as needed by albaGUIFrame
*/
enum ALBA_EXPORT MAIN_EVENT_ID
{
	MENU_START = 10000,
	MENU_FILE_NEW,
	MENU_FILE_OPEN,
	MENU_FILE_SAVE,
	MENU_FILE_SAVEAS,
	MENU_FILE_SAVEAS_LEGACY,
	MENU_FILE_PRINT,
	MENU_FILE_PRINT_PREVIEW,
	MENU_FILE_PRINT_SETUP,
	MENU_FILE_PRINT_PAGE_SETUP,
	MENU_FILE_SNAPSHOT,
	MENU_FILE_MANAGE_SNAPSHOT,
	MENU_FILE_QUIT,
	MENU_EDIT_FIND_VME,
	MENU_OP,
	MENU_WIZARD,
	SASH_START,                // ids of albaGUISashPanel/ ids of Dockable Panes - must be Menu events too
	MENU_VIEW_TOOLBAR,
	MENU_VIEW_LOGBAR,
	MENU_VIEW_SIDEBAR,
	MENU_VIEW_TIMEBAR,
	MENU_VIEW_USER_FIRST,
	MENU_VIEW_USER_LAST = MENU_VIEW_USER_FIRST + 20,
	SASH_END,
	ID_APP_SETTINGS,     // calls the Application-Settings-Panel - not implemented yet
	ABOUT_APPLICATION,
	REGISTER_PRODUCT,
	GENERATE_LICENCE,
	HELP_HOME,
	ID_HELP, // help button of ops, VMEs and views: shows the help entry of the type; global, so it never collides with the MINID-based GUI ids
	ID_GUI_OK,     // ok button of albaGUI::OkCancel and of the dialogs: global, so it never collides with the MINID-based GUI ids
	ID_GUI_CANCEL, // cancel button of albaGUI::OkCancel and of the dialogs
	ID_GUI_CLOSE,  // close button of the dialogs, or the dialog closed from its window frame

	// events about vme
	VME_SELECTED,  // from albaGUIVMEChooserTree
	VME_PICKED,    // used sent to the listener a vtkPoint positioned at the picked position
	VME_PICKING,   // same as above, but send point position in continuous configuration (at each mouse motion)
	VME_MATERIAL_CHANGED, // from albaGUIMaterialButton to its listener, after the user chose a new material

	// events about views
	VIEW_CREATE,   // from menu to albaViewManager
	VIEW_CLICKED,  // from albaRWIBase to albaGUIViewPage
	VIEW_AREA_CHANGED, // from albaGUIViewArea to its listener: the active view, the list of the views or the maximized mode changed

	CAMERA_RESET,
	CAMERA_FIT,
	CAMERA_FLYTO,

	ITEM_SELECTED, //used by albaGUIListCtrl and Dictionary

	IMPORT_FILE, // used when drag a non msf or zmsf file into the application as a VTK file.

	//used by albaISATransform to talk with albaOpTransform
	MOUSE_MOVE, // the mouse moved: sent by albaGizmoSlice while dragging and by the segmentation tools
	MOUSE_UP,   // the mouse button was released: sent by albaGizmoSlice and albaToolSegmentation
	MOUSE_WHEEL, ///< sent by albaToolSegmentationEdit for the wheel with SHIFT: rotation (GetArg) and picked position (GetPointer)
	KEY_PRESSED,  // a key was pressed: sent by albaToolSegmentation with the key code (arg); the modifiers are read from the tool, the listener sets the bool to true if it used the key
	KEY_RELEASED, // a key was released: as KEY_PRESSED

	ID_TRANSFORM, //added by Stefano. 30-11-2003

	ID_CLICK_ON_VME, // left button with SHIFT or CTRL on a behavior with the clicks with modifier enabled; arg: ALBA_SHIFT_KEY or ALBA_CTRL_KEY

	// view area (menu and toolbar)
	MENU_VIEW_AREA_MAXIMIZE,
	MENU_VIEW_AREA_CLOSE,
	MENU_VIEW_AREA_LIST_FIRST, // list of the open views in the View menu
	MENU_VIEW_AREA_LIST_LAST = MENU_VIEW_AREA_LIST_FIRST + 99,

	// ids of the wizards (menu) - used by albaWizardManager and albaGUIFrame
	WIZARD_START,
	WIZARD_END = WIZARD_START + MAXWIZARD,

	EVT_USER_START, // to be used from vertical applications
	EVT_USER_END = EVT_USER_START + 1000,

	MENU_USER_START,// to be used from vertical applications
	MENU_USER_END = MENU_USER_START + 1000,

	MENU_END,

	// ids of operations - used by albaOpManager and albaGUIFrame
	// must be after MENU_END
	OP_START,
	OP_UNDO,
	OP_REDO,
	OP_DELETE,
	OP_CUT,
	OP_COPY,
	OP_PASTE,
	OP_RENAME,
	OP_REPARENT,
	OP_USER,
	OP_END = OP_START + MAXOP,

	// ids of views - used by albaViewManager and albaGUIFrame
	// must be after MENU_END
	VIEW_START,
	VIEW_END = VIEW_START + MAXVIEW,

	// events sent by widget

	WIDGETS_START,
	ID_LAYOUT,         //sent from a albaGUISashPanel to albaGUIFrame
	ID_CLOSE_SASH,     //sent from a picture button to albaGUISashPanel or albaGUIRollOut
	ID_RANGE_MODIFIED, //sent from a albaGUILutSlider to the views
	WIDGETS_END,

	// id of pictures - used in albaGUIBitmaps
	PIC_START,
	TIME_PLAY,       //pictures used by the timebar
	TIME_STOP,
	TIME_PREV,
	TIME_NEXT,
	TIME_BEGIN,
	TIME_END,
	MOVIE_RECORD,
	PIC_END,

	// ids issued/observed by albaVME and albaVME
	NODE_DETACHED_FROM_TREE,///< issued when the node is detachment from the tree
	NODE_ATTACHED_TO_TREE,  ///< issued when the node is attached to the tree
	NODE_DESTROYED,         ///< issued when the node is destroyed
	VME_TIME_SET,           ///< used either to set or to advise of time changes
	VME_OUTPUT_DATA_UPDATE, ///< issued when the output data is updated
	VME_ITEM_DATA_MODIFIED, ///< issued by albaVMEItem to advise the data vector that a dataset has been modified
	VME_PICKABLE_MODIFIED,  ///< issued by albaVME when its pickable flag changes


	// const used by albaGUI and albaGUIValidator
	MINID,
	MAXID = MINID + MAXWIDGET,

	ALBA_BASE_ID ///< base numeric ID used by albaIdFactory. This must be the LAST ONE!!!
};

/** @} */

//----------------------------------------------------------------------------
// global functions
//----------------------------------------------------------------------------

// The functions that use the GUI library (frame, yield, file dialogs, colors, bitmaps,
// last user folder) are declared in albaGUIDecl.h

/** Type of a function that returns the application name, used by albaGetAppDataDirectory. */
typedef albaString (*albaAppNameProvider)();

/** Set the function that returns the application name (installed by the GUI library).
Without it the name of the executable is used. */
ALBA_EXPORT void albaSetAppNameProvider(albaAppNameProvider provider);

/** Return the application name: from the provider if set, else the executable name without extension */
ALBA_EXPORT albaString albaGetAppName();

/** return the application start-up directory */
ALBA_EXPORT albaString albaGetApplicationDirectory();

/** return the WorkingData directory */
ALBA_EXPORT albaString albaGetAppDataDirectory();

/** return the Documents directory */
ALBA_EXPORT albaString albaGetDocumentsDirectory();

/** Set the application directory to use instead of the executable one (debug) */
ALBA_EXPORT void albaSetAppDebugDir(const char *ddir);

/** return the config directory */
ALBA_EXPORT albaString albaGetConfigDirectory();

/** translate an event-id into a readable string */
ALBA_EXPORT albaString albaIdString(int id);

/** Return true if the file exists (false for a directory) */
ALBA_EXPORT bool albaFileExists(const char *filename);

/** Return true if the directory exists */
ALBA_EXPORT bool albaDirExists(const char *dir);

/** Create a directory (not its parents); return true on success */
ALBA_EXPORT bool albaCreateDir(const char *dir);

/** Remove an empty directory; return true on success */
ALBA_EXPORT bool albaRemoveDir(const char *dir);

/** Set the current working directory */
ALBA_EXPORT bool albaSetWorkingDirectory(const char *dir);

/** Return the current working directory */
ALBA_EXPORT albaString albaGetWorkingDirectory();

/** Remove a file; return true on success */
ALBA_EXPORT bool albaRemoveFile(const char *filename);

/** Rename or move a file, overwriting the destination; return true on success */
ALBA_EXPORT bool albaRenameFile(const char *oldName, const char *newName);

/** Copy a file, overwriting the destination; return true on success */
ALBA_EXPORT bool albaCopyFile(const char *source, const char *destination);

/** Return the path of a file name without the last separator ("" if there is none) */
ALBA_EXPORT albaString albaPathOnly(const char *filename);

/** Split a file name in folder (without the last separator), name without extension and extension (without the dot) */
ALBA_EXPORT void albaSplitFileName(const char *fileName, albaString &path, albaString &name, albaString &ext);

ALBA_EXPORT float RoundValue(float f_in, int decimal_digits = 2);
ALBA_EXPORT double RoundValue(double d_in, int decimal_digits = 2);

/** Formats the specified size to B, KB, MB or GB */
ALBA_EXPORT void albaFormatDataSize(long long size, albaString& szOut);

ALBA_EXPORT int* GetALBAExpertMode();


#endif
