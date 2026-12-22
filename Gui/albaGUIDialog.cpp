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
//----------------------------------------------------------------------------
// NOTE: Every CPP file in the ALBA must include "albaDefines.h" as first.
// This force to include Window,wxWidgets and VTK exactly in this order.
// Failing in doing this will result in a run-time error saying:
// "Failure#0: The value of ESP was not properly saved across a function call"
//----------------------------------------------------------------------------
#include <wx/statline.h>
#include <wx/msw/wrapwin.h>

#include "albaGUIDialog.h"
#include "albaGUIWXDecl.h"
#include "albaGUIBusyInfo.h"
#include "albaDecl.h"
#include "albaGUIDecl.h"
#include "albaView.h"

//----------------------------------------------------------------------------
// Event Table:
BEGIN_EVENT_TABLE(albaGUIDialog, wxDialog)
	EVT_CLOSE(albaGUIDialog::nvOnCloseWindow)

  EVT_BUTTON(wxID_OK, albaGUIDialog::nvOnOK)
  EVT_BUTTON(wxID_CANCEL, albaGUIDialog::nvOnCancel)
	EVT_BUTTON(wxID_CLOSE, albaGUIDialog::nvOnClose)

  EVT_BUTTON(ID_GUI_OK, albaGUIDialog::nvOnOK)
  EVT_BUTTON(ID_GUI_CANCEL, albaGUIDialog::nvOnCancel)
  EVT_SIZE(albaGUIDialog::OnSize)

/* todo: discover if the following syntax is valid -- if yes I can have the redefined handler called (if handler are virtual)
  EVT_CLOSE(OnCloseWindow)
  EVT_BUTTON(wxID_OK, OnOK)
  EVT_BUTTON(wxID_CANCEL, OnCancel)
  EVT_BUTTON(wxID_CLOSE, OnClose)
  EVT_BUTTON(ID_GUI_OK, OnOK)
  EVT_BUTTON(ID_GUI_CANCEL, OnCancel)
*/
END_EVENT_TABLE()

