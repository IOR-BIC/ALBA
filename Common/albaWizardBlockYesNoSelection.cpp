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

#include "albaDefines.h" 
//----------------------------------------------------------------------------
// NOTE: Every CPP file in the ALBA must include "albaDefines.h" as first.
// This force to include Window,wxWidgets and VTK exactly in this order.
// Failing in doing this will result in a run-time error saying:
// "Failure#0: The value of ESP was not properly saved across a function call"
//----------------------------------------------------------------------------

#include "albaDecl.h"
#include "albaWizardBlockYesNoSelection.h"




//----------------------------------------------------------------------------
albaWizardBlockYesNoSelection::albaWizardBlockYesNoSelection(const char *name):albaWizardBlock(name)
//----------------------------------------------------------------------------
{
  m_CancelEnabled=true;
  m_UserYes = ALBA_ANSWER_NO;
}

//----------------------------------------------------------------------------
albaWizardBlockYesNoSelection::~albaWizardBlockYesNoSelection()
//----------------------------------------------------------------------------
{
}

//----------------------------------------------------------------------------
void albaWizardBlockYesNoSelection::SetWindowTitle( const char *Title )
//----------------------------------------------------------------------------
{
  //setting the name of the window title
  m_Title=Title;
}


//----------------------------------------------------------------------------
albaString albaWizardBlockYesNoSelection::GetNextBlock()
//----------------------------------------------------------------------------
{
  albaString block;
  //Return the next block according on user choice
  if (!m_Success)
    block=m_AbortBlock;
  else if (m_UserYes == ALBA_ANSWER_YES)
    block=m_YesBlock;
  else 
    block=m_NoBlock;
  return block;
}

//----------------------------------------------------------------------------
void albaWizardBlockYesNoSelection::SetDescription( const char *description )
//----------------------------------------------------------------------------
{
  //set the description showed to the user
  m_Description=description;
}



//----------------------------------------------------------------------------
void albaWizardBlockYesNoSelection::ExcutionBegin()
//----------------------------------------------------------------------------
{
  albaWizardBlock::ExcutionBegin();

  //Show Modal window
  m_UserYes = albaAskYesNoCancel(m_Description, m_Title, m_CancelEnabled);

  //User has pessed cancel
  if (m_UserYes == ALBA_ANSWER_CANCEL)
    Abort();

}

//----------------------------------------------------------------------------
void albaWizardBlockYesNoSelection::SetNextBlockOnYes( const char *block )
//----------------------------------------------------------------------------
{
  //set next block on user yes
  m_YesBlock=block;
}

//----------------------------------------------------------------------------
void albaWizardBlockYesNoSelection::SetNextBlockOnNo( const char *block )
//----------------------------------------------------------------------------
{
  //set next block on user no
  m_NoBlock=block;
}

//----------------------------------------------------------------------------
void albaWizardBlockYesNoSelection::EnableCancelButton( bool cancel/*=true*/ )
//----------------------------------------------------------------------------
{
  //enable/disable cancel button
  m_CancelEnabled=cancel;
}




