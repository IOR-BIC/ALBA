/*=========================================================================

 Program: ALBA (Agile Library for Biomedical Applications)
 Module: albaGUI
 Authors: Silvano Imboden - Paolo Quadrani
 
 Copyright (c) BIC
 All rights reserved. See Copyright.txt or


 This software is distributed WITHOUT ANY WARRANTY; without even
 the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR
 PURPOSE.  See the above copyright notice for more information.

=========================================================================*/


#include "albaDefines.h" 
#include "albaIncludeWX.h"
#include "albaGUIWXDecl.h"
#include "albaGUIDecl.h"
//----------------------------------------------------------------------------
// NOTE: Every CPP file in the ALBA must include "albaDefines.h" as first.
// This force to include Window,wxWidgets and VTK exactly in this order.
// Failing in doing this will result in a run-time error saying:
// "Failure#0: The value of ESP was not properly saved across a function call"
//----------------------------------------------------------------------------

#include <wx/statline.h>

#include "albaGUIFloatSlider.h"
#include "albaGUICheckListBox.h"
#include "albaGUICrossIncremental.h"

#include "albaGUIValidator.h"
#include "albaColor.h"
#include "albaGUI.h"
#include "albaGUIImage.h"
#include "wx/statbmp.h"
#include "albaGUIListBox.h"
#include "albaGUITable.h"
#include "albaGUIComboBox.h"
#include "albaGUISlider.h"
#include "albaGUIButton.h"
#include "albaGUIPicButton.h"
#include "albaGUIRollOut.h"
#include "albaGUIScrolledPanel.h"


#ifdef ALBA_USE_VTK //:::::::::::::::::::::::::::::::::
#include "albaGUILutSwatch.h"
#endif             //:::::::::::::::::::::::::::::::::

#include "albaString.h"
#include <wx/image.h>

// ugly hack to make FindWindow Work
// if you remove this line you will have a Compile-Error "FindWindowA is not defined for wxWindow"
// .... waiting a better workaround. SIL 30/11/05 
#if WIN32  
  #include <wx/msw/winundef.h> 
#endif
#include "wx/sizer.h"
#include "albaPics.h"
// end of hack

//----------------------------------------------------------------------------
// constant
//----------------------------------------------------------------------------
/*
     the GUI area is divided in 4 main columns as follow,
		(all widget except Slider and VectorN use this convention)

		 +------------------------------------------------+ 
		 | +----------------+--+------+-+------+-+------+ |
     | |                |  |      | |      | |      | |  rows height is BH (for buttons) or LH (for labels and everything else)
		 | +----------------+--+------+-+------+-+------+ |
		 | +----------------+--+------+-+------+-+------+ |    
     | |                |  |      | |      | |      | |
		 | +----------------+--+------+-+------+-+------+ |
		 | +----------------+--+------+-+------+-+------+ |  rows are separated by a margin M all around
     | |                |  |      | |      | |      | |
		 | +----------------+--+------+-+------+-+------+ | 

		                       <------> <------> <------>    EW: entry width
        <--------------->                                LW: label width
				                <-->                             LM: label margin
                                   <->      <->          HM: horizontal margin
     <->                                            <->   M: margin alla around a row
	      <------------------------------------------->    FW: full width
                           <------------------------>    DW: data width

*/
const int  M	= 1;											// margin all around a row  
const int LM	= 5;											// label margin             
const int HM	= 2*M;										// horizontal margin        (2)

const int LH	= 18;											// label/entry height       
const int BH	= 20;											// button height            

//const int LW	= 60;											// label width
//const int EW	= 60;											// entry width  - (was 48)  

#ifdef WIN32
const int LW	= 55;	// label width Windows
#else
const int LW	= 100;	// label width Linux
#endif
const int EW	= 45;											// entry width  - (was 48)  
const int FW	= LW+LM+EW+HM+EW+HM+EW;		// full width               (304)
const int DW	= EW+HM+EW+HM+EW;					// Data Width - Full Width without the Label (184)

static wxPoint dp = wxDefaultPosition; 

//----------------------------------------------------------------------------
// Notify a slider moved by code as if the user had moved it: its validator updates the variable and the text, and sends the event
static void albaGUISliderMoved(wxControl *slider)
{
	wxScrollEvent event(wxEVT_SCROLL_CHANGED, slider->GetId());
	event.SetEventObject(slider);
	slider->GetEventHandler()->ProcessEvent(event);
}

//----------------------------------------------------------------------------
// Step of a slider: 1 for the int sliders, the current step for the float ones (it changes with SetNumberOfSteps)
static double albaGUISliderStep(wxSlider *slider) { return 1; }
static double albaGUISliderStep(albaGUIFloatSlider *slider) { return slider->GetStep(); }

// wx window of a slider
static wxWindow *albaGUISliderWindow(wxSlider *slider) { return slider; }
static wxWindow *albaGUISliderWindow(albaGUIFloatSlider *slider) { return albaGUIWindow(slider); }

//----------------------------------------------------------------------------
// Add a slider to the line of its widget, between a "<" and a ">" button that move it by one step if stepButtons is true
template <class SLIDER> static void albaGUIAddSlider(albaGUI *gui, int id, wxSizer *sizer, SLIDER *slider, int proportion, bool stepButtons)
{
	if (!stepButtons)
	{
		sizer->Add(albaGUISliderWindow(slider), proportion);
		return;
	}

	const char *labels[2] = { "<", ">" };
	double directions[2] = { -1, 1 };
	wxButton *buttons[2];
	for (int i = 0; i < 2; i++)
	{
		buttons[i] = new wxButton(albaGUIWindow(gui), gui->GetWidgetId(id), labels[i], dp, wxDefaultSize, wxBU_EXACTFIT);
		buttons[i]->SetFont(albaGUIFont(gui));
		double direction = directions[i];
		buttons[i]->Bind(wxEVT_BUTTON, [slider, direction](wxCommandEvent &)
		{
			double value = slider->GetValue() + direction * albaGUISliderStep(slider);
			if (value < slider->GetMin())
				value = slider->GetMin();
			if (value > slider->GetMax())
				value = slider->GetMax();
			slider->SetValue(value);
			albaGUISliderMoved((wxControl *)albaGUISliderWindow(slider));
		});
	}

	sizer->Add(buttons[0], 0, wxRIGHT, HM);
	sizer->Add(albaGUISliderWindow(slider), proportion);
	sizer->Add(buttons[1], 0, wxLEFT, HM);
}

// int ALBAWidgetId = MINID;

//----------------------------------------------------------------------------
// albaGUI
//----------------------------------------------------------------------------
//----------------------------------------------------------------------------
// albaGUIWX: the wx panel of an albaGUI, that holds its widgets
//----------------------------------------------------------------------------
class albaGUIWX : public albaGUIPanel
{
public:
	albaGUIWX(albaGUI *gui) : albaGUIPanel(), m_Gui(NULL)
	{
		// the gui waits hidden on the frame until it is placed: created hidden, not to appear on it
		Hide();
		Create(albaGetFrame(), -1, dp, wxDefaultSize, wxNO_BORDER | wxCLIP_CHILDREN | wxTAB_TRAVERSAL);
		// set only now: hiding the panel above must not fit the guis containing it, the gui does not know its panel yet
		m_Gui = gui;
	}

	/** Destroyed with its parent window: delete the gui too */
	~albaGUIWX()
	{
		if (m_Gui)
		{
			m_Gui->m_Widget = NULL;
			delete m_Gui;
		}
	}

	/** Show or hide the panel, then fit the guis containing it */
	virtual bool Show(bool show = true) override
	{
		bool changed = albaGUIPanel::Show(show);
		if (changed && m_Gui && !IsBeingDeleted())
			m_Gui->FitParents();
		return changed;
	}

	void OnListBox(wxCommandEvent &event)
	{
		wxListBox *lb = (wxListBox *)event.GetEventObject();
		((albaGUIValidator *)lb->GetValidator())->TransferFromWindow();
		m_Gui->OnEvent(&albaEvent(m_Gui, event.GetId(), (long)event.GetInt()));
	}

	void OnListCtrl(wxCommandEvent &event)
	{
		wxListCtrl *lb = (wxListCtrl *)event.GetEventObject();
		((albaGUIValidator *)lb->GetValidator())->TransferFromWindow();
		long index = ((wxListEvent *)&event)->GetIndex();
		m_Gui->OnEvent(&albaEvent(m_Gui, event.GetId(), index));
	}

	void OnCheckListBox(wxCommandEvent &event)
	{
		m_Gui->OnEvent(&albaEvent(m_Gui, event.GetId(), (long)event.GetInt()));
	}

	void OnRadioButton(wxCommandEvent &event)
	{
		m_Gui->OnEvent(&albaEvent(m_Gui, event.GetId()));
	}

	albaGUI *m_Gui;

	DECLARE_EVENT_TABLE()
};

BEGIN_EVENT_TABLE(albaGUIWX, albaGUIPanel)
	EVT_COMMAND_RANGE(MINID, MAXID, wxEVT_COMMAND_LISTBOX_SELECTED, albaGUIWX::OnListBox)
	EVT_COMMAND_RANGE(MINID, MAXID, wxEVT_COMMAND_LIST_ITEM_SELECTED, albaGUIWX::OnListCtrl)
	EVT_COMMAND_RANGE(MINID, MAXID, wxEVT_COMMAND_CHECKLISTBOX_TOGGLED, albaGUIWX::OnCheckListBox)
	EVT_COMMAND_RANGE(MINID, MAXID, wxEVT_COMMAND_RADIOBUTTON_SELECTED, albaGUIWX::OnRadioButton)
END_EVENT_TABLE()

//----------------------------------------------------------------------------
wxWindow *albaGUIWindow(albaGUI *gui) { return gui ? gui->m_Widget : NULL; }
void albaGUIAddWindow(albaGUI *gui, wxWindow *window, int proportion, int flag, int border) { gui->AddWindow(window, proportion, flag, border); }
void albaGUIAddSizer(albaGUI *gui, wxSizer *sizer, int proportion, int flag, int border) { gui->AddSizer(sizer, proportion, flag, border); }
bool albaGUIRemoveWindow(albaGUI *gui, wxWindow *window) { return gui->RemoveWindow(window); }
void albaGUIReparent(albaGUI *gui, wxWindow *parent) { gui->Reparent(parent); }
wxFont &albaGUIFont(albaGUI *gui) { return *gui->m_Font; }
wxFont &albaGUIBoldFont(albaGUI *gui) { return *gui->m_BoldFont; }

//----------------------------------------------------------------------------
albaGUI *albaGUIFromWindow(wxWindow *window)
{
	albaGUIWX *panel = dynamic_cast<albaGUIWX *>(window);
	return panel ? panel->m_Gui : NULL;
}

//----------------------------------------------------------------------------
// albaGUI
//----------------------------------------------------------------------------
albaGUI::albaGUI(albaObserver *listener)
{
	m_Widget = new albaGUIWX(this);

	m_Listener = listener;

	m_UseBackgroundColor = false;
	m_BackgroundColor = albaColor(251, 251, 253);

	m_EntryStyle = wxBORDER_SIMPLE;

	m_Sizer = new wxBoxSizer(wxVERTICAL);
	m_RowSizer = NULL;
	m_Widget->SetAutoLayout(true);
	m_Widget->SetSizer(m_Sizer);
	m_Sizer->Fit(m_Widget);
	m_Sizer->SetSizeHints(m_Widget);

	m_BoldFont = new wxFont(wxSystemSettings::GetFont(wxSYS_DEFAULT_GUI_FONT));
	m_Font = new wxFont(wxSystemSettings::GetFont(wxSYS_DEFAULT_GUI_FONT));
#if WIN32   
	m_BoldFont->SetPointSize(9);
#endif
	m_BoldFont->SetWeight(wxBOLD);

	m_WidgetTableID.clear();
}
//----------------------------------------------------------------------------
albaGUI::~albaGUI()
{
	// deleted by the code that created it: destroy the panel with its widgets
	if (m_Widget)
	{
		m_Widget->m_Gui = NULL;
		m_Widget->Destroy();
	}

	for (int i = 0; i < m_ListBoxes.size(); i++)
		delete m_ListBoxes[i];
	for (int i = 0; i < m_ComboBoxes.size(); i++)
		delete m_ComboBoxes[i];
	for (int i = 0; i < m_CheckListBoxes.size(); i++)
		delete m_CheckListBoxes[i];
	for (int i = 0; i < m_Sliders.size(); i++)
		delete m_Sliders[i];
	for (int i = 0; i < m_Tables.size(); i++)
		delete m_Tables[i];
	for (int i = 0; i < m_Images.size(); i++)
		delete m_Images[i];
	delete m_Font;
	delete m_BoldFont;
}
//----------------------------------------------------------------------------
wxFont &albaGUI::GetGuiFont()
{
	return *m_Font;
}
//----------------------------------------------------------------------------
wxFont &albaGUI::GetBoldFont()
{
	return *m_BoldFont;
}
//----------------------------------------------------------------------------
wxSizer *albaGUI::LineSizer()
{
	return m_GroupSizers.empty() ? (wxSizer *)m_Sizer : m_GroupSizers.back();
}
//----------------------------------------------------------------------------
wxSizer *albaGUI::CurrentSizer()
{
	return m_RowSizer ? (wxSizer *)m_RowSizer : LineSizer();
}
//----------------------------------------------------------------------------
void albaGUI::FitGui()
{
	// the standard width, or more if the contents need it (e.g. an image beside a group)
	wxSize minSize = m_Sizer->GetMinSize();
	int width = MAX(FW + M + M, minSize.GetWidth());
	m_Widget->SetMinSize(wxSize(width, minSize.GetHeight()));
	m_Widget->SetSize(wxSize(width, minSize.GetHeight()));
}
//----------------------------------------------------------------------------
void albaGUI::FitGuiAndParents()
{
	FitGui();
	FitParents();
}
//----------------------------------------------------------------------------
void albaGUI::FitParents()
{
	// the guis containing this one take its new size, up to the scrolled panel that updates its scrollbar
	for (wxWindow *parent = m_Widget->GetParent(); parent && !parent->IsTopLevel() && !parent->IsBeingDeleted(); parent = parent->GetParent())
	{
		if (albaGUI *gui = albaGUIFromWindow(parent))
			gui->FitGui();
		else if (albaGUIScrolledPanel *panel = dynamic_cast<albaGUIScrolledPanel *>(parent))
		{
			panel->FitInside();
			break;
		}
	}
}
//----------------------------------------------------------------------------
bool albaGUI::Show(bool show)
{
	return m_Widget->Show(show);
}
//----------------------------------------------------------------------------
bool albaGUI::IsShown()
{
	return m_Widget->IsShown();
}
//----------------------------------------------------------------------------
void albaGUI::SetFocus()
{
	m_Widget->SetFocusIgnoringChildren();
}
//----------------------------------------------------------------------------
void albaGUI::AddWindow(wxWindow *window, int proportion, int flag, int border)
{
	window->Reparent(m_Widget);
	window->Show(true);
	CurrentSizer()->Add(window, proportion, flag, border);
}
//----------------------------------------------------------------------------
void albaGUI::AddSizer(wxSizer *sizer, int proportion, int flag, int border)
{
	CurrentSizer()->Add(sizer, proportion, flag, border);
}
//----------------------------------------------------------------------------
bool albaGUI::RemoveWindow(wxWindow *window)
{
	window->Show(false);
	window->Reparent(albaGetFrame());
	bool detached = m_Sizer->Detach(window);
	FitGuiAndParents();
	return detached;
}
//----------------------------------------------------------------------------
bool albaGUI::Remove(albaGUI *gui)
{
	return RemoveWindow(gui->m_Widget);
}
//----------------------------------------------------------------------------
void albaGUI::Add(albaGUILutSlider *slider, int proportion)
{
	AddWindow(albaGUIWindow(slider), proportion, wxEXPAND, 0);
}
//----------------------------------------------------------------------------
bool albaGUI::Remove(albaGUILutSlider *slider)
{
	return RemoveWindow(albaGUIWindow(slider));
}
//----------------------------------------------------------------------------
int albaGUI::GetMetrics(int id)
{
	switch (id)
	{
	case GUI_ROW_MARGIN:
		return M;
		break;
	case GUI_LABEL_MARGIN:
		return LM;
		break;
	case GUI_WIDGET_MARGIN:
		return HM;
		break;
	case GUI_LABEL_HEIGHT:
		return LH;
		break;
	case GUI_BUTTON_HEIGHT:
		return BH;
		break;
	case GUI_LABEL_WIDTH:
		return LW;
		break;
	case GUI_WIDGET_WIDTH:
		return EW;
		break;
	case GUI_FULL_WIDTH:
		return FW;
		break;
	case GUI_DATA_WIDTH:
		return DW;
		break;
	case GUI_HOLDER_WIDTH:
		return FW + 18;
		break; // 18 is the scrollbar width
	default:
		return 0;
	}
}

