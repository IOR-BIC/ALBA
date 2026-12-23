/*=========================================================================

 Program: ALBA (Agile Library for Biomedical Applications)
 Module: albaGUIHistogramWidget
 Authors: Paolo Quadrani, Gianluigi Crimi
 
 Copyright (c) BIC
 All rights reserved. See Copyright.txt or


 This software is distributed WITHOUT ANY WARRANTY; without even
 the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR
 PURPOSE.  See the above copyright notice for more information.

=========================================================================*/

#ifndef __albaGUIHistogramWidget_H__
#define __albaGUIHistogramWidget_H__


//----------------------------------------------------------------------------
// Include:
//----------------------------------------------------------------------------
#include "albaDecl.h"
#include "albaObserver.h"
#include "albaString.h"
#include "albaEvent.h"

#include "vtkALBAHistogram.h"

//----------------------------------------------------------------------------
// forward refs
//----------------------------------------------------------------------------
class albaRWI;
class albaGUIPanel;
class vtkDataArray;
class albaGUI;
class albaVME;
class vtkImageData;
class albaGUIRangeSlider;
class albaGUILutSlider;
class vtkLookupTable;
class albaInteractionTool;

//----------------------------------------------------------------------------
/** albaGUIHistogramWidget : widget that encapsulate render window into a gui*/
class ALBA_EXPORT albaGUIHistogramWidget: public albaObserver
{
public:
  /** Creates a widget of the given size and adds it to the parent gui, where it takes the free height. */
  albaGUIHistogramWidget(albaGUI *parent, int id, int width, int height, bool showThresholds = false);
  /** Destructor. */
  virtual ~albaGUIHistogramWidget();

  /** Set the listener for the widget */
  virtual void SetListener(albaObserver *Listener) {m_Listener = Listener;};
  
  /** Main Event handler */
  void OnEvent(albaEventBase *event);

  enum HISTOGRAM_IDS
  {
		ID_LOGSCALE = MINID,
		ID_NUMBER_OF_BIN,
    ID_RANGE_SLICER,
    ID_SLIDER_THRESHOLD,
		ID_EXPORT_DATA,
		ID_EXPORT_STATS,
		ID_BIN_PICKED, // CTRL+click on a bin, sent to the listener: scalar value in GetDouble(), number of samples in GetArg()
  };

	/** Set a pre-calculated histogram, just visualize it instead calculate. It is used like a cache.*/
	void SetHistogramData(vtkImageData *histogram);

  /** Input data from which generate histogram.*/
  void SetData(vtkDataArray *data, int component = 0, albaVME *vme = NULL);

  /** Enable/disable logarithmic scale for histogram.*/
  void LogarithmicScale(int enable = 1);

  /** Turn On log scale.*/
  void LogarithmicScaleOn() {LogarithmicScale();};

  /** Turn Off log scale.*/
  void LogarithmicScaleOff() {LogarithmicScale(0);};

  /** Return the status of log scale flag.*/
  bool IsLogarithmicScale() {return m_LogHistogramFlag != 0;};

    
  /** Enable/Disable threshold lines visualization */
  void ShowLines(int value=1);

  /** Enable/Disable the visualization of the number of samples in the bin under the mouse cursor */
  void ShowText(int value=1){m_ShowText=value;};
  
  /** Set the reference to the lut which range will be adjusted by the slider.
  The reference to the Lookup Table should be set before asking for the Histogram's Gui, so the slider to 
  change the lookup table's range will appear on the UI.*/
  void SetLut(vtkLookupTable *lut);

  /** Return a reference to the UI.*/
  albaGUI *GetGui();

  /** Get the threshold of the histogram if setted */
  void GetThresholds(double *lower, double *upper);

  /* Get the number of samples in the bin associated to the x coordinate */
  long int GetHistogramValue(int x, int y);

  /* Get the scalar vale of the histogram associated to the x coordinate */
  double GetHistogramScalarValue(int x, int y);
  
  /** Update position of the gizmo lines */
  void UpdateLines(int min,int max);

  /** The mouse moved on the histogram: show the number of samples of the bin under the cursor */
  void OnMouseMove(double pos[2]);

  /** CTRL+click on the histogram: send ID_BIN_PICKED to the listener */
  void OnCtrlClick(double pos[2]);

  /** Redraw the widget */
  void Refresh();
protected:

	/** Returns the component name */
	albaString GetComponentName(vtkDataArray *scalars, int compNum);

  /** Create GUI for histogram widget.*/
  void CreateGui();

  /** Update UI parameters according to the vtkALBAHistogram.*/
  void UpdateGui();

  /** Enable/disable view widgets.*/
  void EnableWidgets(bool enable = true);

	/** Exports Input Data as CSV file*/
  void ExportData();

  /** Exports Input Data statsistics as CSV file*/
  void ExportStats();

	/** Return a proposed name for CSV file export */
	albaString GetProposedCSVNane();


  albaObserver   *m_Listener;
  int            m_HisctogramValue;
  int            m_NumberOfBins;
  int            m_LogHistogramFlag;
  double         m_Threshold[2];
  int            m_ShowText;
  int            m_Component;

  albaGUI        *m_Gui;
  albaGUIPanel   *m_Panel; ///< panel of the render window and of the threshold slider

  albaGUIRangeSlider *m_Slider;
  albaGUILutSlider *m_SliderThresholds;
  double m_SelectedRange[2];
  
  vtkLookupTable*m_Lut;
  vtkDataArray  *m_Data;
	albaVME *m_VME;
  albaRWI        *m_HistogramRWI;
  vtkALBAHistogram  *m_Histogram;
	vtkImageData  *m_HistogramData;
  albaInteractionTool *m_Tool; ///< tool getting the mouse moves and the CTRL+clicks of the render window

  friend class albaGUIHistogramPanel;
};
#endif
