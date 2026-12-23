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
#ifndef __albaGUI_H__
#define __albaGUI_H__
//----------------------------------------------------------------------------
// Include:
//----------------------------------------------------------------------------

#include "albaDecl.h"
#include "albaGUIDecl.h"
#include "albaColor.h"
#include "albaEvent.h"
#include "albaObserver.h"
#include <map>
#include <vector>


//----------------------------------------------------------------------------
// class forward :
//----------------------------------------------------------------------------
class albaGUIFloatSlider;
class albaGUICheckListBox;
class albaGUIListBox;
class albaGUIComboBox;
class albaGUISlider;
class albaGUITable;
class albaGUIImage;
class albaGUICrossIncremental;
class albaGUILutSlider;
class albaGUIWX;
class wxWindow;
class wxSizer;
class wxBoxSizer;
class wxFont;


#ifdef ALBA_USE_VTK //:::::::::::::::::::::::::::::::::
class vtkLookupTable;
#endif             //:::::::::::::::::::::::::::::::::


#ifdef ALBA_EXPORTS
#include "albaDllMacros.h"
EXPORT_STL_MAP(ALBA_EXPORT, int, int);
#endif


/**  \par implementation details:
ALBAWidgetId is a counter that holds the last generated widget_ID.
It is used and incremented by GetWidgetId.
\sa GetWidgetId GetModuleId ALBAWidgetId m_WidgetTableID
*/
//extern "C" int ALBAWidgetId;

//----------------------------------------------------------------------------
// Constants :
//----------------------------------------------------------------------------
#pragma warning(push)
#pragma warning (disable:4005)

#define MININT    -2147483647-1
#define MAXINT     2147483647
#define MINFLOAT  -1.0e+38F
#define MAXFLOAT   1.0e+38F
#define MINDOUBLE -1.0e+299
#define MAXDOUBLE 1.0e+299
#pragma warning(pop)

//----------------------------------------------------------------------------
// Constants to be used with albaGUI::GetMetrics()
//----------------------------------------------------------------------------
enum GUI_CONSTANTS
{
  GUI_ROW_MARGIN,
  GUI_LABEL_MARGIN,
  GUI_WIDGET_MARGIN,
  GUI_LABEL_HEIGHT,
  GUI_BUTTON_HEIGHT,
  GUI_LABEL_WIDTH,
  GUI_WIDGET_WIDTH,
  GUI_FULL_WIDTH,
  GUI_DATA_WIDTH,
  GUI_HOLDER_WIDTH,
};

/** Width of a widget: the fixed width of the gui, or at least that width and growing with the panel */
enum GUI_WIDTH_MODE
{
  GUI_FIXED_WIDTH = 0,
  GUI_EXPAND_WIDTH,
};
//----------------------------------------------------------------------------
// albaGUI :
/**  albaGUI is a panel with function to easily create GUI.
The user calls function like Vector,String,Color ecc.. .
albaGUI take care of: 
- creating and Layout the widgets,
- filter and validate user input, widget are constrained in range and type. 
- manage widget initialization user variables updates. 
- notify the user of gui-events by sending albaEvents to a albaObserver.

\par implementation details:
On creation of widget, the user passes an ID that will be
used by the widget when sending notification back. 
One command may cause the creation of more than one widget, ex:
the Vector create 3 wxTextCtrl, and I can't use the same ID for every widget.
So user-ID are translated into widgets-ID using 
two member functions : GetModuleID and GetWidgetId. GetWidgetId increments an internal ID_counter.
\sa GetWidgetId GetModuleId ALBAWidgetId m_WidgetTableID
*/
//----------------------------------------------------------------------------
class ALBA_EXPORT albaGUI: public albaObserver
{
public:
           albaGUI(albaObserver *listener);
  virtual ~albaGUI();
    
  /** Set the Listener that will receive event-notification, the Listener can be changed any time  */
  void SetListener(albaObserver *listener)   {m_Listener = listener;}; 

  /** The widgets created between BeginRow and EndRow are placed on one line, left to right.
    Inside a row the labels and the buttons take their natural width, the widgets in GUI_FIXED_WIDTH
    their minimum width, and the widgets in GUI_EXPAND_WIDTH share the free width. */
  void BeginRow();
  void EndRow();

