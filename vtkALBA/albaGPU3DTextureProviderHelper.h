/*=========================================================================

Program: ALBA
Module: albaGPU3DTextureProviderHelper.h
Authors: Gianluigi Crimi

Copyright (c) BIC
All rights reserved. See Copyright.txt

This software is distributed WITHOUT ANY WARRANTY; without even
the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR
PURPOSE.  See the above copyright notice for more information.

=========================================================================*/

#ifndef __albaGPU3DTextureProviderHelper_H__
#define __albaGPU3DTextureProviderHelper_H__


#include <vector>

//#include "albaDefines.h"
class vtkImageData;
class albaGPUOGL;
struct TextureList;




class albaGPU3DTextureProviderHelper 
{
public:
	albaGPU3DTextureProviderHelper();
	~albaGPU3DTextureProviderHelper();

	/** Uses the GPU texture of the volume, uploading its voxels if the texture does not exist or the volume has changed since the upload.
	The texture used before for another volume is released. Returns false if the GPU cannot slice the volume. */
	int InitializeTexture(vtkImageData *volume);

	/** Releases the texture used by this helper; the texture is deleted when no helper uses it anymore. */
	void UnregisterTexture();

	void CreateImage(vtkImageData *outputObject, float *globPlaneX, float *globPlaneY, float *globPlaneZ, double *globPlaneOrigin);
protected:
	
	/** Slices voxels from input producing image in output using GPU. */
	template<typename OutputDataType>
	void CreateImage(OutputDataType* output, vtkImageData *outputObject, float *globPlaneX, float *globPlaneY, float *globPlaneZ, double *globPlaneOrigin);

	/** return the position of the texture in the TextureList vector*/
	int GetTextureIndex(vtkImageData *volume);
	/** return the position of the texture in the TextureList vector*/
	int GetTextureIndex(int textureId);

	/** Returns a texture id from a vtk dataset, -1 if the the volume is not already registered*/
	int GetTextureId(vtkImageData *volume);

	/** Gets the GL data type (to be used for albaGPU_OGL) for the given VTK data type
	Returns -1, if the given data type has no equivalent in OpenGL*/
	unsigned int GetGLDataType(int nVTKdata_type);

	/** Creates GPU provider, shaders, etc.
	Returns false, if GPU provider could not be created */
	albaGPUOGL *CreateGPUProvider();

	/** Uploads the voxels of the item volume into its texture, creating the texture if needed. Returns false if the upload fails. */
	bool UploadVolume(TextureList &item);

	unsigned int m_TextureId;
};


#endif