//----------------------------------------------------------------------------
albaGUIDialog::albaGUIDialog(const wxString& title,long style, albaObserver *listener)
: wxDialog()
{
  m_Listener = listener;
  m_DialogInitialized = false;
  m_GripSpaceReserved = false;
  
  long s = wxCAPTION;
  if(style & albaRESIZABLE) 
    s |= wxRESIZE_BORDER;
  if(style & albaCLOSEWINDOW) 
  {
    s |= wxSYSTEM_MENU;
    s |= wxCLOSE_BOX;
  }

  Create(albaGetFrame(),-1,title,wxDefaultPosition,wxDefaultSize,s); 

  m_DialogSizer  =  new wxBoxSizer( wxVERTICAL );
  m_GuiSizer     =  new wxBoxSizer( wxVERTICAL );
  m_DialogSizer->Add(m_GuiSizer,1,wxEXPAND);

  m_ButtonsSizer =  NULL;
  m_OkButton     = NULL;
  m_CancelButton = NULL;
  m_CloseButton  = NULL;

  if(style & albaOK || style & albaCANCEL || style & albaCLOSE )
  {
    m_ButtonsSizer =  new wxBoxSizer( wxHORIZONTAL );

    wxBoxSizer *vsz = new wxBoxSizer(wxVERTICAL);
    vsz->Add(new wxStaticLine(this,-1),0,wxEXPAND | wxALL, 3);
    vsz->Add(m_ButtonsSizer,0,wxALIGN_CENTRE);

    m_DialogSizer->Add(vsz,0,wxEXPAND);
  }
  if( style & albaOK )
  {
    m_OkButton = new wxButton(this,wxID_OK,"ok");
    m_ButtonsSizer->Add(m_OkButton);
  }
  if( style & albaCANCEL )
  {
    m_CancelButton = new wxButton(this,wxID_CANCEL,"cancel");
    m_ButtonsSizer->Add(m_CancelButton);
  }
  if( (style & albaCLOSE) )
  {
    m_CloseButton = new wxButton(this,wxID_CLOSE,"close");
    m_ButtonsSizer->Add(m_CloseButton);
  }
  this->SetSizer( m_DialogSizer );
  SetMinSize(wxSize(200,100));
  SetSize(wxSize(200,100));
  m_DialogSizer->Fit(this);
}
//----------------------------------------------------------------------------
void albaGUIDialog::Add(albaGUI* window, int option, int flag, int border)
{
	albaGUIReparent(window, this);
	window->FitGui();
	m_GuiSizer->Add(albaGUIWindow(window), option, flag, border);
}
//----------------------------------------------------------------------------
albaGUIDialog::~albaGUIDialog()
{
  m_DialogInitialized = false;
}
//----------------------------------------------------------------------------
int albaGUIDialog::ShowModal()
{
  albaGUIBusyInfo::HideAll(); 
  // the size grip of a resizable dialog lies under the other windows: without the centered
  // buttons row, the last line of a gui at the bottom leaves it an empty space at its end
  if (HasFlag(wxRESIZE_BORDER) && m_ButtonsSizer == NULL && !m_GripSpaceReserved && m_GuiSizer->GetItemCount() > 0)
  {
    albaGUI *gui = dynamic_cast<albaGUI *>(m_GuiSizer->GetItem(m_GuiSizer->GetItemCount() - 1)->GetWindow());
    if (gui)
      gui->ReserveLastLineEnd(wxSystemSettings::GetMetric(wxSYS_VSCROLL_X));
    m_GripSpaceReserved = true;
  }
  if(! m_DialogInitialized )
  {
    // these operations are delayed from the Ctor,
    // to allow the user to Add other gui in the meanwhile
    
    m_DialogSizer->Layout();           // resize & fit the contents
		m_DialogSizer->SetSizeHints(this); // resize the dialog accordingly
    }
  CentreOnParent(); // dialogs are always shown at the center of the main frame
  int retValue = wxDialog::ShowModal();
  albaGUIBusyInfo::ShowAll();
  return (retValue == wxID_OK || retValue == wxOK) ? albaDIALOG_OK : albaDIALOG_CANCEL;
}
//--------------------------------------------------------------------------------
bool albaGUIDialog::Show(bool show)
{
  if (show)
    CentreOnParent(); // dialogs are always shown at the center of the main frame
  return wxDialog::Show(show);
}
//--------------------------------------------------------------------------------
void albaGUIDialog::SetIcon(const char *const *xpm)
{
  wxDialog::SetIcon(wxIcon(xpm));
}
//--------------------------------------------------------------------------------
void albaGUIDialog::OnSize(wxSizeEvent &event)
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
}
//--------------------------------------------------------------------------------
void albaGUIDialog::AddView(albaView *view, albaGUI *underView, albaGUI *sidePanel)
{
	// the view creates its window as a child of the frame: the dialog is the frame meanwhile
	wxWindow *oldFrame = albaGetFrame();
	albaSetFrame(this);
	view->Create();
	albaSetFrame(oldFrame);
	albaGUIWindow(view)->Show(true); // the render window is created hidden

	wxBoxSizer *viewSizer = new wxBoxSizer(wxVERTICAL);
	viewSizer->Add(albaGUIWindow(view), 1, wxEXPAND);
	if (underView)
	{
		albaGUIReparent(underView, this);
		underView->FitGui();
		viewSizer->Add(albaGUIWindow(underView), 0, wxEXPAND);
	}

	if (sidePanel == NULL)
	{
		m_GuiSizer->Add(viewSizer, 1, wxEXPAND);
		return;
	}
	albaGUIReparent(sidePanel, this);
	sidePanel->FitGui();
	wxBoxSizer *panelSizer = new wxBoxSizer(wxHORIZONTAL);
	panelSizer->Add(viewSizer, 1, wxEXPAND);
	panelSizer->Add(albaGUIWindow(sidePanel), 0, wxEXPAND);
	m_GuiSizer->Add(panelSizer, 1, wxEXPAND);
}
//--------------------------------------------------------------------------------
void albaGUIDialog::EndModal(DIALOG_RESULTS result)
{
	wxDialog::EndModal(result == albaDIALOG_OK ? wxID_OK : wxID_CANCEL);
}
//--------------------------------------------------------------------------------
void albaGUIDialog::OnEvent(albaEventBase *alba_event)
{
  // POURPOSE:
  // allow ID_GUI_OK and ID_GUI_CANCEL generated by a albaGUI to be considered 
  // like the corresponding events generated by normal buttons.
  if (albaEvent *e = albaEvent::SafeDownCast(alba_event))
  {
    switch(e->GetId())
    {
      case wxID_OK:
      case ID_GUI_OK:
      {
        wxCommandEvent c(0, wxID_OK);
        OnOK(c);
      }
      break;
      case wxID_CANCEL:
      case ID_GUI_CANCEL:
      {
        wxCommandEvent c(0, wxID_CANCEL);
        OnCancel(c);  
      }
      break;
      case wxID_CLOSE:
        wxDialog::Close(); // will call OnCloseWindow -- which will call OnCancel
      break;
      default:
        albaEventMacro(*e);
    }
  }
}

