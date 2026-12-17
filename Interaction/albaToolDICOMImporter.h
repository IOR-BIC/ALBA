/*=========================================================================

 Program: ALBA (Agile Library for Biomedical Applications)
 Module: albaToolDICOMImporter
 Authors: Gianluigi Crimi, from albaInteractorDICOMImporter by Paolo Quadrani, Stefano Perticoni

 Copyright (c) BIC
 All rights reserved. See Copyright.txt or


 This software is distributed WITHOUT ANY WARRANTY; without even
 the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR
 PURPOSE.  See the above copyright notice for more information.

=========================================================================*/

#ifndef __albaToolDICOMImporter_h
#define __albaToolDICOMImporter_h

#include "albaInteractionTool.h"
#include "vtkALBASmartPointer.h"
#include "albaCursor.h"

//----------------------------------------------------------------------------
// forward declarations :
//----------------------------------------------------------------------------
class vtkPlaneSource;
class vtkActor;
class vtkRenderer;
class albaRWIBase;

/** Tool editing the crop rectangle of the DICOM importer in the render window of its renderer.
  The rectangle is visible while the tool is pushed: the left button draws a new rectangle or drags its sides
  and corners, and moving the mouse updates the cursor; the other drags move the camera. */
class ALBA_EXPORT albaToolDICOMImporter : public albaInteractionTool
{
public:
  albaTypeMacro(albaToolDICOMImporter, albaInteractionTool);

  /** Update the cursor on the sides of the crop rectangle */
  bool OnMoveImpl(albaRWIBase *rwi, vtkRenderer *ren, double pos[2]) override;

  /** Start drawing or dragging the crop rectangle */
  bool OnLeftButtonDownImpl(albaRWIBase *rwi, vtkRenderer *ren, double pos[2]) override;

  /** Draw or drag the crop rectangle */
  bool OnDragImpl(albaRWIBase *rwi, vtkRenderer *ren, double pos[2]) override;

  /** End drawing or dragging the crop rectangle */
  bool OnLeftButtonUpImpl(albaRWIBase *rwi, vtkRenderer *ren, double pos[2]) override;

  /** Set the renderer of the crop rectangle, the front renderer of the crop view: the rectangle is added to it */
  void SetRenderer(vtkRenderer *ren);

  /** Show the crop rectangle */
  void OnPush() override;

  /** Hide the crop rectangle */
  void OnPop() override;

  void GetPlaneBounds(double *bounds);
  void SetSliceBounds(double *bounds);

protected:
  albaToolDICOMImporter();
  virtual ~albaToolDICOMImporter();

  /** Find the side or corner of the crop rectangle at the given world position */
  void CalculateSideDragged(double *pos);

  /** Move the side or corner being dragged, or resize the new rectangle, to the given display position */
  void MoveCropPlane(double x, double y);

  /** Set the cursor of the render window for the side or corner under the mouse */
  void UpdateCursor(albaRWIBase *rwi);

  void SetPlaneFromSliceSize();

  vtkPlaneSource *m_CropPlane;
  vtkActor *m_CropActor;
  int m_GizmoStatus;
  int m_SideToBeDragged;
  double m_SliceSize[2];
  double m_Delta;
  vtkALBASmartPointer<vtkRenderer> m_Renderer; ///< the renderer of the crop rectangle
  albaCursorType m_CurrentArrow;

private:
  albaToolDICOMImporter(const albaToolDICOMImporter&);  // Not implemented.
  void operator=(const albaToolDICOMImporter&);  // Not implemented.
};

#endif
