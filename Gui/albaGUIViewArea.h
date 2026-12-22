/*=========================================================================

 Program: ALBA (Agile Library for Biomedical Applications)
 Module: albaGUIViewArea
 Authors: Gianluigi Crimi

 Copyright (c) BIC
 All rights reserved. See Copyright.txt or


 This software is distributed WITHOUT ANY WARRANTY; without even
 the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR
 PURPOSE.  See the above copyright notice for more information.

=========================================================================*/
#ifndef __albaGUIViewArea_H__
#define __albaGUIViewArea_H__

//----------------------------------------------------------------------------
// Include:
//----------------------------------------------------------------------------
#include "albaDefines.h"
#include "albaString.h"
#include <vector>

//----------------------------------------------------------------------------
// forward reference
//----------------------------------------------------------------------------
class albaGUIViewAreaWX;
class albaGUIViewPage;
class albaObserver;
class albaView;
class wxWindow;

/**
  Class Name: albaGUIViewArea.
  The area of the main frame that shows the views. It is split into at most four areas (at most one vertical and one
  horizontal division), each one a notebook whose pages are the views. Views are moved between the areas and new areas
  are created by dragging a tab.
  In maximized mode only the active view is shown, on the whole view area, without tab bar; a single view is always
  shown this way.
  The listener receives VIEW_AREA_CHANGED when the active view, the list of the views or the maximized mode change.
*/
class ALBA_EXPORT albaGUIViewArea
{
public:
	void SetListener(albaObserver *listener);

	/** Add a view to the active area and make it the active view */
	void AddView(albaView *view);

	/** Show the view and make it the active one */
	void ActivateView(albaView *view);

	/** Return the view shown in the active area, NULL if there are no views */
	albaView *GetActiveView();

	/** Return all the views, area by area (left to right, top to bottom) */
	std::vector<albaView *> GetViews();

	/** Set the title of the view on its tab */
	void SetViewCaption(albaView *view, const char *caption);

	/** Return the title of the view */
	albaString GetViewCaption(albaView *view);

	/** Maximized mode: only the active view is shown, without tab bar */
	void SetMaximized(bool maximize);
	bool IsMaximized();

	/** Allow or forbid closing the view, e.g. while an operation is running */
	void SetAllowCloseView(albaView *view, bool allowClose);

	/** Give the keyboard focus to the view */
	void FocusView(albaView *view);

	/** Redraw the page of the view */
	void RefreshView(albaView *view);

	/** Called when the application quits: the views are no longer selected */
	static void OnQuit();

protected:
	friend class albaGUIMainFrame;
	friend class albaGUIViewAreaWX;
	friend class albaGUIViewPage;

	/** Created by the main frame */
	albaGUIViewArea(wxWindow *parent);
	virtual ~albaGUIViewArea();

	/** Return the window of the view area */
	wxWindow *GetWindow();

	/** Return the page that shows the view, NULL if none */
	albaGUIViewPage *FindPage(albaView *view);

	/** Remove the page from its area and destroy it; called by the page when it is closed */
	void RemovePage(albaGUIViewPage *page);

	albaGUIViewAreaWX *m_Widget;
};
#endif