/**  \par implementation details:
called by the widgets (via a albaGUIValidator), forward the events to the eventListener
\todo
make it protected, and make albaGUIValidator friend
*/
//----------------------------------------------------------------------------
void albaGUI::OnEvent(albaEventBase *alba_event)
{
	if (albaEvent *e = albaEvent::SafeDownCast(alba_event))
	{
		int id = e->GetId();
		if (id >= MINID && id < MAXID)
			id = GetModuleId(id);
		e->SetSender(this);
		e->SetId(id);
		albaEventMacro(*e);
	}
}
//----------------------------------------------------------------------------
void albaGUI::AddGui(albaGUI *gui, int proportion)
{
	gui->Reparent(m_Widget);
	gui->FitGui();
	gui->Show(true);

	AddWindow(gui->m_Widget, proportion, wxEXPAND, 0);
	FitGuiAndParents();
}//----------------------------------------------------------------------------
void albaGUI::Update()
{
  m_Widget->TransferDataToWindow();
}
//----------------------------------------------------------------------------
bool albaGUI::IsOkEnabled()
{
	wxWindow *win = m_Widget->FindWindow(ID_GUI_OK);
	return win && win->IsEnabled();
}
//----------------------------------------------------------------------------
int albaGUI::GetBestHeight()
{
  return m_Widget->GetBestSize().GetHeight();
}
//----------------------------------------------------------------------------
void albaGUI::PlaceAt(int x, int y, int width, int height)
{
  m_Widget->SetMinSize(wxSize(width, height));
  m_Widget->SetSize(x, y, width, height);
}
//----------------------------------------------------------------------------
void albaGUI::Enable(bool enable)
{
	m_Widget->Enable(enable);
}
//----------------------------------------------------------------------------
void albaGUI::Enable(int mod_id, bool enable)
{
	if (mod_id == ID_GUI_OK || mod_id == ID_GUI_CANCEL)
	{
		wxWindow* win = m_Widget->FindWindow(mod_id);
		if (win)
			win->Enable(enable);
	}
	else
	{
		for (int i = MINID; i <= (*GetALBAWidgetId()); i++)
		{
			if (m_WidgetTableID[i - MINID] == mod_id)
			{
				wxWindow* win = m_Widget->FindWindow(i);
				if (win)
					win->Enable(enable);
			}
		}
	}
}
//----------------------------------------------------------------------------
void albaGUI::SetToolTip(int mod_id, albaString tooltip)
{
	for (int i = MINID; i <= (*GetALBAWidgetId()); i++)
	{
		if (m_WidgetTableID[i - MINID] == mod_id)
		{
			wxWindow* win = m_Widget->FindWindow(i);
			if (win)
				win->SetToolTip(tooltip.GetCStr());
		}
	}
}

// WIDGETS

// warning!: related to the label of all widgets
// if the string is longer of the available space for the label and it contain some spaces
// the text following the space is not shown
// max length for long label:  "12345678901234567890123456789012345" 
// max length for short label: "1234567890"

//----------------------------------------------------------------------------
void albaGUI::BeginRow()
{
	if (m_RowSizer == NULL)
		m_RowSizer = new wxBoxSizer(wxHORIZONTAL);
}
//----------------------------------------------------------------------------
void albaGUI::EndRow()
{
	if (m_RowSizer == NULL)
		return;
	wxBoxSizer *row = m_RowSizer;
	m_RowSizer = NULL;
	LineSizer()->Add(row, 0, wxEXPAND);
}
//----------------------------------------------------------------------------
void albaGUI::FlexibleSpace()
{
	CurrentSizer()->AddStretchSpacer(1);
}
//----------------------------------------------------------------------------
void albaGUI::FixedSpace(int size)
{
	CurrentSizer()->AddSpacer(size);
}
//----------------------------------------------------------------------------
void albaGUI::ReserveLastLineEnd(int width)
{
	if (m_Sizer->GetItemCount() == 0)
		return;
	wxBoxSizer *lastLine = dynamic_cast<wxBoxSizer *>(m_Sizer->GetItem(m_Sizer->GetItemCount() - 1)->GetSizer());
	if (lastLine && lastLine->GetOrientation() == wxHORIZONTAL)
		lastLine->AddSpacer(width);
}
//----------------------------------------------------------------------------
void albaGUI::SetBackgroundColor(const albaColor &color)
{
	m_BackgroundColor = color;
	m_UseBackgroundColor = true;
}
//----------------------------------------------------------------------------
void albaGUI::ResetBackgroundColor()
{
	m_UseBackgroundColor = false;
}
//----------------------------------------------------------------------------
// When no control of a line says that it grows, its controls share the width: labels keep theirs, and buttons too unless the line has only buttons
static void albaGUIShareWidth(wxSizer *line)
{
	std::vector<wxSizerItem *> controls, buttons;
	for (wxSizerItem *item : line->GetChildren())
	{
		if (item->GetProportion() > 0)
			return;
		if (!item->IsWindow() || wxDynamicCast(item->GetWindow(), wxStaticText))
			continue;
		if (wxDynamicCast(item->GetWindow(), wxButton))
			buttons.push_back(item);
		else
			controls.push_back(item);
	}
	for (wxSizerItem *item : controls.empty() ? buttons : controls)
		item->SetProportion(1);
}

//----------------------------------------------------------------------------
void albaGUI::BeginGroup(albaString title, int id)
{
	wxStaticBox *box = new wxStaticBox(m_Widget, id == -1 ? -1 : GetWidgetId(id), title.GetCStr());
	m_GroupRowSizers.push_back(m_RowSizer);
	m_GroupSizers.push_back(new wxStaticBoxSizer(box, wxVERTICAL));
	m_RowSizer = NULL;
}

//----------------------------------------------------------------------------
void albaGUI::EndGroup()
{
	if (m_GroupSizers.empty())
		return;
	EndRow();
	wxSizer *group = m_GroupSizers.back();
	m_GroupSizers.pop_back();
	m_RowSizer = m_GroupRowSizers.back();
	m_GroupRowSizers.pop_back();
	CurrentSizer()->Add(group, 0, m_RowSizer ? wxALL : wxALL | wxEXPAND, M);
}

//----------------------------------------------------------------------------
void albaGUI::SetGroupTitle(int id, albaString title)
{
	wxWindow *box = m_Widget->FindWindow(GetWidgetId(id));
	if (box)
		box->SetLabel(title.GetCStr());
}

//----------------------------------------------------------------------------
albaGUIImage *albaGUI::Image(albaString fileName, bool mirror)
{
	wxStaticBitmap *bitmap = new wxStaticBitmap(m_Widget, -1, wxNullBitmap);
	albaGUIImage *image = new albaGUIImage(this, bitmap);
	m_Images.push_back(image);
	image->SetImage(fileName, mirror);
	CurrentSizer()->Add(bitmap, 0, wxALL | wxALIGN_CENTER, M);
	return image;
}

//----------------------------------------------------------------------------
void albaGUI::AddLine(wxSizer *line, GUI_WIDTH_MODE widthMode)
{
	AddLine(line, widthMode, wxALL);
}
//----------------------------------------------------------------------------
void albaGUI::AddLine(wxWindow *window, GUI_WIDTH_MODE widthMode)
{
	AddLine(window, widthMode, wxALL);
}
//----------------------------------------------------------------------------
void albaGUI::AddLine(wxSizer *line, GUI_WIDTH_MODE widthMode, int flag, int border)
{
	if (border < 0)
		border = M;
	if (widthMode == GUI_EXPAND_WIDTH)
		albaGUIShareWidth(line);
	if (m_RowSizer)
		m_RowSizer->Add(line, widthMode == GUI_EXPAND_WIDTH ? 1 : 0, wxALL | wxALIGN_CENTER_VERTICAL, M);
	else
		LineSizer()->Add(line, 0, widthMode == GUI_EXPAND_WIDTH ? flag | wxEXPAND : flag, border);
}

//----------------------------------------------------------------------------
void albaGUI::AddLine(wxWindow *window, GUI_WIDTH_MODE widthMode, int flag, int border)
{
	wxBoxSizer *line = new wxBoxSizer(wxHORIZONTAL);
	line->Add(window, 0);
	AddLine(line, widthMode, flag, border);
}
//----------------------------------------------------------------------------
void albaGUI::Divider(bool showLine)
{
	if (showLine) 
	{
		wxStaticLine *div = new wxStaticLine(m_Widget, -1, dp, wxSize(FW, 1));
		AddWindow(div, 0, wxALL, 2 * M);
	}
	else //simple empty space
	{
		wxStaticText *div = new wxStaticText(m_Widget, -1, "", dp, wxSize(FW, 2), 0);
		AddWindow(div, 0, wxALL, M);
	}
	
}

//----------------------------------------------------------------------------
/** in the multiline case - explicit newline must be inserted in the string - also append a newline at the end */
void albaGUI::Label(albaString label, bool bold, bool multiline)
{
	int h = (multiline) ? -1 : LH;
	wxStaticText* lab = new wxStaticText(m_Widget, -1, label.GetCStr(), dp, wxSize(-1, h), wxALIGN_LEFT);
	
	if (m_UseBackgroundColor) lab->SetBackgroundColour(albaToWxColour(m_BackgroundColor));
	
	if (bold)
		lab->SetFont(*m_BoldFont);
	else
		lab->SetFont(*m_Font);
	
	AddWindow(lab, 0, wxEXPAND | wxALL, M);
}
//----------------------------------------------------------------------------
void albaGUI::Label(albaString label, const albaColor &textColor, bool bold)
{
	wxStaticText *lab = new wxStaticText(m_Widget, -1, label.GetCStr(), dp, wxSize(-1, LH), wxALIGN_LEFT);
	lab->SetForegroundColour(albaToWxColour(textColor));

	if (m_UseBackgroundColor) lab->SetBackgroundColour(albaToWxColour(m_BackgroundColor));

	lab->SetFont(bold ? *m_BoldFont : *m_Font);

	AddWindow(lab, 0, wxEXPAND | wxALL, M);
}
//----------------------------------------------------------------------------
void albaGUI::Label(albaString *var, bool bold, bool multiline)
{
	int h = (multiline) ? -1 : LH;
	wxStaticText* lab = new wxStaticText(m_Widget, -1, var->GetCStr(), dp, wxSize(-1, h), wxALIGN_LEFT);
	
	if (m_UseBackgroundColor) lab->SetBackgroundColour(albaToWxColour(m_BackgroundColor));
	
	if (bold)
		lab->SetFont(*m_BoldFont);
	else
		lab->SetFont(*m_Font);

	lab->SetValidator(albaGUIValidator(this, -1, lab, var));
	
	// in a row the label takes the free space, since its text changes
	if (m_RowSizer)
		AddLine(lab, GUI_EXPAND_WIDTH);
	else
		AddWindow(lab, 0, wxEXPAND | wxALL, M);
}
//----------------------------------------------------------------------------
void albaGUI::Label(albaString label1, albaString label2, bool bold_label, bool bold_var, double customSizer, GUI_WIDTH_MODE widthMode)
{
	int fw = FW;
	int lw = LW;
	int dw = -1;
	long labStyle = wxALIGN_RIGHT | wxST_NO_AUTORESIZE;

	if (customSizer <1.0 && customSizer > 0.0)
	{
		lw = (fw * customSizer) - (2 * LM);
		dw = (fw - lw) - LM;
		fw *= customSizer;
		labStyle = wxALIGN_LEFT | wxST_NO_AUTORESIZE;
	}

	wxStaticText* lab1 = new wxStaticText(m_Widget, -1, label1.GetCStr(), dp, wxSize(LabelWidth(lw), LH), labStyle);
	wxStaticText* lab2 = new wxStaticText(m_Widget, -1, label2.GetCStr(), dp, wxSize(dw, LH), wxALIGN_LEFT);
	
	if (bold_label)
		lab1->SetFont(*m_BoldFont);
	else
		lab1->SetFont(*m_Font);
	
	if (bold_var)
		lab2->SetFont(*m_BoldFont);
	else
		lab2->SetFont(*m_Font);

	if (m_UseBackgroundColor) 
	{
		lab1->SetBackgroundColour(albaToWxColour(m_BackgroundColor));
		lab2->SetBackgroundColour(albaToWxColour(m_BackgroundColor));
	}

	wxBoxSizer *sizer = new wxBoxSizer(wxHORIZONTAL);
	sizer->Add(lab1, 0, wxRIGHT, LM);
	sizer->Add(lab2, widthMode == GUI_EXPAND_WIDTH ? 1 : 0, wxEXPAND);
	
	AddLine(sizer, widthMode);
}
//----------------------------------------------------------------------------
void albaGUI::Label(albaString label1, albaString *var, bool bold_label, bool bold_var, bool multiline, double customSizer, GUI_WIDTH_MODE widthMode)
{
	Label(-1, label1.GetCStr(), var, bold_label, bold_var, multiline, customSizer, widthMode);
}

