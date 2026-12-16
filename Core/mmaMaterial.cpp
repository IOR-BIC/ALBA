/*=========================================================================

 Program: ALBA (Agile Library for Biomedical Applications)
 Module: mmaMaterial
 Authors: Paolo Quadrani
 
 Copyright (c) BIC
 All rights reserved. See Copyright.txt or


 This software is distributed WITHOUT ANY WARRANTY; without even
 the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR
 PURPOSE.  See the above copyright notice for more information.

=========================================================================*/


#include "albaDefines.h" 
//----------------------------------------------------------------------------
// NOTE: Every CPP file in the ALBA must include "albaDefines.h" as first.
// This force to include Window,wxWidgets and VTK exactly in this order.
// Failing in doing this will result in a run-time error saying:
// "Failure#0: The value of ESP was not properly saved across a function call"
//----------------------------------------------------------------------------


#include "mmaMaterial.h"
#include "albaDecl.h"
#include "albaGUIDecl.h"
#include "albaColor.h"
#include "albaEvent.h"
#include "albaGUILutPreset.h"

#include "albaStorageElement.h"
#include "albaIndent.h"
#include "albaVME.h"

#include "vtkALBASmartPointer.h"
#include "vtkProperty.h"
#include "vtkALBATransferFunction2D.h"
#include "vtkTexturedSphereSource.h"
#include "vtkTexture.h"
#include "vtkPolyDataMapper.h"
#include "vtkActor.h"
#include "vtkRenderer.h"
#include "vtkWindowToImageFilter.h"
#include "vtkRenderWindow.h"
#include "vtkImageData.h"
#include "vtkCamera.h"
#include "vtkLight.h"
#include "vtkImageExport.h"
#include "vtkLookupTable.h"

//----------------------------------------------------------------------------
albaCxxTypeMacro(mmaMaterial)
//----------------------------------------------------------------------------

