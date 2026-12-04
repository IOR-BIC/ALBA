/*=========================================================================

 Program: ALBA (Agile Library for Biomedical Applications)
 Module: albaVMELandmarkCloud
 Authors: Marco Petrone, Paolo Quadrani, Gianluigi Crimi
 
 Copyright (c) BIC
 All rights reserved. See Copyright.txt or


 This software is distributed WITHOUT ANY WARRANTY; without even
 the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR
 PURPOSE.  See the above copyright notice for more information.

=========================================================================*/

#ifndef __albaVMELandmarkCloud_h
#define __albaVMELandmarkCloud_h

//----------------------------------------------------------------------------
// Include:
//----------------------------------------------------------------------------
#include "albaVMEGeneric.h"
#include "albaEvent.h"

//----------------------------------------------------------------------------
// forward declarations :
//----------------------------------------------------------------------------
class albaVMELandmark;
class albaVMEOutputLandmarkCloud;
class mmaMaterial;
class vtkPolyData;

/** albaVMELandmarkCloud - this class represents a cloud of landmarks whose relative
position can change along time.

The landmarks are the albaVMELandmark children of the cloud: they are the master data and
hold names, positions and visibility along time. They are the only data stored in the MSF.

The cloud also keeps a polydata of points for each time stamp, used for rendering. It is
derived from the children and it is not stored: it is updated when a landmark is added,
moved, removed, shown or hidden. All the time stamps have one point for each landmark, in
the same order of the landmarks. Each point has:
- a visibility scalar, used by the visual pipe to draw the landmark or not
- a vertex cell, only if the point is visible
When a landmark is reparented to the cloud its point is added as not visible: it becomes
visible with ShowLandmark, if the landmark is visible at that time stamp.

Positions returned by GetLandmark are absolute, the ones of the polydata (GetPoint,
GetLandmarkPosition) are relative to the cloud.

The landmarks communicate with the cloud through the parent pointer, and some special
management is defined in albaLogicWithManagers.
@sa
albaVME albaVMELandmark albaLogicWithManagers.*/
class ALBA_EXPORT albaVMELandmarkCloud : public albaVMEGeneric
{
public:
  //------------------------------------------------------------------------------
  // Events
  //------------------------------------------------------------------------------
  /** Events sent to the observers, such as the visual pipes: they start from MINID as the gui ids of the receivers, which check the sender */
  enum LANDMARK_CLOUD_EVENT_IDS
  {
    ID_CLOUD_RADIUS_MODIFIED = MINID, ///< the radius is changed with SetRadius()
    ID_CLOUD_SPHERE_RES,              ///< the sphere resolution is changed with SetSphereResolution()
  };

  albaTypeMacro(albaVMELandmarkCloud, albaVMEGeneric);

  /** return the right type of output */
  virtual albaVMEOutput *GetOutput();

  /** return the output casted to albaVMEOutputLandmarkCloud */
  albaVMEOutputLandmarkCloud *GetPointSetOutput() {return (albaVMEOutputLandmarkCloud *)GetOutput();}

  /** Return the points of the cloud at the current time: one point for each landmark, relative to the cloud,
  with the visibility scalar and a vertex for the shown landmarks. Use it, not the output, where the landmark
  positions are needed (registration, export, centers): the output data is meant for the visualization. */
  vtkPolyData *GetPointSetData();

  /** Get the coordinates of the idx-th point at the time stamp t (the current time if t<0).
  Return ALBA_ERROR if the index is out of range. */
  virtual int GetPoint(int idx, double &x,double &y,double &z,albaTimeStamp t=-1);
  virtual int GetPoint(int idx, double xyz[3],albaTimeStamp t=-1);

  /** Return the number of points stored at the time stamp t (the current time if t<0) */
  virtual int GetNumberOfPoints(albaTimeStamp t=-1);

  /** Precess events coming from other objects */ 
  virtual void OnEvent(albaEventBase *alba_event);

  /** Copy the contents of another landmarkcloud into this one. */
  virtual int DeepCopy(albaVME *a);

	/** Copy landmarks form a specified landmark cloud */
	void CopyLandmarks(albaVMELandmarkCloud *lmc);

  /** Compare with another landmarkcloud. */
  virtual bool Equals(albaVME *vme);

  /**
  Return the modification time.*/
  virtual vtkMTimeType GetMTime();

  /**
  Add a new landmark an returns its index. BEWARE: landmark is added to all the
  VME-items, and its position should for each time frame by means SetPoint()
  The second syntax is used to add points in t=0, and is used in place of corresponding
  function of ex. RigidLandmarkClouds.
  The check for duplicates flag is used to inhibit append if the cloud contains a landmark 
  with the same name already. Set this flag to false for faster appending. 
*/
	int AppendLandmark(double x, double y, double z, const char *name);
	int AppendLandmark(double *pos, const char *name) {return AppendLandmark(pos[0], pos[1], pos[2], name); }
	int AppendLandmark(const char *name) { return AppendLandmark(0,0,0,name); }