//----------------------------------------------------------------------------
void albaGUI::Label(int id, const char *label1, albaString *var, bool bold_label, bool bold_var, bool multiline, double customSizer, GUI_WIDTH_MODE widthMode)
{
	int h = (multiline) ? -1 : LH;

	int fw = FW;
	int lw = LW;
	int dw = -1;
	long labStyle = wxALIGN_RIGHT | wxST_NO_AUTORESIZE;

	if (customSizer <1.0 && customSizer > 0.0)
	{
		lw = (fw * customSizer) - (2 * LM);
		dw = (fw - lw) - LM;
		fw *= customSizer;
		labStyle = wxALIGN_LEFT | wxST_NO_AUTORESIZE;
	}

	// each label gets its own widget id, since Enable() finds one window for each id
	wxStaticText* lab1 = new wxStaticText(m_Widget, (id == -1) ? -1 : GetWidgetId(id), label1, dp, wxSize(LabelWidth(lw), h), labStyle);
	int w_id = (id == -1) ? -1 : GetWidgetId(id);
	wxStaticText* lab2 = new wxStaticText(m_Widget, w_id, var->GetCStr(), dp, wxSize(dw, h), wxALIGN_LEFT);

	if (m_UseBackgroundColor)
	{
		lab1->SetBackgroundColour(albaToWxColour(m_BackgroundColor));
		lab2->SetBackgroundColour(albaToWxColour(m_BackgroundColor));
	}

	if (bold_label)
		lab1->SetFont(*m_BoldFont);
	else
		lab1->SetFont(*m_Font);

	if (bold_var)
		lab2->SetFont(*m_BoldFont);
	else
		lab2->SetFont(*m_Font);

	lab2->SetValidator(albaGUIValidator(this, w_id, lab2, var));

	wxBoxSizer *sizer = new wxBoxSizer(wxHORIZONTAL);
	sizer->Add(lab1, 0, wxRIGHT, LM);
	sizer->Add(lab2, widthMode == GUI_EXPAND_WIDTH ? 1 : 0, wxEXPAND);

	AddLine(sizer, widthMode);
}

//----------------------------------------------------------------------------
void albaGUI::HintBox(int id, albaString labelText, albaString titleText, int mode, bool showIcon, GUI_WIDTH_MODE widthMode)
{
	wxString label = labelText.GetCStr();
	wxString title = titleText.GetCStr();
	wxStaticBoxSizer *boxSizer = new wxStaticBoxSizer(wxHORIZONTAL, m_Widget, title);

	if (showIcon)
	{
		wxString iconName = "HINT_IMAGE_ICON";
		if (mode == 1) iconName = "INFO_IMAGE_ICON";
		if (mode == 2) iconName = "WARN_IMAGE_ICON";

		int w_id = GetWidgetId(id);
		wxBitmap bitmap = albaGetBitmap(iconName.ToAscii());
		wxBitmapButton *bmpButton = new wxBitmapButton(m_Widget, w_id, bitmap, wxPoint(0, 0), wxSize(19, 20));
		bmpButton->SetValidator(albaGUIValidator(this, w_id, bmpButton));

		boxSizer->GetStaticBox()->SetBackgroundColour(wxColor(255, 255, 224));
		boxSizer->Add(bmpButton);
		boxSizer->Add(new wxStaticText(m_Widget, NULL, " ")); // Separator
	}

	boxSizer->Add(new wxStaticText(m_Widget, NULL, label), widthMode == GUI_EXPAND_WIDTH ? 1 : 0);

	AddLine(boxSizer, widthMode);
}

//----------------------------------------------------------------------------
void albaGUI::Button(int id, albaString button_text, albaString label, albaString tooltip, GUI_WIDTH_MODE widthMode)
{
	if (label.IsEmpty())
	{
		int w_id = GetWidgetId(id);
		albaGUIButton *butt = new albaGUIButton(m_Widget, w_id, button_text.GetCStr(), dp, wxSize(DataWidth(FW, -1), BH), m_RowSizer ? wxBU_EXACTFIT : 0);
		// in a row a button fits its text, but it is never narrower than a standard button
		if (m_RowSizer && widthMode == GUI_FIXED_WIDTH)
			butt->SetMinSize(wxSize(wxMax(butt->GetBestSize().GetWidth(), wxButton::GetDefaultSize().GetWidth()), -1));
		butt->SetValidator(albaGUIValidator(this, w_id, butt));
		butt->SetFont(*m_Font);
		if (!tooltip.IsEmpty())
			butt->SetToolTip(tooltip.GetCStr());

		AddLine(butt, widthMode);
	}
	else
	{
		wxStaticText *lab = new wxStaticText(m_Widget, GetWidgetId(id), label.GetCStr(), dp, wxSize(LabelWidth(LW), LH), wxALIGN_RIGHT | wxST_NO_AUTORESIZE);
		if (m_UseBackgroundColor)
			lab->SetBackgroundColour(albaToWxColour(m_BackgroundColor));
		lab->SetFont(*m_Font);
		int w_id = GetWidgetId(id);

		albaGUIButton *butt = new albaGUIButton(m_Widget, w_id, button_text.GetCStr(), dp, wxSize(DataWidth(DW, -1), BH));
		butt->SetValidator(albaGUIValidator(this, w_id, butt));
		butt->SetFont(*m_Font);
		if (!tooltip.IsEmpty())
			butt->SetToolTip(tooltip.GetCStr());

		wxBoxSizer *sizer = new wxBoxSizer(wxHORIZONTAL);
		sizer->Add(lab, 0, wxALIGN_CENTRE | wxRIGHT, LM);
		sizer->Add(butt, 0);
		AddLine(sizer, widthMode);
	}
}
//----------------------------------------------------------------------------
void albaGUI::Button(int id, albaString *label, albaString button_text, albaString tooltip, GUI_WIDTH_MODE widthMode)
{
	int w_id = GetWidgetId(id);
	wxStaticText *lab = new wxStaticText(m_Widget, w_id, label->GetCStr(), dp, wxSize(LabelWidth(LW), LH), wxALIGN_RIGHT | wxST_NO_AUTORESIZE);
	lab->SetValidator(albaGUIValidator(this, w_id, lab, label));
	lab->SetFont(*m_Font);
	if (m_UseBackgroundColor)
		lab->SetBackgroundColour(albaToWxColour(m_BackgroundColor));

	w_id = GetWidgetId(id);
	albaGUIButton    *butt = new albaGUIButton(m_Widget, w_id, button_text.GetCStr(), dp, wxSize(DW, BH));
	butt->SetValidator(albaGUIValidator(this, w_id, butt));
	butt->SetFont(*m_Font);
	if (!tooltip.IsEmpty())
		butt->SetToolTip(tooltip.GetCStr());

	wxBoxSizer *sizer = new wxBoxSizer(wxHORIZONTAL);
	sizer->Add(lab, 0, wxALIGN_CENTRE | wxRIGHT, LM);
	sizer->Add(butt, 0);
	AddLine(sizer, widthMode);
}

//----------------------------------------------------------------------------
albaGUICrossIncremental *albaGUI::CrossIncremental(int id, const char* label, double *stepVariable, double *topBottomVariable, double *leftRightVariable, int modality, albaString tooltipText /* ="" */, bool boldLabel /* = true */, bool comboStep /* = false */, int digits /* = -1 */, albaString *buttonUpDown_text /* = NULL */, albaString *buttonLeftRight_text /* = NULL */)
{
	wxString tooltip = tooltipText.GetCStr();
	int width = (label == "") ? FW : DW;

	albaGUICrossIncremental *cI = new albaGUICrossIncremental(m_Widget, GetWidgetId(id), label, stepVariable, topBottomVariable, leftRightVariable, boldLabel, modality, dp, wxDefaultSize, MINFLOAT, MAXFLOAT, digits, wxTAB_TRAVERSAL | wxCLIP_CHILDREN, comboStep, buttonUpDown_text, buttonLeftRight_text);
	cI->SetListener(this);

	AddWindow(cI, 0, wxALL, M);

	return cI;
}

