/*=========================================================================

 Program: ALBA (Agile Library for Biomedical Applications)
 Module: albaGUIDialog
 Authors: Silvano Imboden, Gianluigi Crimi
 
 Copyright (c) BIC
 All rights reserved. See Copyright.txt or


 This software is distributed WITHOUT ANY WARRANTY; without even
 the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR
 PURPOSE.  See the above copyright notice for more information.

=========================================================================*/


#include "albaDefines.h" 
#include "albaIncludeWX.h"
//----------------------------------------------------------------------------
// NOTE: Every CPP file in the ALBA must include "albaDefines.h" as first.
// This force to include Window,wxWidgets and VTK exactly in this order.
// Failing in doing this will result in a run-time error saying:
// "Failure#0: The value of ESP was not properly saved across a function call"
//----------------------------------------------------------------------------
#include <wx/dialog.h>
#include <wx/statline.h>
#include <wx/msw/wrapwin.h>

#include "albaGUIDialog.h"
#include "albaGUIWXDecl.h"
#include "albaGUIBusyInfo.h"
#include "albaDecl.h"
#include "albaGUIDecl.h"
#include "albaView.h"

//----------------------------------------------------------------------------
/** The wx dialog of an albaGUIDialog: it lays out the contents and calls the virtual functions of the owner */
class albaGUIDialogWX : public wxDialog
{
public:
	albaGUIDialogWX(albaGUIDialog *owner, const albaString &title, long style);

	/** Compare client sizes: the window size includes borders and caption */
	virtual void WXSetInitialFittingClientSize(int flags, wxSizer *sizer = NULL) override;

	albaGUIDialog *m_Owner;
	wxBoxSizer *m_GuiSizer;      ///< sizer of the contents
	wxBoxSizer *m_ButtonsSizer;  ///< sizer of the ok, cancel and close buttons, if any
	wxBoxSizer *m_DialogSizer;   ///< contents and buttons
	wxBoxSizer *m_RwiSizer;      ///< sizer of the last view or render window added, with the guis under it
	wxButton *m_OkButton;
	wxButton *m_CancelButton;
	wxButton *m_CloseButton;
	bool m_DialogInitialized;
	bool m_GripSpaceReserved;    ///< the space for the size grip has been left at the end of the last gui line

protected:
	void OnOKButton(wxCommandEvent &event) { if (m_Owner) m_Owner->OnOK(); };
	void OnCancelButton(wxCommandEvent &event) { if (m_Owner) m_Owner->OnCancel(); };
	void OnCloseButton(wxCommandEvent &event) { Close(); }; // calls OnCloseWindow
	void OnCloseWindow(wxCloseEvent &event) { if (m_Owner) m_Owner->OnClose(); };
	void OnSize(wxSizeEvent &event);

	DECLARE_EVENT_TABLE()
};

BEGIN_EVENT_TABLE(albaGUIDialogWX, wxDialog)
	EVT_CLOSE(albaGUIDialogWX::OnCloseWindow)
	EVT_BUTTON(wxID_OK, albaGUIDialogWX::OnOKButton)
	EVT_BUTTON(wxID_CANCEL, albaGUIDialogWX::OnCancelButton)
	EVT_BUTTON(wxID_CLOSE, albaGUIDialogWX::OnCloseButton)
	EVT_BUTTON(ID_GUI_OK, albaGUIDialogWX::OnOKButton)
	EVT_BUTTON(ID_GUI_CANCEL, albaGUIDialogWX::OnCancelButton)
	EVT_SIZE(albaGUIDialogWX::OnSize)
END_EVENT_TABLE()