	/** similar to Append Landmark but add the landmark in is absolute position (the lm position does not change after the append)*/
	int AppendAbsoluteLandmark(double x, double y, double z, const char *name);
	int AppendAbsoluteLandmark(double *pos, const char *name) { return AppendAbsoluteLandmark(pos[0], pos[1], pos[2], name); }
	int AppendAbsoluteLandmark(const char *name) { return AppendAbsoluteLandmark(0, 0, 0, name); }

  /** Set/Get a landmark. In case the specified idx is invalid return ALBA_ERROR*/
  int SetLandmark(int idx,double x,double y,double z,albaTimeStamp t=0);
	int SetLandmark(const char *name, double x, double y, double z, albaTimeStamp t = 0) { return this->SetLandmark(this->GetLandmarkIndex(name), x, y, z, t); }
	int SetLandmark(albaVMELandmark *lm, double x, double y, double z, albaTimeStamp t = 0) { return this->SetLandmark(this->GetLandmarkIndex(lm), x, y, z, t); }

  /** Get the absolute position of a landmark at the time stamp t (the current time if t<0).
  Return ALBA_ERROR if the landmark does not exist. */
  int GetLandmark(int idx, double &x,double &y,double &z,albaTimeStamp t=-1);
  int GetLandmark(const char *name, double &x,double &y,double &z,albaTimeStamp t=-1) {return this->GetLandmark(this->GetLandmarkIndex(name),x,y,z,t);}
  int GetLandmark(int idx, double xyz[3],albaTimeStamp t=-1);
  int GetLandmark(const char *name, double xyz[3],albaTimeStamp t=-1) {return this->GetLandmark(this->GetLandmarkIndex(name), xyz,t);}

  /** Find the index of a landmark given its name.*/
  albaVMELandmark *GetLandmark(const char *name);

  /** Get the landmark by index.*/
  albaVMELandmark *GetLandmark(int idx);

	/** Get index for specified LM*/
	int GetLandmarkIndex(albaVMELandmark *lm);

	/** Find the index of a landmark given its name*/
	int GetLandmarkIndex(const char *name);


  /** Return the position, relative to the cloud, of the landmark number 'idx' at the timestamp t.*/
  void GetLandmarkPosition(int idx, double pos[3], albaTimeStamp t=-1);

  
  /** Remove a landmark. In case the id is invalid return ALBA_ERROR
  BEWARE: landmark is removed from all the VME-items*/
  int RemoveLandmark(int idx);

  /** Get the number of landmarks of the cloud, it is the same for all the time frames */
  int GetNumberOfLandmarks();

  /** Set/get the name for idx-th landmark. Return null in case no landmark name 
  was defined for that index.*/
  virtual const char *GetLandmarkName(int idx);
  virtual void SetLandmarkName(int idx,const char *name);
  
  /**
  Set/Get the m_Radius of this landmark. The radius is stored as an TAG item: "LM_RADIUS".
  If no radius has been ever set, the default value is "1".*/
  virtual void SetRadius(double rad, bool force_update = false);
  virtual double GetRadius();

  /** Set/Get if the landmarks can be picked: when false the picking goes through them. It is not stored. */
  void SetPickable(bool pickable) {m_Pickable = pickable;}
  bool GetPickable() {return m_Pickable;}

  /**
  Set/Get the resolution of the landmarks' spheres. The resolution is stored as an TAG item: "LM_SPHERE_RESOLUTION".
  If no resolution has been ever set, default value is "15".*/
  virtual void SetSphereResolution(int res, bool force_update = false);
  virtual int GetSphereResolution();

  
  enum LANDMARK_CLOUD_WIDGET_ID
  {
    ID_LM_RADIUS = Superclass::ID_LAST,
    ID_LM_SPHERE_RESOLUTION,
    ID_LAST
  };

  /**
  Set/Get the visibility property for a given landmark for a given 
  time stamp. The visibility is stored as a scalar attribute of the
  associated polydata's point. Notice that visibility is implicitly defined
  as 'm_DefaultVisibility' when a position is specified for a timestamp nd nothing is specified
  for the visibility at that time. On the other hand, if visibility is defined
  for some time a position is implicitly defined for that time stamp.*/
  virtual int SetLandmarkVisibility(int idx,bool a,albaTimeStamp t=0);
  int SetLandmarkVisibility(const char *name,bool a,albaTimeStamp t=0) {return this->SetLandmarkVisibility(this->GetLandmarkIndex(name),a,t);}
  virtual bool GetLandmarkVisibility(int idx,albaTimeStamp t=0);
  bool GetLandmarkVisibility(const char *name,albaTimeStamp t=0) {return this->GetLandmarkVisibility(this->GetLandmarkIndex(name),t);}