// integer vector form 1
//----------------------------------------------------------------------------
void albaGUI::Vector(int id, albaString labelText, int var[3], int min, int max, albaString tooltipText, albaColor *bgColor, GUI_WIDTH_MODE widthMode)
{
	wxString label = labelText.GetCStr();
	wxString tooltip = tooltipText.GetCStr();
	wxColour bgColour;
	wxColour *bg_colour = bgColor ? &(bgColour = albaToWxColour(*bgColor)) : NULL;
	int w_id;
	wxStaticText *lab = new wxStaticText(m_Widget, GetWidgetId(id), label, dp, wxSize(LabelWidth(LW), LH), wxALIGN_RIGHT | wxST_NO_AUTORESIZE);
	if (m_UseBackgroundColor)
		lab->SetBackgroundColour(albaToWxColour(m_BackgroundColor));
	lab->SetFont(*m_Font);

	w_id = GetWidgetId(id);
	wxTextCtrl  *text1 = new wxTextCtrl(m_Widget, w_id, "", dp, wxSize(EW, LH), m_EntryStyle);
	text1->SetValidator(albaGUIValidator(this, w_id, text1, var, min, max));
	text1->SetFont(*m_Font);

	w_id = GetWidgetId(id);
	wxTextCtrl  *text2 = new wxTextCtrl(m_Widget, w_id, "", dp, wxSize(EW, LH), m_EntryStyle);
	text2->SetValidator(albaGUIValidator(this, w_id, text2, &(var[1]), min, max));
	text2->SetFont(*m_Font);

	w_id = GetWidgetId(id);
	wxTextCtrl  *text3 = new wxTextCtrl(m_Widget, w_id, "", dp, wxSize(EW, LH), m_EntryStyle);
	text3->SetValidator(albaGUIValidator(this, w_id, text3, &(var[2]), min, max));
	text3->SetFont(*m_Font);

	if (tooltip != "")
	{
		text1->SetToolTip(tooltip);
		text2->SetToolTip(tooltip);
		text3->SetToolTip(tooltip);
	}
	if (bg_colour != NULL)
	{
		text1->SetBackgroundColour(bg_colour[0]);
		text2->SetBackgroundColour(bg_colour[1]);
		text3->SetBackgroundColour(bg_colour[2]);
	}

	wxBoxSizer *sizer = new wxBoxSizer(wxHORIZONTAL);
	sizer->Add(lab, 0, wxRIGHT, LM);
	sizer->Add(text1, 0, wxRIGHT, HM);
	sizer->Add(text2, 0, wxRIGHT, HM);
	sizer->Add(text3, 0, wxRIGHT, HM);
	AddLine(sizer, widthMode);
}
// integer vector form 2
//----------------------------------------------------------------------------
void albaGUI::Vector(int id, albaString labelText, int var[3], int minx, int maxx, int miny, int maxy, int minz, int maxz, albaString tooltipText, albaColor *bgColor, GUI_WIDTH_MODE widthMode)
{
	wxString label = labelText.GetCStr();
	wxString tooltip = tooltipText.GetCStr();
	wxColour bgColour;
	wxColour *bg_colour = bgColor ? &(bgColour = albaToWxColour(*bgColor)) : NULL;
	int w_id;
	wxStaticText *lab = new wxStaticText(m_Widget, GetWidgetId(id), label, dp, wxSize(LabelWidth(LW), LH), wxALIGN_RIGHT | wxST_NO_AUTORESIZE);
	if (m_UseBackgroundColor)
		lab->SetBackgroundColour(albaToWxColour(m_BackgroundColor));

	w_id = GetWidgetId(id);
	wxTextCtrl  *text1 = new wxTextCtrl(m_Widget, w_id, "", dp, wxSize(EW, LH), m_EntryStyle);
	text1->SetValidator(albaGUIValidator(this, w_id, text1, var, minx, maxx));
	text1->SetFont(*m_Font);

	w_id = GetWidgetId(id);
	wxTextCtrl  *text2 = new wxTextCtrl(m_Widget, w_id, "", dp, wxSize(EW, LH), m_EntryStyle);
	text2->SetValidator(albaGUIValidator(this, w_id, text2, &(var[1]), miny, maxy));
	text2->SetFont(*m_Font);

	w_id = GetWidgetId(id);
	wxTextCtrl  *text3 = new wxTextCtrl(m_Widget, w_id, "", dp, wxSize(EW, LH), m_EntryStyle);
	text3->SetValidator(albaGUIValidator(this, w_id, text3, &(var[2]), minz, maxz));
	text3->SetFont(*m_Font);

	if (tooltip != "")
	{
		text1->SetToolTip(tooltip);
		text2->SetToolTip(tooltip);
		text3->SetToolTip(tooltip);
	}
	if (bg_colour != NULL)
	{
		text1->SetBackgroundColour(bg_colour[0]);
		text2->SetBackgroundColour(bg_colour[1]);
		text3->SetBackgroundColour(bg_colour[2]);
	}

	wxBoxSizer *sizer = new wxBoxSizer(wxHORIZONTAL);
	sizer->Add(lab, 0, wxRIGHT, LM);
	sizer->Add(text1, 0, wxRIGHT, HM);
	sizer->Add(text2, 0, wxRIGHT, HM);
	sizer->Add(text3, 0, wxRIGHT, HM);
	AddLine(sizer, widthMode);
}
// float vector form 1
//----------------------------------------------------------------------------
void albaGUI::Vector(int id, albaString labelText, float var[3], float min, float max, int decimal_digit, albaString tooltipText, albaColor *bgColor, GUI_WIDTH_MODE widthMode) // <*> togliere la seconda forma
{
	wxString label = labelText.GetCStr();
	wxString tooltip = tooltipText.GetCStr();
	wxColour bgColour;
	wxColour *bg_colour = bgColor ? &(bgColour = albaToWxColour(*bgColor)) : NULL;
	int w_id;
	wxStaticText *lab = new wxStaticText(m_Widget, GetWidgetId(id), label, dp, wxSize(LabelWidth(LW), LH), wxALIGN_RIGHT | wxST_NO_AUTORESIZE);
	if (m_UseBackgroundColor) lab->SetBackgroundColour(albaToWxColour(m_BackgroundColor));

	w_id = GetWidgetId(id);
	wxTextCtrl  *text1 = new wxTextCtrl(m_Widget, w_id, "", dp, wxSize(EW, LH), m_EntryStyle);
	text1->SetValidator(albaGUIValidator(this, w_id, text1, var, min, max, decimal_digit));
	text1->SetFont(*m_Font);

	w_id = GetWidgetId(id);
	wxTextCtrl  *text2 = new wxTextCtrl(m_Widget, w_id, "", dp, wxSize(EW, LH), m_EntryStyle);
	text2->SetValidator(albaGUIValidator(this, w_id, text2, &(var[1]), min, max, decimal_digit));
	text2->SetFont(*m_Font);

	w_id = GetWidgetId(id);
	wxTextCtrl  *text3 = new wxTextCtrl(m_Widget, w_id, "", dp, wxSize(EW, LH), m_EntryStyle);
	text3->SetValidator(albaGUIValidator(this, w_id, text3, &(var[2]), min, max, decimal_digit));
	text3->SetFont(*m_Font);

	if (tooltip != "")
	{
		text1->SetToolTip(tooltip);
		text2->SetToolTip(tooltip);
		text3->SetToolTip(tooltip);
	}
	if (bg_colour != NULL)
	{
		text1->SetBackgroundColour(bg_colour[0]);
		text2->SetBackgroundColour(bg_colour[1]);
		text3->SetBackgroundColour(bg_colour[2]);
	}

	wxBoxSizer *sizer = new wxBoxSizer(wxHORIZONTAL);
	sizer->Add(lab, 0, wxRIGHT, LM);
	sizer->Add(text1, 0, wxRIGHT, HM);
	sizer->Add(text2, 0, wxRIGHT, HM);
	sizer->Add(text3, 0, wxRIGHT, HM);
	AddLine(sizer, widthMode);
}
// float vector form 2
//----------------------------------------------------------------------------
void albaGUI::Vector(int id, albaString labelText, float var[3], float minx, float maxx, float miny, float maxy, float minz, float maxz, int decimal_digit, albaString tooltipText, albaColor *bgColor, GUI_WIDTH_MODE widthMode)
{
	wxString label = labelText.GetCStr();
	wxString tooltip = tooltipText.GetCStr();
	wxColour bgColour;
	wxColour *bg_colour = bgColor ? &(bgColour = albaToWxColour(*bgColor)) : NULL;
	int w_id;
	wxStaticText *lab = new wxStaticText(m_Widget, GetWidgetId(id), label, dp, wxSize(LabelWidth(LW), LH), wxALIGN_RIGHT | wxST_NO_AUTORESIZE);
	if (m_UseBackgroundColor)
		lab->SetBackgroundColour(albaToWxColour(m_BackgroundColor));
	lab->SetFont(*m_Font);

	w_id = GetWidgetId(id);
	wxTextCtrl  *text1 = new wxTextCtrl(m_Widget, w_id, "", dp, wxSize(EW, LH), m_EntryStyle);
	text1->SetValidator(albaGUIValidator(this, w_id, text1, var, minx, maxx, decimal_digit));
	text1->SetFont(*m_Font);

	w_id = GetWidgetId(id);
	wxTextCtrl  *text2 = new wxTextCtrl(m_Widget, w_id, "", dp, wxSize(EW, LH), m_EntryStyle);
	text2->SetValidator(albaGUIValidator(this, w_id, text2, &(var[1]), miny, maxy, decimal_digit));
	text2->SetFont(*m_Font);

	w_id = GetWidgetId(id);
	wxTextCtrl  *text3 = new wxTextCtrl(m_Widget, w_id, "", dp, wxSize(EW, LH), m_EntryStyle);
	text3->SetValidator(albaGUIValidator(this, w_id, text3, &(var[2]), minz, maxz, decimal_digit));
	text3->SetFont(*m_Font);

	if (tooltip != "")
	{
		text1->SetToolTip(tooltip);
		text2->SetToolTip(tooltip);
		text3->SetToolTip(tooltip);
	}
	if (bg_colour != NULL)
	{
		text1->SetBackgroundColour(bg_colour[0]);
		text2->SetBackgroundColour(bg_colour[1]);
		text3->SetBackgroundColour(bg_colour[2]);
	}

	wxBoxSizer *sizer = new wxBoxSizer(wxHORIZONTAL);
	sizer->Add(lab, 0, wxRIGHT, LM);
	sizer->Add(text1, 0, wxRIGHT, HM);
	sizer->Add(text2, 0, wxRIGHT, HM);
	sizer->Add(text3, 0, wxRIGHT, HM);
	AddLine(sizer, widthMode);
}
// double vector form 1
//----------------------------------------------------------------------------
void albaGUI::Vector(int id, albaString labelText, double var[3], double min, double max, int decimal_digit, albaString tooltipText, albaColor *bgColor, GUI_WIDTH_MODE widthMode)
{
	wxString label = labelText.GetCStr();
	wxString tooltip = tooltipText.GetCStr();
	wxColour bgColour;
	wxColour *bg_colour = bgColor ? &(bgColour = albaToWxColour(*bgColor)) : NULL;
	int w_id;
	wxStaticText *lab = new wxStaticText(m_Widget, GetWidgetId(id), label, dp, wxSize(LabelWidth(LW), LH), wxALIGN_RIGHT | wxST_NO_AUTORESIZE);
	if (m_UseBackgroundColor)
		lab->SetBackgroundColour(albaToWxColour(m_BackgroundColor));
	lab->SetFont(*m_Font);

	w_id = GetWidgetId(id);
	wxTextCtrl  *text1 = new wxTextCtrl(m_Widget, w_id, "", dp, wxSize(EW, LH), m_EntryStyle);
	text1->SetValidator(albaGUIValidator(this, w_id, text1, var, min, max, decimal_digit));
	text1->SetFont(*m_Font);

	w_id = GetWidgetId(id);
	wxTextCtrl  *text2 = new wxTextCtrl(m_Widget, w_id, "", dp, wxSize(EW, LH), m_EntryStyle);
	text2->SetValidator(albaGUIValidator(this, w_id, text2, &(var[1]), min, max, decimal_digit));
	text2->SetFont(*m_Font);

	w_id = GetWidgetId(id);
	wxTextCtrl  *text3 = new wxTextCtrl(m_Widget, w_id, "", dp, wxSize(EW, LH), m_EntryStyle);
	text3->SetValidator(albaGUIValidator(this, w_id, text3, &(var[2]), min, max, decimal_digit));
	text3->SetFont(*m_Font);

	if (tooltip != "")
	{
		text1->SetToolTip(tooltip);
		text2->SetToolTip(tooltip);
		text3->SetToolTip(tooltip);
	}
	if (bg_colour != NULL)
	{
		text1->SetBackgroundColour(bg_colour[0]);
		text2->SetBackgroundColour(bg_colour[1]);
		text3->SetBackgroundColour(bg_colour[2]);
	}

	wxBoxSizer *sizer = new wxBoxSizer(wxHORIZONTAL);
	sizer->Add(lab, 0, wxRIGHT, LM);
	sizer->Add(text1, 0, wxRIGHT, HM);
	sizer->Add(text2, 0, wxRIGHT, HM);
	sizer->Add(text3, 0, wxRIGHT, HM);
	AddLine(sizer, widthMode);
}
// double vector form 2
//----------------------------------------------------------------------------
void albaGUI::Vector(int id, albaString labelText, double var[3], double minx, double maxx, double miny, double maxy, double minz, double maxz, int decimal_digit, albaString tooltipText, albaColor *bgColor, GUI_WIDTH_MODE widthMode)
{
	wxString label = labelText.GetCStr();
	wxString tooltip = tooltipText.GetCStr();
	wxColour bgColour;
	wxColour *bg_colour = bgColor ? &(bgColour = albaToWxColour(*bgColor)) : NULL;
	int w_id;
	wxStaticText *lab = new wxStaticText(m_Widget, GetWidgetId(id), label, dp, wxSize(LabelWidth(LW), LH), wxALIGN_RIGHT | wxST_NO_AUTORESIZE);
	if (m_UseBackgroundColor)
		lab->SetBackgroundColour(albaToWxColour(m_BackgroundColor));
	lab->SetFont(*m_Font);

	w_id = GetWidgetId(id);
	wxTextCtrl  *text1 = new wxTextCtrl(m_Widget, w_id, "", dp, wxSize(EW, LH), m_EntryStyle);
	text1->SetValidator(albaGUIValidator(this, w_id, text1, var, minx, maxx, decimal_digit));
	text1->SetFont(*m_Font);

	w_id = GetWidgetId(id);
	wxTextCtrl  *text2 = new wxTextCtrl(m_Widget, w_id, "", dp, wxSize(EW, LH), m_EntryStyle);
	text2->SetValidator(albaGUIValidator(this, w_id, text2, &(var[1]), miny, maxy, decimal_digit));
	text2->SetFont(*m_Font);

	w_id = GetWidgetId(id);
	wxTextCtrl  *text3 = new wxTextCtrl(m_Widget, w_id, "", dp, wxSize(EW, LH), m_EntryStyle);
	text3->SetValidator(albaGUIValidator(this, w_id, text3, &(var[2]), minz, maxz, decimal_digit));
	text3->SetFont(*m_Font);

	if (tooltip != "")
	{
		text1->SetToolTip(tooltip);
		text2->SetToolTip(tooltip);
		text3->SetToolTip(tooltip);
	}
	if (bg_colour != NULL)
	{
		text1->SetBackgroundColour(bg_colour[0]);
		text2->SetBackgroundColour(bg_colour[1]);
		text3->SetBackgroundColour(bg_colour[2]);
	}

	wxBoxSizer *sizer = new wxBoxSizer(wxHORIZONTAL);
	sizer->Add(lab, 0, wxRIGHT, LM);
	sizer->Add(text1, 0, wxRIGHT, HM);
	sizer->Add(text2, 0, wxRIGHT, HM);
	sizer->Add(text3, 0, wxRIGHT, HM);
	AddLine(sizer, widthMode);
}

