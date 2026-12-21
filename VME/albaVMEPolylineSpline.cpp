/*=========================================================================

 Program: ALBA (Agile Library for Biomedical Applications)
 Module: albaVMEPolylineSpline
 Authors: Daniele Giunchi & Matteo Giacomoni, Nicola Vanella
 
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

#include "albaVMEPolylineSpline.h"
#include "albaTransform.h"
#include "albaStorageElement.h"
#include "albaIndent.h"
#include "albaDataPipeCustom.h"
#include "albaVMEPolyline.h"
#include "albaVMEOutputPolyline.h"
#include "albaGUI.h"
#include "mmaMaterial.h"

#include "vtkALBASmartPointer.h"
#include "vtkALBADataPipe.h"
#include "vtkPolyData.h"
#include "vtkKochanekSpline.h"
#include "vtkPoints.h"
#include "vtkTransform.h"
#include "vtkCellArray.h"
#include "vtkPointData.h"
#include "vtkIdList.h"
#include "vtkCellData.h"
#include "vtkTransformPolyDataFilter.h"

#include "vtkMath.h"
#include <vector>

#include <assert.h>
#include "albaVMELandmarkCloud.h"
#include "albaVME.h"
#include "albaVMEOutput.h"

//-------------------------------------------------------------------------
albaCxxTypeMacro(albaVMEPolylineSpline)
//-------------------------------------------------------------------------

//-------------------------------------------------------------------------
albaVMEPolylineSpline::albaVMEPolylineSpline()
{
  albaNEW(m_Transform);
  albaVMEOutputPolyline *output=albaVMEOutputPolyline::New(); // an output with no data
  output->SetTransform(m_Transform); // force my transform in the output
  SetOutput(output);

  DependsOnLinkedNodeOn();

  // attach a datapipe which creates a bridge between VTK and ALBA
  albaDataPipeCustom *dpipe = albaDataPipeCustom::New();
  dpipe->SetDependOnAbsPose(true);
  SetDataPipe(dpipe);
	
	m_Polyline = NULL;
	vtkNEW(m_Polyline);
  dpipe->SetInput(m_Polyline);

	m_SplineCoefficient = 50;
  m_OrderByAxisMode   = AXIS_NONE;

	m_ClosePolyline = false;
	m_SplineTension = 0;
  //m_MinimumSpacing = 0.;
}
//-------------------------------------------------------------------------
albaVMEPolylineSpline::~albaVMEPolylineSpline()
{
  vtkDEL(m_Polyline);
  albaDEL(m_Transform);
  SetOutput(NULL);
}

//-------------------------------------------------------------------------
int albaVMEPolylineSpline::DeepCopy(albaVME *a)
{ 
  if (Superclass::DeepCopy(a)==ALBA_OK)
  {
    albaVMEPolylineSpline *splinePolyline = albaVMEPolylineSpline::SafeDownCast(a);
    albaVME *linked_node = splinePolyline->GetPolylineLink();
    if (linked_node)
    {
      this->SetPolylineLink(linked_node);
    }
    
    m_Transform->SetMatrix(splinePolyline->m_Transform->GetMatrix());

    albaDataPipeCustom *dpipe = albaDataPipeCustom::SafeDownCast(GetDataPipe());
    if (dpipe)
    {
      dpipe->SetInput(m_Polyline);
    }
    m_SplineCoefficient = splinePolyline->m_SplineCoefficient;
    m_OrderByAxisMode = splinePolyline->m_OrderByAxisMode;
    m_ClosePolyline = splinePolyline->m_ClosePolyline;
    m_SplineTension = splinePolyline->m_SplineTension;

    return ALBA_OK;
  }  
  return ALBA_ERROR;
}

//-------------------------------------------------------------------------
bool albaVMEPolylineSpline::Equals(albaVME *vme)
{
  bool ret = false;
  if (Superclass::Equals(vme))
  {
    ret = m_Transform->GetMatrix() == ((albaVMEPolylineSpline *)vme)->m_Transform->GetMatrix() && \
          GetPolylineLink() == ((albaVMEPolylineSpline *)vme)->GetPolylineLink() && \
          m_OrderByAxisMode == ((albaVMEPolylineSpline *)vme)->m_OrderByAxisMode &&
          m_ClosePolyline == ((albaVMEPolylineSpline *)vme)->m_ClosePolyline &&
          m_SplineTension == ((albaVMEPolylineSpline *)vme)->m_SplineTension &&
          m_SplineCoefficient == ((albaVMEPolylineSpline *)vme)->m_SplineCoefficient;

  }
  return ret;
}

//-------------------------------------------------------------------------
albaVMEOutputPolyline *albaVMEPolylineSpline::GetPolylineOutput()
{
  return (albaVMEOutputPolyline *)GetOutput();
}

//-------------------------------------------------------------------------
void albaVMEPolylineSpline::SetMatrix(const albaMatrix &mat)
{
  m_Transform->SetMatrix(mat);
  Modified();
}

//-------------------------------------------------------------------------
bool albaVMEPolylineSpline::IsAnimated()
{
  return false;
}

//-------------------------------------------------------------------------
bool albaVMEPolylineSpline::IsDataAvailable()
{
  if(GetPolylineLink())
    return GetPolylineLink()->IsDataAvailable();
  else
    return false;
}

//-------------------------------------------------------------------------
void albaVMEPolylineSpline::GetLocalTimeStamps(std::vector<albaTimeStamp> &kframes)
{
  kframes.clear(); // no timestamps
}

//-----------------------------------------------------------------------
void albaVMEPolylineSpline::InternalUpdate() //Multi
{
	//wxBusyCursor wait;

	albaVMEPolyline *vmePL = albaVMEPolyline::SafeDownCast(GetPolylineLink());
	albaVMELandmarkCloud *vmeLC = albaVMELandmarkCloud::SafeDownCast(GetPolylineLink());

	if (vmePL == NULL && vmeLC == NULL)
	{
		return;
	}

	
	vtkALBASmartPointer<vtkPolyData> poly;

	if (vmePL) 
	{
		vmePL->Update();

		vtkPolyData *polyline = ((vtkPolyData *)vmePL->GetOutput()->GetVTKData());

		// order the copy, not the data of the linked polyline
		poly->DeepCopy(polyline);

		if (m_OrderByAxisMode) OrderPolylineByAxis(poly, m_OrderByAxisMode);
	}
	else
	{
		vmeLC->Update();

		vtkALBASmartPointer<vtkPoints> in_points;
		vtkALBASmartPointer<vtkCellArray> in_cells;
		vtkIdType pointId[2];

		for (int i = 0; i < vmeLC->GetNumberOfChildren(); i++)
		{
			double point[3], rot[3];
			vmeLC->GetChild(i)->GetOutput()->GetPose(point, rot);
			in_points->InsertNextPoint(point);

			if (i > 0)
			{
				pointId[0] = i - 1;
				pointId[1] = i;
				in_cells->InsertNextCell(2, pointId);
			}
		}

		in_points->Modified();

		poly->SetPoints(in_points);
		poly->SetLines(in_cells);
		poly->Modified();


		albaMatrix *vmeAbsPose = vmeLC->GetOutput()->GetAbsMatrix();

		if (vmeAbsPose)
			this->SetAbsMatrix(*vmeAbsPose, vmeLC->GetTimeStamp());
	}
	

  this->SplinePolyline(poly); // generate the "splined" polyline, as a single polyline cell

  m_Polyline->DeepCopy(poly);

	Modified();
}
//-----------------------------------------------------------------------
void albaVMEPolylineSpline::InternalPreUpdate()
{
}
//-----------------------------------------------------------------------
int albaVMEPolylineSpline::InternalStore(albaStorageElement *parent)
{  
	if (Superclass::InternalStore(parent) == ALBA_OK)
	{
		if (parent->StoreMatrix("Transform", &m_Transform->GetMatrix()) == ALBA_OK &&
			parent->StoreInteger("AxisReorder", m_OrderByAxisMode) == ALBA_OK &&
			parent->StoreInteger("ClosePolyline", m_ClosePolyline) == ALBA_OK &&
			parent->StoreInteger("SplineDensity", m_SplineCoefficient) == ALBA_OK &&
			parent->StoreDouble("SplineTension", m_SplineTension) == ALBA_OK)
			return ALBA_OK;
	}
  return ALBA_ERROR;
}
//-----------------------------------------------------------------------
int albaVMEPolylineSpline::InternalRestore(albaStorageElement *node)
{
  if (Superclass::InternalRestore(node)==ALBA_OK)
  {
    albaMatrix matrix;
    if (node->RestoreMatrix("Transform",&matrix)==ALBA_OK)
    {
			node->RestoreInteger("AxisReorder", m_OrderByAxisMode);
			node->RestoreInteger("ClosePolyline", m_ClosePolyline);
			// missing in files saved before they existed: the defaults are kept
			node->RestoreInteger("SplineDensity", m_SplineCoefficient);
			node->RestoreDouble("SplineTension", m_SplineTension);
      m_Transform->SetMatrix(matrix);
			GetViewManager()->CameraUpdate();
      return ALBA_OK;
    }
  }

  return ALBA_ERROR;
}

//-----------------------------------------------------------------------
void albaVMEPolylineSpline::Print(std::ostream& os, const int tabs)
{
  Superclass::Print(os,tabs);
  albaIndent indent(tabs);

  albaMatrix m = m_Transform->GetMatrix();
  m.Print(os,indent.GetNextIndent());
}

//-------------------------------------------------------------------------
char** albaVMEPolylineSpline::GetIcon() 
{
  #include "albaVMEPolylineSpline.xpm"
  return albaVMEPolylineSpline_xpm;
}

//-------------------------------------------------------------------------
void albaVMEPolylineSpline::SetPolylineLink(albaVME *n)
{
	SetMandatoryLink("PolylineSource", n);
}

//-------------------------------------------------------------------------
albaVME *albaVMEPolylineSpline::GetPolylineLink()
{
  return GetLink("PolylineSource");
}

//-------------------------------------------------------------------------
albaGUI* albaVMEPolylineSpline::CreateGui()
{
	albaID sub_id = -1;

  m_Gui = albaVME::CreateGui(); // Called to show info about vmes' type and name
  m_Gui->SetListener(this);
  m_Gui->Divider();

	albaVME *polyline_vme = GetPolylineLink();
  m_PolylineLinkName = polyline_vme ? polyline_vme->GetName() : "none";
  m_Gui->Button(ID_LINK_POLYLINE,&m_PolylineLinkName,"Polyline / Landmark Cloud", "Select the Polyline or Landmark Cloud to create the Spline");
	m_Gui->Bool(ID_CLOSE_POLYLINE, "Close Polyline", &m_ClosePolyline, 1);
	m_Gui->Label("Spline:");
	m_Gui->Slider(ID_NUMBER_NODES, "Density", &m_SplineCoefficient, 5, 100, "Average number of points of the spline for each segment of the source, the points are equally spaced along the spline");
	m_Gui->FloatSlider(ID_SPLINE_PARAMETERS, "Tension", &m_SplineTension, -1, 1, "How tight the curve is: 1 gives almost straight segments, -1 a looser and rounder curve");
	m_Gui->Update();
	//this->InternalUpdate();

  return m_Gui;
}

//-------------------------------------------------------------------------
void albaVMEPolylineSpline::OnEvent(albaEventBase *alba_event)
{
  // events to be sent up or down in the tree are simply forwarded
  if (albaEvent *e = albaEvent::SafeDownCast(alba_event))
  {
    switch(e->GetId())
    {
      case ID_LINK_POLYLINE:
      {
        albaID button_id = e->GetId();
        albaVME *n = GetLogicManager()->ChooseVME("Choose vme", &albaVMEPolylineSpline::PolylineAccept);
        if (n != NULL)
        {
					SetPolylineLink(n);
					m_PolylineLinkName = n->GetName();
					InternalUpdate();
          GetPolylineOutput()->Update();
					m_Gui->Update();
					GetViewManager()->CameraUpdate();
        }
      }
      break;
			case ID_CLOSE_POLYLINE:
			case ID_SPLINE_PARAMETERS:
			case ID_NUMBER_NODES:
				{
					InternalUpdate();
          GetPolylineOutput()->Update();
					Update();
					GetViewManager()->CameraUpdate();
				}
				break;
      default:
      albaVME::OnEvent(alba_event);
    }
  }
  else
  {
    Superclass::OnEvent(alba_event);
  }
}

//-------------------------------------------------------------------------
void albaVMEPolylineSpline::OrderPolyline(vtkPolyData *polyline)
{
  //cell 
  vtkALBASmartPointer<vtkCellArray> cellArray;
	vtkIdType pointId[2];

  for(int i = 0; i< polyline->GetNumberOfPoints();i++)
  {
    if (i > 0)
    {             
      pointId[0] = i - 1;
      pointId[1] = i;
      cellArray->InsertNextCell(2 , pointId);
    }
  }

  polyline->SetLines(cellArray);
  polyline->Modified();
}

//-------------------------------------------------------------------------
// Copies to toId the cell data of the polyline cell that contains both points, null data if no cell does.
// The polyline links must be built.
static void CopyEdgeCellData(vtkPolyData *polyline, vtkIdType p1, vtkIdType p2, vtkCellData *toData, vtkIdType toId)
{
	vtkALBASmartPointer<vtkIdList> cellIds;
	polyline->GetPointCells(p1, cellIds);

	for (vtkIdType i = 0; i < cellIds->GetNumberOfIds(); i++)
		if (polyline->IsPointUsedByCell(p2, cellIds->GetId(i)))
		{
			toData->CopyData(polyline->GetCellData(), cellIds->GetId(i), toId);
			return;
		}

	toData->NullData(toId);
}

//-------------------------------------------------------------------------
void albaVMEPolylineSpline::SplinePolyline(vtkPolyData *polyline)
{
	vtkPoints *pts = polyline->GetPoints();
	vtkIdType numPts = pts ? pts->GetNumberOfPoints() : 0;
	bool closed = m_ClosePolyline && numPts > 2;
	vtkIdType numSegments = numPts < 2 ? 0 : (closed ? numPts : numPts - 1);
	int density = m_SplineCoefficient > 0 ? m_SplineCoefficient : 1;

	// centripetal parametrization: the parameter interval of a segment is the square root of its length,
	// on a closed spline param[numPts] is the first point again
	std::vector<double> param(numPts + 1, 0.0);
	for (vtkIdType k = 1; k <= numSegments; k++)
	{
		double p0[3], p1[3];
		pts->GetPoint(k - 1, p0);
		pts->GetPoint(k % numPts, p1);
		double interval = sqrt(sqrt(vtkMath::Distance2BetweenPoints(p0, p1)));
		param[k] = param[k - 1] + (interval > 1e-6 ? interval : 1e-6); // coincident points
	}

	vtkALBASmartPointer<vtkKochanekSpline> splineX;
	vtkALBASmartPointer<vtkKochanekSpline> splineY;
	vtkALBASmartPointer<vtkKochanekSpline> splineZ;
	vtkKochanekSpline *splines[3] = { splineX, splineY, splineZ };
	for (int c = 0; c < 3; c++)
	{
		splines[c]->SetClosed(closed);
		splines[c]->SetDefaultTension(m_SplineTension);
		if (closed)
			splines[c]->SetParametricRange(param[0], param[numPts]);

		for (vtkIdType k = 0; k < numPts; k++)
			splines[c]->AddPoint(param[k], pts->GetPoint(k)[c]);
	}

	// arc length of the spline, measured on a fine sampling of each segment
	int fineSteps = 4 * density;
	vtkIdType numFine = numSegments * fineSteps + 1;
	std::vector<double> fineLength(numFine, 0.0);
	double previous[3], current[3];
	for (vtkIdType f = 0; f < numFine && numSegments > 0; f++)
	{
		vtkIdType k = f / fineSteps < numSegments ? f / fineSteps : numSegments - 1;
		double t = param[k] + (param[k + 1] - param[k]) * (f - k * fineSteps) / fineSteps;
		current[0] = splineX->Evaluate(t); current[1] = splineY->Evaluate(t); current[2] = splineZ->Evaluate(t);
		if (f > 0)
			fineLength[f] = fineLength[f - 1] + sqrt(vtkMath::Distance2BetweenPoints(previous, current));
		previous[0] = current[0]; previous[1] = current[1]; previous[2] = current[2];
	}
	double length = numSegments > 0 ? fineLength[numFine - 1] : 0;

	// the points are spaced at a constant length along the spline, "density" points per segment on average.
	// An open spline starts and ends on the source end points, a closed one goes back to the first point
	// without repeating it. The point data are interpolated on the source segment of each point.
	// A source with less than 2 points, or of null length, is kept as it is.
	bool resample = numSegments > 0 && length > 0;
	vtkIdType numSplined = resample ? numSegments * density + (closed ? 0 : 1) : numPts;
	double stepLength = resample ? length / (closed ? numSplined : numSplined - 1) : 0;

	// new points at every call: the output must not share them with a previous one
	vtkALBASmartPointer<vtkPoints> splinedPoints;
	vtkALBASmartPointer<vtkPointData> pointData;
	pointData->InterpolateAllocate(polyline->GetPointData(), numSplined);

	// the output is a single polyline cell, so that the filters working by cell (e.g. tubes) see one continuous line
	vtkALBASmartPointer<vtkCellArray> lines;
	if (numSplined > 0)
		lines->InsertNextCell(resample && closed ? numSplined + 1 : numSplined);

	vtkIdType f = 0;
	for (vtkIdType id = 0; id < numSplined; id++)
	{
		if (!resample)
		{
			splinedPoints->InsertPoint(id, pts->GetPoint(id));
			pointData->CopyData(polyline->GetPointData(), id, id);
		}
		else
		{
			// fine step that contains the arc length of this point, then the parameter by linear interpolation in it
			double s = (!closed && id == numSplined - 1) ? length : stepLength * id;
			while (f < numFine - 2 && fineLength[f + 1] < s)
				f++;
			double stepFraction = fineLength[f + 1] > fineLength[f] ? (s - fineLength[f]) / (fineLength[f + 1] - fineLength[f]) : 0;
			stepFraction = stepFraction < 0 ? 0 : (stepFraction > 1 ? 1 : stepFraction);

			vtkIdType k = f / fineSteps < numSegments ? f / fineSteps : numSegments - 1;
			double weight = (f - k * fineSteps + stepFraction) / fineSteps;
			double t = param[k] + (param[k + 1] - param[k]) * weight;

			splinedPoints->InsertPoint(id, splineX->Evaluate(t), splineY->Evaluate(t), splineZ->Evaluate(t));
			pointData->InterpolateEdge(polyline->GetPointData(), id, k, (k + 1) % numPts, weight);
		}
		lines->InsertCellPoint(id);
	}

	if (resample && closed)
		lines->InsertCellPoint(0);

  /*if(m_MinimumSpacing != 0.)
    OptimizeMinimumSpacingSpline();*/

	// the cell data are kept only for a source made of one cell, the only case that matches the output cell
	vtkALBASmartPointer<vtkCellData> cellData;
	if (polyline->GetNumberOfCells() == 1)
	{
		cellData->CopyAllocate(polyline->GetCellData(), 1);
		vtkIdType firstCell = 0;
		cellData->CopyData(polyline->GetCellData(), firstCell, firstCell);
	}

  polyline->SetPoints(splinedPoints);
	polyline->SetVerts(NULL);
	polyline->SetLines(lines);
	polyline->SetPolys(NULL);
	polyline->SetStrips(NULL);
	polyline->GetPointData()->ShallowCopy(pointData);
	polyline->GetCellData()->ShallowCopy(cellData);
	polyline->Modified();
}