//----------------------------------------------------------------------------
mmaMaterial::mmaMaterial()
//----------------------------------------------------------------------------
{  
	m_MaterialType= USE_VTK_PROPERTY;

  m_Name        = "MaterialAttributes";
  m_MaterialName= "new material";
  vtkNEW(m_ColorLut);
  vtkNEW(m_Prop);
  lutPreset(4,m_ColorLut);
  m_TextureImage= NULL;

  m_TextureMappingMode = PLANE_MAPPING;

  m_Value            = 1.0;
  m_Ambient[0]       = 1.0;
  m_Ambient[1]       = 1.0;
  m_Ambient[2]       = 1.0;
  m_AmbientIntensity = 0.0;
  albaColor color = albaRandomColor();
  m_Diffuse[0]       = color.GetRed()   /255.0;
  m_Diffuse[1]       = color.GetGreen() /255.0;
  m_Diffuse[2]       = color.GetBlue()  /255.0;
  m_DiffuseIntensity = 1.0;
  m_Specular[0]      = 1.0;
  m_Specular[1]      = 1.0;
  m_Specular[2]      = 1.0;
  m_SpecularIntensity= 0.0;
  m_SpecularPower    = 0.0;
  m_Opacity          = 1.0;
  m_Representation   = 2.0;

  m_HueRange[0]         = 0.0;
  m_HueRange[1]         = 0.6667;
  m_SaturationRange[0]  = 0;
  m_SaturationRange[1]  = 1;
  m_TableRange[0]       = 0.0;
  m_TableRange[1]       = 1.0;
  m_NumValues           = 128;

  m_TextureID           = -1;

  UpdateProp();
}
//----------------------------------------------------------------------------
mmaMaterial::~mmaMaterial()
//----------------------------------------------------------------------------
{
  vtkDEL(m_ColorLut);
	vtkDEL(m_Prop); 
}
//-------------------------------------------------------------------------
void mmaMaterial::DeepCopy(const albaAttribute *a)
//-------------------------------------------------------------------------
{ 
  Superclass::DeepCopy(a);
  // property
  m_MaterialName        = ((mmaMaterial *)a)->m_MaterialName;
  m_Value               = ((mmaMaterial *)a)->m_Value;
  m_Ambient[0]          = ((mmaMaterial *)a)->m_Ambient[0];
  m_Ambient[1]          = ((mmaMaterial *)a)->m_Ambient[1];
  m_Ambient[2]          = ((mmaMaterial *)a)->m_Ambient[2];
  m_AmbientIntensity    = ((mmaMaterial *)a)->m_AmbientIntensity;
  m_Diffuse[0]          = ((mmaMaterial *)a)->m_Diffuse[0];
  m_Diffuse[1]          = ((mmaMaterial *)a)->m_Diffuse[1];
  m_Diffuse[2]          = ((mmaMaterial *)a)->m_Diffuse[2];
  m_DiffuseIntensity    = ((mmaMaterial *)a)->m_DiffuseIntensity;
  m_Specular[0]         = ((mmaMaterial *)a)->m_Specular[0];
  m_Specular[1]         = ((mmaMaterial *)a)->m_Specular[1];
  m_Specular[2]         = ((mmaMaterial *)a)->m_Specular[2];
  m_SpecularIntensity   = ((mmaMaterial *)a)->m_SpecularIntensity;
  m_SpecularPower       = ((mmaMaterial *)a)->m_SpecularPower;
  m_Opacity             = ((mmaMaterial *)a)->m_Opacity;
  m_Representation      = ((mmaMaterial *)a)->m_Representation;
  // texture
  m_TextureID           = ((mmaMaterial *)a)->m_TextureID;
  m_TextureMappingMode  = ((mmaMaterial *)a)->m_TextureMappingMode;
  m_TextureImage        = ((mmaMaterial *)a)->m_TextureImage;
  // lut
  m_HueRange[0]         = ((mmaMaterial *)a)->m_HueRange[0];
  m_HueRange[1]         = ((mmaMaterial *)a)->m_HueRange[1];
  m_SaturationRange[0]  = ((mmaMaterial *)a)->m_SaturationRange[0];
  m_SaturationRange[1]  = ((mmaMaterial *)a)->m_SaturationRange[1];
  m_TableRange[0]       = ((mmaMaterial *)a)->m_TableRange[0];
  m_TableRange[1]       = ((mmaMaterial *)a)->m_TableRange[1];
  m_NumValues           = ((mmaMaterial *)a)->m_NumValues;
  
  m_MaterialType        = ((mmaMaterial *)a)->m_MaterialType;
  UpdateProp();
}
//----------------------------------------------------------------------------
bool mmaMaterial::Equals(const albaAttribute *a)
//----------------------------------------------------------------------------
{
  if (Superclass::Equals(a))
  {
    return (m_MaterialName  == ((mmaMaterial *)a)->m_MaterialName       &&
      m_Value               == ((mmaMaterial *)a)->m_Value              &&
      m_Ambient[0]          == ((mmaMaterial *)a)->m_Ambient[0]         &&
      m_Ambient[1]          == ((mmaMaterial *)a)->m_Ambient[1]         &&
      m_Ambient[2]          == ((mmaMaterial *)a)->m_Ambient[2]         &&
      m_AmbientIntensity    == ((mmaMaterial *)a)->m_AmbientIntensity   &&
      m_Diffuse[0]          == ((mmaMaterial *)a)->m_Diffuse[0]         &&
      m_Diffuse[1]          == ((mmaMaterial *)a)->m_Diffuse[1]         &&
      m_Diffuse[2]          == ((mmaMaterial *)a)->m_Diffuse[2]         &&
      m_DiffuseIntensity    == ((mmaMaterial *)a)->m_DiffuseIntensity   &&
      m_Specular[0]         == ((mmaMaterial *)a)->m_Specular[0]        &&
      m_Specular[1]         == ((mmaMaterial *)a)->m_Specular[1]        &&
      m_Specular[2]         == ((mmaMaterial *)a)->m_Specular[2]        &&
      m_SpecularIntensity   == ((mmaMaterial *)a)->m_SpecularIntensity  &&
      m_SpecularPower       == ((mmaMaterial *)a)->m_SpecularPower      &&
      m_Opacity             == ((mmaMaterial *)a)->m_Opacity            &&
      m_TextureID           == ((mmaMaterial *)a)->m_TextureID          &&
      m_TextureImage        == ((mmaMaterial *)a)->m_TextureImage       &&
      m_HueRange[0]         == ((mmaMaterial *)a)->m_HueRange[0]        &&
      m_HueRange[1]         == ((mmaMaterial *)a)->m_HueRange[1]        &&
      m_SaturationRange[0]  == ((mmaMaterial *)a)->m_SaturationRange[0] &&
      m_SaturationRange[1]  == ((mmaMaterial *)a)->m_SaturationRange[1] &&
      m_TableRange[0]       == ((mmaMaterial *)a)->m_TableRange[0]      &&
      m_TableRange[1]       == ((mmaMaterial *)a)->m_TableRange[1]      &&
      m_NumValues           == ((mmaMaterial *)a)->m_NumValues          &&
      m_Representation      == ((mmaMaterial *)a)->m_Representation     &&
      m_MaterialType        == ((mmaMaterial *)a)->m_MaterialType       &&
      m_TextureMappingMode  == ((mmaMaterial *)a)->m_TextureMappingMode);
  }
  return false;
}
//-----------------------------------------------------------------------
int mmaMaterial::InternalStore(albaStorageElement *parent)
//-----------------------------------------------------------------------
{  
  if (Superclass::InternalStore(parent)==ALBA_OK)
  {
    // property
    parent->StoreText("MaterialName",m_MaterialName.GetCStr());
    parent->StoreDouble("Value", m_Value);
    parent->StoreDouble("Ambient0", m_Ambient[0]);
    parent->StoreDouble("Ambient1", m_Ambient[1]);
    parent->StoreDouble("Ambient2", m_Ambient[2]);
    parent->StoreDouble("AmbientIntensity", m_AmbientIntensity);
    parent->StoreDouble("Diffuse0", m_Diffuse[0]);
    parent->StoreDouble("Diffuse1", m_Diffuse[1]);
    parent->StoreDouble("Diffuse2", m_Diffuse[2]);
    parent->StoreDouble("DiffuseIntensity", m_DiffuseIntensity);
    parent->StoreDouble("Specular0", m_Specular[0]);
    parent->StoreDouble("Specular1", m_Specular[1]);
    parent->StoreDouble("Specular2", m_Specular[2]);
    parent->StoreDouble("SpecularIntensity", m_SpecularIntensity);
    parent->StoreDouble("SpecularPower", m_SpecularPower);
    parent->StoreDouble("Opacity", m_Opacity);
    parent->StoreDouble("Representation", m_Representation);
    if (m_MaterialType == USE_LOOKUPTABLE)
    {
      // lut
      parent->StoreDouble("HueRange0", m_HueRange[0]);
      parent->StoreDouble("HueRange1", m_HueRange[1]);
      parent->StoreDouble("SaturationRange0", m_SaturationRange[0]);
      parent->StoreDouble("SaturationRange1", m_SaturationRange[1]);
      parent->StoreDouble("TableRange0", m_TableRange[0]);
      parent->StoreDouble("TableRange1", m_TableRange[1]);
      parent->StoreInteger("NumValues", m_NumValues);
      albaString lutvalues;
      for (int v = 0; v < m_NumValues; v++)
      {
				lutvalues = "LUT_VALUE_";
        lutvalues << v;
        double *rgba = m_ColorLut->GetTableValue(v);
        parent->StoreVectorN(lutvalues.GetCStr(),rgba,4);
      }
    }
    else if (m_MaterialType == USE_TEXTURE)
    {
      // texture
      parent->StoreInteger("TextureID", m_TextureID);
      parent->StoreInteger("TextureMappingMode", m_TextureMappingMode);
    }
    parent->StoreInteger("MaterialType", m_MaterialType);
    return ALBA_OK;
  }
  return ALBA_ERROR;
}
//----------------------------------------------------------------------------
int mmaMaterial::InternalRestore(albaStorageElement *node)
//----------------------------------------------------------------------------
{
  if (Superclass::InternalRestore(node) == ALBA_OK)
  {
    // property
    node->RestoreText("MaterialName",m_MaterialName);
    node->RestoreDouble("Value",m_Value);
    node->RestoreDouble("Ambient0", m_Ambient[0]);
    node->RestoreDouble("Ambient1", m_Ambient[1]);
    node->RestoreDouble("Ambient2", m_Ambient[2]);
    node->RestoreDouble("AmbientIntensity", m_AmbientIntensity);
    node->RestoreDouble("Diffuse0", m_Diffuse[0]);
    node->RestoreDouble("Diffuse1", m_Diffuse[1]);
    node->RestoreDouble("Diffuse2", m_Diffuse[2]);
    node->RestoreDouble("DiffuseIntensity", m_DiffuseIntensity);
    node->RestoreDouble("Specular0", m_Specular[0]);
    node->RestoreDouble("Specular1", m_Specular[1]);
    node->RestoreDouble("Specular2", m_Specular[2]);
    node->RestoreDouble("SpecularIntensity", m_SpecularIntensity);
    node->RestoreDouble("SpecularPower", m_SpecularPower);
    node->RestoreDouble("Opacity", m_Opacity);
    node->RestoreDouble("Representation", m_Representation);
    node->RestoreInteger("MaterialType", m_MaterialType);
    if (m_MaterialType == USE_LOOKUPTABLE)
    {
      // lut
      node->RestoreDouble("HueRange0", m_HueRange[0]);
      node->RestoreDouble("HueRange1", m_HueRange[1]);
      node->RestoreDouble("SaturationRange0", m_SaturationRange[0]);
      node->RestoreDouble("SaturationRange1", m_SaturationRange[1]);
      node->RestoreDouble("TableRange0", m_TableRange[0]);
      node->RestoreDouble("TableRange1", m_TableRange[1]);
      node->RestoreInteger("NumValues", m_NumValues);
      m_ColorLut->SetNumberOfTableValues(m_NumValues);
      albaString lutvalues;
      double rgba[4];
      for (int v = 0; v < m_NumValues; v++)
      {
				lutvalues = "LUT_VALUE_";
				lutvalues << v;
				node->RestoreVectorN(lutvalues,rgba,4);
				m_ColorLut->SetTableValue(v,rgba);
      }
    }
    else if (m_MaterialType == USE_TEXTURE)
    {
      // texture
      node->RestoreInteger("TextureID", m_TextureID);
      node->RestoreInteger("TextureMappingMode", m_TextureMappingMode);
    }
    UpdateProp();
    return ALBA_OK;
  }
  return ALBA_ERROR;
}
//-----------------------------------------------------------------------
void mmaMaterial::UpdateProp()
//-----------------------------------------------------------------------
{
  m_Prop->SetAmbientColor(m_Ambient);
  m_Prop->SetAmbient(m_AmbientIntensity);
  m_Prop->SetDiffuseColor(m_Diffuse);
  m_Prop->SetDiffuse(m_DiffuseIntensity);
  m_Prop->SetSpecularColor(m_Specular);
  m_Prop->SetSpecular(m_SpecularIntensity);
  m_Prop->SetSpecularPower(m_SpecularPower);
  m_Prop->SetOpacity(m_Opacity);
  m_Prop->SetRepresentation((int)m_Representation);
  m_Prop->Modified();

  m_ColorLut->SetHueRange(m_HueRange);
  m_ColorLut->SetSaturationRange(m_SaturationRange);
  m_ColorLut->SetNumberOfTableValues(m_NumValues);
  m_ColorLut->SetTableRange(m_TableRange);
  m_ColorLut->Build();
}
//-----------------------------------------------------------------------
void mmaMaterial::UpdateFromLut()
//-----------------------------------------------------------------------
{
  m_ColorLut->GetHueRange(m_HueRange);
  m_ColorLut->GetSaturationRange(m_SaturationRange);
  m_NumValues = m_ColorLut->GetNumberOfTableValues();
  m_ColorLut->GetTableRange(m_TableRange);
}
//-----------------------------------------------------------------------
void mmaMaterial::SetMaterialTexture(vtkImageData *tex)
//-----------------------------------------------------------------------
{
  m_TextureImage  = tex;
  m_TextureID     = -1;
}
//-----------------------------------------------------------------------
void mmaMaterial::SetMaterialTexture(int tex_id)
//-----------------------------------------------------------------------
{
  m_TextureID     = tex_id;
  m_TextureImage  = NULL;
}
//-----------------------------------------------------------------------
vtkImageData *mmaMaterial::GetMaterialTexture()
//-----------------------------------------------------------------------
{
  return m_TextureImage;
}
//-----------------------------------------------------------------------
int mmaMaterial::GetMaterialTextureID()
//-----------------------------------------------------------------------
{
  return m_TextureID;
}
//-----------------------------------------------------------------------
void mmaMaterial::Print(std::ostream& os, const int tabs) const
//-----------------------------------------------------------------------
{
  Superclass::Print(os,tabs);
  albaIndent indent(tabs);
}