//----------------------------------------------------------------------------
void albaGUI::ReadOnlyString(int id, albaString label, albaString *var, bool multiline, GUI_WIDTH_MODE widthMode)
{
	long entryStyle = m_EntryStyle;
	m_EntryStyle |= wxTE_READONLY;
	String(id, label, var, "", multiline, false, false, 1.0, widthMode);
	m_EntryStyle = entryStyle;
}
//----------------------------------------------------------------------------
void albaGUI::String(int id, albaString label, albaString *var, albaString tooltip, bool multiline, bool password, bool interactive, double customSizer, GUI_WIDTH_MODE widthMode)
{
	int lh = LH;
	int fw = FW;
	int lw = LW;
	int dw = DW;

	long e_style = m_EntryStyle;

	if (multiline)
	{
		lh *= 5;
		e_style |= wxTE_MULTILINE | wxTE_WORDWRAP;
	}
	
	if (password)
		e_style |= wxTE_PASSWORD;

	long labStyle = wxALIGN_RIGHT | wxST_NO_AUTORESIZE;

	if (customSizer <1.0 && customSizer > 0.0)
	{
		lw = (fw * customSizer) - (2 * LM);
		dw = (fw - lw) - LM;
		fw *= customSizer;
		labStyle = wxALIGN_LEFT | wxST_NO_AUTORESIZE;
	}

	if (label.IsEmpty())
	{
		int w_id = GetWidgetId(id);
		wxTextCtrl  *text = NULL;
		text = new wxTextCtrl(m_Widget, w_id, "", dp, wxSize(DataWidth(FW, DW / 2), lh), e_style);
		text->SetValidator(albaGUIValidator(this, w_id, text, var, interactive, multiline));
		text->SetFont(*m_Font);

		if (!tooltip.IsEmpty())
			text->SetToolTip(tooltip.GetCStr());

		wxBoxSizer *sizer = new wxBoxSizer(wxHORIZONTAL);
		sizer->Add(text, widthMode == GUI_EXPAND_WIDTH ? 1 : 0);
		AddLine(sizer, widthMode);
	}
	else
	{
		wxStaticText *lab = new wxStaticText(m_Widget, GetWidgetId(id), label.GetCStr(), dp, wxSize(LabelWidth(lw), lh), labStyle);
		if (m_UseBackgroundColor)
			lab->SetBackgroundColour(albaToWxColour(m_BackgroundColor));
		lab->SetFont(*m_Font);

		int w_id = GetWidgetId(id);
		wxTextCtrl  *text = NULL;
		text = new wxTextCtrl(m_Widget, w_id, "", dp, wxSize(DataWidth(dw, DW / 2), lh), e_style);
		text->SetValidator(albaGUIValidator(this, w_id, text, var,interactive,multiline));
		text->SetFont(*m_Font);

		if (!tooltip.IsEmpty())
			text->SetToolTip(tooltip.GetCStr());

		wxBoxSizer *sizer = new wxBoxSizer(wxHORIZONTAL);
		sizer->Add(lab, 0, wxRIGHT, LM);
		sizer->Add(text, widthMode == GUI_EXPAND_WIDTH ? 1 : 0, wxRIGHT, HM);
		AddLine(sizer, widthMode);
	}
}
//----------------------------------------------------------------------------
void albaGUI::Integer(int id,albaString label,int* var,int min, int max, albaString tooltip, bool labelAlwaysEnable, double customSizer, GUI_WIDTH_MODE widthMode)
{
	int w_id;
	int fw = FW;
	int lw = LW;
	int dw = DW;
	long labStyle = wxALIGN_RIGHT | wxST_NO_AUTORESIZE;

	if (customSizer < 1.0 && customSizer > 0.0)
	{
		lw = (fw * customSizer) - (2 * LM);
		dw = (fw - lw) - LM;
		fw *= customSizer;

		labStyle = wxALIGN_LEFT | wxST_NO_AUTORESIZE;
	}

	if (label.IsEmpty())
	{
		w_id = GetWidgetId(id);
		wxTextCtrl  *text = new wxTextCtrl(m_Widget, w_id, "", dp, wxSize(DataWidth(fw, EW), LH), m_EntryStyle);
		text->SetValidator(albaGUIValidator(this, w_id, text, var, min, max));
		text->SetFont(*m_Font);
		if (!tooltip.IsEmpty())
			text->SetToolTip(tooltip.GetCStr());
		wxBoxSizer *sizer = new wxBoxSizer(wxHORIZONTAL);
		sizer->Add(text, widthMode == GUI_EXPAND_WIDTH ? 1 : 0);
		AddLine(sizer, widthMode);
	}
	else
	{
		wxStaticText *lab = new wxStaticText(m_Widget, labelAlwaysEnable ? -1 : GetWidgetId(id), label.GetCStr(), dp, wxSize(LabelWidth(lw), LH), labStyle);
		if (m_UseBackgroundColor)
			lab->SetBackgroundColour(albaToWxColour(m_BackgroundColor));
		lab->SetFont(*m_Font);

		w_id = GetWidgetId(id);
		wxTextCtrl  *text = new wxTextCtrl(m_Widget, w_id, "", dp, wxSize(DataWidth(dw, EW), LH), m_EntryStyle);
		text->SetValidator(albaGUIValidator(this, w_id, text, var, min, max));
		text->SetFont(*m_Font);
		if (!tooltip.IsEmpty())
			text->SetToolTip(tooltip.GetCStr());

		wxBoxSizer *sizer = new wxBoxSizer(wxHORIZONTAL);
		sizer->Add(lab, 0, wxRIGHT, LM);
		sizer->Add(text, widthMode == GUI_EXPAND_WIDTH ? 1 : 0, wxRIGHT, HM);
		AddLine(sizer, widthMode);
	}
}
//----------------------------------------------------------------------------
void albaGUI::Float(int id, albaString label, float* var, float min, float max, int flag, int decimal_digit, albaString tooltip, double customSizer, GUI_WIDTH_MODE widthMode)
{
	int w_id;
	int fw = FW;
	int lw = LW;
	int dw = DW;
	long labStyle = wxALIGN_RIGHT | wxST_NO_AUTORESIZE;

	if (customSizer < 1.0 && customSizer > 0.0)
	{
		lw = (fw * customSizer) - (2 * LM);
		dw = (fw - lw) - LM;
		fw *= customSizer;

		labStyle = wxALIGN_LEFT | wxST_NO_AUTORESIZE;
	}

	if (label.IsEmpty())
	{
		w_id = GetWidgetId(id);
		wxTextCtrl  *text = new wxTextCtrl(m_Widget, w_id, "", dp, wxSize(DataWidth(fw, EW), LH), m_EntryStyle);
		text->SetValidator(albaGUIValidator(this, w_id, text, var, min, max, decimal_digit));
		text->SetFont(*m_Font);

		if (!tooltip.IsEmpty()) text->SetToolTip(tooltip.GetCStr());
		wxBoxSizer *sizer = new wxBoxSizer(wxHORIZONTAL);
		sizer->Add(text, widthMode == GUI_EXPAND_WIDTH ? 1 : 0);
		AddLine(sizer, widthMode);
	}
	else
	{
		wxStaticText *lab = new wxStaticText(m_Widget, GetWidgetId(id), label.GetCStr(), dp, wxSize(LabelWidth(lw), LH), labStyle);
		if (m_UseBackgroundColor)
			lab->SetBackgroundColour(albaToWxColour(m_BackgroundColor));
		lab->SetFont(*m_Font);

		w_id = GetWidgetId(id);
		wxTextCtrl  *text = new wxTextCtrl(m_Widget, w_id, "", dp, wxSize(DataWidth(dw, EW), LH), m_EntryStyle);
		text->SetValidator(albaGUIValidator(this, w_id, text, var, min, max, decimal_digit));
		text->SetFont(*m_Font);

		if (!tooltip.IsEmpty())
			text->SetToolTip(tooltip.GetCStr());

		wxBoxSizer *sizer = new wxBoxSizer(wxHORIZONTAL);
		sizer->Add(lab, 0, wxRIGHT, LM);
		sizer->Add(text, widthMode == GUI_EXPAND_WIDTH ? 1 : 0, wxRIGHT, HM);
		AddLine(sizer, widthMode);
	}
}
//----------------------------------------------------------------------------
void albaGUI::Double(int id, albaString label, double* var, double min, double max, int decimal_digit, albaString tooltip, bool labelAlwaysEnable, double customSizer, albaColor *fontColor, GUI_WIDTH_MODE widthMode)
{
	wxColour textColor = fontColor ? albaToWxColour(*fontColor) : wxColour(0, 0, 0);
	int w_id;
	int fw = FW;
	int lw = LW;
	int dw = DW;
	long labStyle = wxALIGN_RIGHT | wxST_NO_AUTORESIZE;

	if (customSizer <1.0 && customSizer > 0.0)
	{
		lw = (fw * customSizer) - (2 * LM);
		dw = (fw - lw) - LM;
		fw *= customSizer;
		labStyle = wxALIGN_LEFT | wxST_NO_AUTORESIZE;
	}

	if (label.IsEmpty())
	{
		w_id = GetWidgetId(id);
		wxTextCtrl  *text = new wxTextCtrl(m_Widget, w_id, "", dp, wxSize(DataWidth(lw, EW), LH), m_EntryStyle);
		text->SetValidator(albaGUIValidator(this, w_id, text, var, min, max, decimal_digit));
		text->SetFont(*m_Font);
		text->SetForegroundColour(textColor);
		if (!tooltip.IsEmpty())
			text->SetToolTip(tooltip.GetCStr());
		wxBoxSizer *sizer = new wxBoxSizer(wxHORIZONTAL);
		sizer->Add(text, widthMode == GUI_EXPAND_WIDTH ? 1 : 0);
		AddLine(sizer, widthMode);
	}
	else
	{
		wxStaticText *lab = new wxStaticText(m_Widget, labelAlwaysEnable ? -1 : GetWidgetId(id), label.GetCStr(), dp, wxSize(LabelWidth(lw), LH), labStyle);
		if (m_UseBackgroundColor)
			lab->SetBackgroundColour(albaToWxColour(m_BackgroundColor));
		lab->SetForegroundColour(textColor);
		lab->SetFont(*m_Font);
		
		w_id = GetWidgetId(id);
		wxTextCtrl  *text = new wxTextCtrl(m_Widget, w_id, "", dp, wxSize(DataWidth(dw, EW), LH), m_EntryStyle);
		text->SetValidator(albaGUIValidator(this, w_id, text, var, min, max, decimal_digit));
		text->SetFont(*m_Font);
		text->SetForegroundColour(textColor);
		if (!tooltip.IsEmpty())
			text->SetToolTip(tooltip.GetCStr());

		wxBoxSizer *sizer = new wxBoxSizer(wxHORIZONTAL);
		sizer->Add(lab, 0, wxRIGHT, LM);
		sizer->Add(text, widthMode == GUI_EXPAND_WIDTH ? 1 : 0, wxRIGHT, HM);
		AddLine(sizer, widthMode);
	}
}
//----------------------------------------------------------------------------
void albaGUI::Bool(int id, albaString label, int* var, int flag, albaString tooltip, GUI_WIDTH_MODE widthMode)   
{
	// <*> non mi piace il flag - trovare una sintassi piu comprensibile
	// <*> ci vorrebbe anche il layout check al centro, label a destra

	int w_id;
	if (flag != 0) // text on left
	{
		w_id = GetWidgetId(id);
		wxCheckBox *check = new wxCheckBox(m_Widget, w_id, label.GetCStr(), dp, wxSize(-1, BH), 0);
		check->SetValidator(albaGUIValidator(this, w_id, check, var));
		check->SetFont(*m_Font);
		if (m_UseBackgroundColor)
			check->SetBackgroundColour(albaToWxColour(m_BackgroundColor));
		if (!tooltip.IsEmpty())
			check->SetToolTip(tooltip.GetCStr());
		AddLine(check, widthMode);
	}
	else      // text on right
	{
		wxStaticText *lab = new wxStaticText(m_Widget, GetWidgetId(id), label.GetCStr(), dp, wxSize(LabelWidth(LW), LH), wxALIGN_RIGHT | wxST_NO_AUTORESIZE);
		if (m_UseBackgroundColor)
			lab->SetBackgroundColour(albaToWxColour(m_BackgroundColor));
		lab->SetFont(*m_Font);

		w_id = GetWidgetId(id);
		wxCheckBox *check = new wxCheckBox(m_Widget, w_id, "", dp, wxSize(DataWidth(DW, -1), LH), m_EntryStyle);
		check->SetValidator(albaGUIValidator(this, w_id, check, var));
		check->SetFont(*m_Font);
		if (m_UseBackgroundColor)
			check->SetBackgroundColour(albaToWxColour(m_BackgroundColor));
		if (!tooltip.IsEmpty())
			check->SetToolTip(tooltip.GetCStr());

		wxBoxSizer *sizer = new wxBoxSizer(wxHORIZONTAL);
		sizer->Add(lab, 0, wxRIGHT, LM);
		sizer->Add(check, 0, wxRIGHT, HM);
		AddLine(sizer, widthMode);
	}
}