/*/-------------------------------------------------------------------------
void albaVMEPolylineSpline::OptimizeMinimumSpacingSpline()
{
  vtkPoints *points = vtkPoints::New();

  double minimumSpacing2 = m_MinimumSpacing * m_MinimumSpacing;
  double previousPoint[3];
  for(int i = 0; i< m_PointsSplined->GetNumberOfPoints(); i++)
  {
    if(i == 0)
    {
      m_PointsSplined->GetPoint(i,previousPoint);
      points->InsertNextPoint(previousPoint);
    }
    else
    {
      double controlPoint[3];
      m_PointsSplined->GetPoint(i,controlPoint);
      double distance2 = vtkMath::Distance2BetweenPoints(controlPoint,previousPoint);
      if(minimumSpacing2 < distance2)
      {
        points->InsertNextPoint(controlPoint);
        m_PointsSplined->GetPoint(i,previousPoint);
      }
    }
    

  }

  m_PointsSplined->DeepCopy(points);
  vtkDEL(points);
}*/

//-------------------------------------------------------------------------
mmaMaterial *albaVMEPolylineSpline::GetMaterial()
{
  mmaMaterial *material = (mmaMaterial *)GetAttribute("MaterialAttributes");
  if (material == NULL)
  {
    material = mmaMaterial::New();
    SetAttribute("MaterialAttributes", material);
    if (m_Output)
    {
      ((albaVMEOutputPolyline *)m_Output)->SetMaterial(material);
    }
  }
  return material;
}

