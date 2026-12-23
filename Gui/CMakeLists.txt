#
# Copyright and description to be placed here
#

PROJECT(albaGui)
DBG_MESSAGE("Configuring project albaCore")

CONFIGURE_FILE("${ALBA_SOURCE_DIR}/Gui/manifest.in" "${ALBA_BINARY_DIR}/Gui/manifest.in" COPYONLY)

# Resources (cursors, icons, ...) that each application must include in its resource file. They are the ones of
# wxWidgets with full paths, so the applications do not need its include directories
IF (WIN32)
  FILE(READ "${wxWidgets_ROOT_DIR}/include/wx/msw/wx.rc" GUI_RESOURCES)
  STRING(REPLACE "\"wx/msw/" "\"${wxWidgets_ROOT_DIR}/include/wx/msw/" GUI_RESOURCES "${GUI_RESOURCES}")
  FILE(WRITE "${ALBA_BINARY_DIR}/albaGUIResources.rc.tmp" "#define wxUSE_NO_MANIFEST 1\n${GUI_RESOURCES}")
  CONFIGURE_FILE("${ALBA_BINARY_DIR}/albaGUIResources.rc.tmp" "${ALBA_BINARY_DIR}/albaGUIResources.rc" COPYONLY)
ENDIF (WIN32)

SET(PROJECT_SRCS
  albaEvent.cpp  albaEvent.h
  albaIncludeWX.h
  albaGUIDialogFindVme.cpp  albaGUIDialogFindVme.h
  albaGUIDialogLogin.cpp  albaGUIDialogLogin.h
  
  
  albaGUISettings.cpp  albaGUISettings.h
  albaGUISettingsTimeBar.cpp  albaGUISettingsTimeBar.h
  
  albaPics.cpp  						albaPics.h
  albaWXLog.cpp  					albaWXLog.h
  albaGUIApplicationSettings.cpp  	albaGUIApplicationSettings.h
  albaGUIButton.cpp  				albaGUIButton.h
  albaGUIDecl.cpp  					albaGUIDecl.h
  albaGUIWXDecl.h
  albaZipArchive.cpp  					albaZipArchive.h
  albaImageFile.cpp  					albaImageFile.h
  albaApp.cpp  				albaApp.h
  albaGUIProgressBar.cpp  				albaGUIProgressBar.h
  albaProgressBarHelper.cpp  			albaProgressBarHelper.h
  albaGUIListCtrlBitmap.cpp  			albaGUIListCtrlBitmap.h
  albaPrintManager.cpp  			albaPrintManager.h
  albaRWIBase.cpp  			albaRWIBase.h
  albaRWI.cpp  			albaRWI.h
  albaGUIVMEChooser.cpp  			albaGUIVMEChooser.h
  albaGUIVMEChooserTree.cpp  			albaGUIVMEChooserTree.h
  albaGUIMaterialButton.cpp  			albaGUIMaterialButton.h
  albaGUIMaterialChooser.cpp  			albaGUIMaterialChooser.h
  albaGUIImage.cpp  					albaGUIImage.h
  albaLicenceManager.cpp  				albaLicenceManager.h
  albaGUIListBox.cpp  					albaGUIListBox.h
  albaGUICheckListBox.cpp  			albaGUICheckListBox.h
  albaGUIVMETree.cpp  				albaGUIVMETree.h
  albaGUIColorSwatch.cpp  			albaGUIColorSwatch.h
  albaGUIColorWidget.cpp  			albaGUIColorWidget.h
  albaGUICrossSplitter.cpp  			albaGUICrossSplitter.h
  albaGUIDialog.cpp  				albaGUIDialog.h
  albaGUIDockManager.cpp  			albaGUIDockManager.h
  albaGUIFileHistory.cpp  			albaGUIFileHistory.h
  albaGUIFlagSplitter.cpp  			albaGUIFlagSplitter.h
  albaGUIFloatSlider.cpp  			albaGUIFloatSlider.h
  albaGUI.cpp  						albaGUI.h
  albaGUIHolder.cpp  				albaGUIHolder.h
  albaGUILab.cpp  					albaGUILab.h
  albaGUIListCtrl.cpp  				albaGUIListCtrl.h
  albaGUIMovieCtrl.cpp  				albaGUIMovieCtrl.h
  albaGUIMainFrame.cpp  				albaGUIMainFrame.h
  albaGUIMutexPanel.cpp  			albaGUIMutexPanel.h
  albaGUINamedPanel.cpp  			albaGUINamedPanel.h
  albaGUIPanel.cpp  					albaGUIPanel.h
  albaGUIPanelStack.cpp  			albaGUIPanelStack.h
  albaGUIPicButton.cpp  				albaGUIPicButton.h
  albaGUIRangeSlider.cpp  			albaGUIRangeSlider.h
  albaGUIRollOut.cpp  				albaGUIRollOut.h
  albaGUISashPanel.h  				albaGUISashPanel.cpp
  albaGUIScrolledPanel.cpp  			albaGUIScrolledPanel.h
  albaGUISettingsDialog.cpp  		albaGUISettingsDialog.h
  albaGUITimeBar.cpp  				albaGUITimeBar.h
  albaGUITree.cpp  					albaGUITree.h
  albaGUIValidator.cpp  				albaGUIValidator.h
  albaGUIViewArea.cpp  				albaGUIViewArea.h
  albaGUIViewPage.cpp  				albaGUIViewPage.h
  albaGUIViewWin.cpp  				albaGUIViewWin.h
  albaGUICrossIncremental.cpp  		albaGUICrossIncremental.h
  albaGUIComboBox.cpp  				albaGUIComboBox.h
  albaGUISlider.cpp  				albaGUISlider.h
  albaGUITable.cpp  				albaGUITable.h
  albaGUIContextualMenu.cpp  	albaGUIContextualMenu.h
  albaGUIWizard.cpp  				albaGUIWizard.h
  albaGUIWizardPage.cpp  			albaGUIWizardPage.h
  albaGUIDicomSettings.cpp  			albaGUIDicomSettings.h
  albaGUISettingsAdvanced.cpp  		albaGUISettingsAdvanced.h
  albaGUILutHistogramSwatch.cpp  	albaGUILutHistogramSwatch.h
  albaGUILutHistogramEditor.cpp  	albaGUILutHistogramEditor.h
  albaGUIImageViewer.cpp							albaGUIImageViewer.h
  albaGUIAboutDialog.cpp				albaGUIAboutDialog.h
  albaGUISplashScreen.cpp				albaGUISplashScreen.h
  albaGUIDialogProsthesisSelection.cpp	albaGUIDialogProsthesisSelection.h
  albaGUIHyperLink.cpp					albaGUIHyperLink.h
  albaGUIBusyInfo.cpp albaGUIBusyInfo.h
)

