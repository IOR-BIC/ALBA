/*=========================================================================

 Program: ALBA (Agile Library for Biomedical Applications)
 Module: albaGUICheckListBox
 Authors: Silvano Imboden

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

#include <wx/laywin.h>
#include <wx/checklst.h>

#include "albaGUICheckListBox.h"
#include "albaGUIWXDecl.h"
#include "albaEvent.h"
#include "albaGUI.h"
#include "albaGUIPanel.h"
#include "albaString.h"

class albaObserver;

//----------------------------------------------------------------------------
#define albaGUICheckListBox_ArraySize 4096

//----------------------------------------------------------------------------
// albaGUICheckListBoxWX :
/**
wx widget of albaGUICheckListBox, defined only in this file.
a CheckList that send albaEventNotification in the form
albaEvent(this, widget_id, item_id, checked)
*/
//----------------------------------------------------------------------------
class albaGUICheckListBoxWX: public albaGUIPanel
{
public:
  albaGUICheckListBoxWX(wxWindow* parent, 
                  wxWindowID id, 
                  const wxPoint& pos = wxDefaultPosition, 
                  const wxSize& size = wxDefaultSize, 
                  long style = wxTAB_TRAVERSAL | wxCLIP_CHILDREN);

  virtual ~albaGUICheckListBoxWX();

  /** Clear the checked listbox. */
  void Clear();

  /** Add the item to the checked listbox. */
  void AddItem(int id, albaString label);

  /** Add the item to the checked listbox and allow to check it. */
  void AddItem(int id, albaString label, bool checked);

  /** Remove the item from the checked listbox. */
  void RemoveItem(int id);

  /** Check/Uncheck the item into the checked listbox. */
  void CheckItem(int id, bool check);

  /** Set the item label. */
  void SetItemLabel(int id, albaString label);

  /** Get the item label. */
	albaString GetItemLabel(int id);

  /** Select the item. */
	void Select(int id);

  /** Get the selected item. */
	int GetSelection() {return m_SelectedItem;};

  /** Return true if the item is checked. */
  bool IsItemChecked(int id);

  /** Set the check mode of the checked listbox to be MODE_RADIO or MODE_CHECK. */
  void SetCheckMode(int mode) {m_CheckMode = mode;};

  /** Set the check mode of the checked listbox to be MODE_RADIO. */
	void SetCheckModeToRadio() {m_CheckMode = MODE_RADIO;};

  /** Set the check mode of the checked listbox to be MODE_CHECK. */
	void SetCheckModeToCheck() {m_CheckMode = MODE_CHECK;};

  void SetListener(albaObserver *listener) {m_Listener = listener;};

  /** Return the index of the item into the checked listbox, otherwise -1 if the item is not present. */
	int FindItem(wxString label);

  /** Return the index of the item into the array, otherwise -1 if the item is not present. */
  int FindItemIndex(int id);

  /** Return true if the event raised is coming from a check/uncheck item.*/
  bool IsCheckEvent() {return m_CheckEvent;};

  /** Return the number of inserted items.*/
  int GetNumberOfItems() {return m_CheckListBox->GetCount();};

  /** Set Flag used to distinguish between Check item and Select item event*/
  void SetCheckEvent(bool enable){m_CheckEvent = enable;}

  /** Highlight Item*/
  void HighlightItem(int index,  int rgbText[3], int rgbBack[3]);

protected:
  /** Send an event to the listener to notify that an item has been selected. */
  void OnSelect(wxCommandEvent &event);

  /** Send an event to the listener to notify that an item has been checked. */
  void OnCheck(wxCommandEvent &event);

  /** Resize the checked listbox according to the new parent panel size. */
  void OnSize(wxSizeEvent& event);