//-------------------------------------------------------------------------
void albaVMEPolylineSpline::SetColor(double r, double g, double b)
{
	albaVMEPolyline *polyline_vme = (albaVMEPolyline*)GetPolylineLink();

	if (polyline_vme)
	{
		polyline_vme->GetMaterial()->m_MaterialType = mmaMaterial::USE_LOOKUPTABLE;
		polyline_vme->GetMaterial()->m_Diffuse[0] = r;
		polyline_vme->GetMaterial()->m_Diffuse[1] = g;
		polyline_vme->GetMaterial()->m_Diffuse[2] = b;
		polyline_vme->GetMaterial()->UpdateProp();
	}
}

//-------------------------------------------------------------------------
void albaVMEPolylineSpline::OrderPolylineByAxis(vtkPolyData* polyline, int axis)
{
	int coord = (axis == AXIS_X) ? 0 : (axis == AXIS_Y) ? 1 : (axis == AXIS_Z) ? 2 : -1;
	vtkIdType numPts = polyline->GetNumberOfPoints();
	if (coord < 0 || numPts < 2)
		return;

	double firstPoint[3], lastPoint[3];
	polyline->GetPoint(0, firstPoint);
	polyline->GetPoint(numPts - 1, lastPoint);

	// the polyline is reversed when it runs against the axis, together with its point and cell data
	if (firstPoint[coord] <= lastPoint[coord])
		return;

	vtkALBASmartPointer<vtkPoints> newPoints;
	vtkALBASmartPointer<vtkCellArray> newLines;
	vtkALBASmartPointer<vtkPointData> newPointData;
	vtkALBASmartPointer<vtkCellData> newCellData;
	newPointData->CopyAllocate(polyline->GetPointData(), numPts);
	newCellData->CopyAllocate(polyline->GetCellData(), numPts - 1);
	polyline->BuildLinks();

	for (vtkIdType i = 0; i < numPts; i++)
	{
		newPoints->InsertNextPoint(polyline->GetPoint(numPts - 1 - i));
		newPointData->CopyData(polyline->GetPointData(), numPts - 1 - i, i);

		if (i > 0)
		{
			vtkIdType pointId[2] = { i - 1, i };
			newLines->InsertNextCell(2, pointId);
			CopyEdgeCellData(polyline, numPts - i, numPts - 1 - i, newCellData, i - 1);
		}
	}

	polyline->DeleteLinks();
	polyline->SetPoints(newPoints);
	polyline->SetLines(newLines);
	polyline->GetPointData()->ShallowCopy(newPointData);
	polyline->GetCellData()->ShallowCopy(newCellData);
}
