/*=========================================================================

 Program: ALBA (Agile Library for Biomedical Applications)
 Module: vtkALBAImageDataAlgorithm
 Authors: Gianluigi Crimi
 
 Copyright (c) IOR-LTM
 All rights reserved. See Copyright.txt or


 This software is distributed WITHOUT ANY WARRANTY; without even
 the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR
 PURPOSE.  See the above copyright notice for more information.

=========================================================================*/

#ifndef __vtkALBAImageDataAlgorithm_h
#define __vtkALBAImageDataAlgorithm_h

#include "albaConfigure.h"
#include "vtkDataSetAlgorithm.h"
/**
class name: vtkALBAImageDataAlgorithm
 vtkALBAImageDataAlgorithm is a filter whose subclasses take as
 input image data and generate image data on output.
*/
class ALBA_EXPORT vtkALBAImageDataAlgorithm : public vtkDataSetAlgorithm
{
public:
  /** create an instance of the object */
  static vtkALBAImageDataAlgorithm *New();
  /** RTTI Macro */
  vtkTypeMacro(vtkALBAImageDataAlgorithm,vtkDataSetAlgorithm);


protected:
	/** specialize output information type */
	virtual int FillOutputPortInformation(int port, vtkInformation* info);
	/** specialize input information type */
	virtual int FillInputPortInformation(int port, vtkInformation* info);

};

#endif





