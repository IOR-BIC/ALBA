/*=========================================================================
Program:   ALBA (Agile Library for Biomedical Applications)
Module:    albaTool2DMeasure.h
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

#ifndef __albaTool2DMeasure_h
#define __albaTool2DMeasure_h

//----------------------------------------------------------------------------
// Include :
//----------------------------------------------------------------------------
/*#include "appGeometry.h"*/

#include "albaEvent.h"
#include "albaInteractionTool.h"
#include "albaActor2dStackHelper.h"
#include "albaGeometryUtils.h"
#include "albaServiceClient.h"
#include "vtkALBASmartPointer.h"

//----------------------------------------------------------------------------
// Forward references :
//----------------------------------------------------------------------------
class albaRWI;
class albaRWIBase;

class vtkALBATextActorMeter;
class vtkActor2D;
class vtkCoordinate;
class vtkLineSource;
class vtkPointSource;
class vtkPolyDataMapper2D;
class vtkRenderWindow;
class vtkRenderer;
class vtkRendererCollection;
class vtkTextActor;

#define TEXT_W_SHIFT 10
#define TEXT_H_SHIFT 5
// #define POINT_UPDATE_DISTANCE 4
// #define POINT_UPDATE_DISTANCE_2 (POINT_UPDATE_DISTANCE * POINT_UPDATE_DISTANCE)

// Class Name: albaTool2DMeasure
/** Base class of the tools drawing 2D measures in parallel views.
  The left button adds, edits, moves or rotates the measures; with SHIFT, or with CTRL
  while adding a measure, the button is left to the PER. The other buttons are not used. */
class ALBA_EXPORT albaTool2DMeasure : public albaInteractionTool, public albaServiceClient
{
public:

	albaTypeMacro(albaTool2DMeasure, albaInteractionTool);

	enum MEASURE_INTERACTIONS
	{
		ID_MEASURE_STARTED = MINID,
		ID_MEASURE_FINISHED,
		ID_MEASURE_ADDED,
		ID_MEASURE_CHANGED,
		ID_MEASURE_MOVED,
		ID_MEASURE_SELECTED,
	};

	enum MEASURE_ACTIONS
	{
		ACTION_NONE = 0,
		ACTION_ADD_MEASURE,
		ACTION_EDIT_MEASURE,
		ACTION_MOVE_MEASURE,
		ACTION_ROTATE_MEASURE,
		ACTION_ROTATING_MEASURE,
	};

	enum LINE_POINT
	{
		NO_POINT = 0,
		POINT_1,
		POINT_2,
		POINT_3,
		POINT_4,
	};

	/// TOOL EVENTS
	virtual bool OnLeftButtonDownImpl(albaRWIBase *rwi, vtkRenderer *ren, double pos[2]);
	virtual bool OnLeftButtonUpImpl(albaRWIBase *rwi, vtkRenderer *ren, double pos[2]);
	virtual bool OnDragImpl(albaRWIBase *rwi, vtkRenderer *ren, double pos[2]);
	virtual bool OnMoveImpl(albaRWIBase *rwi, vtkRenderer *ren, double pos[2]);

	/// MEASURE
	/** Add Measure*/
	virtual void AddMeasure(double *point1, double *point2 = NULL);
	/** Delete the Measure*/
	virtual void RemoveMeasure(int index);
	/** Delete all Measures*/
	virtual void RemoveAllMeasures();
	/** Select a Measure*/
	virtual void SelectMeasure(int index);
	/** Disable Measure*/
	virtual void ActivateMeasure(int index = -1 /*-1=All*/, bool activate = true);
	
	/** Enable/Disable Measure Interactor*/
	virtual void Enable(bool enable = true) { m_IsEnabled = enable; SelectMeasure(-1); };

	/** Enable/Disable Add Mode*/
	void EnableAddMeasure(bool move = true) { m_AddMeasureEnable = move; };
	/** Enable/Disable Editing Mode*/
	void EnableEditMeasure(bool edit = true) { m_EditMeasureEnable = edit; };
	/** Enable/Disable Moving Mode*/
	void EnableMoveMeasure(bool move = true) { m_MoveMeasureEnable = move; };
		