  /** Empty space that takes the free width of a row, to push the next widgets to the right */
  void FlexibleSpace();

  /** Empty space of the given size: horizontal inside a row, vertical otherwise */
  void FixedSpace(int size);

  /** Leave an empty space of the given width at the end of the last line, when that line is a row
    (e.g. for the size grip in the corner of a dialog) */
  void ReserveLastLineEnd(int width);

  /** Set the background color of the labels added afterwards */
  void SetBackgroundColor(const albaColor &color);

  /** The labels added afterwards have the default background color */
  void ResetBackgroundColor();

  /** The widgets created between BeginGroup and EndGroup are placed, one under the other, in a box with a title.
    Groups can be nested and placed in a row. The id is needed only to change the title with SetGroupTitle. */
  void BeginGroup(albaString title, int id = -1);
  void EndGroup();

  /** Change the title of the group created with that id */
  void SetGroupTitle(int id, albaString title);

  /** Image read from a file, mirrored left to right if mirror is true; the gui deletes it */
  albaGUIImage *Image(albaString fileName, bool mirror = false);

  /** Separator widget. */
	void Divider(bool showLine = false);
	
	/** Label widget. */
  void Label(albaString label,bool bold = false, bool multiline = false);

  /** Label widget with the given text color. */
  void Label(albaString label, const albaColor &textColor, bool bold = false);

  /** Label widget. */
  void Label(albaString *var ,bool bold = false, bool multiline = false);

  /** Double label widget. */
	void Label(albaString label1,albaString label2, bool bold_label = false, bool bold_var = false, double customSizer = 1.0, GUI_WIDTH_MODE widthMode = GUI_FIXED_WIDTH);

  /** Double label widget. */
  void Label(albaString label1,albaString *var, bool bold_label = false, bool bold_var = false, bool multiline = false, double customSizer = 1.0, GUI_WIDTH_MODE widthMode = GUI_FIXED_WIDTH);

  /** Double label widget with an id, so that Enable(id) greys it out. */
  void Label(int id, const char *label1, albaString *var, bool bold_label = false, bool bold_var = false, bool multiline = false, double customSizer = 1.0, GUI_WIDTH_MODE widthMode = GUI_FIXED_WIDTH);

	/** Hint Box widget. */
	void HintBox(int id, albaString label, albaString title = "Hint", int mode = 0 /*0=Hint (default), 1=Info, 2=Warning*/, bool showIcon = true, GUI_WIDTH_MODE widthMode = GUI_FIXED_WIDTH);

  /** String entry widget. */
  void String(int id,albaString label,albaString *var, albaString tooltip = "", bool multiline = false, bool password = false, bool interactive = false, double customSizer = 1.0, GUI_WIDTH_MODE widthMode = GUI_FIXED_WIDTH);

  /** Read-only string widget: shows var, the user cannot change it. */
  void ReadOnlyString(int id, albaString label, albaString *var, bool multiline = false, GUI_WIDTH_MODE widthMode = GUI_FIXED_WIDTH);
  
  /** Integer entry widget. */
  void Integer(int id,albaString label,int *var, int min = MININT, int max = MAXINT, albaString tooltip = "", bool labelAlwaysEnable = false, double customSizer = 1.0, GUI_WIDTH_MODE widthMode = GUI_FIXED_WIDTH);

  /** Float entry widget. */
  void Float(int id,albaString label,float *var, float min = MINFLOAT, float max = MAXFLOAT, int flag=0, int decimal_digit = -1, albaString tooltip = "", double customSizer = 1.0, GUI_WIDTH_MODE widthMode = GUI_FIXED_WIDTH);

  /** Double entry widget. */
  void Double(int id,albaString label,double *var, double	min = MINDOUBLE, double max = MAXDOUBLE, int decimal_digit = -1, albaString tooltip = "", bool labelAlwaysEnable = false, double customSizer = 1.0, albaColor *fontColor = NULL, GUI_WIDTH_MODE widthMode = GUI_FIXED_WIDTH);

  /** Integer vector3 entry widget. */
  void Vector(int id,albaString label, int var[3], int min = MININT, int max = MAXINT, albaString tooltip = "", albaColor *bg_colour = NULL, GUI_WIDTH_MODE widthMode = GUI_FIXED_WIDTH);

