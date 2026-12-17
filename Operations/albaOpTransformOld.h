/*=========================================================================

 Program: ALBA (Agile Library for Biomedical Applications)
 Module: albaOpTransformOld
 Authors: Stefano Perticoni
 
 Copyright (c) BIC
 All rights reserved. See Copyright.txt or


 This software is distributed WITHOUT ANY WARRANTY; without even
 the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR
 PURPOSE.  See the above copyright notice for more information.

=========================================================================*/

#ifndef __albaOpTransformOld_H__
#define __albaOpTransformOld_H__

//----------------------------------------------------------------------------
// includes :
//----------------------------------------------------------------------------
#include "albaOpTransformInterface.h"

//----------------------------------------------------------------------------
// forward references :
//----------------------------------------------------------------------------
class albaGizmoTranslate;
class albaGizmoRotate;
class albaGizmoScale;
class albaBehaviorRotateTranslate;
class albaInteractionBehavior;
class albaRotateTranslateGUI;
class albaSaveRestorePoseGUI;
class albaTransformTextEntriesGUI;
class albaVME;

//----------------------------------------------------------------------------
// albaOpTransformOld :
//----------------------------------------------------------------------------
/** 
Transform a vme using constrains 
*/

class ALBA_EXPORT albaOpTransformOld : public albaOpTransformInterface
{
public:
  albaOpTransformOld(const albaString &label = "Transform  \tCtrl+T");
 ~albaOpTransformOld(); 
  virtual void OnEvent(albaEventBase *alba_event);
  
  albaTypeMacro(albaOpTransformOld, albaOpTransformInterface);

  albaOp* Copy();

  /** Builds operation's interface. */
  void OpRun();
  
  /** Execute the operation. */
  void OpDo();
  
  /** Makes the undo for the operation. */
  void OpUndo();
	
  void Reset();

	/** Return an xpm-icon that can be used to represent this operation */
	virtual char ** GetIcon();

protected:

	/** Return true for the acceptable vme type. */
	bool InternalAccept(albaVME*node);

  /** Create the gui */
  virtual void CreateGui();
  
  void OnEventThis(albaEventBase *alba_event);  
  void OnEventGizmoTranslate(albaEventBase *alba_event);
  void OnEventGizmoRotate(albaEventBase *alba_event);
  void OnEventGizmoScale(albaEventBase *alba_event);
  void OnEventMouseBehavior(albaEventBase *alba_event);
  void OnEventGuiSaveRestorePose(albaEventBase *alba_event);
  void OnEventGuiTransformTextEntries(albaEventBase *alba_event);

  void OpStop(int result);

  /** 
  plugged objects */
  albaGizmoTranslate           *m_GizmoTranslate;  
  albaGizmoRotate              *m_GizmoRotate;
  albaGizmoScale               *m_GizmoScale;
  albaRotateTranslateGUI        *m_GuiTransform;
  albaBehaviorRotateTranslate  *m_MouseBehavior;  ///< moves the input VME with the mouse
  albaInteractionBehavior      *m_OldBehavior;  ///< the behavior of the input VME before the operation
  albaSaveRestorePoseGUI       *m_GuiSaveRestorePose;
  albaTransformTextEntriesGUI  *m_GuiTransformTextEntries;

  double m_RotationStep;
  double m_TranslationStep;
  int    m_EnableStep;

  /** 
  Override superclass*/
  void RefSysVmeChanged();

  /** test friend */
  friend class albaOpTransformOldTest;
};
#endif
  