//----------------------------------------------------------------------------
void albaGUIDialog::WXSetInitialFittingClientSize(int flags, wxSizer* sizer /*= NULL*/)
{
	// compare client sizes: the window size includes borders and caption
	wxSize curSize = GetClientSize();
	wxSize minSize = GetMinClientSize();
	

	// Use the window sizer by default.
	if (!sizer)
	{
		sizer = GetSizer();

		// If there is none, we can't compute the fitting size.
		if (!sizer)
			return;
	}

	wxSize size = sizer->ComputeFittingClientSize(static_cast<wxWindow *>(this));

	size.Set(MAX(size.x, curSize.x), MAX(size.y, curSize.y));

	// It is important to set the min client size before changing the size
	// itself as the existing size hints could prevent SetClientSize() from
	// working otherwise.
	if (flags & wxSIZE_SET_MIN)
		SetMinClientSize(minSize);

	if (flags & wxSIZE_SET_CURRENT)
			SetClientSize(size);
}

//----------------------------------------------------------------------------
void albaGUIDialog::OnOK(wxCommandEvent &event)
{
  //wxDialog::OnOK(event);
  /* --- this is what wxDialog::OnOK does
  // this is what is done 
  if ( Validate() && TransferDataFromWindow() )
  {
    SetReturnCode(wxID_OK);  
    Show(false);
  }
  Note that the Window just hidden, is not destroyed.  
  */

  //SIL 12-07-05
  // redefined because our TransferDataFromWindow
  // use a different semantic for the return value :
  //     wxWin - return false mean problem
  //     alba   - return false mean value not changed 
  if ( Validate()  )
  {
    TransferDataFromWindow();
    SetReturnCode(wxID_OK);
    Show(false);

		if (m_Listener)
			albaEventMacro(albaEvent(this, wxID_OK));
  }
}
//----------------------------------------------------------------------------
void albaGUIDialog::OnCancel(wxCommandEvent &event)
{
  SetReturnCode(wxID_CANCEL);
  Show(false);

	if (m_Listener)
		albaEventMacro(albaEvent(this, wxID_CANCEL));

}

//----------------------------------------------------------------------------
void albaGUIDialog::OnCloseWindow(wxCloseEvent &event)
{
	SetReturnCode(wxID_CLOSE);
	Show(false);

	if (m_Listener)
		albaEventMacro(albaEvent(this, wxID_CLOSE));
}
