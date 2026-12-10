/*=========================================================================

 Program: ALBA (Agile Library for Biomedical Applications)
 Module: vtkALBADataPipe
 Authors: Marco Petrone, Gianluigi Crimi
 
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


#include "albaDecl.h"
#include "vtkALBADataPipe.h"
#include "albaEventBase.h"

#include "albaDataPipeInterpolatorVTK.h"
#include "albaVME.h"

#include "vtkDataSet.h"
#include "vtkObjectFactory.h"
#include "vtkErrorCode.h"
#include "vtkAlgorithm.h"
#include "vtkExecutive.h"
#include "vtkInformationVector.h"
#include "vtkInformation.h"
#include "vtkCompositeDataPipeline.h"

//------------------------------------------------------------------------------
vtkStandardNewMacro(vtkALBADataPipe)

// The default executive of the algorithms, giving access to the protected time of the last information request
class vtkALBADataPipeExecutive : public vtkCompositeDataPipeline
{
public:
	static vtkALBADataPipeExecutive *New();
	vtkTypeMacro(vtkALBADataPipeExecutive, vtkCompositeDataPipeline);
	vtkMTimeType GetInformationTime() { return this->InformationTime.GetMTime(); }
};
vtkStandardNewMacro(vtkALBADataPipeExecutive)

//------------------------------------------------------------------------------
vtkALBADataPipe::vtkALBADataPipe()
{
  m_DataPipe = NULL;
}

//------------------------------------------------------------------------------
vtkALBADataPipe::~vtkALBADataPipe()
{
}

//----------------------------------------------------------------------------
void vtkALBADataPipe::SetDataPipe(albaDataPipe *dpipe)
{
  m_DataPipe=dpipe;
}

//----------------------------------------------------------------------------
void vtkALBADataPipe::SetNumberOfInputs(int n)
{
	this->SetNumberOfInputPorts(n);
	this->SetNumberOfOutputPorts(n);
}

//----------------------------------------------------------------------------
void vtkALBADataPipe::SetNthInput(int num, vtkDataSet *input)
{
	int currentPortNum=this->GetNumberOfInputPorts();

	if (num>currentPortNum-1)
    SetNumberOfInputs(num+1);

  SetInputData(num,input);
}

//----------------------------------------------------------------------------
// Get the MTime. Take in consideration also modifications to the ALBA data pipe
vtkMTimeType vtkALBADataPipe::GetMTime()
{
	vtkMTimeType mtime = this->Superclass::GetMTime();

  if (m_DataPipe)
  {
		vtkMTimeType dpipeMTime = m_DataPipe->GetMTime();
    if (dpipeMTime > mtime)
    {
      mtime = dpipeMTime;
    }
  }

  return mtime;
}

//------------------------------------------------------------------------------
vtkExecutive *vtkALBADataPipe::CreateDefaultExecutive()
{
	return vtkALBADataPipeExecutive::New();
}

//------------------------------------------------------------------------------
vtkMTimeType vtkALBADataPipe::GetInformationTime()
{
	// 0 if the executive was replaced: the information is then always considered outdated
	vtkALBADataPipeExecutive *executive = vtkALBADataPipeExecutive::SafeDownCast(this->GetExecutive());
	return executive ? executive->GetInformationTime() : 0;
}

//------------------------------------------------------------------------------
void vtkALBADataPipe::UpdateInformation()
{
  // forward event to ALBA data pipe
  if (m_DataPipe)
    m_DataPipe->OnPreUpdate();

  this->Superclass::UpdateInformation();	
}

//------------------------------------------------------------------------------
int vtkALBADataPipe::RequestData(vtkInformation *request,	vtkInformationVector **inputVector,	vtkInformationVector *outputVector)
{
	if(m_DataPipe && m_DataPipe->IsA("albaDataPipeCustom"))
     m_DataPipe->OnUpdate();


	for (int i = 0; i < this->GetNumberOfInputPorts(); ++i)
	{
		vtkDataObject *input = vtkDataObject::GetData(inputVector[i]);
		vtkInformation *out_info = outputVector->GetInformationObject(i);
		vtkDataObject *output = vtkDataObject::GetData(out_info);

		if (!input)
			return 0;

		// if the data type is different recreate the output
		if (!output || !output->IsA(input->GetClassName()))
		{
			vtkSmartPointer<vtkDataObject> new_output;
			new_output.TakeReference(input->NewInstance());
			out_info->Set(vtkDataObject::DATA_OBJECT(), new_output);
			output = new_output;
		}

		output->ShallowCopy(input);
	}


  // forward event to ALBA data pipe
  if(m_DataPipe && !m_DataPipe->IsA("albaDataPipeCustom"))
    m_DataPipe->OnUpdate();

  return 1;
}