IF (ALBA_USE_VTK)
  SET(PROJECT_SRCS
  ${PROJECT_SRCS}
  albaLightKit.cpp					  albaLightKit.h
  albaGUIDialogPreview.cpp			  albaGUIDialogPreview.h
  albaGUIDictionaryWidget.cpp		  albaGUIDictionaryWidget.h
  albaAnimate.cpp					  albaAnimate.h
  albaAttachCamera.cpp				  albaAttachCamera.h
	albaAbsSideBar.h
  albaSideBar.cpp					  albaSideBar.h
  albaTextKit.cpp					  albaTextKit.h
  albaVTKLog.cpp						  albaVTKLog.h

  # depends on albaAssembly -> albaRWIBase
  albaView.cpp						  albaView.h

  # these depends on vtkLookupTable
  albaColor.cpp						  albaColor.h
  albaGUILutEditor.cpp				  albaGUILutEditor.h
  albaGUILutPreset.cpp				  albaGUILutPreset.h
  albaGUILutSlider.cpp				  albaGUILutSlider.h
  albaGUILutSwatch.cpp				  albaGUILutSwatch.h
  albaGUILutWidget.cpp				  albaGUILutWidget.h
  albaGUIHistogramWidget.cpp		  albaGUIHistogramWidget.h
  albaGUIDialogAskAndRemember.cpp 	  albaGUIDialogAskAndRemember.h
  albaGUIDialogWarnAndSkipOthers.cpp  albaGUIDialogWarnAndSkipOthers.h

  albaCursor.cpp						  albaCursor.h
  )
ENDIF (ALBA_USE_VTK)

IF (ALBA_USE_CRYPTO)
SET(PROJECT_SRCS  ${PROJECT_SRCS}
  albaCrypt.cpp  						albaCrypt.h
  )

	ADD_DEFINITIONS(-DCRYPTOPP_DISABLE_ASM)
ENDIF (ALBA_USE_CRYPTO)

IF (WITH_OPENSSL)

ENDIF(WITH_OPENSSL)

# Fake application of the unit tests
IF (BUILD_TESTING)
SET(PROJECT_SRCS  ${PROJECT_SRCS}
  albaTestApp.cpp  						albaTestApp.h
  )
ENDIF (BUILD_TESTING)


# List the kits from VTK that are needed by this project.
SET(PROJECT_LIBS albaBase XercesC ${wxWidgets_LIBRARIES} GPUAPI)

IF (ALBA_USE_CRYPTO)
  SET(PROJECT_LIBS ${PROJECT_LIBS} Crypto)
ENDIF (ALBA_USE_CRYPTO)

# Need to include class headers and the configuration header.
INCLUDE_DIRECTORIES(${PROJECT_SOURCE_DIR})
INCLUDE_DIRECTORIES(${PROJECT_BINARY_DIR})

# Create the library.
ADD_LIBRARY(${PROJECT_NAME} ${PROJECT_SRCS})
##MESSAGE ("${PROJECT_NAME} linked libraries: ${PROJECT_LIBS}")
TARGET_LINK_LIBRARIES(${PROJECT_NAME} ${PROJECT_LIBS})

# albaGui is the only library that uses wxWidgets: its headers are not visible to the other projects
TARGET_INCLUDE_DIRECTORIES(${PROJECT_NAME} PRIVATE ${wxWidgets_INCLUDE_DIRS})
TARGET_COMPILE_DEFINITIONS(${PROJECT_NAME} PRIVATE ${wxWidgets_DEFINITIONS})

# this is necessaty to force MFL compilation....
##MESSAGE ("${PROJECT_NAME} dependencies: ${MFL_BUILD_TARGETS}")
##ADD_DEPENDENCIES(${PROJECT_NAME} ${MFL_BUILD_TARGETS})

#--------------------------------------------------------
#SUBDIRS(examples)

ADD_DEPENDENCIES(${PROJECT_NAME} albaService)