  bool              m_CheckEvent; ///< Flag used to distinguish between Check item and Select item event
  albaObserver*      m_Listener;
  wxCheckListBox   *m_CheckListBox;
  bool              m_PreventNotify;
	int               m_CheckMode;
  int               m_Array[albaGUICheckListBox_ArraySize];   // item_position_in_CheckListBox -> id
  int               m_SelectedItem;

  DECLARE_EVENT_TABLE()
};

//----------------------------------------------------------------------------
// costants :
//----------------------------------------------------------------------------
#define ID_CLB 100

//----------------------------------------------------------------------------
// albaGUICheckListBoxWX
//----------------------------------------------------------------------------
BEGIN_EVENT_TABLE(albaGUICheckListBoxWX,albaGUIPanel)
		EVT_CHECKLISTBOX(ID_CLB, albaGUICheckListBoxWX::OnCheck)
		EVT_LISTBOX(ID_CLB, albaGUICheckListBoxWX::OnSelect)
    EVT_SIZE(albaGUICheckListBoxWX::OnSize)
END_EVENT_TABLE()

//----------------------------------------------------------------------------
albaGUICheckListBoxWX::albaGUICheckListBoxWX(wxWindow* parent, wxWindowID id, const wxPoint& pos, const wxSize& size, long style)
:albaGUIPanel(parent,id,pos,size,style) 
//----------------------------------------------------------------------------
{
  m_Listener = NULL;
	m_SelectedItem = -1;
  m_PreventNotify = false;
  m_CheckEvent = false;
	m_CheckMode = MODE_CHECK;
  m_CheckListBox = new wxCheckListBox(this, ID_CLB, wxDefaultPosition, size, 0,NULL,wxNO_BORDER);
}
//----------------------------------------------------------------------------
albaGUICheckListBoxWX::~albaGUICheckListBoxWX( ) 
//----------------------------------------------------------------------------
{
}
//----------------------------------------------------------------------------
void albaGUICheckListBoxWX::Clear()
//----------------------------------------------------------------------------
{
  m_CheckListBox->Clear();
}
//----------------------------------------------------------------------------
void albaGUICheckListBoxWX::AddItem(int id, albaString label)
//----------------------------------------------------------------------------
{
  // SIL: 05-may-06
  // in passing from wx242 -> wx263
  // Number() become GetCount()

  //if( m_CheckListBox->Number() == albaGUICheckListBox_ArraySize ) 
  if( m_CheckListBox->GetCount() == albaGUICheckListBox_ArraySize ) 
  {
    albaLogMessage("albaGUICheckListBoxWX:overflow");
    return;
  }
  
  m_CheckListBox->Append(label.GetCStr());

  //m_Array[m_CheckListBox->Number()-1] = id;
  m_Array[m_CheckListBox->GetCount()-1] = id;
}
//----------------------------------------------------------------------------
void albaGUICheckListBoxWX::AddItem(int id, albaString label, bool check)
//----------------------------------------------------------------------------
{
  // SIL: 05-may-06
  // in passing from wx242 -> wx263
  // Number() become GetCount()

  //if( m_CheckListBox->Number() == albaGUICheckListBox_ArraySize ) 
  if( m_CheckListBox->GetCount() == albaGUICheckListBox_ArraySize ) 
  {
    albaLogMessage("albaGUICheckListBoxWX:overflow");
    return;
  }

  m_CheckListBox->Append(label.GetCStr());
  //m_Array[m_CheckListBox->Number()-1] = id;
  m_Array[m_CheckListBox->GetCount()-1] = id;

  m_PreventNotify = true;
  //m_CheckListBox->Check(m_CheckListBox->Number()-1,check);
  m_CheckListBox->Check(m_CheckListBox->GetCount()-1,check);
  m_PreventNotify = false;
}
//----------------------------------------------------------------------------
void albaGUICheckListBoxWX::RemoveItem(int id)
//----------------------------------------------------------------------------
{
  int index,i,n = m_CheckListBox->GetCount(); // number prior to delete

  index=FindItemIndex(id);
  if( index == -1 ) return;

  m_CheckListBox->Delete(index);

  // keep the array consistent
  for(i=index+1; i<n; i++) 
    m_Array[i-1] = m_Array[i];
}
//----------------------------------------------------------------------------
void albaGUICheckListBoxWX::CheckItem(int id, bool check)
//----------------------------------------------------------------------------
{
  int index=FindItemIndex(id);
  if( index == -1 ) return;

  m_PreventNotify = true;
  m_CheckListBox->Check(index,check);
  m_PreventNotify = false;
}
//----------------------------------------------------------------------------
void albaGUICheckListBoxWX::SetItemLabel(int id, const albaString label)
//----------------------------------------------------------------------------
{
  int index;
  index = FindItemIndex(id);
  if( index == -1 ) return;

  m_PreventNotify = true;
  m_CheckListBox->SetString(index,label.GetCStr());
  m_PreventNotify = false;
}
//----------------------------------------------------------------------------
albaString albaGUICheckListBoxWX::GetItemLabel(int id)
//----------------------------------------------------------------------------
{
	albaString label;

  m_PreventNotify = true;
  int index = FindItemIndex(id);
  label = albaFromWxString(m_CheckListBox->GetString(index));
  m_PreventNotify = false;

	return label;
}
//----------------------------------------------------------------------------
void albaGUICheckListBoxWX::Select(int id)
//----------------------------------------------------------------------------
{
  m_PreventNotify = true;
  m_CheckListBox->Select(id);
  m_SelectedItem = id;
  m_PreventNotify = false;
}
//----------------------------------------------------------------------------
bool albaGUICheckListBoxWX::IsItemChecked(int id)
//----------------------------------------------------------------------------
{
	return m_CheckListBox->IsChecked(id);
}
//----------------------------------------------------------------------------
int albaGUICheckListBoxWX::FindItem(wxString label)
//----------------------------------------------------------------------------
{
	return m_CheckListBox->FindString(label);
}
//----------------------------------------------------------------------------
int albaGUICheckListBoxWX::FindItemIndex(int id)
//----------------------------------------------------------------------------
{

  int i = 0;
  //int n = m_CheckListBox->Number();
  int n = m_CheckListBox->GetCount();
  while(i<n)
  {
    if (m_Array[i] == id) return i;
    i++;
  }

  albaLogMessage("albaGUICheckListBoxWX: ItemNotFound: %d",id);
  return -1;
}
//----------------------------------------------------------------------------
void albaGUICheckListBoxWX::OnCheck(wxCommandEvent &event)
//----------------------------------------------------------------------------
{
  if(m_PreventNotify) return;
  int widget_id = this->GetId();
  int index = event.GetInt();

	m_PreventNotify = true;
	m_CheckListBox->Select(index);
	m_SelectedItem = index;
	
	if(m_CheckMode == MODE_RADIO)
	{
    //for(int i=0; i<m_CheckListBox->Number(); i++)
	  for(int i=0; i<m_CheckListBox->GetCount(); i++)
	    m_CheckListBox->Check(i,false);
		m_CheckListBox->Check(index);
	}

	m_PreventNotify = false;

  int item_id = m_Array[index];
  bool checked = m_CheckListBox->IsChecked(index);

  m_CheckEvent = true;
  albaEventMacro(albaEvent(this, widget_id, checked, item_id ) );
}
//----------------------------------------------------------------------------
void albaGUICheckListBoxWX::OnSize(wxSizeEvent& event)
//----------------------------------------------------------------------------
{
  //wxSize s = event.GetSize();
  //m_CheckListBox->SetSize(s);
}
//----------------------------------------------------------------------------
void albaGUICheckListBoxWX::OnSelect(wxCommandEvent &event)
//----------------------------------------------------------------------------
{
  if(m_PreventNotify) return;
  int widget_id = this->GetId();
  int index = event.GetInt();
  int item_id = m_Array[index];
	m_SelectedItem = item_id;

  m_CheckEvent = false;
  albaEventMacro(albaEvent(this, widget_id, (long)item_id ));
}
//----------------------------------------------------------------------------
void albaGUICheckListBoxWX::HighlightItem(int index, int rgbText[3], int rgbBack[3])
//----------------------------------------------------------------------------
{
   m_CheckListBox->GetItem(index)->SetTextColour(wxColor(rgbText[0], rgbText[1], rgbText[2]));
   m_CheckListBox->GetItem(index)->SetBackgroundColour(wxColor(rgbBack[0], rgbBack[1], rgbBack[2]));
}

