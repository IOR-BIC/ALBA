/*=========================================================================

 Program: ALBA (Agile Library for Biomedical Applications)
 Module: albaPolyDataNormalsProvider
 Authors: Gianluigi Crimi

 Copyright (c) BIC
 All rights reserved. See Copyright.txt or


 This software is distributed WITHOUT ANY WARRANTY; without even
 the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR
 PURPOSE.  See the above copyright notice for more information.

=========================================================================*/

#ifndef __albaPolyDataNormalsProvider_h
#define __albaPolyDataNormalsProvider_h

class vtkALBAPolyDataNormals;
class vtkAlgorithmOutput;

/**Provides shared access to polydata normals filters.

Every view that shows a surface without point normals needs a normals filter,
and each filter keeps a full copy of the surface. This class lets the visual
pipes of all the views share one filter for a given input port.

The filter is created when first requested and deleted when no pipe uses it.
*/
class albaPolyDataNormalsProvider
{

public:
	albaPolyDataNormalsProvider();
	~albaPolyDataNormalsProvider();

	/** Get the normals filter for the specific output port, creates a new filter or returns an existing one */
	vtkALBAPolyDataNormals *GetFilter(vtkAlgorithmOutput *port);

	/** Release the normals filter for the specific output port, if the reference count is 0, delete it */
	void ReleaseFilter();

protected:
	/** Get the index of the filter for the specific output port, returns -1 if not found */
	int GetFilterIndex(vtkAlgorithmOutput *port);

	vtkAlgorithmOutput *m_Port;
};

#endif