//----------------------------------------------------------------------------
albaGUIDialogWX::albaGUIDialogWX(albaGUIDialog *owner, const albaString &title, long style)
: wxDialog()
{
	m_Owner = owner;
	m_DialogInitialized = false;
	m_GripSpaceReserved = false;
	m_RwiSizer = NULL;

	long s = wxCAPTION;
	if (style & albaRESIZABLE)
		s |= wxRESIZE_BORDER;
	if (style & albaCLOSEWINDOW)
		s |= wxSYSTEM_MENU | wxCLOSE_BOX;

	Create(albaGetFrame(), -1, title.GetCStr(), wxDefaultPosition, wxDefaultSize, s);

	m_DialogSizer = new wxBoxSizer(wxVERTICAL);
	m_GuiSizer = new wxBoxSizer(wxVERTICAL);
	m_DialogSizer->Add(m_GuiSizer, 1, wxEXPAND);

	m_ButtonsSizer = NULL;
	m_OkButton = NULL;
	m_CancelButton = NULL;
	m_CloseButton = NULL;

	if (style & albaOK || style & albaCANCEL || style & albaCLOSE)
	{
		m_ButtonsSizer = new wxBoxSizer(wxHORIZONTAL);
		wxBoxSizer *vsz = new wxBoxSizer(wxVERTICAL);
		vsz->Add(new wxStaticLine(this, -1), 0, wxEXPAND | wxALL, 3);
		vsz->Add(m_ButtonsSizer, 0, wxALIGN_CENTRE);
		m_DialogSizer->Add(vsz, 0, wxEXPAND);
	}
	if (style & albaOK)
	{
		m_OkButton = new wxButton(this, wxID_OK, "ok");
		m_ButtonsSizer->Add(m_OkButton);
	}
	if (style & albaCANCEL)
	{
		m_CancelButton = new wxButton(this, wxID_CANCEL, "cancel");
		m_ButtonsSizer->Add(m_CancelButton);
	}
	if (style & albaCLOSE)
	{
		m_CloseButton = new wxButton(this, wxID_CLOSE, "close");
		m_ButtonsSizer->Add(m_CloseButton);
	}
	SetSizer(m_DialogSizer);
	SetMinSize(wxSize(200, 100));
	SetSize(wxSize(200, 100));
	m_DialogSizer->Fit(this);
}
//----------------------------------------------------------------------------
void albaGUIDialogWX::OnSize(wxSizeEvent &event)
{
	DoLayout();
	// wx puts the size grip under the other windows at every resize: the widgets of the dialog would
	// cover it, so it is brought on top (the last gui line leaves it an empty space, see ShowModal)
	if (HasFlag(wxRESIZE_BORDER))
	{
		HWND grip = NULL;
		while ((grip = ::FindWindowEx((HWND)GetHWND(), grip, wxT("SCROLLBAR"), NULL)) != NULL)
			if (::GetWindowLong(grip, GWL_STYLE) & SBS_SIZEGRIP)
				::SetWindowPos(grip, HWND_TOP, 0, 0, 0, 0, SWP_NOSIZE | SWP_NOMOVE | SWP_NOACTIVATE);
	}
	if (m_Owner)
		m_Owner->OnSize(event.GetSize().GetWidth(), event.GetSize().GetHeight());
}
//----------------------------------------------------------------------------
void albaGUIDialogWX::WXSetInitialFittingClientSize(int flags, wxSizer *sizer)
{
	wxSize curSize = GetClientSize();
	wxSize minSize = GetMinClientSize();

	// Use the window sizer by default; if there is none, we can't compute the fitting size.
	if (!sizer)
		sizer = GetSizer();
	if (!sizer)
		return;

	wxSize size = sizer->ComputeFittingClientSize(static_cast<wxWindow *>(this));
	size.Set(MAX(size.x, curSize.x), MAX(size.y, curSize.y));

	// It is important to set the min client size before changing the size itself
	// as the existing size hints could prevent SetClientSize() from working otherwise.
	if (flags & wxSIZE_SET_MIN)
		SetMinClientSize(minSize);
	if (flags & wxSIZE_SET_CURRENT)
		SetClientSize(size);
}

//----------------------------------------------------------------------------
wxDialog *albaGUIWindow(albaGUIDialog *dialog)
{
	return dialog ? dialog->m_Window : NULL;
}
//----------------------------------------------------------------------------
void albaGUIAddWindow(albaGUIDialog *dialog, wxWindow *window, int proportion, int flag, int border)
{
	window->Reparent(dialog->m_Window);
	dialog->m_Window->m_GuiSizer->Add(window, proportion, flag, border);
}
//----------------------------------------------------------------------------
void albaGUIAddSizer(albaGUIDialog *dialog, wxSizer *sizer, int proportion, int flag, int border)
{
	dialog->m_Window->m_GuiSizer->Add(sizer, proportion, flag, border);
}

