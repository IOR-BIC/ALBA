/*=========================================================================

 Program: ALBA (Agile Library for Biomedical Applications)
 Module: albaOpManager
 Authors: Silvano Imboden
 
 Copyright (c) BIC
 All rights reserved. See Copyright.txt or


 This software is distributed WITHOUT ANY WARRANTY; without even
 the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR
 PURPOSE.  See the above copyright notice for more information.

=========================================================================*/

#ifndef __albaOpManager_H__
#define __albaOpManager_H__

//----------------------------------------------------------------------------
// includes :
//----------------------------------------------------------------------------
#include "albaEvent.h"
#include "albaObserver.h"
#include "albaOpContextStack.h"
#include "albaServiceClient.h"
#include "albaAbsLogicManager.h"

//----------------------------------------------------------------------------
// forward references :
//----------------------------------------------------------------------------
class albaVME;
class albaVME;
class albaOp;
class albaOpSelect;
class albaOpCut;
class albaOpCopy;
class albaOpPaste;
class albaOpRename;
class albaOpReparentTo;
class albaOpCreateGroup;
class albaOpShowHistory;
class albaOpImporterFile;
class vtkMatrix4x4;
class albaGUISettings;
class albaGUISettingsDialog;
class albaUser;
class albaGUIMainFrame;
class albaGUIContextualMenu;

#ifdef ALBA_EXPORTS
#include "albaDllMacros.h"
EXPORT_STL_VECTOR(ALBA_EXPORT,albaOp*);
#endif
#include "albaTreeContextualMenu.h"

//----------------------------------------------------------------------------
// albaOpManager :
//----------------------------------------------------------------------------
/**  */
class ALBA_EXPORT albaOpManager: public albaObserver, public albaServiceClient, public albaAbsOpManager
{
public:
	         albaOpManager();
	virtual ~albaOpManager(); 
	virtual void OnEvent(albaEventBase *alba_event);

	/** Add the operation 'op' to the list of available operations. */
	virtual void OpAdd(albaOp *op, albaString menuPath = "", bool can_undo = true, albaGUISettings *setting = NULL);

	/** Add the operations to the menus of the frame: Operations, File/Import and File/Export, when present */
	virtual void FillMenu(albaGUIMainFrame *frame);

  /** Fill the setting dialog with the settings associated to the plugged operations.*/
  void FillSettingDialog(albaGUISettingsDialog *settingDialog);

	/** Record the selected vme and enable the menu_entries relative to the compatible operations. */
	virtual void VmeSelected(albaVME* v);

	/** Record the modified vme and enable the menu_entries relative to the compatible operations. */
	virtual void VmeModified(albaVME* v);

	/** Vme removed notification */
	virtual void VmeRemove(albaVME* v);
	
	/** Return the selected vme. */
	virtual albaVME* GetSelectedVme();

	/** Run the operation by id. */
  virtual void OpRun(int op_id);
	
	/** Call this to exec an operation with user interaction and undo/redo services. */
  virtual void OpRun(albaOp *op, void *op_param = NULL);

  /** Run the operation by searching it from its type name.*/
  virtual void OpRun(albaString &op_type, void *op_param = NULL);

	void RunOpAddGroup();

	void RunOpCut();
	void RunOpCopy();
	void RunOpPaste();
	void RunOpDelete();
	void RunOpRename();
	void RunOpReparentTo();
	void RunOpShowHistory();

	/** Execute the operation 'op' and warn the user if the operation is undoable. */
  virtual void OpExec		(albaOp *op);

	/** Execute the select operation. */
  virtual void OpSelect(albaVME* v);

	/** Set the flag for warning the user if the operation is undoable. */
  virtual void WarningIfCantUndo (bool warn) override {m_Warn = warn;};

	/** return true if there is a running operation. */
  virtual bool Running()								 {return m_Context.Caller() != NULL;};

	/** Clear the stack of executed operation and the clipboard; ignored while an operation is running. */
  virtual void ClearUndoStack() override;

