/*=========================================================================
  Program: Multimod Application Framework RELOADED
  Module: $RCSfile: albaPipeCompoundVolume.cpp,v $
  Language: C++
  Date: $Date: 2012-04-06 10:01:46 $
  Version: $Revision: 1.1.2.4 $
  Authors: Josef Kohout (Josef.Kohout *AT* beds.ac.uk)
  ==========================================================================
  Copyright (c) 2009 University of Bedfordshire (www.beds.ac.uk)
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

#include "albaPipeCompoundVolume.h"

//----------------------------------------------------------------------------
albaCxxTypeMacro(albaPipeCompoundVolume);

//----------------------------------------------------------------------------
albaPipeCompoundVolume::albaPipeCompoundVolume()
{
  AddPipe("albaPipeIsosurface", "Iso-surface");
  AddPipe("albaPipeVolumeMIP", "MIP");
  AddPipe("albaPipeVolumeDRR", "DRR");
  AddPipe("albaPipeVolumeVR", "Volume rendering");
}