//----------------------------------------------------------------------------
albaGUIDialog::albaGUIDialog(const albaString &title, long style, albaObserver *listener)
{
	m_Listener = listener;
	m_Window = new albaGUIDialogWX(this, title, style);
}
//----------------------------------------------------------------------------
albaGUIDialog::~albaGUIDialog()
{
	// the guis on the dialog are deleted with their wx panels
	m_Window->m_Owner = NULL;
	delete m_Window;
}
//----------------------------------------------------------------------------
void albaGUIDialog::Add(albaGUI *gui, int proportion)
{
	albaGUIReparent(gui, m_Window);
	gui->FitGui();
	m_Window->m_GuiSizer->Add(albaGUIWindow(gui), proportion, wxEXPAND);
}
//----------------------------------------------------------------------------
void albaGUIAddRenderWindow(albaGUIDialog *dialog, wxWindow *window, albaGUI *under, albaGUI *sidePanel)
{
	albaGUIDialogWX *dlg = dialog->m_Window;
	wxBoxSizer *windowSizer = new wxBoxSizer(wxVERTICAL);
	windowSizer->Add(window, 1, wxEXPAND);
	dlg->m_RwiSizer = windowSizer;
	if (under)
		dialog->AddUnderRWI(under);

	if (sidePanel == NULL)
	{
		dlg->m_GuiSizer->Add(windowSizer, 1, wxEXPAND);
		return;
	}
	albaGUIReparent(sidePanel, dlg);
	sidePanel->FitGui();
	wxBoxSizer *panelSizer = new wxBoxSizer(wxHORIZONTAL);
	panelSizer->Add(windowSizer, 1, wxEXPAND);
	panelSizer->Add(albaGUIWindow(sidePanel), 0, wxEXPAND);
	dlg->m_GuiSizer->Add(panelSizer, 1, wxEXPAND);
}
//----------------------------------------------------------------------------
void albaGUIDialog::AddView(albaView *view, albaGUI *underView, albaGUI *sidePanel)
{
	// the view creates its window as a child of the frame: the dialog is the frame meanwhile
	wxWindow *oldFrame = albaGetFrame();
	albaSetFrame(m_Window);
	view->Create();
	albaSetFrame(oldFrame);
	albaGUIWindow(view)->Show(true); // the render window is created hidden
	albaGUIAddRenderWindow(this, albaGUIWindow(view), underView, sidePanel);
}
// albaGUIDialog::AddRWI is in albaRWI.cpp: here it would make albaRWI a dependency of every user of the dialogs
//----------------------------------------------------------------------------
void albaGUIDialog::AddUnderRWI(albaGUI *gui)
{
	if (m_Window->m_RwiSizer == NULL)
	{
		Add(gui);
		return;
	}
	albaGUIReparent(gui, m_Window);
	gui->FitGui();
	m_Window->m_RwiSizer->Add(albaGUIWindow(gui), 0, wxEXPAND);
}
//----------------------------------------------------------------------------
void albaGUIDialog::SetTitle(const albaString &title)
{
	m_Window->SetTitle(title.GetCStr());
}
//----------------------------------------------------------------------------
void albaGUIDialog::SetIcon(const char *const *xpm)
{
	m_Window->SetIcon(wxIcon(xpm));
}
//----------------------------------------------------------------------------
void albaGUIDialog::SetDialogSize(int width, int height)
{
	m_Window->SetMinSize(wxSize(width, height));
	m_Window->SetSize(wxSize(width, height));
}
//----------------------------------------------------------------------------
void albaGUIDialog::SetMinSize(int width, int height)
{
	m_Window->SetMinSize(wxSize(width, height));
}
//----------------------------------------------------------------------------
void albaGUIDialog::SetSize(int width, int height)
{
	m_Window->SetSize(wxSize(width, height));
}
//----------------------------------------------------------------------------
void albaGUIDialog::GetSize(int *width, int *height)
{
	m_Window->GetSize(width, height);
}
//----------------------------------------------------------------------------
void albaGUIDialog::Fit()
{
	m_Window->Fit();
}
//----------------------------------------------------------------------------
void albaGUIDialog::Update()
{
	m_Window->Refresh();
	m_Window->Update();
}
//----------------------------------------------------------------------------
int albaGUIDialog::ShowModal()
{
	albaGUIBusyInfo::HideAll();
	wxBoxSizer *guiSizer = m_Window->m_GuiSizer;
	// the size grip of a resizable dialog lies under the other windows: without the centered
	// buttons row, the last line of a gui at the bottom leaves it an empty space at its end
	if (m_Window->HasFlag(wxRESIZE_BORDER) && m_Window->m_ButtonsSizer == NULL && !m_Window->m_GripSpaceReserved && guiSizer->GetItemCount() > 0)
	{
		albaGUI *gui = albaGUIFromWindow(guiSizer->GetItem(guiSizer->GetItemCount() - 1)->GetWindow());
		if (gui)
			gui->ReserveLastLineEnd(wxSystemSettings::GetMetric(wxSYS_VSCROLL_X));
		m_Window->m_GripSpaceReserved = true;
	}
	if (!m_Window->m_DialogInitialized)
	{
		// delayed from the constructor, to allow adding the contents meanwhile
		m_Window->m_DialogSizer->Layout();
		m_Window->m_DialogSizer->SetSizeHints(m_Window);
	}
	m_Window->CentreOnParent(); // dialogs are always shown at the center of the main frame
	int retValue = m_Window->ShowModal();
	albaGUIBusyInfo::ShowAll();
	return (retValue == wxID_OK || retValue == wxOK) ? albaDIALOG_OK : albaDIALOG_CANCEL;
}
//----------------------------------------------------------------------------
bool albaGUIDialog::Show(bool show)
{
	if (show)
		m_Window->CentreOnParent(); // dialogs are always shown at the center of the main frame
	return m_Window->Show(show);
}
//----------------------------------------------------------------------------
bool albaGUIDialog::IsShown()
{
	return m_Window->IsShown();
}
//----------------------------------------------------------------------------
void albaGUIDialog::Close()
{
	m_Window->Close();
}
//----------------------------------------------------------------------------
void albaGUIDialog::EndModal(DIALOG_RESULTS result)
{
	m_Window->EndModal(result == albaDIALOG_OK ? wxID_OK : wxID_CANCEL);
}
//----------------------------------------------------------------------------
void albaGUIDialog::EnableOk(bool enable)
{
	if (m_Window->m_OkButton)
		m_Window->m_OkButton->Enable(enable);
}
//----------------------------------------------------------------------------
void albaGUIDialog::EnableCancel(bool enable)
{
	if (m_Window->m_CancelButton)
		m_Window->m_CancelButton->Enable(enable);
}
//----------------------------------------------------------------------------
void albaGUIDialog::EnableClose(bool enable)
{
	if (m_Window->m_CloseButton)
		m_Window->m_CloseButton->Enable(enable);
}
//----------------------------------------------------------------------------
void albaGUIDialog::OnEvent(albaEventBase *alba_event)
{
	// the ID_GUI_OK and ID_GUI_CANCEL of a gui on the dialog work like its ok and cancel buttons
	if (albaEvent *e = albaEvent::SafeDownCast(alba_event))
	{
		switch (e->GetId())
		{
			case wxID_OK:
			case ID_GUI_OK:
				OnOK();
			break;
			case wxID_CANCEL:
			case ID_GUI_CANCEL:
				OnCancel();
			break;
			case wxID_CLOSE:
			case ID_GUI_CLOSE:
				Close(); // calls OnClose
			break;
			default:
				albaEventMacro(*e);
		}
	}
}
//----------------------------------------------------------------------------
void albaGUIDialog::OnOK()
{
	// not wxDialog::OnOK: the alba validators return false from TransferDataFromWindow when a value did not change
	if (m_Window->Validate())
	{
		m_Window->TransferDataFromWindow();
		m_Window->SetReturnCode(wxID_OK);
		m_Window->Show(false);
		if (m_Listener)
			albaEventMacro(albaEvent(this, ID_GUI_OK));
	}
}
//----------------------------------------------------------------------------
void albaGUIDialog::OnCancel()
{
	m_Window->SetReturnCode(wxID_CANCEL);
	m_Window->Show(false);
	if (m_Listener)
		albaEventMacro(albaEvent(this, ID_GUI_CANCEL));
}
//----------------------------------------------------------------------------
void albaGUIDialog::OnClose()
{
	m_Window->SetReturnCode(wxID_CLOSE);
	m_Window->Show(false);
	if (m_Listener)
		albaEventMacro(albaEvent(this, ID_GUI_CLOSE));
}
