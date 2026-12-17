/*=========================================================================
  Program: Multimod Application Framework RELOADED
  Module: $RCSfile: albaPipeCompoundVolume.h,v $
  Language: C++
  Date: $Date: 2012-04-06 10:01:46 $
  Version: $Revision: 1.1.2.4 $
  Authors: Josef Kohout (Josef.Kohout *AT* beds.ac.uk)
  ==========================================================================
  Copyright (c) 2009 University of Bedfordshire (www.beds.ac.uk)
  See the COPYINGS file for license details
  =========================================================================
*/
#ifndef albaPipeCompoundVolume_h__
#define albaPipeCompoundVolume_h__

//----------------------------------------------------------------------------
// Include:
//----------------------------------------------------------------------------
#include "albaDefines.h"
#include "albaPipeCompound.h"

/** Compound pipe for volumes: iso-surface, MIP, DRR or volume rendering, one at a time */
class ALBA_EXPORT albaPipeCompoundVolume : public albaPipeCompound
{
public:
  albaTypeMacro(albaPipeCompoundVolume, albaPipeCompound);

  albaPipeCompoundVolume();
};
#endif // albaPipeCompoundVolume_h__
