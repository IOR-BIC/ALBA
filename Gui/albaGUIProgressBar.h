/*=========================================================================

 Program: ALBA (Agile Library for Biomedical Applications)
 Module: albaGUIProgressBar
 Authors: Gianluigi Crimi

 Copyright (c) BIC
 All rights reserved. See Copyright.txt or


 This software is distributed WITHOUT ANY WARRANTY; without even
 the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR
 PURPOSE.  See the above copyright notice for more information.

=========================================================================*/

#ifndef __albaGUIProgressBar_H__
#define __albaGUIProgressBar_H__

#include "albaDefines.h"

class albaGUIMainFrame;
class wxGauge;
class wxWindow;

/**
  A progress bar (0..100) with a label at its side, docked in the top toolbar area of the main frame.
  The windows are destroyed with the frame.
*/
class ALBA_EXPORT albaGUIProgressBar
{
public:
  /** Create the progress bar and its label in frame, docked as the panes <name>gauge and <name>label;
  both start disabled */
  albaGUIProgressBar(albaGUIMainFrame *frame, const char *name, const char *label);

  /** Enable or disable the progress bar and its label; disabling resets the progress */
  void Enable(bool enable);

  /** Set the progress, from 0 to 100 */
  void SetValue(int value);

protected:
  wxGauge  *m_Gauge;       ///< progress bar
  wxWindow *m_LabelWindow; ///< window that contains the label
};
#endif
