/*=========================================================================

 Program: ALBA (Agile Library for Biomedical Applications)
 Module: albaGUIDialog
 Authors: Silvano Imboden
 
 Copyright (c) BIC
 All rights reserved. See Copyright.txt or


 This software is distributed WITHOUT ANY WARRANTY; without even
 the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR
 PURPOSE.  See the above copyright notice for more information.

=========================================================================*/
#ifndef __albaGUIDialog_H__
#define __albaGUIDialog_H__
//----------------------------------------------------------------------------
// Include:
//----------------------------------------------------------------------------
#include "albaEvent.h"
#include "albaObserver.h"
#include "albaGUI.h"
#include "albaServiceClient.h"
#include "albaAbsLogicManager.h"

class albaView;
class albaRWI;
class albaGUIDialogWX;
class wxDialog;
class wxWindow;
class wxSizer;

//----------------------------------------------------------------------------
// Const:
//----------------------------------------------------------------------------
enum DIALOG_STYLES
{
  albaRESIZABLE    =  1,  // make the Dialog Resizable  
  albaCLOSEWINDOW  =  2,  // to enable the close button on the window frame
  albaOK           =  4,  // to create an ok button
  albaCANCEL       =  8,  // to create a cancel button 
  albaCLOSE        = 16, // to create a close button
};

/** Values returned by albaGUIDialog::ShowModal, independent of the GUI library */
enum DIALOG_RESULTS
{
  albaDIALOG_CANCEL = 0, // the dialog was closed with cancel or from the window frame
  albaDIALOG_OK     = 1, // the dialog was closed with ok
};
//----------------------------------------------------------------------------
// albaGUIDialog :
//----------------------------------------------------------------------------
/**
albaGUIDialog is the base class for albaDialogs.
albaGUIDialog can be constructed on the Stack as well as on the Heap
ex1: {albaGUIDialog dlg("foo"); dlg.ShowModal();}
ex2: {albaGUIDialog* dlg = new albaGUIDialog("foo"); dlg->ShowModal(); cppDEL(dlg);}

depending on the flag passed as the "Style" parameter
albaGUIDialog can be resizable or not, 
have a close button on the frame or nor,
have an ok and/or cancel and/or close button.

The Close button has the same behaviour of the button on the dialog frame: both call OnClose().
The ok and cancel buttons, and the ID_GUI_OK and ID_GUI_CANCEL events of a gui placed on the dialog,
call OnOK() and OnCancel(). A derived dialog can redefine them.

The dialog contents are albaGUI, views and render windows, added with Add, AddView and AddRWI:
the dialog has no widget of the GUI library in its interface.

It is possible to place a albaGUI on an albaGUIDialog (call Add).
Normally a albaGUI send event to it's creator,
but if you place an OkCancel button on the Gui, to be able to close the Dialog,
then events from the Gui must go first to the Dialog.
Example: 
-create GUI
-Create Dialog
-Dialog Add GUI
-Gui SetListener Dialog
-Dialog SetListener Me

@sa albaGUIDialogPreview
*/
class ALBA_EXPORT albaGUIDialog : public albaObserver, public albaServiceClient
{
public:
	albaGUIDialog(const albaString &title, long style = albaCLOSEWINDOW | albaRESIZABLE | albaCLOSE, albaObserver *listener = NULL);
	virtual ~albaGUIDialog();

	void SetListener(albaObserver *listener) { m_Listener = listener; };
	albaObserver *GetListener() { return m_Listener; };

	virtual void OnEvent(albaEventBase *alba_event);

	/** Add a gui to the dialog, under the contents already added; a proportion > 0 makes it take the free height */
	void Add(albaGUI *gui, int proportion = 0);

	/** Create the window of a view inside the dialog and add it, taking the free space.
	The gui underView, if given, goes under the view; the gui sidePanel, if given, at its right */
	void AddView(albaView *view, albaGUI *underView = NULL, albaGUI *sidePanel = NULL);

	/** Add a render window to the dialog, taking the free space.
	The gui underRWI, if given, goes under it; the gui sidePanel, if given, at its right */
	void AddRWI(albaRWI *rwi, albaGUI *underRWI = NULL, albaGUI *sidePanel = NULL);

	/** Add a gui under the last view or render window added */
	void AddUnderRWI(albaGUI *gui);

	/** Title of the dialog */
	void SetTitle(const albaString &title);

	/** Icon of the dialog title bar, from an xpm image */
	void SetIcon(const char *const *xpm);

	/** Set the minimum size of the dialog and resize it to that size */
	void SetDialogSize(int width, int height);

	/** Minimum size of the dialog */
	void SetMinSize(int width, int height);

	/** Size of the dialog */
	void SetSize(int width, int height);
	void GetSize(int *width, int *height);

	/** Resize the dialog to fit its contents */
	void Fit();

	/** Repaint the dialog */
	void Update();

	/** Show the dialog and wait until it is closed; return albaDIALOG_OK or albaDIALOG_CANCEL */
	int ShowModal();

	/** Show or hide the dialog without waiting; it is shown at the center of the main frame */
	bool Show(bool show = true);
	void Hide() { Show(false); };
	bool IsShown();

	/** Close the dialog as its close button does (OnClose is called) */
	void Close();

	/** Close the dialog shown with ShowModal, which then returns result */
	void EndModal(DIALOG_RESULTS result);

	/** Enable/Disable the default buttons -- doesn't apply to user created buttons */
	void EnableOk(bool enable);
	void EnableCancel(bool enable);
	void EnableClose(bool enable);

protected:
	/** Called by the ok button and by ID_GUI_OK: hide the dialog, ShowModal returns albaDIALOG_OK */
	virtual void OnOK();

	/** Called by the cancel button and by ID_GUI_CANCEL: hide the dialog, ShowModal returns albaDIALOG_CANCEL */
	virtual void OnCancel();

	/** Called by the close button and by the close button of the window frame: hide the dialog, ShowModal returns albaDIALOG_CANCEL */
	virtual void OnClose();

	/** Called after the dialog has been resized and its contents laid out */
	virtual void OnSize(int width, int height) {};

	albaObserver *m_Listener;

private:
	friend class albaGUIDialogWX;
	friend ALBA_EXPORT wxDialog *albaGUIWindow(albaGUIDialog *dialog);
	friend ALBA_EXPORT void albaGUIAddWindow(albaGUIDialog *dialog, wxWindow *window, int proportion, int flag, int border);
	friend ALBA_EXPORT void albaGUIAddSizer(albaGUIDialog *dialog, wxSizer *sizer, int proportion, int flag, int border);
	friend ALBA_EXPORT void albaGUIAddRenderWindow(albaGUIDialog *dialog, wxWindow *window, albaGUI *under, albaGUI *sidePanel);

	albaGUIDialogWX *m_Window; ///< the wx dialog: it is destroyed with this
};
#endif