  /** Integer vector3 entry widget. */
  void Vector(int id,albaString label, int var[3], int minx, int maxx, int miny, int maxy, int minz, int maxz, albaString tooltip = "", albaColor *bg_colour = NULL, GUI_WIDTH_MODE widthMode = GUI_FIXED_WIDTH);

  /** Float vector3 entry widget. */
  void Vector(int id,albaString label, float var[3], float min = MINFLOAT, float max = MAXFLOAT, int decimal_digit = -1, albaString tooltip = "", albaColor *bg_colour = NULL, GUI_WIDTH_MODE widthMode = GUI_FIXED_WIDTH);

  /** Float vector3 entry widget. */
  void Vector(int id,albaString label, float var[3], float minx, float maxx, float miny, float maxy, float minz, float maxz, int decimal_digit = -1, albaString tooltip = "", albaColor *bg_colour = NULL, GUI_WIDTH_MODE widthMode = GUI_FIXED_WIDTH);

  /** Double vector3 entry widget. */
  void Vector(int id,albaString label, double var[3], double min = MINFLOAT, double max = MAXFLOAT, int decimal_digit = -1, albaString tooltip = "", albaColor *bg_colour = NULL, GUI_WIDTH_MODE widthMode = GUI_FIXED_WIDTH);

  /** Double vector3 entry widget. */
  void Vector(int id,albaString label, double var[3], double minx, double maxx, double miny, double maxy, double minz, double maxz, int decimal_digit = -1, albaString tooltip = "", albaColor *bg_colour = NULL, GUI_WIDTH_MODE widthMode = GUI_FIXED_WIDTH);

  /** Double vectorN entry widget. */
  void VectorN(int id,albaString label, double *var, int num_elem = 3, double min = MINFLOAT, double max = MAXFLOAT, int decimal_digit = -1, albaString tooltip = "", GUI_WIDTH_MODE widthMode = GUI_FIXED_WIDTH);
  
  /** Int vectorN entry widget. */
  void VectorN(int id,albaString label, int *var,int num_elem = 3,int min = MININT, int max = MAXINT, albaString tooltip = "", GUI_WIDTH_MODE widthMode = GUI_FIXED_WIDTH);

  /** Checkbutton widget. */
  void Bool(int id, albaString label, int *var, int flag = 0, albaString tooltip = "", GUI_WIDTH_MODE widthMode = GUI_FIXED_WIDTH);

  /** Checkbutton grid widget. */
  void BoolGrid(int numRows, int numColumns, std::vector<int> &ids, std::vector<const char*> &labelsRows,std::vector<const char*> &labelsColumns, int *var, albaString tooltip = ""	);

  /** RadioBox widget: the choices are placed in dim columns. */
  void Radio(int id,albaString label, int *var, int numchoices = 0, const albaString choices[] = NULL, int dim = 1, albaString tooltip = "", GUI_WIDTH_MODE widthMode = GUI_FIXED_WIDTH);

	/** Radiobutton widget. */
	void RadioButton(int id, albaString label, int selected=true, albaString tooltip = "");

  /** Combo widget. */
  albaGUIComboBox *Combo(int id,albaString label, int *var, int numchoices = 0, const albaString choices[] = NULL, albaString tooltip = "", double customSizer = 1.0, GUI_WIDTH_MODE widthMode = GUI_FIXED_WIDTH);

  /** File open dialog widget. */
  void FileOpen(int id,albaString label,albaString *var, const albaString wildcard = "", albaString tooltip = "", GUI_WIDTH_MODE widthMode = GUI_FIXED_WIDTH);

  /** File save dialog widget. */
  void FileSave(int id,albaString label,albaString *var, const albaString wildcard = "", albaString tooltip = "", bool enableTextCtrl = true, GUI_WIDTH_MODE widthMode = GUI_FIXED_WIDTH);

  /** Dir Open dialog widget. */
  void DirOpen(int id,albaString label,albaString *var, albaString tooltip = "", GUI_WIDTH_MODE widthMode = GUI_FIXED_WIDTH);

  /** Color dialog widget. */
  void Color(int id,albaString label,albaColor *var, albaString tooltip = "", GUI_WIDTH_MODE widthMode = GUI_FIXED_WIDTH);

