/*=========================================================================

 Program: ALBA (Agile Library for Biomedical Applications)
 Module: albaOpWizardWait
 Authors: Gianluigi Crimi
 
 Copyright (c) BIC
 All rights reserved. See Copyright.txt or


 This software is distributed WITHOUT ANY WARRANTY; without even
 the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR
 PURPOSE.  See the above copyright notice for more information.

=========================================================================*/

#ifndef __albaWizardWaitOp_H__
#define __albaWizardWaitOp_H__

//----------------------------------------------------------------------------
// Include:
//----------------------------------------------------------------------------
#include "albaDefines.h"
#include "albaOp.h"

//----------------------------------------------------------------------------
// forward references :
//----------------------------------------------------------------------------
class albaGui;
class albaEvent;

/** 
  class name: albaWizardWaitOp
  Operation with only a next step button, to make an application wizard (albaWizard) wait for the user.
*/
class ALBA_EXPORT albaWizardWaitOp: public albaOp
{
public:
  /** constructor */
  albaWizardWaitOp(const albaString &label = "Go to text step\n");
  /** destructor */
  ~albaWizardWaitOp();

  /** RTTI macro*/
  albaTypeMacro(albaWizardWaitOp, albaOp);

  /** clone the object and retrieve a copy*/
  albaOp* Copy();

  /** Return true for the acceptable vme type. */
  bool Accept(albaVME*node);

  /** Builds operation's interface. */
  void OpRun();
  
  /**Event management*/
  void OnEvent(albaEventBase *alba_event);

protected: 
  enum WAIT_OP_ID
  {
    ID_CANCEL = MINID,
    ID_NEXT_STEP,
  };

};
#endif