	/** Update All Actors*/
	virtual void Update(int index = -1 /*Update All*/) {};

	/// LOAD/SAVE
	virtual bool Load(albaVME *input, wxString tag) { return true; };
	virtual bool Save(albaVME *input, wxString tag) { return true; };

	/// GET
	/** Get Measure Value*/
	double GetMeasureValue(int index);
	/** Get Measure Text Value*/
	virtual albaString GetMeasureText(int index);	
	/** Get Measure Extra Label*/
	albaString GetMeasureLabel(int index);
	/** Get a string type of measure*/
	albaString GetMeasureType() { return m_MeasureTypeText; };
	
	/** Get Max Measures*/
	int GetMaxMeasures(){ return m_MaxMeasures; };
	/** Get Number of Measures*/
	int GetMeasureCount() {	return m_Measure2DVector.size(); };
	/** Returns the last Edited Measure index*/
	int GetLastEditedMeasureIndex() { return m_LastEditing; }
	/** Returns the Current Measure Selected index*/
	inline int GetSelectedMeasure() { return m_CurrMeasure; }
	/** Measure Interactor Is Enabled */
	bool IsEnabled() { return m_IsEnabled; };
		
	double GetPointSize() { return m_PointSize; };
	double GetLineWidth() { return m_LineWidth; };
	
	/// SET
	/** Set Max Measures*/
	void SetMaxMeasures(int maxMeasures) { m_MaxMeasures = maxMeasures; };
	/** Set Measure Extra Label*/
	void SetMeasureLabel(int index, albaString text);

	/** Set Color Default*/
	void SetColorDefault(double r, double g, double b, double a = 1.0) { iSetColor(COLOR_DEFAULT, r, g, b, a); };
	/** Set Color Selection*/
	void SetColorSelection(double r, double g, double b, double a = 1.0) { iSetColor(COLOR_SELECTION, r, g, b, a); };
	/** Set Color Edit*/
	void SetColorEdit(double r, double g, double b, double a = 1.0) { iSetColor(COLOR_EDIT, r, g, b, a); };
	/** Set Color For Disable Measure*/
	void SetColorDisable(double r, double g, double b, double a = 1.0) { iSetColor(COLOR_DISABLE, r, g, b, a); };
	/** Set Color For Disable Measure*/
	void SetColorText(double r, double g, double b, double a = 1.0) { iSetColor(COLOR_TEXT, r, g, b, a); };

	virtual void SetPointSize(double size) {};
	virtual void SetLineWidth(double width) {};

	virtual void Show(bool show) {};

	/** Show/Hide Text Labels*/
	void ShowText(bool show);
	void ShowText(int measure, bool show);

	/** Set the renderer of the measures: the measures of the old renderer are removed */
	void SetRenderer(vtkRenderer *ren);

	/* Call Rendering and Camera Update */
	void Render();

	/** return the current rwi */
	albaRWIBase* GetCurrentRwi() { return m_CurrentRwi; }
	albaRWIBase* GetCurrentRwi(int m) {	return m_Measure2DVector[m].Rwi; }

	int GetCurrPlane() { return m_CurrPlane; }
	void SetCurrPlane(int plane) { m_CurrPlane = plane; }

	// Update and Draw All Measure
	virtual void ReDrawAll() {};

	void SetUpdateDistance(double  dist);

	/** Set Measure Action (None, Add, Edit, Move) and Update mouse Cursor */
	void SetAction(MEASURE_ACTIONS action);
	
protected:

	struct Measure2D
	{
		bool Active;
		albaString MeasureType;
		albaString Text;
		albaString Label;
		vtkRenderer *Renderer = NULL;
		albaRWIBase *Rwi;
		double Value = 0.0;
		//std::vector<double[3]> Points;
	};

	// Measure Vector
	std::vector<Measure2D> m_Measure2DVector;
	int m_MaxMeasures;

	enum AXIS { X, Y, Z, };
	enum Colors { COLOR_DEFAULT, COLOR_EDIT, COLOR_SELECTION, COLOR_DISABLE, COLOR_TEXT };
	
	albaTool2DMeasure();
	virtual ~albaTool2DMeasure();