  /** Get the default visibility of the points added to a new time frame */
  int GetDefaultVisibility() {return m_DefaultVisibility;}

  /** Return true if it's a rigid landmark cloud (i.e. it has a single time frame)*/
  bool IsRigid();

  /** Return icon */
  static char** GetIcon();

  /** Return pointer to material attribute. */
  mmaMaterial *GetMaterial();

  /** Return the suggested pipe-typename for the visualization of this vme */
  virtual albaString GetVisualPipe() {return albaString("albaPipeLandmarkCloud");};

  void Print(std::ostream &os, const int tabs=0);


  /** Return true if the data associated with the VME is present and updated at the current time.*/
  virtual bool IsDataAvailable();

	/** Add a child node: a landmark is also added, as not shown, to the points of the cloud */
	virtual int AddChild(albaVME *node);

	/** Remove a child node: a landmark is also removed from the points of the cloud */
	virtual void RemoveChild(albaVME *node);

	/** Show/hide a landmark in the cloud points: a shown landmark is drawn in the time stamps where it is visible */
	void ShowLandmark(albaVMELandmark *lm, bool show);
	void ShowAllLandmarks(bool show=true);

	/** Return true if the landmark is shown */
	bool IsLandmarkShow(albaVMELandmark *lm);

	/** Return the number of shown landmarks */
	int GetLandmarkShowNumber();

	/** Create the landmark children from the points of the data vector, used by importers and to load old clouds.
	Landmark names are read from the "LM_NAME_" tags of old clouds, otherwise they are named "Landmark <index>" */
	void CreateLMStructureFromDataVector();

	/** Return the landmark nearest to the given absolute position */
	albaVMELandmark *GetNearestLandmark(double pos[3],  bool SerchOnlyVisible);

protected:
  albaVMELandmarkCloud();
  virtual ~albaVMELandmarkCloud();

  virtual int InternalStore(albaStorageElement *parent);
  virtual int InternalRestore(albaStorageElement *node);

  /** used to initialize and create the material attribute if not yet present */
  virtual int InternalInitialize();

  /** Internal function to instantiate a VMEItem with for timestamp t containing a new polydata*/
  virtual vtkPolyData *NewPolyData(albaTimeStamp t);

  /** Return the polydata stored at the time stamp t, NULL if it does not exist */
  vtkPolyData *GetPolyData(albaTimeStamp t);

  /** Return the polydata of all the time stamps */
  std::vector<vtkPolyData *> GetAllPolyData();

  /** Set the number of points of all the time stamps: new points are added in the origin, exceeding points are removed.
  Called when a landmark is added, the landmark children are not changed. */
  int SetNumberOfLandmarks(int num);

  /** Internal functions to append, set, get and remove the points of the given polydata.
  AppendPoint also adds the visibility scalar and the vertex cell of the new points. */
  virtual int AppendPoint(vtkPolyData *polydata,double x,double y,double z,int num=1);
  int SetPoint(vtkPolyData *polydata,int idx, double x,double y,double z);
  int GetPoint(vtkPolyData *polydata,int idx,double xyz[3]);
  virtual int RemovePoint(vtkPolyData *polydata,int idx);

  /** Internal functions used to set/get visibility for point idx of the given polydata*/
  virtual int SetLandmarkVisibility(vtkPolyData *polydata,int idx,bool a);
  virtual bool GetLandmarkVisibility(vtkPolyData *polydata,int idx);

	int SetLandmarkToPolydata(int idx, double x, double y, double z, bool visibility, albaTimeStamp &t);

	 
  /** Internally used to create a new instance of the GUI.*/
  virtual albaGUI *CreateGui();

  int m_NumberOfLandmarks;
  int m_DefaultVisibility;
  int m_SphereResolution;
  double m_Radius;
  bool m_Pickable; ///< false if the picking goes through the landmarks

	int m_LandmarkShowNumber;
	std::vector<albaVMELandmark *> m_LMChildren;
	std::vector<bool> m_LMChildrenShow;
	std::map<albaVMELandmark *, int> m_LMIndexesMap;


  
private:
  albaVMELandmarkCloud(const albaVMELandmarkCloud&); // Not implemented
  void operator=(const albaVMELandmarkCloud&); // Not implemented

  /** private to avoid calling by external classes, only polydata without lines and polygons are accepted */
  virtual int SetData(vtkDataSet *data, albaTimeStamp t, int mode=ALBA_VME_COPY_DATA);
};
#endif