  #ifdef ALBA_USE_VTK //:::::::::::::::::::::::::::::::::
  /** LookupTable dialog widget. */
  void Lut(int id,albaString label,vtkLookupTable *lut, GUI_WIDTH_MODE widthMode = GUI_FIXED_WIDTH);

  /** Show the lookup table lut in the LookupTable widget id, e.g. after it changed */
  void SetLut(int id, vtkLookupTable *lut);
  #endif //:::::::::::::::::::::::::::::::::

  /** Button widget. */
  void Button(int id,albaString button_text,albaString label="", albaString tooltip="", GUI_WIDTH_MODE widthMode = GUI_FIXED_WIDTH); 
  
  /** Button widget with variable label. */
  void Button(int id,albaString *label,albaString button_text, albaString tooltip="", GUI_WIDTH_MODE widthMode = GUI_FIXED_WIDTH); 

	/** Widget with 4 buttons and a text array disposed like a cross.*/
  albaGUICrossIncremental *CrossIncremental(int id,const char* label, double *stepVariable, double *topBottomVariable, double *leftRightVariable, int modality ,albaString tooltip ="", bool boldLabel = true, bool comboStep = false, int digits = -1, albaString *buttonUpDown_text = NULL, albaString *buttonLeftRight_text = NULL);

  /** two generic Buttons widget. */
  void TwoButtons(int firstID, int secondID, const char* label1, const char* label2, GUI_WIDTH_MODE widthMode = GUI_FIXED_WIDTH);

	/** Double entry widget and two generic Buttons widget. */
	void DoubleUpDown(int labelID, int firstID, int secondID, albaString label, double *var, double	min = MINDOUBLE, double max = MAXDOUBLE, int decimal_digit = -1, albaString tooltip = "", bool labelAlwaysEnable = false, GUI_WIDTH_MODE widthMode = GUI_FIXED_WIDTH);
	
	/** Button showing a picture of the picture factory (see albaPics.h), followed by a label */
	void ImageButton(int id, const char* label, const char *pictureId, albaString tooltip);

	/** Button showing a picture of the picture factory (see albaPics.h), without label: inside a row it takes the size of the picture */
	void PicButton(int id, const char *pictureId, albaString tooltip = "");

	/** Change the picture of the buttons created by PicButton with the given id */
	void SetPicButtonPicture(int id, const char *pictureId);

	/** two generic Buttons widget. */
	void ButtonAndHelp(int firstID, int secondID, const char* label1, albaString tooltip = "", GUI_WIDTH_MODE widthMode = GUI_FIXED_WIDTH);

  /** Multiple Generic Buttons widget. */
  void MultipleButtons(int numButtons, int numColumns, std::vector<int> &ids, std::vector<const char*> &labels, GUI_WIDTH_MODE widthMode = GUI_FIXED_WIDTH);

	/** Multiple Image Buttons widget. */
	void MultipleImageButtons(int numButtons, int numColumns, std::vector<int> &ids, std::vector<const char*> &labels, std::vector<const char*> &images, GUI_WIDTH_MODE widthMode = GUI_FIXED_WIDTH);
	
	/** Ok-Cancel Button widget. */
  void OkCancel();

  /** Integer slider widget. With stepButtons a "<" and a ">" button move the slider by one step. */
	albaGUISlider *Slider(int id, albaString label, int *var,int min = MININT, int max = MAXINT, albaString tooltip = "",bool showText=true, GUI_WIDTH_MODE widthMode = GUI_FIXED_WIDTH, bool stepButtons = false);

  /** Float slider widget. With stepButtons a "<" and a ">" button move the slider by one step. */
  albaGUIFloatSlider *FloatSlider(int id, albaString label, double *var,double min, double max, albaString tooltip = "", bool textBoxEnable = true, GUI_WIDTH_MODE widthMode = GUI_FIXED_WIDTH, bool stepButtons = false);

  /** Float slider widget.*/
  albaGUIFloatSlider *FloatSlider(int id, double *var, double min, double max, albaString minLab, albaString maxLab, albaString tooltip = "", bool textBoxEnable = true, GUI_WIDTH_MODE widthMode = GUI_FIXED_WIDTH);

  /** Checked listbox widget. */
  albaGUICheckListBox *CheckList(int id, albaString label = "", int height = 60, albaString tooltip = "", GUI_WIDTH_MODE widthMode = GUI_FIXED_WIDTH);

