/*=========================================================================
  Program: Multimod Application Framework RELOADED
  Module: $RCSfile: albaPipeCompound.cpp,v $
  Language: C++
  Date: $Date: 2009-09-04 10:29:43 $
  Version: $Revision: 1.1.2.3 $
  Authors: Josef Kohout (Josef.Kohout *AT* beds.ac.uk)
  ==========================================================================
  Copyright (c) 2008 University of Bedfordshire (www.beds.ac.uk)
  See the COPYINGS file for license details
  =========================================================================
*/

#include "albaDefines.h"
//----------------------------------------------------------------------------
// NOTE: Every CPP file in the ALBA must include "albaDefines.h" as first.
// This force to include Window,wxWidgets and VTK exactly in this order.
// Failing in doing this will result in a run-time error saying:
// "Failure#0: The value of ESP was not properly saved across a function call"
//----------------------------------------------------------------------------

#include "albaPipeCompound.h"
#include "albaPipeFactory.h"
#include "albaSceneNode.h"
#include "albaGUI.h"

//----------------------------------------------------------------------------
albaCxxAbstractTypeMacro(albaPipeCompound);

//----------------------------------------------------------------------------
albaPipeCompound::albaPipeCompound() : albaPipe()
{
  m_SelectedPipe = 0;
  m_CurrentPipe = NULL;
  m_SceneNode = NULL;
  m_PipeGui = NULL;
}
//----------------------------------------------------------------------------
albaPipeCompound::~albaPipeCompound()
{
  cppDEL(m_CurrentPipe);
}
//----------------------------------------------------------------------------
void albaPipeCompound::AddPipe(const char *className, const char *label)
{
  m_PipeClassNames.push_back(className);
  m_PipeLabels.push_back(label);
}
//----------------------------------------------------------------------------
void albaPipeCompound::Create(albaSceneNode *n)
{
  Superclass::Create(n);
  m_SceneNode = n;
  SelectPipe(m_SelectedPipe);
}
//----------------------------------------------------------------------------
void albaPipeCompound::SelectPipe(int index)
{
  if (index < 0 || index >= GetNumberOfPipes())
    return;
  m_SelectedPipe = index;
  if (m_SceneNode == NULL)
    return;

  if (m_CurrentPipe && m_CurrentPipe->m_Gui && m_PipeGui)
    m_PipeGui->Remove(m_CurrentPipe->m_Gui);
  cppDEL(m_CurrentPipe);

  m_CurrentPipe = (albaPipe *)albaPipeFactory::GetInstance()->CreateInstance(m_PipeClassNames[index].GetCStr());
  if (m_CurrentPipe)
  {
    m_CurrentPipe->Create(m_SceneNode);
    m_SceneNode->SetPipe(this); // Create links the pipe to the scene node: the node keeps the compound
    m_CurrentPipe->Select(m_Selected);
  }

  ShowCurrentPipeGui();
  if (m_Gui)
    m_Gui->Update();
}
//----------------------------------------------------------------------------
void albaPipeCompound::ShowCurrentPipeGui()
{
  if (m_PipeGui == NULL || m_CurrentPipe == NULL)
    return;
  m_PipeGui->AddGui(m_CurrentPipe->GetGui());
  m_PipeGui->FitGui();
  m_Gui->FitGui();
}
//----------------------------------------------------------------------------
albaGUI *albaPipeCompound::CreateGui()
{
  m_Gui = new albaGUI(this);
  m_Gui->Radio(ID_PIPE, "Pipe", &m_SelectedPipe, GetNumberOfPipes(), m_PipeLabels.data());
  m_Gui->Divider(true);

  m_PipeGui = new albaGUI(this);
  m_Gui->AddGui(m_PipeGui);
  ShowCurrentPipeGui();
  return m_Gui;
}
//----------------------------------------------------------------------------
void albaPipeCompound::Select(bool select)
{
  m_Selected = select;
  if (m_CurrentPipe)
    m_CurrentPipe->Select(select);
}
//----------------------------------------------------------------------------
void albaPipeCompound::UpdateProperty(bool fromTag)
{
  if (m_CurrentPipe)
    m_CurrentPipe->UpdateProperty(fromTag);
}
//----------------------------------------------------------------------------
void albaPipeCompound::OnEvent(albaEventBase *alba_event)
{
  if (albaEvent *e = albaEvent::SafeDownCast(alba_event))
  {
    if (e->GetId() == ID_PIPE)
    {
      SelectPipe(m_SelectedPipe);
      if (GetViewManager())
        GetViewManager()->CameraUpdate();
      return;
    }
  }
  Superclass::OnEvent(alba_event);
}