//----------------------------------------------------------------------------
albaGUISlider *albaGUI::Slider(int id, albaString labelText, int* var, int min, int max, albaString tooltipText, bool showText, GUI_WIDTH_MODE widthMode, bool stepButtons)
{
	wxString label = labelText.GetCStr();
	wxString tooltip = tooltipText.GetCStr();
	wxTextCtrl   *text = NULL;
	wxSlider     *sli = NULL;
	wxStaticText *lab = NULL;
	int w_id_text;
	int w_id_sli;

	if (label == "" && showText)
	{
		int text_w = EW*0.8;
		int slider_w = DataWidth(FW - text_w, DW - text_w);
		w_id_text = GetWidgetId(id);
		text = new wxTextCtrl(m_Widget, w_id_text, "", dp, wxSize(text_w, LH), m_EntryStyle);
		text->SetFont(*m_Font);

		w_id_sli = GetWidgetId(id);
		sli = new wxSlider(m_Widget, w_id_sli, min, min, max, dp, wxSize(slider_w, LH));
		if (m_UseBackgroundColor)
			sli->SetBackgroundColour(albaToWxColour(m_BackgroundColor));

		wxBoxSizer *sizer = new wxBoxSizer(wxHORIZONTAL);
		sizer->Add(text, 0);
		albaGUIAddSlider(this, id, sizer, sli, widthMode == GUI_EXPAND_WIDTH ? 1 : 0, stepButtons);
		AddLine(sizer, widthMode);
	}
	else if (showText)
	{
		int text_w = EW*0.8;
		int slider_w = DataWidth(DW - text_w, EW);
		lab = new wxStaticText(m_Widget, GetWidgetId(id), label, dp, wxSize(LabelWidth(LW), LH), wxALIGN_RIGHT | wxST_NO_AUTORESIZE);
		if (m_UseBackgroundColor)
			lab->SetBackgroundColour(albaToWxColour(m_BackgroundColor));
		lab->SetFont(*m_Font);

		w_id_text = GetWidgetId(id);
		text = new wxTextCtrl(m_Widget, w_id_text, "", dp, wxSize(text_w, LH), m_EntryStyle);
		text->SetFont(*m_Font);

		w_id_sli = GetWidgetId(id);
		sli = new wxSlider(m_Widget, w_id_sli, min, min, max, dp, wxSize(slider_w, LH));
		if (m_UseBackgroundColor)
			sli->SetBackgroundColour(albaToWxColour(m_BackgroundColor));

		wxBoxSizer *sizer = new wxBoxSizer(wxHORIZONTAL);
		sizer->Add(lab, 0, wxRIGHT, LM);
		sizer->Add(text, 0);
		albaGUIAddSlider(this, id, sizer, sli, widthMode == GUI_EXPAND_WIDTH ? 1 : 0, stepButtons);
		AddLine(sizer, widthMode);
	}
	else if (!showText)
	{
		int text_w = EW*0.8;
		int slider_w = FW;
		w_id_text = GetWidgetId(id);
		text = new wxTextCtrl(m_Widget, w_id_text, "", dp, wxSize(text_w, LH), m_EntryStyle);
		text->SetFont(*m_Font);

		w_id_sli = GetWidgetId(id);
		sli = new wxSlider(m_Widget, w_id_sli, min, min, max, dp, wxSize(slider_w, LH));
		if (m_UseBackgroundColor)
			sli->SetBackgroundColour(albaToWxColour(m_BackgroundColor));

		wxBoxSizer *sizer = new wxBoxSizer(wxHORIZONTAL);
		sizer->Add(text, 0);
		albaGUIAddSlider(this, id, sizer, sli, widthMode == GUI_EXPAND_WIDTH ? 1 : 0, stepButtons);
		AddLine(sizer, widthMode);
		text->Show(showText);
	}
	sli->SetValidator(albaGUIValidator(this, w_id_sli, sli, var, text));
	text->SetValidator(albaGUIValidator(this, w_id_text, text, var, sli, min, max)); //- if uncommented, remove also wxTE_READONLY from the text (in both places)
	if (tooltip != "")	text->SetToolTip(tooltip);

	albaGUISlider *slider = new albaGUISlider(this, w_id_sli);
	m_Sliders.push_back(slider);
	return slider;
}
//----------------------------------------------------------------------------
albaGUIFloatSlider *albaGUI::FloatSlider(int id, albaString labelText, double *var, double min, double max, albaString tooltipText, bool textBoxEnable, GUI_WIDTH_MODE widthMode, bool stepButtons)
{
	wxString label = labelText.GetCStr();
	wxString tooltip = tooltipText.GetCStr();
	//<*> Si puo Chiamare Slider lo stesso 
	//<*> verificare se le entry erano abilitate o no

	wxTextCtrl     *text = NULL;
	albaGUIFloatSlider *sli = NULL;
	wxStaticText   *lab = NULL;
	int w_id_text;
	int w_id_sli;
	wxBoxSizer *sizer = new wxBoxSizer(wxHORIZONTAL);
	if (label == "")
	{
		int text_w = EW * 0.8;
		int slider_w = DataWidth(FW - text_w, DW - text_w);
		w_id_text = GetWidgetId(id);
		text = new wxTextCtrl(m_Widget, w_id_text, "", dp, wxSize(text_w, LH), m_EntryStyle);
		text->SetFont(*m_Font);
		text->Enable(textBoxEnable);

		w_id_sli = GetWidgetId(id);
		sli = new albaGUIFloatSlider(m_Widget, w_id_sli, *var, min, max);
		if (m_UseBackgroundColor)
			albaGUIWindow(sli)->SetBackgroundColour(albaToWxColour(m_BackgroundColor));
		text->SetValidator(albaGUIValidator(this, w_id_text, text, var, sli, min, max));
		albaGUIWindow(sli)->SetValidator(albaGUIValidator(this, w_id_sli, sli, var, text));
		sizer->Add(text, 0);
		albaGUIAddSlider(this, id, sizer, sli, widthMode == GUI_EXPAND_WIDTH ? 1 : 0, stepButtons);
	}
	else
	{
		int text_w = EW * 0.8;
		int slider_w = DataWidth(DW - text_w, EW);
		lab = new wxStaticText(m_Widget, GetWidgetId(id), label, dp, wxSize(LabelWidth(LW), LH), wxALIGN_RIGHT | wxST_NO_AUTORESIZE);
		if (m_UseBackgroundColor)
			lab->SetBackgroundColour(albaToWxColour(m_BackgroundColor));
		lab->SetFont(*m_Font);

		w_id_text = GetWidgetId(id);
		text = new wxTextCtrl(m_Widget, w_id_text, "", dp, wxSize(text_w, LH), m_EntryStyle);
		text->SetFont(*m_Font);
		text->Enable(textBoxEnable);
		w_id_sli = GetWidgetId(id);
		sli = new albaGUIFloatSlider(m_Widget, w_id_sli, *var, min, max);
		if (m_UseBackgroundColor)
			albaGUIWindow(sli)->SetBackgroundColour(albaToWxColour(m_BackgroundColor));

		text->SetValidator(albaGUIValidator(this, w_id_text, text, var, sli, min, max));
		albaGUIWindow(sli)->SetValidator(albaGUIValidator(this, w_id_sli, sli, var, text));
		sizer->Add(lab, 0, wxRIGHT, LM);
		sizer->Add(text, 0);
		albaGUIAddSlider(this, id, sizer, sli, widthMode == GUI_EXPAND_WIDTH ? 1 : 0, stepButtons);
	}

	AddLine(sizer, widthMode);
	if (tooltip != "")
		text->SetToolTip(tooltip);
	return sli;
}
//----------------------------------------------------------------------------
albaGUIFloatSlider *albaGUI::FloatSlider(int id, double *var, double min, double max, albaString minLabText, albaString maxLabText, albaString tooltipText, bool textBoxEnable, GUI_WIDTH_MODE widthMode) //<*> Si puo Chiamare Slider lo stesso 
//----------------------------------------------------------------------------                                            //<*> verificare se le entry erano abilitate o no
{
	wxString minLab = minLabText.GetCStr();
	wxString maxLab = maxLabText.GetCStr();
	wxString tooltip = tooltipText.GetCStr();
	wxTextCtrl     *text = NULL;
	albaGUIFloatSlider *sli = NULL;
	wxStaticText   *minText = NULL;
	wxStaticText   *maxText = NULL;
	int w_id_sli;
	wxBoxSizer *sizer = new wxBoxSizer(wxHORIZONTAL);

	int text_w = 0.1;
	int slider_w = FW - EW * 2;
	minText = new wxStaticText(m_Widget, GetWidgetId(id), minLab, dp, wxSize(EW, LH), wxALIGN_RIGHT | wxST_NO_AUTORESIZE);
	if (m_UseBackgroundColor)
		minText->SetBackgroundColour(albaToWxColour(m_BackgroundColor));
	minText->SetFont(*m_Font);

	maxText = new wxStaticText(m_Widget, GetWidgetId(id), maxLab, dp, wxSize(EW, LH), wxALIGN_LEFT | wxST_NO_AUTORESIZE);
	if (m_UseBackgroundColor)
		maxText->SetBackgroundColour(albaToWxColour(m_BackgroundColor));
	maxText->SetFont(*m_Font);

	w_id_sli = GetWidgetId(id);
	sli = new albaGUIFloatSlider(m_Widget, w_id_sli, *var, min, max);
	if (m_UseBackgroundColor)
		albaGUIWindow(sli)->SetBackgroundColour(albaToWxColour(m_BackgroundColor));

	int w_id_text = GetWidgetId(id);
	text = new wxTextCtrl(m_Widget, w_id_text, "", dp, wxSize(text_w, LH), m_EntryStyle);
	text->SetFont(*m_Font);
	text->Enable(textBoxEnable);

	text->SetValidator(albaGUIValidator(this, w_id_text, text, var, sli, min, max));
	albaGUIWindow(sli)->SetValidator(albaGUIValidator(this, w_id_sli, sli, var, text));

	sizer->Add(minText, 0, wxRIGHT, LM);
	sizer->Add(albaGUIWindow(sli), 0, 0, LM);
	sizer->Add(maxText, 0);

	AddLine(sizer, widthMode);

	return sli;
}

//----------------------------------------------------------------------------
void albaGUI::Radio(int id, albaString labelText, int* var, int numchoices, const albaString choices[], int dim, albaString tooltipText, GUI_WIDTH_MODE widthMode)
{
	wxString label = labelText.GetCStr();
	wxString tooltip = tooltipText.GetCStr();
	int style = wxRA_SPECIFY_COLS;
	wxArrayString wxChoices;
	for (int i = 0; i < numchoices; i++)
		wxChoices.Add(choices[i].GetCStr());

	// SIL: 24/04/03
	// wxWindows assign by itself the RadioButtons id's in a way 
	// that it break the correct tab-ordering - and there's is no workaround
	// workaround: - use combo instead
	// SIL. 23-may-2006 : -- fixed with wxWidgets 2.6.3

	wxRadioBox *radio = NULL;
	int w_id;

	if (!label.IsEmpty())
	{
		wxBoxSizer *sizer = NULL;
		sizer = new wxBoxSizer(wxHORIZONTAL);
		wxStaticText *lab = new wxStaticText(m_Widget, GetWidgetId(id), label, dp, wxSize(LabelWidth(LW), -1), wxALIGN_RIGHT | wxST_NO_AUTORESIZE);
		if (m_UseBackgroundColor) lab->SetBackgroundColour(albaToWxColour(m_BackgroundColor));
		lab->SetFont(*m_Font);

		w_id = GetWidgetId(id);
		radio = new wxRadioBox(m_Widget, w_id, "", dp, wxSize(DW, -1), wxChoices, dim, style | wxBORDER_NONE | wxTAB_TRAVERSAL);
	
		sizer->Add(lab, 0, wxRIGHT, LM);
		sizer->Add(radio, 0, wxRIGHT, HM);
		AddLine(sizer, widthMode);
	}
	else
	{
		w_id = GetWidgetId(id);
		radio = new wxRadioBox(m_Widget, w_id, "", dp, wxSize(FW, -1), wxChoices, dim, style | m_EntryStyle | wxTAB_TRAVERSAL);
		AddLine(radio, widthMode, wxRIGHT, HM);
	}

	if (m_UseBackgroundColor)
		radio->SetBackgroundColour(albaToWxColour(m_BackgroundColor));
	radio->SetValidator(albaGUIValidator(this, w_id, radio, var));
	radio->SetFont(*m_Font);
	if (tooltip != "")
		radio->SetToolTip(tooltip);
}

//----------------------------------------------------------------------------
void albaGUI::RadioButton(int id, albaString labelText, int selected, albaString tooltipText /*= ""*/)
{
	wxString label = labelText.GetCStr();
	wxString tooltip = tooltipText.GetCStr();
	wxRadioButton *radioButton = NULL;
	int w_id = GetWidgetId(id);
	radioButton = new wxRadioButton(m_Widget, w_id, label);

	radioButton->SetValue(selected);
	
	AddWindow(radioButton, 0, wxEXPAND, 0);
 	if (tooltip != "")
 		radioButton->SetToolTip(tooltip);
}

//----------------------------------------------------------------------------
albaGUIComboBox *albaGUI::Combo(int id, albaString label, int* var, int numchoices, const albaString choices[], albaString tooltip, double customSizer, GUI_WIDTH_MODE widthMode)
{
	wxArrayString wxChoices;
	for (int i = 0; i < numchoices; i++)
		wxChoices.Add(choices[i].GetCStr());

	wxComboBox *combo = NULL;
	wxBoxSizer *sizer = new wxBoxSizer(wxHORIZONTAL);
	int w_id;

	int fw = FW;
	int lw = LW;
	int dw = DW;
	long labStyle = wxALIGN_RIGHT | wxST_NO_AUTORESIZE;

	if (customSizer < 1.0 && customSizer > 0.0)
	{
		lw = (fw * customSizer) - (2 * LM);
		dw = (fw - lw) - LM;
		fw *= customSizer;
		labStyle = wxALIGN_LEFT | wxST_NO_AUTORESIZE;
	}

	if (!label.IsEmpty())
	{
		wxStaticText *lab = new wxStaticText(m_Widget, GetWidgetId(id), label.GetCStr(), dp, wxSize(LabelWidth(lw), -1), labStyle);
		if (m_UseBackgroundColor)
			lab->SetBackgroundColour(albaToWxColour(m_BackgroundColor));
		lab->SetFont(*m_Font);

		w_id = GetWidgetId(id);
		combo = new wxComboBox(m_Widget, w_id, "", dp, wxSize(DataWidth(dw, DW / 2), -1), wxChoices, wxCB_READONLY);
		combo->SetFont(*m_Font);
		sizer->Add(lab, 0, wxRIGHT, LM);
		sizer->Add(combo, widthMode == GUI_EXPAND_WIDTH ? 1 : 0, wxRIGHT, HM);
	}
	else
	{
		w_id = GetWidgetId(id);
		combo = new wxComboBox(m_Widget, w_id, "", dp, wxSize(DataWidth(fw, DW / 2), -1), wxChoices, wxCB_READONLY);
		combo->SetFont(*m_Font);
		sizer->Add(combo, widthMode == GUI_EXPAND_WIDTH ? 1 : 0, wxRIGHT, HM);
	}

	combo->SetValidator(albaGUIValidator(this, w_id, combo, var));
	if (!tooltip.IsEmpty())
		combo->SetToolTip(tooltip.GetCStr());

	AddLine(sizer, widthMode);
	albaGUIComboBox *comboBox = new albaGUIComboBox(this, w_id);
	m_ComboBoxes.push_back(comboBox);
	return comboBox;
}

//----------------------------------------------------------------------------
void albaGUI::FileOpen(int id, albaString label, albaString* var, const albaString wildcard, albaString tooltip, GUI_WIDTH_MODE widthMode)
{
	int text_w = EW + HM + EW;
	int butt_w;
	wxStaticText *lab = new wxStaticText(m_Widget, GetWidgetId(id), label.GetCStr(), dp, wxSize(LabelWidth(LW), BH), wxALIGN_RIGHT | wxST_NO_AUTORESIZE);
	if (m_UseBackgroundColor)
		lab->SetBackgroundColour(albaToWxColour(m_BackgroundColor));
	lab->SetFont(*m_Font);
	int w_id = GetWidgetId(id);
	if (label.IsEmpty())
	{
		butt_w = FW - text_w - HM;
	}
	else
	{
		butt_w = EW;
	}
	albaGUIButton  *butt = new albaGUIButton(m_Widget, w_id, "Open", dp, wxSize(butt_w, BH));
	wxTextCtrl *text = new wxTextCtrl(m_Widget, GetWidgetId(id), "", dp, wxSize(text_w, BH), wxTE_READONLY | m_EntryStyle);
	text->SetFont(*m_Font);
	butt->SetValidator(albaGUIValidator(this, w_id, butt, var, text, true, wildcard));
	butt->SetFont(*m_Font);

	if (!tooltip.IsEmpty())
	{
		text->SetToolTip(tooltip.GetCStr());
		butt->SetToolTip(tooltip.GetCStr());
	}
	wxBoxSizer *sizer = new wxBoxSizer(wxHORIZONTAL);

	if (!label.IsEmpty())
	{
		sizer->Add(lab, 0, wxRIGHT, LM);
	}

	sizer->Add(butt, 0, wxRIGHT, HM);
	sizer->Add(text, 0);
	AddLine(sizer, widthMode);
}
//----------------------------------------------------------------------------
void albaGUI::DirOpen(int id, albaString label, albaString *var, albaString tooltip, GUI_WIDTH_MODE widthMode)
{
	int text_w = EW + HM + EW;
	int butt_w;
	wxStaticText *lab = new wxStaticText(m_Widget, GetWidgetId(id), label.GetCStr(), dp, wxSize(LabelWidth(LW), BH), wxALIGN_RIGHT | wxST_NO_AUTORESIZE);
	if (m_UseBackgroundColor)
		lab->SetBackgroundColour(albaToWxColour(m_BackgroundColor));
	lab->SetFont(*m_Font);
	int w_id = GetWidgetId(id);
	if (label.IsEmpty())
	{
		butt_w = FW - text_w - HM;
	}
	else
	{
		butt_w = EW;
	}
	albaGUIButton    *butt = new albaGUIButton(m_Widget, w_id, "Browse", dp, wxSize(butt_w, BH));
	wxTextCtrl   *text = new wxTextCtrl(m_Widget, GetWidgetId(id), "", dp, wxSize(text_w, BH), wxTE_READONLY | m_EntryStyle);
	text->SetFont(*m_Font);
	butt->SetValidator(albaGUIValidator(this, w_id, butt, var, text));
	butt->SetFont(*m_Font);
	if (!tooltip.IsEmpty())
	{
		text->SetToolTip(tooltip.GetCStr());
		butt->SetToolTip(tooltip.GetCStr());
	}
	wxBoxSizer *sizer = new wxBoxSizer(wxHORIZONTAL);
	if (!label.IsEmpty())
	{
		sizer->Add(lab, 0, wxRIGHT, LM);
	}
	sizer->Add(butt, 0, wxRIGHT, HM);
	sizer->Add(text, 0);
	AddLine(sizer, widthMode);
}
//----------------------------------------------------------------------------
void albaGUI::FileSave(int id, albaString label, albaString* var, const albaString wildcard, albaString tooltip, bool enableTextCtrl, GUI_WIDTH_MODE widthMode)
{
	int text_w = EW + HM + EW;
	int butt_w;

	wxStaticText *lab = new wxStaticText(m_Widget, GetWidgetId(id), label.GetCStr(), dp, wxSize(LabelWidth(LW), BH), wxALIGN_RIGHT | wxST_NO_AUTORESIZE);
	if (m_UseBackgroundColor)
		lab->SetBackgroundColour(albaToWxColour(m_BackgroundColor));
	lab->SetFont(*m_Font);
	int w_id = GetWidgetId(id);
	if (label.IsEmpty())
	{
		butt_w = FW - text_w - HM;
	}
	else
	{
		butt_w = EW;
	}
	albaGUIButton *butt = new albaGUIButton(m_Widget, w_id, "save", dp, wxSize(butt_w, BH));
	wxTextCtrl *text = new wxTextCtrl(m_Widget, GetWidgetId(id), "", dp, wxSize(text_w, BH), wxTE_READONLY | m_EntryStyle);
	text->SetFont(*m_Font);
	butt->SetValidator(albaGUIValidator(this, w_id, butt, var, text, false, wildcard));
	butt->SetFont(*m_Font);

	if (!tooltip.IsEmpty())
	{
		text->SetToolTip(tooltip.GetCStr());
		butt->SetToolTip(tooltip.GetCStr());
	}

	text->Enable(enableTextCtrl);
	wxBoxSizer *sizer = new wxBoxSizer(wxHORIZONTAL);
	if (!label.IsEmpty())
	{
		sizer->Add(lab, 0, wxRIGHT, LM);
	}

	sizer->Add(butt, 0, wxRIGHT, HM);
	sizer->Add(text, 0);
	AddLine(sizer, widthMode);
}

