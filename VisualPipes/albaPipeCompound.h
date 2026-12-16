/*=========================================================================
  Program: Multimod Application Framework RELOADED
  Module: $RCSfile: albaPipeCompound.h,v $
  Language: C++
  Date: $Date: 2012-04-06 09:52:00 $
  Version: $Revision: 1.1.2.6 $
  Authors: Josef Kohout (Josef.Kohout *AT* beds.ac.uk)
  ==========================================================================
  Copyright (c) 2008 University of Bedfordshire (www.beds.ac.uk)
  See the COPYINGS file for license details
  =========================================================================
*/
#ifndef __albaPipeCompound_H__
#define __albaPipeCompound_H__

//----------------------------------------------------------------------------
// Include:
//----------------------------------------------------------------------------
#include "albaDefines.h"
#include "albaPipe.h"
#include "albaString.h"
#include <vector>

//----------------------------------------------------------------------------
// forward refs :
//----------------------------------------------------------------------------
class albaGUI;

/**
  class name: albaPipeCompound
  Pipe that shows one pipe of a list at a time: the user chooses it in the GUI, and its GUI is shown below.
  Subclasses only fill the list with AddPipe, in their constructor.
*/
class ALBA_EXPORT albaPipeCompound : public albaPipe
{
public:
  /** RTTI Macro */
  albaAbstractTypeMacro(albaPipeCompound, albaPipe);

  /** constructor */
  albaPipeCompound();

  /** destructor */
  virtual ~albaPipeCompound();

  /** Creates the pipe selected in the list, the first one by default */
  virtual void Create(albaSceneNode *n);

  /** The current pipe follows the pickable flag of the VME by itself */
  virtual void UpdatePickable() {}

  /** Passes the selection to the current pipe */
  virtual void Select(bool select);

  /** Passes the update to the current pipe */
  virtual void UpdateProperty(bool fromTag = false);

  /** Processes events coming from GUI */
  virtual void OnEvent(albaEventBase *alba_event);

  /** Destroys the current pipe and creates the one with the given index in the list */
  void SelectPipe(int index);

  /** Returns the index in the list of the current pipe */
  int GetSelectedPipe() { return m_SelectedPipe; }

  /** Returns the current pipe, NULL if it could not be created */
  albaPipe *GetCurrentPipe() { return m_CurrentPipe; }

  /** Returns the number of pipes in the list */
  int GetNumberOfPipes() { return (int)m_PipeClassNames.size(); }

protected:
  /** IDs for the GUI */
  enum PIPE_COMPOUND_WIDGET_ID
  {
    ID_PIPE = Superclass::ID_LAST,
    ID_LAST,
  };

  /** Adds a pipe to the list: className is the name used by the pipe factory, label the name shown to the user */
  void AddPipe(const char *className, const char *label);

  /** Creates the GUI: the list of pipes, and below it the GUI of the current pipe */
  virtual albaGUI *CreateGui();

  /** Shows the GUI of the current pipe below the list */
  void ShowCurrentPipeGui();

  std::vector<albaString> m_PipeClassNames; ///< class names of the pipes in the list
  std::vector<albaString> m_PipeLabels;     ///< names of the pipes shown to the user
  int m_SelectedPipe;                       ///< index of the current pipe in the list
  albaPipe *m_CurrentPipe;                  ///< the pipe now shown
  albaSceneNode *m_SceneNode;               ///< scene node of the pipes
  albaGUI *m_PipeGui;                       ///< container of the GUI of the current pipe
};
#endif // __albaPipeCompound_H__
