/*=========================================================================
Program:   ALBA (Agile Library for Biomedical Applications)
Module:    albaTool2DMeasureAngleLine.h
Language:  C++
Date:      $Date: 2021-01-01 12:00:00 $
Version:   $Revision: 1.0.0.0 $
Authors:   Nicola Vanella
==========================================================================
Copyright (c) BIC-IOR 2021 (https://github.com/IOR-BIC)

This software is distributed WITHOUT ANY WARRANTY; without even
the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR
PURPOSE. See the above copyright notice for more information.
=========================================================================*/

#ifndef __albaTool2DMeasureAngleLine_h
#define __albaTool2DMeasureAngleLine_h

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

// Class Name: albaTool2DMeasureAngleLine
class ALBA_EXPORT albaTool2DMeasureAngleLine : public albaTool2DMeasure
{
public:

	albaTypeMacro(albaTool2DMeasureAngleLine, albaTool2DMeasure);

	// MEASURE
	/** Add Measure*/
	virtual void AddMeasure(double *point1, double *point2, double *point3, double * point4);
	
	/** Edit Measure*/
	virtual void EditMeasure(int index, double *point1, double *point2, double *point3, double *point4);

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
	void GetMeasureLinePoints(int index, double *point1, double *point2, double * point3, double * point4);
	void GetCenter(int index, double *center);

	bool Load(albaVME *input, albaString tag);
	bool Save(albaVME *input, albaString tag);

	double GetMeasureAngle(int idx);
	double CalculateAngle(double * point1, double * point2, double * point3, double * point4);
protected:

	albaTool2DMeasureAngleLine();
	virtual ~albaTool2DMeasureAngleLine();

	// Draw Measure
	void MoveMeasure(int index, double * point);
	void DrawNewMeasure(double * wp);
	
	void UpdateMeasure(int index, double measure);

	// RENDERING
	virtual void UpdateLineActors(double * point1, double * point2, double * point3, double * point4);
	virtual void UpdatePointsActor(double * point1, double * point2, double * point3, double * point4);
	void UpdateCircleActor(double * point, double angle, double radius);
	void UpdateTextActor(double * point1, double * point2);

	/** Get Measure Text Value*/
	virtual albaString GetMeasureText(int index);
	
	// UTILS
	virtual void FindAndHighlight(double * point);

	// Persistent Points
	std::vector<albaActor2dStackHelper *> m_PointsStackVectorA;
	std::vector<albaActor2dStackHelper *> m_PointsStackVectorB;
	std::vector<albaActor2dStackHelper *> m_PointsStackVectorC;
	std::vector<albaActor2dStackHelper *> m_PointsStackVectorD;

	// Persistent line
	std::vector<albaActor2dStackHelper *> m_LineStackVectorAB;	// First Line 
	std::vector<albaActor2dStackHelper *> m_LineStackVectorCD; // Second Line

	// Persistent Circle
	std::vector<albaActor2dStackHelper *> m_CircleStackVector;

	std::vector<bool> m_SecondLineP1Added;
	std::vector<bool> m_SecondLineP2Added;
	std::vector<double> m_Angles;

	double m_LineExtensionLength;
	int m_LineStipplePattern;

	bool m_MoveLineAB;
	bool m_MoveLineCD;
	double m_OldLineP3[3];
	double m_OldLineP4[3];

	Color m_ColorAux;

	bool m_AddModeCompleted;

private:
	albaTool2DMeasureAngleLine(const albaTool2DMeasureAngleLine&);   // Not implemented.
	void operator=(const albaTool2DMeasureAngleLine&);  // Not implemented.
	friend class albaTool2DMeasureAngleLineTest;
};
#endif