//----------------------------------------------------------------------------
void albaGUI::Color(int id, albaString labelText, albaColor* var, albaString tooltipText, GUI_WIDTH_MODE widthMode)
{
	wxString label = labelText.GetCStr();
	wxString tooltip = tooltipText.GetCStr();
	wxStaticText	*lab = new wxStaticText(m_Widget, GetWidgetId(id), label, dp, wxSize(LabelWidth(LW), LH), wxALIGN_RIGHT | wxST_NO_AUTORESIZE);
	if (m_UseBackgroundColor)
		lab->SetBackgroundColour(albaToWxColour(m_BackgroundColor));
	lab->SetFont(*m_Font);

	wxTextCtrl		*text = new wxTextCtrl(m_Widget, GetWidgetId(id), "", dp, wxSize(EW, LH), wxTE_READONLY | m_EntryStyle);
	text->SetFont(*m_Font);

	int w_id = GetWidgetId(id);
	albaGUIButton *butt = new albaGUIButton(m_Widget, w_id, "...", dp, wxSize(BH, BH));
	butt->SetValidator(albaGUIValidator(this, w_id, butt, var, text));
	butt->SetFont(*m_Font);
	if (tooltip != "")
		butt->SetToolTip(tooltip);

	wxBoxSizer *sizer = new wxBoxSizer(wxHORIZONTAL);
	sizer->Add(lab, 0, wxRIGHT, LM);
	sizer->Add(text, 0, wxRIGHT, HM);
	sizer->Add(butt, 0);
	AddLine(sizer, widthMode);
}

//----------------------------------------------------------------------------
void albaGUI::Lut(int id, albaString labelText, vtkLookupTable *lut, GUI_WIDTH_MODE widthMode)
{
	wxString label = labelText.GetCStr();
	wxStaticText	*lab = new wxStaticText(m_Widget, GetWidgetId(id), label, dp, wxSize(LabelWidth(LW), LH), wxALIGN_RIGHT | wxST_NO_AUTORESIZE);
	if (m_UseBackgroundColor)
		lab->SetBackgroundColour(albaToWxColour(m_BackgroundColor));
	lab->SetFont(*m_Font);

	albaGUILutSwatch *luts = new albaGUILutSwatch(m_Widget, GetWidgetId(id), dp, wxSize(DW, 18), wxTAB_TRAVERSAL | wxSIMPLE_BORDER);
	luts->SetLut(lut);
	luts->SetEditable(true);
	luts->SetListener(this);

	wxBoxSizer *sizer = new wxBoxSizer(wxHORIZONTAL);
	sizer->Add(lab, 0, wxRIGHT, LM);
	sizer->Add(luts, widthMode == GUI_EXPAND_WIDTH ? 1 : 0, wxEXPAND, HM);
	AddLine(sizer, widthMode);
}
//----------------------------------------------------------------------------
void albaGUI::SetLut(int id, vtkLookupTable *lut)
{
	// the label has the same id: the swatch is found among the children
	int w_id = GetWidgetId(id);
	for (wxWindowList::compatibility_iterator node = m_Widget->GetChildren().GetFirst(); node; node = node->GetNext())
	{
		albaGUILutSwatch *swatch = dynamic_cast<albaGUILutSwatch *>(node->GetData());
		if (swatch && swatch->GetId() == w_id)
			swatch->SetLut(lut);
	}
}

//----------------------------------------------------------------------------
void albaGUI::TwoButtons(int firstID, int secondID, const char* label1, const char* label2, GUI_WIDTH_MODE widthMode)
{
	int w = DataWidth(FW / 2, -1);
	int w_idFirst = GetWidgetId(firstID);
	int w_idSecond = GetWidgetId(secondID);

	albaGUIButton *b1 = new albaGUIButton(m_Widget, w_idFirst, label1, dp, wxSize(w, BH));
	b1->SetValidator(albaGUIValidator(this, w_idFirst, b1));
	b1->SetFont(*m_Font);

	albaGUIButton *b2 = new albaGUIButton(m_Widget, w_idSecond, label2, dp, wxSize(w, BH));
	b2->SetValidator(albaGUIValidator(this, w_idSecond, b2));
	b2->SetFont(*m_Font);

	int proportion = widthMode == GUI_EXPAND_WIDTH ? 1 : 0;
	wxBoxSizer *sizer = new wxBoxSizer(wxHORIZONTAL);
	sizer->Add(b1, proportion);
	sizer->Add(b2, proportion);
	AddLine(sizer, widthMode);
}

//----------------------------------------------------------------------------
void albaGUI::DoubleUpDown(int labelID, int firstID, int secondID, albaString label, double *var, double min /*= MINDOUBLE*/, double max /*= MAXDOUBLE*/, int decimal_digit /*= -1*/, albaString tooltip /*= ""*/, bool labelAlwaysEnable /*= false*/, GUI_WIDTH_MODE widthMode)
{
	// Double entry
	int w_id;
	wxBoxSizer *sizer = new wxBoxSizer(wxHORIZONTAL);
	int btnW = LH;

	if (label.IsEmpty())
	{
		w_id = GetWidgetId(labelID);
		wxTextCtrl  *text = new wxTextCtrl(m_Widget, w_id, "", dp, wxSize(FW - (2 * btnW) - HM, BH), m_EntryStyle);
		text->SetValidator(albaGUIValidator(this, w_id, text, var, min, max, decimal_digit));
		text->SetFont(*m_Font);
		if (!tooltip.IsEmpty())
			text->SetToolTip(tooltip.GetCStr());

		sizer->Add(text, 0, wxRIGHT, HM);
	}
	else
	{
		wxStaticText *lab = new wxStaticText(m_Widget, labelAlwaysEnable ? -1 : GetWidgetId(labelID), label.GetCStr(), dp, wxSize(LabelWidth(LW), BH), wxALIGN_RIGHT | wxST_NO_AUTORESIZE);
		if (m_UseBackgroundColor)
			lab->SetBackgroundColour(albaToWxColour(m_BackgroundColor));
		lab->SetFont(*m_Font);

		w_id = GetWidgetId(labelID);
		wxTextCtrl  *text = new wxTextCtrl(m_Widget, w_id, "", dp, wxSize(DW - (2 * btnW) - HM, BH), m_EntryStyle);
		text->SetValidator(albaGUIValidator(this, w_id, text, var, min, max, decimal_digit));
		text->SetFont(*m_Font);
		if (!tooltip.IsEmpty())
			text->SetToolTip(tooltip.GetCStr());

		sizer->Add(lab, 0, wxRIGHT, LM);
		sizer->Add(text, 0, wxRIGHT, HM);
	}

	// Two Buttons
	int w_idFirst = GetWidgetId(firstID);
	albaGUIButton    *b1 = new albaGUIButton(m_Widget, w_idFirst, "-", dp, wxSize(btnW, BH));
	b1->SetValidator(albaGUIValidator(this, w_idFirst, b1));
	b1->SetFont(*m_Font);

	int w_idSecond = GetWidgetId(secondID);
	albaGUIButton    *b2 = new albaGUIButton(m_Widget, w_idSecond, "+", dp, wxSize(btnW, BH));
	b2->SetValidator(albaGUIValidator(this, w_idSecond, b2));
	b2->SetFont(*m_Font);
	
	sizer->Add(b1, 0, wxRIGHT, 0);
	sizer->Add(b2, 0, wxRIGHT, 0);

	AddLine(sizer, widthMode);
}

//----------------------------------------------------------------------------
void albaGUI::ImageButton(int id, const char* label, const char *pictureId, albaString tooltip)
{
	wxBitmap bitmap = albaGetBitmap(pictureId);
	int w_id = GetWidgetId(id);

	int offset = 4;
	wxSize size(bitmap.GetWidth() + offset, bitmap.GetHeight() + offset); //wxSize(DW, BH));

	albaGUIPicButton *btn = new albaGUIPicButton();

	btn->Create(m_Widget, w_id, bitmap, wxDefaultPosition, size);
	btn->SetBitmapLabel(bitmap);
	btn->SetFont(*m_Font);
	btn->Refresh();
	btn->SetValidator(albaGUIValidator(this, w_id, btn));

	if (!tooltip.IsEmpty())
		btn->SetToolTip(tooltip.GetCStr());

	wxStaticText *lab = new wxStaticText(m_Widget, w_id, label, dp, wxSize(DW, LH), wxALIGN_LEFT | wxST_NO_AUTORESIZE);

	wxBoxSizer *sizer = new wxBoxSizer(wxHORIZONTAL);
	sizer->Add(btn, 0);
	sizer->Add(lab, 0);
	
	AddSizer(sizer, 0, wxALL | wxEXPAND, M);
}
//----------------------------------------------------------------------------
void albaGUI::PicButton(int id, const char *pictureId, albaString tooltip)
{
	int w_id = GetWidgetId(id);
	albaGUIPicButton *btn = new albaGUIPicButton(m_Widget, pictureId, w_id, this);
	if (!tooltip.IsEmpty())
		btn->SetToolTip(tooltip.GetCStr());
	CurrentSizer()->Add(btn, 0, wxEXPAND, 0);
}
//----------------------------------------------------------------------------
void albaGUI::SetPicButtonPicture(int id, const char *pictureId)
{
	for (int i = MINID; i <= (*GetALBAWidgetId()); i++)
	{
		if (m_WidgetTableID[i - MINID] == id)
		{
			if (albaGUIPicButton *btn = dynamic_cast<albaGUIPicButton *>(m_Widget->FindWindow(i)))
				btn->SetBitmap(pictureId, i);
		}
	}
}

//----------------------------------------------------------------------------
void albaGUI::ButtonAndHelp(int firstID, int secondID, const char* label1, albaString tooltip, GUI_WIDTH_MODE widthMode)
{
	int w = DataWidth(FW - 20, -1);
	int w_idFirst = GetWidgetId(firstID);
	int w_idSecond = GetWidgetId(secondID);

	albaGUIButton *b1 = new albaGUIButton(m_Widget, w_idFirst, label1, dp, wxSize(w, BH));
	b1->SetValidator(albaGUIValidator(this, w_idFirst, b1));
	b1->SetFont(*m_Font);
	if (!tooltip.IsEmpty())
		b1->SetToolTip(tooltip.GetCStr());

	albaGUIPicButton *b2 = new albaGUIPicButton(m_Widget, "BUTTON_HELP", secondID, this, 4);
	b2->SetValidator(albaGUIValidator(this, w_idSecond, b2));
	b2->SetFont(*m_Font);

	wxBoxSizer *sizer = new wxBoxSizer(wxHORIZONTAL);
	sizer->Add(b1, widthMode == GUI_EXPAND_WIDTH ? 1 : 0);
	sizer->Add(b2, 0);
	AddLine(sizer, widthMode);
}
//----------------------------------------------------------------------------
void albaGUI::MultipleButtons(int numButtons, int numColumns, std::vector<int> &ids, std::vector<const char*> &labels, GUI_WIDTH_MODE widthMode)
{
	std::vector<int> w_ids;
	std::vector<albaGUIButton *> button_list;
	for (int i = 0; i < ids.size(); i++)
	{
		w_ids.push_back(GetWidgetId(ids[i]));
		button_list.push_back(new albaGUIButton(m_Widget, w_ids[i], labels[i], dp, wxSize(DataWidth(FW / numColumns, -1), BH)));
		button_list[i]->SetValidator(albaGUIValidator(this, w_ids[i], button_list[i]));
		button_list[i]->SetFont(*m_Font);
	}

	int rows = numButtons / numColumns;
	wxFlexGridSizer *fgSizer = new wxFlexGridSizer(rows, numColumns, 1, 1);
	for (int i = 0; i < button_list.size(); i++)
	{
		fgSizer->Add(button_list[i], 0, widthMode == GUI_EXPAND_WIDTH ? wxEXPAND : 0);
	}

	if (widthMode == GUI_EXPAND_WIDTH)
		for (int c = 0; c < numColumns; c++)
			fgSizer->AddGrowableCol(c, 1);
	AddLine(fgSizer, widthMode);
}
//----------------------------------------------------------------------------
void albaGUI::MultipleImageButtons(int numButtons, int numColumns, std::vector<int> &ids, std::vector<const char*> &labels, std::vector<const char*> &images, GUI_WIDTH_MODE widthMode)
{
	std::vector<int> w_ids;
	std::vector<albaGUIPicButton *> button_list;
	for (int i = 0; i < ids.size(); i++)
	{
		w_ids.push_back(GetWidgetId(ids[i]));

		albaGUIPicButton *btn = new albaGUIPicButton();
		wxBitmap bitmap = albaGetBitmap(images[i]);

		btn->Create(m_Widget, w_ids[i], bitmap, wxDefaultPosition, wxSize(DataWidth(FW / numColumns, -1), bitmap.GetHeight()));
		btn->SetBitmapLabel(bitmap);
		btn->SetFont(*m_Font);
		btn->Refresh();
		btn->SetValidator(albaGUIValidator(this, w_ids[i], btn));

		wxString tooltip = labels[i];

		if (!tooltip.IsEmpty())
			btn->SetToolTip(tooltip);

		button_list.push_back(btn);
	}

	int rows = numButtons / numColumns;
	wxFlexGridSizer *fgSizer = new wxFlexGridSizer(rows, numColumns, 1, 1);
	for (int i = 0; i < button_list.size(); i++)
	{
		fgSizer->Add(button_list[i], 0, widthMode == GUI_EXPAND_WIDTH ? wxEXPAND : 0);
	}

	if (widthMode == GUI_EXPAND_WIDTH)
		for (int c = 0; c < numColumns; c++)
			fgSizer->AddGrowableCol(c, 1);
	AddLine(fgSizer, widthMode);
}
//----------------------------------------------------------------------------
void albaGUI::OkCancel()
{
	albaGUIButton *b1 = new albaGUIButton(m_Widget, ID_GUI_OK, "Ok", dp, wxSize(FW / 2, BH));
	b1->SetValidator(albaGUIValidator(this, ID_GUI_OK, b1));
	b1->SetFont(*m_Font);

	albaGUIButton *b2 = new albaGUIButton(m_Widget, ID_GUI_CANCEL, "Cancel", dp, wxSize(FW / 2, BH));
	b2->SetValidator(albaGUIValidator(this, ID_GUI_CANCEL, b2));
	b2->SetFont(*m_Font);

	wxBoxSizer *sizer = new wxBoxSizer(wxHORIZONTAL);
	sizer->Add(b1, 0);
	sizer->Add(b2, 0);
	AddSizer(sizer, 0, wxALL, M);
}

