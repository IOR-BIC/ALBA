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

#include "albaPolyDataNormalsProvider.h"
#include "vtkALBAPolyDataNormals.h"
#include <vector>

struct PolyDataNormalsFilterList
{
	vtkAlgorithmOutput *m_Port;
	vtkALBAPolyDataNormals *m_Filter;
	int m_ReferenceCount;
};

// filters shared by all the visual pipes
static std::vector<PolyDataNormalsFilterList> glo_NormalsFilters;

//----------------------------------------------------------------------------
albaPolyDataNormalsProvider::albaPolyDataNormalsProvider()
{
	m_Port = NULL;
}

//----------------------------------------------------------------------------
albaPolyDataNormalsProvider::~albaPolyDataNormalsProvider()
{
	ReleaseFilter();
}

//----------------------------------------------------------------------------
vtkALBAPolyDataNormals *albaPolyDataNormalsProvider::GetFilter(vtkAlgorithmOutput *port)
{
	// if a filter already exists release it
	ReleaseFilter();

	m_Port = port;
	int pos = GetFilterIndex(port);
	if (pos != -1)
	{
		glo_NormalsFilters[pos].m_ReferenceCount++;
		return glo_NormalsFilters[pos].m_Filter;
	}

	PolyDataNormalsFilterList newFilter;
	newFilter.m_Port = port;
	newFilter.m_Filter = vtkALBAPolyDataNormals::New();
	newFilter.m_Filter->SetComputePointNormals(true);
	newFilter.m_Filter->SetInputConnection(port);
	newFilter.m_Filter->SetFeatureAngle(91);
	newFilter.m_Filter->AutoOrientNormalsOn();
	newFilter.m_ReferenceCount = 1;
	glo_NormalsFilters.push_back(newFilter);

	return newFilter.m_Filter;
}

//----------------------------------------------------------------------------
void albaPolyDataNormalsProvider::ReleaseFilter()
{
	int pos = GetFilterIndex(m_Port);

	if (pos != -1)
	{
		glo_NormalsFilters[pos].m_ReferenceCount--;
		if (glo_NormalsFilters[pos].m_ReferenceCount == 0)
		{
			glo_NormalsFilters[pos].m_Filter->Delete();
			glo_NormalsFilters.erase(glo_NormalsFilters.begin() + pos);
		}
	}

	m_Port = NULL;
}

//----------------------------------------------------------------------------
int albaPolyDataNormalsProvider::GetFilterIndex(vtkAlgorithmOutput *port)
{
	if (port == NULL)
		return -1;

	for (int i = 0; i < glo_NormalsFilters.size(); i++)
		if (glo_NormalsFilters[i].m_Port == port)
			return i;

	return -1;
}
