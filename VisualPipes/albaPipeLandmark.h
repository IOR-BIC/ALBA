/*=========================================================================

 Program: ALBA (Agile Library for Biomedical Applications)
 Module: albaPipeLandmark
 Authors: Paolo Quadrani

 Copyright (c) BIC
 All rights reserved. See Copyright.txt or


 This software is distributed WITHOUT ANY WARRANTY; without even
 the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR
 PURPOSE.  See the above copyright notice for more information.

=========================================================================*/

#ifndef __albaPipeLandmark_H__
#define __albaPipeLandmark_H__

#include "albaPipe.h"
//----------------------------------------------------------------------------
// forward refs :
//----------------------------------------------------------------------------
class vtkActor;
class vtkALBALandmarkCloudOutlineCornerFilter;

//----------------------------------------------------------------------------
// albaPipeLandmark :
//----------------------------------------------------------------------------
/** Visual pipe of albaVMELandmark: it draws only the corners of the selection box around the landmark,
with the radius of its cloud. The sphere of the landmark is drawn by the pipe of the cloud, and the views
create this pipe only for the selected landmark.*/
class ALBA_EXPORT albaPipeLandmark : public albaPipe
{
public:
  albaTypeMacro(albaPipeLandmark,albaPipe);

               albaPipeLandmark();
  virtual     ~albaPipeLandmark ();

  /** Create the VTK rendering pipeline*/
  virtual void Create(albaSceneNode *n);
  /** The selection actor is never pickable: nothing to update */
  virtual void UpdatePickable() {}

	/** Show the selection corners, with the current radius of the cloud. */
  virtual void Select(bool select);

protected:
	vtkALBALandmarkCloudOutlineCornerFilter *m_CornerFilter;
  vtkActor *m_SelectionActor;
};
#endif // __albaPipeLandmark_H__
