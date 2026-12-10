/*=========================================================================

 Program: ALBA (Agile Library for Biomedical Applications)
 Module: albaDataPipeCustom
 Authors: Marco Petrone
 
 Copyright (c) BIC
 All rights reserved. See Copyright.txt or


 This software is distributed WITHOUT ANY WARRANTY; without even
 the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR
 PURPOSE.  See the above copyright notice for more information.

=========================================================================*/
#ifndef __albaDataPipeCustom_h
#define __albaDataPipeCustom_h
//----------------------------------------------------------------------------
// Include:
//----------------------------------------------------------------------------
#include "albaDataPipeInterpolator.h"
//----------------------------------------------------------------------------
// forward declarations
//----------------------------------------------------------------------------
class vtkALBADataPipe;
class vtkAlgorithmOutput;

/** a data pipe which simply forwards VTK update events to the VME.
  This data pipe creates an internal vtkSource objects and links to it to 
  receive update events and forward them to the VME.
  @sa vtkALBADataPipe
*/
class ALBA_EXPORT albaDataPipeCustom : public albaDataPipe
{
public:
  albaTypeMacro(albaDataPipeCustom,albaDataPipe);

  /** process events coming from vtkALBADataPipe bridge component */
  void OnEvent(albaEventBase *e);

  /** return the VTK dataset generated as output to this data pipe */
  virtual vtkDataSet *GetVTKData();

  /** return the bridge object between VTK datapipe and ALBA update mechanism */
  virtual vtkALBADataPipe *GetVTKDataPipe();

  /** returns the VTK Data Pipe Output Port */
	virtual vtkAlgorithmOutput *GetVTKOutputPort();

  /** update the data pipe output */
  virtual void Update();

  /** update bounds of the data pipe copying from VTK filter output bounds */
  virtual void UpdateBounds();

  /** The output does not depend on time (see SetTimeStamp): return the current bounds */
  virtual void GetBoundsAt(albaTimeStamp t, albaOBB &bounds) {UpdateBounds();bounds.DeepCopy(&m_Bounds);}

  /** sets the first input of the datapipe */
  void SetInput(vtkDataSet *input_dataset);

  /** sets the N-th input of the datapipe */
  void SetNthInput(int n, vtkDataSet *input_dataset);

	/** sets the first input connection of the datapipe */
	void SetInputConnection(vtkAlgorithmOutput *input);

	/** sets the N-th input connection of the datapipe */
	void SetInputConnection(int n, vtkAlgorithmOutput *input);

  /**
  * Update the modification time for this object. Many filters rely on
  * the modification time to determine if they need to recompute their
  * data. The modification time is a unique monotonically increasing
  * unsigned long integer.
  */
  virtual void Modified();

  /** Set the current time without Modified(): the output depends on time only through the VME (animated VMEs are modified when time changes) */
  virtual void SetTimeStamp(albaTimeStamp t) {m_CurrentTime=t;}

protected:
  albaDataPipeCustom();
  virtual ~albaDataPipeCustom();

  vtkALBADataPipe *m_VTKDataPipe; ///< VTK pipeline bridge component

private:
  albaDataPipeCustom(const albaDataPipeCustom&); // Not implemented
  void operator=(const albaDataPipeCustom&); // Not implemented  
};

#endif /* __albaDataPipeCustom_h */
 