	/** Try to Stop the Current operation with OK condition. */
	virtual bool ForceStopWithOk();

	/** Try to Stop the Current Stop operation with CANCEL condition. */
	virtual bool ForceStopWithCancel();

	/** Stop the current operation in any case - to be used as last resort. */
  virtual bool StopCurrentOperation();

	void EnableContextualMenu(albaGUIContextualMenu *contextualMenu, albaVME *node, bool CanEnable = true);

  /** Return the current running operation. Return NULL if no operation is running.*/
  albaOp *GetRunningOperation();

  /** Return an instance of operation from id.*/
  albaOp *GetOperationById(int id);

	
  /** Called by logic to refresh the operation's men� items.*/
  void RefreshMenu();

  /** Set MafUser */
  void SetMafUser(albaUser *user);

  /** Return the current alba user */
  albaUser* GetMafUser(){return m_User;};

	/** Enable/Disable the men items operation. */
	virtual void EnableOp(bool CanEnable = true) override;


	/**Set Build Num*/
	albaString GetBuildNum() const { return m_BuildNum; }

	/** Get Build Num*/
	void SetBuildNum(albaString val) { m_BuildNum = val; }

	int ImportFile(albaString filename);

	/** Execute the running operation op (called by op when it ends with OK); ignored if op is not the running one */
	virtual void OpRunOk(albaOp *op) override;

	/** Delete the running operation op without executing it (called by op when it ends with CANCEL); ignored if op is not the running one */
	virtual void OpRunCancel(albaOp *op) override;

protected:
	/** Execute the current operation. */
  virtual void OpDo(albaOp *op);

	/** Execute the 'UnDo' method of the operation. */
  virtual void OpUndo();

	/** Execute the 'Do' method of the operation. */
	virtual void OpRedo();

	/** Warn the user if the operation is undoable. */
  virtual bool WarnUser(albaOp *op);

  /** Fill the attribute for traceability events*/
  void FillTraceabilityAttribute(albaOp *op, albaVME *in_node, albaVME *out_node);

  bool               m_Warn; ///< Flag to warn the user when an operation that can not undo is starting.
	albaOpContextStack  m_Context;
  albaOp             *m_RunningOp; ///< Pointer to the current running operation.
  albaVME						*m_Selected; ///< Pointer to the current selected node.
  albaVME           	*m_NaturalNode; ///< Pointer to the NATURAL node on which is running a non-input preserving operation.

  albaUser           *m_User; ///<User credentials

	std::vector<albaOp *> m_OpList; ///< List of pointer of plugged operations.
	std::vector<albaOpImporterFile *> m_OpImporterFileList; ///< List of pointer of plugged importer file operations.
	int                m_NumOp; ///< Number of plugged operations.

  void *m_OpParameters; ///< Pointer to the operation's parameter list.

  albaOpSelect       *m_OpSelect; ///< Pointer to the (always available) operation for selecting VMEs
  albaOpCut          *m_OpCut; ///< Pointer to the (always available) operation for cutting VMEs
  albaOpCopy         *m_OpCopy; ///< Pointer to the (always available) operation for copying VMEs
  albaOpPaste        *m_OpPaste; ///< Pointer to the (always available) operation for pasting VMEs
  albaOpRename		*m_OpRename; ///< Pointer to the (always available) operation for reparenting VMEs
	albaOpReparentTo		*m_OpReparent; ///< Pointer to the (always available) operation for reparenting VMEs
	albaOpCreateGroup	*m_OpAddGroup; ///< Pointer to the (always available) operation for Adding Group VMEs
	albaOpShowHistory *m_OpShowHistory;
	albaGUIMainFrame  *m_Frame; ///< main frame with the menus and the toolbar
	albaString				 m_BuildNum;


  /** test friend */
  friend class albaOpManagerTest;
private:
	albaOpImporterFile *SelectOpFromList(std::vector<albaOpImporterFile *> opList);
};
#endif
