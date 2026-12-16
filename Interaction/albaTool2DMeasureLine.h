/*=========================================================================
Program:   ALBA (Agile Library for Biomedical Applications)
Module:    albaTool2DMeasureLine.h
Language:  C++
Date:      $Date: 2021-01-01 12:00:00 $
Version:   $Revision: 1.0.0.0 $
Authors:   Gianluigi Crimi
==========================================================================
Copyright (c) BIC-IOR 2021 (https://github.com/IOR-BIC)

This software is distributed WITHOUT ANY WARRANTY; without even
the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR
PURPOSE. See the above copyright notice for more information.
=========================================================================*/

#ifndef __albaTool2DMeasureLine_h
#define __albaTool2DMeasureLine_h

//----------------------------------------------------------------------------
// Include :
//----------------------------------------------------------------------------
#include "albaTool2DMeasure.h"

//----------------------------------------------------------------------------
// Forward references :
//----------------------------------------------------------------------------
class vtkLineSource;
class vtkPolyDataMapper2D;
class vtkActor2D;

// Class Name: albaTool2DMeasureLine
class ALBA_EXPORT albaTool2DMeasureLine : public albaTool2DMeasure
{
public:

	albaTypeMacro(albaTool2DMeasureLine, albaTool2DMeasure);

	// MEASURE
	/** Add Measure*/
	virtual void AddMeasure(double *point1, double *point2);
	/** Edit Measure*/
	virtual void EditMeasure(int index, double *point);
	/** Delete the Measure*/
	virtual void RemoveMeasure(int index);
	/** Select a Measure*/
	virtual void SelectMeasure(int index);
	
	virtual void SetPointSize(double size);
	virtual void SetLineWidth(double width);

	virtual void Show(bool show);

	void SetLineExtensionLength(double length) { m_LineExtensionLength = length; };
	void SetLineStipplePattern(int lp) { m_LineStipplePattern = lp; };

	/** Get measure line extremity points*/
	void GetMeasureLinePoints(int index, double *point1, double *point2);

	bool Load(albaVME *input, albaString tag);
	bool Save(albaVME *input, albaString tag);

protected:

	albaTool2DMeasureLine();
	virtual ~albaTool2DMeasureLine();

	// Draw Measure
	void MoveMeasure(int index, double * point);
	void DrawNewMeasure(double * wp);
	
	// RENDERING
	virtual void UpdateLineActors(double * point1, double * point2);
	virtual void UpdatePointsActor(double * point1, double * point2);
	void UpdateLR(vtkLineSource *line, vtkLineSource *lineL, vtkLineSource *lineR);
	void UpdateTextActor(double * point1, double * point2);
	
	//UTILS
	virtual void FindAndHighlight(double * point);

	// Persistent line
	std::vector<albaActor2dStackHelper *> m_LineStackVector;
	std::vector<albaActor2dStackHelper *> m_LineStackVectorL;	// Persistent line
	std::vector<albaActor2dStackHelper *> m_LineStackVectorR;

	// Persistent Points
	std::vector<albaActor2dStackHelper *> m_PointsStackVectorL;
	std::vector<albaActor2dStackHelper *> m_PointsStackVectorR;

	double m_LineExtensionLength;
	int m_LineStipplePattern;

private:
	albaTool2DMeasureLine(const albaTool2DMeasureLine&);   // Not implemented.
	void operator=(const albaTool2DMeasureLine&);  // Not implemented.
	friend class albaTool2DMeasureLineTest;
};
#endif
