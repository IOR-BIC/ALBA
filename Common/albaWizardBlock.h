/*=========================================================================

 Program: ALBA (Agile Library for Biomedical Applications)
 Module: albaWizardBlock
 Authors: Gianluigi Crimi
 
 Copyright (c) BIC
 All rights reserved. See Copyright.txt or


 This software is distributed WITHOUT ANY WARRANTY; without even
 the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR
 PURPOSE.  See the above copyright notice for more information.

=========================================================================*/

#ifndef __albaWizardBlock_H__
#define __albaWizardBlock_H__

//----------------------------------------------------------------------------
// includes :
//----------------------------------------------------------------------------
#include "albaDefines.h"
#include "albaEvent.h"
#include "albaServiceClient.h"
#include "albaAbsLogicManager.h"

//----------------------------------------------------------------------------
// forward reference
//----------------------------------------------------------------------------

/**
  Class Name: albaWizardBlock.
  Base class of the steps of an application wizard (albaWizard): each block does one thing (runs an
  operation, asks for a VME, shows an information...) and names the block that comes next.
*/
class albaWizard;

class ALBA_EXPORT albaWizardBlock: public albaServiceClient 
{
public:

  /** Default constructor   
      Requires the name of the block 
      "START","END" are reserved. */
  albaWizardBlock(const char *name);

  /** Default destructor */
  virtual ~albaWizardBlock();

  
  /** Get the name of the block */
  albaString GetName();


  /** Set name of the Block called after operation. 
      There are some special blocks:
      WIZARD{<name>} Switch to the wizard <name> and execute it
      START Goes to the first block of the wizard
      END Exits from the wizard
      */
  virtual void SetNextBlock(const char *block);

  /** Return the name of the Block witch will be executed after this */
  virtual albaString GetNextBlock();

  /** Called to clean up memory*/
  virtual void Delete(){delete this;};

  /** Get a Label containing a description of the the current step*/
  albaString GetDescriptionLabel();

  /** Set a Label containing a description of the the current step*/
  void SetDescriptionLabel(const char *label);

  /** Set a Label containing a description of the the current step*/
  void SetNextBlockOnAbort(const char *label);

  /** Abort the execution of the block */
  virtual void Abort();

  /** Set the progress associated to this block */
  void SetBlockProgress(int progress){m_BlockProgress=progress;};

  /** Get the progress associated to this block */
  int GetBlockProgress(){return m_BlockProgress;};

protected:

  /** Starts the execution of the block */
  virtual void ExcutionBegin();

  /** Ends the execution of the block */
  virtual void ExcutionEnd();

  /** Set the selected VME, this function must be called before execution begin*/
  void SetSelectedVME(albaVME *node);

  /** Return true if the user has aborted the operation */
  int Success();

  /** Returns the name of the operation required by this block 
      Return an empty string if no operation is required */
  virtual albaString GetRequiredOperation();

  albaString m_Name;
  albaString m_BlockType;
  albaString m_AbortBlock;
  albaString m_NextBlock;
  albaVME	*m_SelectedVME; ///< Pointer to the current selected node.
  albaVME *m_InputVME; ///< The vme selected on operation start.
  int m_Success;
  int m_Running;
  albaWizard      *m_Wizard; ///< The wizard of the block, set by albaWizard::AddBlock
  albaString m_DescriptionLabel;
  long m_BlockProgress;

private:

  friend class albaWizard; // class albaWizard can now access data directly
};
#endif
