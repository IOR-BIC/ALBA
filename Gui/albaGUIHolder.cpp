/*=========================================================================

 Program: ALBA (Agile Library for Biomedical Applications)
 Module: albaGUIHolder
 Authors: Silvano Imboden
 
 Copyright (c) BIC
 All rights reserved. See Copyright.txt or


 This software is distributed WITHOUT ANY WARRANTY; without even
 the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR
 PURPOSE.  See the above copyright notice for more information.

=========================================================================*/


#include "albaDefines.h" 
#include "albaIncludeWX.h"
#include "albaGUIDecl.h"
//----------------------------------------------------------------------------
// NOTE: Every CPP file in the ALBA must include "albaDefines.h" as first.
// This force to include Window,wxWidgets and VTK exactly in this order.
// Failing in doing this will result in a run-time error saying:
// "Failure#0: The value of ESP was not properly saved across a function call"
//----------------------------------------------------------------------------

#include "albaGUIHolder.h"
#include "albaGUIWXDecl.h"
#include "albaGUI.h"
#include "albaGUINamedPanel.h"
#include "albaGUIPicButton.h"
#include "albaGUIScrolledPanel.h"
#include <wx/list.h>

//----------------------------------------------------------------------------
// albaGUIHolderWX: the wx panel of albaGUIHolder
//----------------------------------------------------------------------------
class albaGUIHolderWX : public albaGUINamedPanel
{
public:
  albaGUIHolderWX(wxWindow* parent, bool closeButton, bool hideTitle, albaGUIHolder *wrapper);
  virtual ~albaGUIHolderWX();

  bool Put(albaGUI *gui);
  bool RemoveCurrentGui();
  wxWindow *GetCurrentGui();
  void AddHelpButton(albaObserver *listener, int id);

  albaGUIHolder *m_Wrapper;

protected:
  albaGUIScrolledPanel *m_Panel;
};

//----------------------------------------------------------------------------
albaGUIHolderWX::albaGUIHolderWX(wxWindow* parent, bool closeButton, bool hideTitle, albaGUIHolder *wrapper)
:albaGUINamedPanel(parent, -1, closeButton, hideTitle)
{
  m_Wrapper = wrapper;
  SetTitle(" module controls area:");
  m_Panel = new albaGUIScrolledPanel(this,-1);
  Add(m_Panel,1,wxEXPAND);
}
//----------------------------------------------------------------------------
albaGUIHolderWX::~albaGUIHolderWX()
{
  // destroyed by its parent window: the wrapper goes with it
  if (m_Wrapper)
  {
    m_Wrapper->m_Widget = NULL;
    delete m_Wrapper;
  }
}
//----------------------------------------------------------------------------
bool albaGUIHolderWX::Put(albaGUI* gui)
{
  if((gui ? albaGUIWindow(gui) : NULL) == GetCurrentGui())
    return false; //SIL. 22-4-2005: -- if passing the current content, nothing happen

  RemoveCurrentGui();
  if(gui == NULL)
    return false; //SIL. 22-4-2005: -- if passing NULL, the old content is removed 

  gui->FitGui();
  albaGUIReparent(gui, m_Panel);
  m_Panel->Add(albaGUIWindow(gui),1,wxEXPAND);
  gui->Show(true);
  gui->Update();
  m_Panel->Layout();
  albaGUIWindow(gui)->SetFocus();
  return true;
}
//----------------------------------------------------------------------------
bool albaGUIHolderWX::RemoveCurrentGui()
{
  wxWindow *current_gui = GetCurrentGui();
  if(current_gui == NULL) 
    return false;  //nothing to remove

  m_Panel->Remove(current_gui);
  current_gui->Show(false);
  current_gui->Reparent(albaGetFrame());
  m_Panel->Layout();
  return true;
}
//----------------------------------------------------------------------------
wxWindow *albaGUIHolderWX::GetCurrentGui()
{
  int num_children = m_Panel->GetChildren().GetCount();
  assert(num_children <= 1);
  if (num_children == 1)
  {
    wxWindowList::Node *node = m_Panel->GetChildren().GetFirst();
    return (wxWindow *)node->GetData();
  }
  return NULL;
}
//----------------------------------------------------------------------------
void albaGUIHolderWX::AddHelpButton(albaObserver *listener, int id)
{
	albaGUIPicButton *b = new albaGUIPicButton(GetTopPanel(), "OP_HELP", id);
	b->SetEventId(id);
	b->SetMinSize(wxSize(16, 16));
	b->SetListener(listener);
	GetTopSizer()->Add(b, 0, wxRIGHT, 2);
}

//----------------------------------------------------------------------------
albaGUIHolder::albaGUIHolder(bool closeButton, bool hideTitle)
{
  m_Widget = new albaGUIHolderWX(albaGetFrame(), closeButton, hideTitle, this);
}
//----------------------------------------------------------------------------
albaGUIHolder::albaGUIHolder(wxWindow *parent, bool closeButton, bool hideTitle)
{
  m_Widget = new albaGUIHolderWX(parent, closeButton, hideTitle, this);
}
//----------------------------------------------------------------------------
albaGUIHolder::~albaGUIHolder()
{
  // deleted by its owner: the panel goes with it
  if (m_Widget)
  {
    m_Widget->m_Wrapper = NULL;
    delete m_Widget;
  }
}
//----------------------------------------------------------------------------
bool albaGUIHolder::Put(albaGUI *gui)
{
  return m_Widget->Put(gui);
}
//----------------------------------------------------------------------------
bool albaGUIHolder::RemoveCurrentGui()
{
  return m_Widget->RemoveCurrentGui();
}
//----------------------------------------------------------------------------
void albaGUIHolder::SetTitle(const char *title)
{
  m_Widget->SetTitle(title);
}
//----------------------------------------------------------------------------
void albaGUIHolder::AddHelpButton(albaObserver *listener, int id)
{
  m_Widget->AddHelpButton(listener, id);
}
//----------------------------------------------------------------------------
albaGUIPanel *albaGUIHolder::GetPanel()
{
  return m_Widget;
}
