/*=========================================================================

 Program: ALBA (Agile Library for Biomedical Applications)
 Module: albaInteractionAgent
 Authors: Gianluigi Crimi

 Copyright (c) BIC
 All rights reserved. See Copyright.txt or


 This software is distributed WITHOUT ANY WARRANTY; without even
 the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR
 PURPOSE.  See the above copyright notice for more information.

=========================================================================*/

#ifndef __albaInteractionAgent_h
#define __albaInteractionAgent_h

#include "albaReferenceCounted.h"
#include "albaEventBroadcaster.h"
#include "vtkType.h"

//----------------------------------------------------------------------------
// forward declarations :
//----------------------------------------------------------------------------
class albaVME;
class vtkRenderer;

/** Common base class of the interaction tools and behaviors.
  It holds the state of the modifier keys and the helpers that do not depend on devices or buttons:
  the tools and the behaviors receive the render window, the renderer and the position of each event from the PER,
  and send their events to the listener (SetListener). */
class ALBA_EXPORT albaInteractionAgent : public albaReferenceCounted, public albaEventBroadcaster
{
public:
  albaInteractionAgent();
  virtual ~albaInteractionAgent();

  albaAbstractTypeMacro(albaInteractionAgent, albaReferenceCounted);

  /** Set the state of the modifier keys: the PER updates it from the mouse events and the keys,
    for all the tools and for the behavior receiving the events */
  virtual void SetModifierKeys(bool ctrlDown, bool altDown, bool shiftDown);
  bool GetCtrlDown() {return m_CtrlDown;}
  bool GetAltDown() {return m_AltDown;}
  bool GetShiftDown() {return m_ShiftDown;}

protected:
  /** Convert a display point to world coordinates with the renderer; nothing is done without renderer */
  void ComputeDisplayToWorld(vtkRenderer *ren, double x, double y, double z, double worldPt[4]);

  /** Convert a world point to display coordinates with the renderer; nothing is done without renderer */
  void ComputeWorldToDisplay(vtkRenderer *ren, double x, double y, double z, double displayPt[3]);

  /**
    Send to the listener the event eventId carrying the picked position as a vtkPoints with one point (GetVtkObj),
    the id of the picked point or cell (GetArg), a scalar value (GetDouble) and the picked VME (GetVme). */
  void SendPickedPointEvent(int eventId, double pos[3], vtkIdType id = 0, double scalar = 0, albaVME *vme = NULL);

  bool m_CtrlDown;  ///< true while CTRL is down
  bool m_AltDown;   ///< true while ALT is down
  bool m_ShiftDown; ///< true while SHIFT is down

private:
  albaInteractionAgent(const albaInteractionAgent&);  // Not implemented.
  void operator=(const albaInteractionAgent&);  // Not implemented.
};

#endif