//----------------------------------------------------------------------------
albaGUICheckListBox::albaGUICheckListBox(albaGUI *gui, int widgetId, int width, int height)
{
	m_Widget = new albaGUICheckListBoxWX(albaGUIWindow(gui), widgetId, wxDefaultPosition, wxSize(width, height));
	m_Widget->SetListener(gui);
}

//----------------------------------------------------------------------------
wxWindow *albaGUICheckListBox::GetWindow()
{
	return m_Widget;
}
//----------------------------------------------------------------------------
void albaGUICheckListBox::Clear()
{
	m_Widget->Clear();
}
//----------------------------------------------------------------------------
void albaGUICheckListBox::AddItem(int id, albaString label)
{
	m_Widget->AddItem(id, label);
}
//----------------------------------------------------------------------------
void albaGUICheckListBox::AddItem(int id, albaString label, bool checked)
{
	m_Widget->AddItem(id, label, checked);
}
//----------------------------------------------------------------------------
void albaGUICheckListBox::RemoveItem(int id)
{
	m_Widget->RemoveItem(id);
}
//----------------------------------------------------------------------------
void albaGUICheckListBox::CheckItem(int id, bool check)
{
	m_Widget->CheckItem(id, check);
}
//----------------------------------------------------------------------------
void albaGUICheckListBox::SetItemLabel(int id, albaString label)
{
	m_Widget->SetItemLabel(id, label);
}
//----------------------------------------------------------------------------
albaString albaGUICheckListBox::GetItemLabel(int id)
{
	return m_Widget->GetItemLabel(id);
}
//----------------------------------------------------------------------------
void albaGUICheckListBox::Select(int id)
{
	m_Widget->Select(id);
}
//----------------------------------------------------------------------------
int albaGUICheckListBox::GetSelection()
{
	return m_Widget->GetSelection();
}
//----------------------------------------------------------------------------
bool albaGUICheckListBox::IsItemChecked(int id)
{
	return m_Widget->IsItemChecked(id);
}
//----------------------------------------------------------------------------
void albaGUICheckListBox::SetCheckMode(int mode)
{
	m_Widget->SetCheckMode(mode);
}
//----------------------------------------------------------------------------
int albaGUICheckListBox::FindItem(const char *label)
{
	return m_Widget->FindItem(label);
}
//----------------------------------------------------------------------------
int albaGUICheckListBox::FindItemIndex(int id)
{
	return m_Widget->FindItemIndex(id);
}
//----------------------------------------------------------------------------
bool albaGUICheckListBox::IsCheckEvent()
{
	return m_Widget->IsCheckEvent();
}
//----------------------------------------------------------------------------
int albaGUICheckListBox::GetNumberOfItems()
{
	return m_Widget->GetNumberOfItems();
}
//----------------------------------------------------------------------------
void albaGUICheckListBox::HighlightItem(int index, int rgbText[3], int rgbBack[3])
{
	m_Widget->HighlightItem(index, rgbText, rgbBack);
}
//----------------------------------------------------------------------------
void albaGUICheckListBox::Enable(bool enable)
{
	m_Widget->Enable(enable);
}
//----------------------------------------------------------------------------
void albaGUICheckListBox::Update()
{
	m_Widget->Update();
}
