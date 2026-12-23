/*=========================================================================

 Program: ALBA (Agile Library for Biomedical Applications)
 Module: albaGUIWizardPage
 Authors: Matteo Giacomoni, Gianluigi Crimi
 
 Copyright (c) BIC
 All rights reserved. See Copyright.txt or


 This software is distributed WITHOUT ANY WARRANTY; without even
 the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR
 PURPOSE.  See the above copyright notice for more information.

=========================================================================*/
#ifndef __albaGUIWizardPage_H__
#define __albaGUIWizardPage_H__
//----------------------------------------------------------------------------
// Include:
//----------------------------------------------------------------------------
#include "albaDefines.h"
#include "albaObserver.h"

//----------------------------------------------------------------------------
// forward references :
//----------------------------------------------------------------------------
class albaGUIWizard;
class albaGUIWizardPageWX;
class albaGUI;
class albaGUILutSlider;
class albaRWI;
class albaViewVTK;
class vtkLookupTable;
class wxWindow;
class wxWizardPage;
class wxWizardPageSimple;

//----------------------------------------------------------------------------
// Const:
//----------------------------------------------------------------------------
/** IDs for the Dialog Style */
enum DIALOG_EXSTYLES
{
	albaWIZARDUSEGUI = 1,
	albaWIZARDUSERWI = 2,
};

/** IDs for the view GUI */
enum GUI_WIZARD_WIDGET_ID
{
  ID_LUT_CHOOSER = 3,
};

/**
  Class Name: albaGUIWizardPage.
  Page of an operation dialog wizard (albaGUIWizard): a VTK view with its render window, optional
  lut and z crop sliders, and the guis added in these positions:
  - lower left
  - lower right
  - lower center
  - lower under left
  - lower under center
*/
class ALBA_EXPORT albaGUIWizardPage : public albaObserver
{
public:
  /** construct. */
	albaGUIWizardPage(albaGUIWizard *wizardParent, long style = albaWIZARDUSEGUI | albaWIZARDUSERWI, bool ZCrop = false, const char *label = "");
  /** destructor. */
	virtual ~albaGUIWizardPage();
  /** Set the Listener that will receive event-notification. */
	void SetListener(albaObserver *Listener) {m_Listener = Listener;};
  /** Precess events coming from other objects. */
	void OnEvent(albaEventBase *alba_event);

  /** Add in wizard gui, another gui in lower left position. */
	void AddGuiLowerLeft(albaGUI *gui);
  /** Add in wizard gui, another gui in lower right position. */
  void AddGuiLowerRight(albaGUI *gui);
  /** Add in wizard gui, another gui in lower center position. */
  void AddGuiLowerCenter(albaGUI *gui);
  /** Add in wizard gui, another gui in lower center bottom position. */
  void AddGuiLowerUnderLeft(albaGUI *gui);

  /** Add in wizard gui, another gui in lower center bottom position. */
  void AddGuiLowerUnderCenter(albaGUI *gui);

  /** Remove in wizard gui, another gui in lower left position. */
  void RemoveGuiLowerLeft(albaGUI *gui);

  /** Remove in wizard gui, another gui under lower left position. */
  void RemoveGuiLowerUnderLeft(albaGUI *gui);

	/** Remove in wizard gui, another gui in lower center position. */
	void RemoveGuiLowerCenter(albaGUI *gui);

	/** Create a chain between this page ad nextPage. */
	void SetNextPage(albaGUIWizardPage *nextPage);

	/** Return the previous and the next page, NULL if none */
	albaGUIWizardPage *GetPrevPage();
	albaGUIWizardPage *GetNextPage();

  /** Set bounds of ZCrop slider. */
  void SetZCropBounds(double ZMin = 0, double ZMax = 1);

  /** Return bounds of ZCrop slider. */
  void GetZCropBounds(double ZCropBpunds[2]);

  /** Update windowing in order to set correct values in lut slider. */
  void UpdateWindowing();

  /** Update windowing (with custom range) in order to set correct values in lut slider.  
  (used in dicom importer because the windowing must be that of the total dicom
  and we see only a slice)*/
  void UpdateWindowing(double *scalarRange,double *scalarSubRange);

  /** Get the windowing range values */
  void GetWindowing(double *scalarRange,double *scalarSubRange);

  /** Update Actor Texture from current lut slider values. */
  void UpdateActor();

  /** Redraw the page */
  void Update();

  /** Retrieve the current Render Window. */
	albaRWI* GetRWI(){return m_Rwi;};

  /** Retrieve the view of the page: an operation can select it with SelectView, so the mouse and the interaction work on it */
	albaViewVTK* GetView(){return m_View;};

protected:
	friend class albaGUIWizard;
	friend class albaGUIWizardPageWX;
  friend class albaGUIWizardPageTest;

	/** Return the wx page */
	wxWizardPageSimple *GetPage();

	/** Return the wrapper of the wx page, NULL if none */
	static albaGUIWizardPage *FromPage(wxWizardPage *page);

	albaGUIWizardPageWX *m_Widget;
	albaObserver *m_Listener;

	albaRWI     *m_Rwi; ///< Render window of m_View
	albaViewVTK *m_View; ///< the view of the page

  albaGUI     *m_GuiLowerLeft; ///< Gui variable used to plug custom widgets localized in LOWER LEFT
  albaGUI     *m_GuiLowerCenter; ///< Gui variable used to plug custom widgets localized in LOWER CENTER
  albaGUI     *m_GuiLowerUnderCenter; ///< Gui variable used to plug custom widgets localized under LOWER CENTER
  albaGUI     *m_GuiLowerUnderLeft; ///< Gui variable used to plug custom widgets localized under LOWER LEFT
  albaGUI     *m_GuiView;

  albaGUILutSlider		*m_LutSlider;
  albaGUILutSlider		*m_ZCropSlider;
  vtkLookupTable	*m_ColorLUT;

  bool m_ZCropOn;
};
#endif