  /** Listbox widget. */
	albaGUIListBox *ListBox(int id, albaString label = "", int height = 60, albaString tooltip = "", bool horizontalScroll = false, int width = -1, GUI_WIDTH_MODE widthMode = GUI_FIXED_WIDTH);

  /** Table widget: read-only rows of text in numColumns columns, with the given headers, as wide as the gui.
    With fillHeight the table takes the free height of the gui (add the gui to its parent with a proportion). */
	albaGUITable *Table(int id, int numColumns, const albaString columns[], int height = 200, bool fillHeight = false);

  /** Create a roll out gui.*/
  void RollOut(int id, albaString title, albaGUI *roll_gui, bool rollOutOpen = true);

  /** Open or close the roll out gui id */
  void RollOutOpenClose(int id, bool open);

  /** Add a gui to the current row or line of this gui; with a proportion it takes the free space of a row */
  void AddGui(albaGUI *gui, int proportion = 0);

  /** Add a lut slider to the current row or line of this gui; with a proportion it takes the free space of a row */
  void Add(albaGUILutSlider *slider, int proportion = 0);

  /** Remove a gui added with AddGui: it is hidden, not deleted. Return false if it was not in this gui. */
  bool Remove(albaGUI *gui);

  /** Remove a lut slider added with Add: it is hidden, not deleted. Return false if it was not in this gui. */
  bool Remove(albaGUILutSlider *slider);

  /** Recalculate 'this' Gui Size and MinSize considering the space required by the children widgets.
      FitGui is called implicitly when a gui is inserted in a albaGUIHolder or albaGUIPanel.
      FitGui must call explicitly when children widget are changed dynamically. */
  void FitGui();

  /** Fit this gui, the guis containing it and the scrollbar of the scrolled panel holding them.
      AddGui and Remove call it, Show fits the parents: call it explicitly only when the widgets of the gui change in another way. */
  void FitGuiAndParents();

  /** Show or hide the gui, then fit the guis containing it, so that a sub gui shown or hidden (e.g. by a roll out) resizes them.
    Return true if the gui was shown or hidden, false if it already was. */
  bool Show(bool show = true);

  /** Return true if the gui is shown */
  bool IsShown();

  /** Give the keyboard focus to the gui itself, not to one of its widgets */
  void SetFocus();

	/** Update gui widget. */
  void Update();
  
	/** Enable/Disable gui widget. */
  void Enable(int mod_id, bool enable);

  /** Enable or disable the whole gui. */
  void Enable(bool enable);

  /** Set the tooltip of the widgets with the given id */
  void SetToolTip(int mod_id, albaString tooltip);

  /** Return true if the Ok button of the gui exists and is enabled */
  bool IsOkEnabled();

  /** Return the height the gui needs to show all its widgets */
  int GetBestHeight();

  /** Place the gui at the given position and size inside its parent; the size becomes its minimum size */
  void PlaceAt(int x, int y, int width, int height);

  /** Return the measure used to layout the widgets - pass one of the GUI_xxx constants. */
  int GetMetrics( int id); 

  void OnEvent(albaEventBase *alba_event);

  /**  \par implementation details:
  GetWidgetId is used to obtain a new/unique widget_ID. 
  As a side effect a new pair widget_ID->module_ID is stored in m_WidgetTableID
  \sa GetWidgetId GetModuleId ALBAWidgetId m_WidgetTableID
  */
  int GetWidgetId(int mod_id);

  int* GetALBAWidgetId();

	void DisableRecursive();

protected:
  friend class albaGUIWX;
  friend ALBA_EXPORT wxWindow *albaGUIWindow(albaGUI *gui);
  friend ALBA_EXPORT void albaGUIAddWindow(albaGUI *gui, wxWindow *window, int proportion, int flag, int border);
  friend ALBA_EXPORT void albaGUIAddSizer(albaGUI *gui, wxSizer *sizer, int proportion, int flag, int border);
  friend ALBA_EXPORT bool albaGUIRemoveWindow(albaGUI *gui, wxWindow *window);
  friend ALBA_EXPORT void albaGUIReparent(albaGUI *gui, wxWindow *parent);
  friend ALBA_EXPORT wxFont &albaGUIFont(albaGUI *gui);
  friend ALBA_EXPORT wxFont &albaGUIBoldFont(albaGUI *gui);