//----------------------------------------------------------------------------
albaGUIListBox *albaGUI::ListBox(int id, albaString label, int height, albaString tooltip, bool horizontalScroll, int width, GUI_WIDTH_MODE widthMode) //<*> togliere direction
{
	if (width < 0)
		width = (label == "") ? FW : DW;

	int w_id = GetWidgetId(id);
	wxListBox *lb = new wxListBox(m_Widget, w_id, dp, wxSize(width, height), 0, NULL, (horizontalScroll ? wxLB_HSCROLL : 0) | m_EntryStyle);  
	lb->SetValidator(albaGUIValidator(this, w_id, lb));
	lb->SetFont(*m_Font);
	if (tooltip != "") lb->SetToolTip(tooltip.GetCStr());

	if (label == "")
	{
		AddLine(lb, widthMode);
	}
	else
	{
		wxStaticText *lab = new wxStaticText(m_Widget, GetWidgetId(id), label.GetCStr(), dp, wxSize(LabelWidth(LW), LH), wxALIGN_RIGHT | wxST_NO_AUTORESIZE);
		if (m_UseBackgroundColor)
			lab->SetBackgroundColour(albaToWxColour(m_BackgroundColor));
		lab->SetFont(*m_Font);
		if (tooltip != "")
			lab->SetToolTip(tooltip.GetCStr());

		wxBoxSizer *sizer = new wxBoxSizer(wxHORIZONTAL);
		sizer->Add(lab, 0, wxRIGHT, LM);
		sizer->Add(lb, 0, wxRIGHT, HM);
		AddLine(sizer, widthMode);
	}

	albaGUIListBox *listBox = new albaGUIListBox(this, w_id);
	m_ListBoxes.push_back(listBox);
	return listBox;
}
//----------------------------------------------------------------------------
albaGUITable *albaGUI::Table(int id, int numColumns, const albaString columns[], int height, bool fillHeight)
{
	int w_id = GetWidgetId(id);
	albaGUITable *table = new albaGUITable(this, w_id, numColumns, columns, height);
	wxWindow *widget = wxWindow::FindWindowById(w_id, m_Widget);
	widget->SetFont(*m_Font);
	if (m_RowSizer)
		m_RowSizer->Add(widget, 1, wxALL | wxEXPAND, M);
	else
		LineSizer()->Add(widget, fillHeight ? 1 : 0, wxALL | wxEXPAND, M);
	m_Tables.push_back(table);
	return table;
}

//----------------------------------------------------------------------------
albaGUICheckListBox* albaGUI::CheckList(int id, albaString labelText, int height, albaString tooltipText, GUI_WIDTH_MODE widthMode)
{
	wxString label = labelText.GetCStr();
	wxString tooltip = tooltipText.GetCStr();
	int width = (label == "") ? FW : DW;
	albaGUICheckListBox *checkList = new albaGUICheckListBox(this, GetWidgetId(id), width, height);
	m_CheckListBoxes.push_back(checkList);
	wxWindow *clb = checkList->GetWindow();
	if (tooltip != "")
		clb->SetToolTip(tooltip);

	if (label == "")
	{
		AddLine(clb, widthMode, wxALL, LM);
	}
	else
	{
		wxStaticText *lab = new wxStaticText(m_Widget, GetWidgetId(id), label, dp, wxSize(LabelWidth(LW), LH), wxALIGN_RIGHT | wxST_NO_AUTORESIZE);
		if (m_UseBackgroundColor)
			lab->SetBackgroundColour(albaToWxColour(m_BackgroundColor));
		lab->SetFont(*m_Font);
		if (tooltip != "")
			lab->SetToolTip(tooltip);

		wxBoxSizer *sizer = new wxBoxSizer(wxHORIZONTAL);
		sizer->Add(lab, 0, wxRIGHT, LM);
		sizer->Add(clb, 0, wxRIGHT, HM);
		AddLine(sizer, widthMode);
	}

	return checkList;
}

//----------------------------------------------------------------------------
void albaGUI::VectorN(int id, albaString labelText, double *var, int num_elem, double min, double max, int decimal_digit, albaString tooltipText, GUI_WIDTH_MODE widthMode)
{
	wxString label = labelText.GetCStr();
	wxString tooltip = tooltipText.GetCStr();
	// if the label is empty the available space for widget is FW (full width)
	// if label is non empty the available space for widget is DW = FW-LW (full width minus label width) 
	int space = (label == "") ? FW : DW;

	// the space available for widget is divided in num_elem pieces
	// and widgetS ARE placed in each piece 
	int w = space / num_elem - M;

	wxBoxSizer *sizer = new wxBoxSizer(wxHORIZONTAL);
	if (label != "")
	{
		wxStaticText *lab = new wxStaticText(m_Widget, GetWidgetId(id), label, dp, wxSize(LabelWidth(LW), LH), wxALIGN_RIGHT | wxST_NO_AUTORESIZE);
		if (m_UseBackgroundColor)
			lab->SetBackgroundColour(albaToWxColour(m_BackgroundColor));
		lab->SetFont(*m_Font);
		sizer->Add(lab, 0, wxRIGHT, LM);
	}
	for (int i = 0; i < num_elem; i++)
	{
		int w_id = GetWidgetId(id);
		wxTextCtrl *tex = new wxTextCtrl(m_Widget, w_id, "", dp, wxSize(w, LH), m_EntryStyle);
		tex->SetFont(*m_Font);
		tex->SetValidator(albaGUIValidator(this, w_id, tex, &var[i], min, max, decimal_digit));
		if (tooltip != "")
			tex->SetToolTip(tooltip);
		sizer->Add(tex, 0, wxRIGHT, HM);
	}
	AddLine(sizer, widthMode, wxEXPAND, M);
}
//----------------------------------------------------------------------------
void albaGUI::VectorN(int id, albaString labelText, int *var, int num_elem, int min, int max, albaString tooltipText, GUI_WIDTH_MODE widthMode)
{
	wxString label = labelText.GetCStr();
	wxString tooltip = tooltipText.GetCStr();
	// if the label is empty the available space for widget is FW (full width)
	// if label is non empty the available space for widget is DW = FW-LW (full width minus label width) 
	int space = (label == "") ? FW : DW;

	// the space available for widget is divided in num_elem pieces
	// and widgetS ARE placed in each piece 
	int w = space / num_elem - M;

	wxBoxSizer *sizer = new wxBoxSizer(wxHORIZONTAL);
	if (label != "")
	{
		wxStaticText *lab = new wxStaticText(m_Widget, GetWidgetId(id), label, dp, wxSize(LabelWidth(LW), LH), wxALIGN_RIGHT | wxST_NO_AUTORESIZE);
		if (m_UseBackgroundColor)
			lab->SetBackgroundColour(albaToWxColour(m_BackgroundColor));
		lab->SetFont(*m_Font);
		sizer->Add(lab, 0, wxRIGHT, LM);
	}

	for (int i = 0; i < num_elem; i++)
	{
		int w_id = GetWidgetId(id);
		wxTextCtrl *tex = new wxTextCtrl(m_Widget, w_id, "", dp, wxSize(w, LH), m_EntryStyle);
		tex->SetFont(*m_Font);
		tex->SetValidator(albaGUIValidator(this, w_id, tex, &var[i], min, max));
		if (tooltip != "")
			tex->SetToolTip(tooltip);
		sizer->Add(tex, 0, wxRIGHT, HM);
	}

	AddLine(sizer, widthMode, wxEXPAND, M);
}

//----------------------------------------------------------------------------
void albaGUI::RollOut(int id, albaString title, albaGUI *roll_gui, bool rollOutOpen)
{
	int w_id = GetWidgetId(id);
	albaGUIRollOut *roll = new albaGUIRollOut(this, title, roll_gui, w_id, rollOutOpen);
	roll->SetListener(this);
}
//----------------------------------------------------------------------------
void albaGUI::RollOutOpenClose(int id, bool open)
{
	int w_id = GetWidgetId(id);
	for (wxWindowList::compatibility_iterator node = m_Widget->GetChildren().GetFirst(); node; node = node->GetNext())
	{
		albaGUIRollOut *roll = dynamic_cast<albaGUIRollOut *>(node->GetData());
		if (roll && roll->GetId() == w_id)
			roll->RollOut(open);
	}
}

//----------------------------------------------------------------------------
void albaGUI::DisableRecursive()
{
	DisableRecursive(m_Widget);
	Update();
}

//----------------------------------------------------------------------------
void albaGUI::DisableRecursive(wxWindow* parent)
{
	parent->Disable();
	wxWindowList& children = parent->GetChildren();
	for (wxWindowList::iterator it = children.begin(); it != children.end(); ++it)
	{
		wxWindow* child = *it;
		DisableRecursive(child); // Recursive call
	}
}


//----------------------------------------------------------------------------
void albaGUI::Reparent(wxWindow *parent)
{
	assert(parent);
	m_Widget->Reparent(parent);
	FitGui();
	Update();
	Show(true);
}
//----------------------------------------------------------------------------
void albaAddMenuItem(wxMenu *menu, int id, const char *label, char **icon)
{
	int osVersion;
	wxGetOsVersion(&osVersion);

	//menu icons does not work on this version of wxwindows under winxp
	if (icon != NULL && osVersion > 5)
	{
		wxMenuItem *menuItem = new wxMenuItem(menu, id, label, label);
		menuItem->SetBitmap(wxImage(icon));
		menu->Append(menuItem);
		menu->UpdateUI();
	}
	else
	{
		menu->Append(id, label, (wxMenu *)NULL, label);
	}
}

//----------------------------------------------------------------------------
int* albaGUI::GetALBAWidgetId()
{
	static int ALBAWidgetId = MINID;
	return &ALBAWidgetId;
}
//----------------------------------------------------------------------------
int albaGUI::GetWidgetId(int mod_id)
{
	int *ALBAWidgetId = GetALBAWidgetId();
	(*ALBAWidgetId)++;
	m_WidgetTableID[(*ALBAWidgetId) - MINID] = mod_id;
	return (*ALBAWidgetId);
}

//----------------------------------------------------------------------------
void albaGUI::BoolGrid(int numRows, int numColumns, std::vector<int> &ids, std::vector<const char*> &labelsRows,std::vector<const char*> &labelsColumns, int *var, albaString tooltip /* = "" */ )
{
  std::vector<int> w_ids;
  std::vector<wxCheckBox *> check_list;
  for(int i=0; i< ids.size(); i++)
  {
    w_ids.push_back(GetWidgetId(ids[i]));
    check_list.push_back(new wxCheckBox(m_Widget, w_ids[i], "" ,dp, wxSize(FW/(numColumns+1),BH),m_EntryStyle ));
    check_list[i]->SetValidator( albaGUIValidator(this,w_ids[i],check_list[i],&(var[i])));
    check_list[i]->SetFont(*m_Font);
  }

  wxStaticText* div = new wxStaticText(m_Widget, -1, "",dp, wxSize(-1, LH), wxALIGN_RIGHT | wxST_NO_AUTORESIZE);

  wxFlexGridSizer *fgSizer=  new wxFlexGridSizer( numRows+1, numColumns+1, 1, 1 );
  
  fgSizer->Add(div);//ad the position 0,0 an empty cell

  for (int i=0;i<labelsColumns.size();i++)
  {
    const char *a = labelsColumns[i];
    wxStaticText* lab = new wxStaticText(m_Widget, -1, labelsColumns[i],dp, wxSize(FW/(numColumns+1),LH), wxALIGN_LEFT);
    fgSizer->Add(lab);
  }

  for(int i = 0,j=0,k=0; i < (numColumns+1)*numRows; i++)
  {
    if (i%(numColumns+1)!=0)
    {
    	fgSizer->Add(check_list[j]);
      j++;
    }
    else//Add label of rows
    {
      const char *a = labelsRows[k];
      wxStaticText* lab = new wxStaticText(m_Widget, -1, labelsRows[k],dp, wxSize(FW/(numColumns+1),LH), wxALIGN_LEFT);
      fgSizer->Add(lab);
      k++;
    }
  }

  AddSizer(fgSizer,0,wxALL, M);
}