	/** Update the renderer and the plane of the measures when the mouse goes on another RWI;
	return false if the RWI has no view or no renderer under the mouse: the measures do not work there */
	bool InitRenderer(albaRWIBase *rwi, vtkRenderer *ren);
		
	/** Draw New Measure*/
	virtual void DrawNewMeasure(double * wp) {};
	/** Move Measure*/
	virtual void MoveMeasure(int index, double *pointCoord) {};
	/** Edit Measure*/
	virtual void EditMeasure(int index, double *point) {};
	/** Rotate Measure*/
	virtual void RotateMeasure(int index, double *point) {};

	/** Find Measure Point and Set Action*/
	virtual void FindAndHighlight(double *pointCoord) {};

	/// Update
	virtual void UpdateEditActors(double * point1, double * point2 = NULL) {};
	virtual void UpdatePointActor(double * point) {};
	virtual void UpdateTextActor(int index, double * point);

	virtual void ShowEditLineActors() {};
	virtual void HideEditActors() {};

// 	/** Set Measure Action (None, Add, Edit, Move) and Update mouse Cursor */
// 	void SetAction(MEASURE_ACTIONS action);

	void SetColor(vtkActor2D *actor, Color *color);

	/** Get current Measure */
	MEASURE_ACTIONS GetAction() { return m_Action; }

	void iSetColor(int color, double r, double g, double b, double a);

	/// Utilities
	bool IsInBound(double *pos);
	void ScreenToWorld(double screen[2], double world[3]);
	double PixelSizeInWorld();
	void WorldToScreen(double world[3], double screen[2]);
	
	//vtkPointSource produces a random-distributed pointCloud, use this method to obtain a fixed position single point output
	vtkPointSource *GetNewPointSource();
	
	double DistanceBetweenPoints(double *point1, double *point2);
	double DistancePointToLine(double * point, double * lineP1, double * lineP2);
	void GetMidPoint(double(&midPoint)[3], double *point1, double *point2);
	bool FindPointOnLine(double(&point)[3], double *linePoint1, double *linePoint2, double distance);
	double GetAngle(double* point1, double* point2, double* origin);
	void RotatePoint(double *point, double *origin, double angle);
	int PointUpDownLine(double *point, double *lp1, double *lp2);
	void GetParallelLine(double(&point1)[3], double(&point2)[3], double *linePoint1, double *linePoint2, double distance);

	vtkALBASmartPointer<vtkRenderer> m_Renderer; ///< the front renderer of the view under the mouse, where the measures are drawn
	vtkRenderer					*m_CurrentRenderer;
	std::vector<vtkRenderer *> m_AllRenderersVector;
	vtkCoordinate							*m_Coordinate;

	albaRWIBase *m_CurrentRwi;

	// Text Actor Vector
	std::vector<vtkALBATextActorMeter *> m_TextActorVector;
	
 	albaString m_MeasureTypeText;


	Color m_Colors[5];

	int m_CurrPoint;

	double m_OldLineP1[3];
	double m_OldLineP2[3];

	bool m_IsInBound;
	bool m_ButtonDownInside;

	double m_StartMousePosition[3];
	
	bool m_EndMeasure;
	bool m_ParallelView;
	double m_ViewPlaneNormal[3];
	int m_CurrPlane;
	double m_ParallelScale_OnStart;

	int m_CurrMeasure;

	long m_AddMeasurePhase_Counter;

	double m_MeasureValue;
	int m_LastEditing;

	bool m_IsEnabled;
	bool m_MovingMeasure;
	bool m_AddMeasureEnable;
	bool m_EditMeasureEnable;
	bool m_MoveMeasureEnable;

	bool m_ShowText;
	bool m_ShowPoint;

	double m_PointSize;
	double m_LineWidth;
	int m_TextSide;

	double m_PointUpdateDist;
	double m_PointUpdateDist2;

private:


	MEASURE_ACTIONS m_Action; // Measure Action
	
	albaTool2DMeasure(const albaTool2DMeasure&);   // Not implemented.
	void operator=(const albaTool2DMeasure&);  // Not implemented.
	friend class albaTool2DMeasureTest;
};

#endif