  /** Add a wx window to the current row or line: it is reparented on the gui and shown */
  void AddWindow(wxWindow *window, int proportion, int flag, int border);

  /** Add a wx sizer to the current row or line */
  void AddSizer(wxSizer *sizer, int proportion, int flag, int border);

  /** Remove a wx window from the gui: it is hidden and moved to the frame */
  bool RemoveWindow(wxWindow *window);

  /** Place the gui on a different parent window, and perform the required Resize/Stretch/ and Show */
  void Reparent(wxWindow *parent);

  /** The fonts of the labels */
  wxFont &GetBoldFont();
  wxFont &GetGuiFont();

  /** Fit the guis containing this gui and the scrollbar of the first scrolled panel holding them */
  void FitParents();

  std::vector<albaGUIListBox *> m_ListBoxes; ///< lists created by ListBox(), deleted with the GUI
  std::vector<albaGUIComboBox *> m_ComboBoxes; ///< combos created by Combo(), deleted with the GUI
  std::vector<albaGUICheckListBox *> m_CheckListBoxes; ///< lists created by CheckList(), deleted with the GUI
  std::vector<albaGUITable *> m_Tables; ///< tables created by Table(), deleted with the GUI
  std::vector<albaGUISlider *> m_Sliders; ///< sliders created by Slider(), deleted with the GUI
  std::vector<albaGUIImage *> m_Images; ///< images created by Image(), deleted with the GUI
  std::vector<wxSizer *> m_GroupSizers; ///< open groups, the innermost last
  std::vector<wxBoxSizer *> m_GroupRowSizers; ///< row open when each group began

  albaGUIWX     *m_Widget; ///< the wx panel, destroyed with its parent window: it deletes this gui
  albaObserver  *m_Listener;     
  wxBoxSizer   *m_Sizer;
  wxBoxSizer   *m_RowSizer; ///< sizer of the row between BeginRow and EndRow, NULL outside a row

  /** Sizer that receives the next line: the innermost open group, or the gui */
  wxSizer *LineSizer();

  /** Sizer that receives the next widget: the row, if one is open */
  wxSizer *CurrentSizer();

  /** Add a line of controls to the current row or to the gui: in GUI_EXPAND_WIDTH its controls grow.
    Without flag the line has the standard margin all around; a border of -1 is the standard margin. */
  void AddLine(wxSizer *line, GUI_WIDTH_MODE widthMode);
  void AddLine(wxSizer *line, GUI_WIDTH_MODE widthMode, int flag, int border = -1);
  void AddLine(wxWindow *window, GUI_WIDTH_MODE widthMode);
  void AddLine(wxWindow *window, GUI_WIDTH_MODE widthMode, int flag, int border = -1);

  /** Width of a label: natural inside a row (-1), else the given one */
  int LabelWidth(int width) { return m_RowSizer ? -1 : width; }

  /** Width of the data part of a widget: the minimum inside a row, else the given one */
  int DataWidth(int width, int rowWidth) { return m_RowSizer ? rowWidth : width; }

  albaColor     m_BackgroundColor;
  bool          m_UseBackgroundColor;
  long          m_EntryStyle;

  /**  \par implementation details:
  m_BoldFont is the font used for the Bold labels*/
  wxFont *m_BoldFont;
  wxFont *m_Font;

  /**  \par implementation details:
  m_WidgetTableID is an std::map holding a table of conversion widget_id -> user_id.
  The range of widget_IDs is between MINID and MAXID (created widget_IDs are <= then ALBAWidgetId)    
  To obtain the Module ID, widget_ID are shifted by MINID and used to index the array
  \sa GetWidgetId GetModuleId ALBAWidgetId m_WidgetTableID
  */
  std::map<int,int> m_WidgetTableID;

  /**
  \par implementation details:
  translate a widget_ID in it's module_ID, accessing m_WidgetTableID
  \sa GetWidgetId GetModuleId ALBAWidgetId m_WidgetTableID
  */
  int GetModuleId(int w_id)   {assert(w_id > 0 && w_id <= (*GetALBAWidgetId())); return  m_WidgetTableID[w_id - MINID];};

	void DisableRecursive(wxWindow* parent);
};
#endif
