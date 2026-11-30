/*=========================================================================

 Program: ALBA (Agile Library for Biomedical Applications)
 Module: albaVMEOutputLandmarkCloud
 Authors: Paolo Quadrani

 Copyright (c) BIC
 All rights reserved. See Copyright.txt or


 This software is distributed WITHOUT ANY WARRANTY; without even
 the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR
 PURPOSE.  See the above copyright notice for more information.

=========================================================================*/

#ifndef __albaVMEOutputLandmarkCloud_h
#define __albaVMEOutputLandmarkCloud_h

//----------------------------------------------------------------------------
// Include:
//----------------------------------------------------------------------------
#include "albaVMEOutputVTK.h"

//----------------------------------------------------------------------------
// forward declarations :
//----------------------------------------------------------------------------
class vtkPolyData;
class mmaMaterial;
class albaVMELandmarkCloud;

/** Output of albaVMELandmarkCloud and albaVMELandmark.
  The VTK data is a polydata of points with a visibility scalar: the points of the cloud,
  or the single point of a landmark. The cloud is the VME itself, or the parent of a landmark.
*/
class ALBA_EXPORT albaVMEOutputLandmarkCloud : public albaVMEOutputVTK
{
public:
  albaVMEOutputLandmarkCloud();
  virtual ~albaVMEOutputLandmarkCloud();

  albaTypeMacro(albaVMEOutputLandmarkCloud,albaVMEOutputVTK);

  /** Return the VTK data as polydata: the points of the cloud, or the single point of a landmark */
  vtkPolyData *GetPointSetData();

  /** Return the cloud: the VME itself, or the parent of a landmark. NULL for a landmark without a cloud */
  albaVMELandmarkCloud *GetCloud();

  /** Return the material set in the output, otherwise the material attribute of the VME */
  mmaMaterial *GetMaterial();

  /** Set the material of the output */
  void SetMaterial(mmaMaterial *material);

  /** Redefined to update gui.*/
  virtual void Update();

  /** Return the number of points shown in the gui: the landmarks of a cloud, the vertices of a landmark */
  albaString GetNumberOfLandmarksSTR(){return m_NumLandmarks;};

protected:
  albaGUI *CreateGui();

  /** Update the number of points shown in the gui */
  void UpdateNumberOfLandmarks();

  albaString m_NumLandmarks;
  mmaMaterial *m_Material; ///< material set directly in the output, used in place of the attribute of the VME

private:
  albaVMEOutputLandmarkCloud(const albaVMEOutputLandmarkCloud&); // Not implemented
  void operator=(const albaVMEOutputLandmarkCloud&); // Not implemented
};

#endif
