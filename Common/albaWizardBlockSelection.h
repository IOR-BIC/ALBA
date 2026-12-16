/*=========================================================================

 Program: ALBA (Agile Library for Biomedical Applications)
 Module: albaWizardSelectionBlock
 Authors: Gianluigi Crimi
 
 Copyright (c) BIC
 All rights reserved. See Copyright.txt or


 This software is distributed WITHOUT ANY WARRANTY; without even
 the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR
 PURPOSE.  See the above copyright notice for more information.

=========================================================================*/

#ifndef __albaWizardBlockSelection_H__
#define __albaWizardBlockSelection_H__

//----------------------------------------------------------------------------
// includes :
//----------------------------------------------------------------------------
#include "albaDefines.h"
#include "albaWizardBlock.h"
#include <vector>

//----------------------------------------------------------------------------
// forward reference
//----------------------------------------------------------------------------

/**
  Class Name: albaWizardSelectionBlock.
  Class for create a multiple choice switch inside wizard graph
*/
class ALBA_EXPORT albaWizardBlockSelection : public albaWizardBlock
{
public:

  /** Default constructor */
  albaWizardBlockSelection(const char *name);

  /** Default destructor */
  ~albaWizardBlockSelection();
    
  /** Set The title of the selection window */
  void SetWindowTitle(const char *Title);

  /** Get The title of the selection window */
  albaString GetWindowTitle(){return m_Title;};

  /** Set The title of the selection window */
  void SetDescription(const char *description);

  /** Get The title of the selection window */
  albaString GetDescription(){return m_Description;};

  /** Add a new choice in the selection.
      The choice is composed by the text showed to the user and the correspondent block
      */
  void AddChoice(const char *label, const char *block);

  /** Returns the label of the n-th choice*/
  albaString GetChoiceLabel(int n);

  /** Returns the Next Block of the n-th choice*/
  albaString GetChoiceNextBlock(int n);

  
  /** This method has no sense in this class, use AddChoice() instead*/
  virtual void SetNextBlock(const char *block){};

protected:
  /** Starts the execution of the block */
  virtual void ExcutionBegin();

  /** Return the name of the Block witch will be executed after this */
  virtual albaString GetNextBlock();
private:

  //Choices struct definition
  typedef struct 
  {
    albaString label;
    albaString block;
  } blockChoice;

  albaString m_Title;
  albaString m_Description;
  std::vector < blockChoice > m_Choices;
  int m_SelectedChoice;
};
#endif
