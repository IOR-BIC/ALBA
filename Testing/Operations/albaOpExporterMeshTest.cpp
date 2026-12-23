/*=========================================================================

 Program: ALBA (Agile Library for Biomedical Applications)
 Module: albaOpExporterMeshTest
 Authors: Simone Brazzale
 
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

#include <cppunit/config/SourcePrefix.h>
#include <fstream>
#include <string>
#include "albaOperationsTests.h"

#include "albaOpExporterMeshTest.h"

#include "albaOpExporterMesh.h"
#include "albaOpImporterVTK.h"
#include "albaString.h"

#include "albaVMERoot.h"
#include "albaVMEStorage.h"
#include "albaVMEMesh.h"

#include "vtkDataSet.h"
#include "vtkUnstructuredGrid.h"


#include <iostream>


void albaOpExporterMeshTest::TestExporterMesh()
{
  // Generate output files
  albaString dirPrefix = ALBA_DATA_ROOT;
  dirPrefix << "/FEM/pipemesh/";

  albaString vtkFileName = dirPrefix;
  vtkFileName << "hex8.vtk";

  albaString outPrefix = GET_TEST_DATA_DIR();

  albaString fileName = outPrefix;
  fileName << "/testMeshExporter.lis";

  albaString nodesFileName = outPrefix;
  nodesFileName << "/testMeshExporter_NODES.lis";

  albaString elementsFileName = outPrefix;
  elementsFileName << "/testMeshExporter_ELEMENTS.lis";

  albaString materialsFileName = outPrefix;
  materialsFileName << "/testMeshExporter_MATERIALS.lis";

  // Import a hex8 VTK file which will be used for testing the Operation
  albaOpImporterVTK* importerVTK = new albaOpImporterVTK();
  importerVTK->TestModeOn();

  // Use a dummy vme as input
  DummyVme *dummyVme = new DummyVme();
  importerVTK->SetInput(dummyVme);
  importerVTK->SetFileName(vtkFileName.GetCStr());
  importerVTK->ImportFile();

  // Check that the vme has been correctly generated
  CPPUNIT_ASSERT(dummyVme->GetChild(0) && dummyVme->GetChild(0)->IsA("albaVMEMesh"));
  albaVMEMesh *vmeMesh = albaVMEMesh::SafeDownCast(importerVTK->GetOutput());
	vmeMesh->Update();
	CPPUNIT_ASSERT(vmeMesh);
  CPPUNIT_ASSERT(vmeMesh->GetOutput()->GetVTKData()->GetNumberOfPoints()>0);
  CPPUNIT_ASSERT(vmeMesh->GetOutput()->GetVTKData()->GetNumberOfCells()>0);

  // Call the exporter
  albaOpExporterMesh *meshExporter = new albaOpExporterMesh("mesh exporter");
	meshExporter->TestModeOn();

  meshExporter->SetFileName(fileName.GetCStr());
  meshExporter->SetNodesFileName(nodesFileName.GetCStr());
  meshExporter->SetElementsFileName(elementsFileName.GetCStr());
  meshExporter->SetMaterialsFileName(materialsFileName.GetCStr());
	meshExporter->SetEnableBackCalculation(false);
  meshExporter->SetInput(vmeMesh);
  meshExporter->Write();

	// Test NODE file
  albaString original = ALBA_DATA_ROOT;
  original << "/FEM/ANSYS/hex8/NLIST.lis";

  std::ifstream inputFile(nodesFileName.GetCStr());
  std::ifstream originalFile(original.GetCStr());
  CPPUNIT_ASSERT(inputFile.is_open() && originalFile.is_open());
  std::string line1;
  std::string line2;

  while (std::getline(inputFile, line1))
  {
    std::getline(originalFile, line2);
    std::vector<albaString> tokens1 = albaString(line1.c_str()).Tokenize(" ");
    std::vector<albaString> tokens2 = albaString(line2.c_str()).Tokenize(" ");
    CPPUNIT_ASSERT(tokens1.size() == tokens2.size());

    for (int i = 0; i < tokens1.size(); i++)
    {
      int val_scalar1 = atof(tokens1[i]);
      int val_scalar2 = atof(tokens2[i]);

      CPPUNIT_ASSERT( val_scalar1 == val_scalar2);
    }
  }
  // -------------------

  // Test ELEMENT file
  std::ifstream inputFile_e(elementsFileName.GetCStr());
  std::string line;

  int n = 0;
  int val_scalar[2][14];
  while (std::getline(inputFile_e, line))
  {
    std::vector<albaString> tokens = albaString(line.c_str()).Tokenize(" ");
    CPPUNIT_ASSERT(n < 2 && tokens.size() <= 14);

    for (int j = 0; j < tokens.size(); j++)
      val_scalar[n][j] = atof(tokens[j]);
    n++;
  }
  CPPUNIT_ASSERT( n == 2);
  CPPUNIT_ASSERT( val_scalar[0][0] == 1);
  CPPUNIT_ASSERT( val_scalar[1][0] == 2);
  CPPUNIT_ASSERT( val_scalar[0][1] == 1);
  CPPUNIT_ASSERT( val_scalar[1][1] == 1);
  CPPUNIT_ASSERT( val_scalar[0][4] == 6);
  CPPUNIT_ASSERT( val_scalar[1][4] == 12);
  CPPUNIT_ASSERT( val_scalar[0][6] == 12);
  CPPUNIT_ASSERT( val_scalar[1][6] == 3);
  CPPUNIT_ASSERT( val_scalar[0][9] == 5);
  CPPUNIT_ASSERT( val_scalar[1][9] == 11);
  // -------------------

  // Test MATERIAL file
  std::ifstream inputFile_m(materialsFileName.GetCStr());

	std::getline(inputFile_m, line);
	albaString header = line.c_str();
	CPPUNIT_ASSERT(header.Compare("MAT_N\tEx\tNUxy\tDens") == 0);

	std::getline(inputFile_m, line);
	albaString mat = line.c_str();
	CPPUNIT_ASSERT(mat.Compare("1\t200000\t0.33\t1.07") == 0);

	// -------------------


  albaDEL(meshExporter);
  albaDEL(importerVTK);

  delete dummyVme;
}

//----------------------------------------------------------------------------
void albaOpExporterMeshTest::TestBackCalculation()
{
	// Generate output files
	albaString dirPrefix = ALBA_DATA_ROOT;
	dirPrefix << "/FEM/pipemesh/";

	albaString vtkFileName = dirPrefix;
	vtkFileName << "hex8.vtk";

	albaString outPrefix = GET_TEST_DATA_DIR();

	albaString fileName = outPrefix;
	fileName << "/testMeshExporter.lis";

	albaString nodesFileName = outPrefix;
	nodesFileName << "/testMeshExporter_NODES.lis";

	albaString elementsFileName = outPrefix;
	elementsFileName << "/testMeshExporter_ELEMENTS.lis";

	albaString materialsFileName = outPrefix;
	materialsFileName << "/testMeshExporter_MATERIALS.lis";

	// Import a hex8 VTK file which will be used for testing the Operation
	albaOpImporterVTK* importerVTK = new albaOpImporterVTK();
	importerVTK->TestModeOn();

	// Use a dummy vme as input
	DummyVme *dummyVme = new DummyVme();
	importerVTK->SetInput(dummyVme);
	importerVTK->SetFileName(vtkFileName.GetCStr());
	importerVTK->ImportFile();

	albaVMEMesh *vmeMesh = albaVMEMesh::SafeDownCast(importerVTK->GetOutput());
	vmeMesh->Update();


	// Call the exporter
	albaOpExporterMesh *meshExporter = new albaOpExporterMesh("mesh exporter");
	meshExporter->TestModeOn();

	meshExporter->SetFileName(fileName.GetCStr());
	meshExporter->SetNodesFileName(nodesFileName.GetCStr());
	meshExporter->SetElementsFileName(elementsFileName.GetCStr());
	meshExporter->SetMaterialsFileName(materialsFileName.GetCStr());
	meshExporter->SetEnableBackCalculation(true);
	meshExporter->SetInput(vmeMesh);
	meshExporter->Write();


	// Test MATERIAL file
	std::string line;
	std::ifstream inputFile_m(materialsFileName.GetCStr());

	std::getline(inputFile_m, line);
	albaString header = line.c_str();
	CPPUNIT_ASSERT(header.Compare("MAT_N\tEx\tNUxy\tDens") == 0);

	std::getline(inputFile_m, line);
	albaString mat = line.c_str();
	CPPUNIT_ASSERT(mat.Compare("1\t200000\t0.33\t200000") == 0);

	albaDEL(meshExporter);
	albaDEL(importerVTK);
	delete dummyVme;
}

//----------------------------------------------------------------------------
void albaOpExporterMeshTest::TestBackCalculationSetValues()
{
	// Generate output files
	albaString dirPrefix = ALBA_DATA_ROOT;
	dirPrefix << "/FEM/pipemesh/";

	albaString vtkFileName = dirPrefix;
	vtkFileName << "hex8.vtk";

	albaString outPrefix = GET_TEST_DATA_DIR();

	albaString fileName = outPrefix;
	fileName << "/testMeshExporter.lis";

	albaString nodesFileName = outPrefix;
	nodesFileName << "/testMeshExporter_NODES.lis";

	albaString elementsFileName = outPrefix;
	elementsFileName << "/testMeshExporter_ELEMENTS.lis";

	albaString materialsFileName = outPrefix;
	materialsFileName << "/testMeshExporter_MATERIALS.lis";

	// Import a hex8 VTK file which will be used for testing the Operation
	albaOpImporterVTK* importerVTK = new albaOpImporterVTK();
	importerVTK->TestModeOn();

	// Use a dummy vme as input
	DummyVme *dummyVme = new DummyVme();
	importerVTK->SetInput(dummyVme);
	importerVTK->SetFileName(vtkFileName.GetCStr());
	importerVTK->ImportFile();

	albaVMEMesh *vmeMesh = albaVMEMesh::SafeDownCast(importerVTK->GetOutput());
	vmeMesh->Update();


	// Call the exporter
	albaOpExporterMesh *meshExporter = new albaOpExporterMesh("mesh exporter");
	meshExporter->TestModeOn();

	meshExporter->SetFileName(fileName.GetCStr());
	meshExporter->SetNodesFileName(nodesFileName.GetCStr());
	meshExporter->SetElementsFileName(elementsFileName.GetCStr());
	meshExporter->SetMaterialsFileName(materialsFileName.GetCStr());
	meshExporter->SetEnableBackCalculation(true);
	
	//Change configuration values 
	BonematConfiguration conf = meshExporter->GetConfiguration();
	conf.a_OneInterval++;
	conf.b_OneInterval++;
	conf.c_OneInterval++;
	meshExporter->SetConfiguration(conf);

	meshExporter->SetInput(vmeMesh);
	meshExporter->Write();


	// Test MATERIAL file
	std::string line;
	std::ifstream inputFile_m(materialsFileName.GetCStr());

	std::getline(inputFile_m, line);
	albaString header = line.c_str();
	CPPUNIT_ASSERT(header.Compare("MAT_N\tEx\tNUxy\tDens") == 0);

	std::getline(inputFile_m, line);
	albaString mat = line.c_str();
	CPPUNIT_ASSERT(mat.Compare("1\t200000\t0.33\t316.227") == 0);

	albaDEL(meshExporter);
	albaDEL(importerVTK);
	delete dummyVme;
}

//----------------------------------------------------------------------------
void albaOpExporterMeshTest::TestBackCalculationTripleInterval()
{

	// Generate output files
	albaString dirPrefix = ALBA_DATA_ROOT;
	dirPrefix << "/FEM/pipemesh/";

	albaString vtkFileName = dirPrefix;
	vtkFileName << "hex8.vtk";

	albaString outPrefix = GET_TEST_DATA_DIR();

	albaString fileName = outPrefix;
	fileName << "/testMeshExporter.lis";

	albaString nodesFileName = outPrefix;
	nodesFileName << "/testMeshExporter_NODES.lis";

	albaString elementsFileName = outPrefix;
	elementsFileName << "/testMeshExporter_ELEMENTS.lis";

	albaString materialsFileName = outPrefix;
	materialsFileName << "/testMeshExporter_MATERIALS.lis";

	// Import a hex8 VTK file which will be used for testing the Operation
	albaOpImporterVTK* importerVTK = new albaOpImporterVTK();
	importerVTK->TestModeOn();

	// Use a dummy vme as input
	DummyVme *dummyVme = new DummyVme();
	importerVTK->SetInput(dummyVme);
	importerVTK->SetFileName(vtkFileName.GetCStr());
	importerVTK->ImportFile();

	albaVMEMesh *vmeMesh = albaVMEMesh::SafeDownCast(importerVTK->GetOutput());
	vmeMesh->Update();


	// Call the exporter
	albaOpExporterMesh *meshExporter = new albaOpExporterMesh("mesh exporter");
	meshExporter->TestModeOn();

	meshExporter->SetFileName(fileName.GetCStr());
	meshExporter->SetNodesFileName(nodesFileName.GetCStr());
	meshExporter->SetElementsFileName(elementsFileName.GetCStr());
	meshExporter->SetMaterialsFileName(materialsFileName.GetCStr());
	meshExporter->SetEnableBackCalculation(true);

	//Change configuration values 
	BonematConfiguration conf = meshExporter->GetConfiguration();
	conf.densityIntervalsNumber = THREE_INTERVALS;
	conf.a_RhoBiggerThanRho2 = 1;
	conf.b_RhoBiggerThanRho2 = 3;
	conf.c_RhoBiggerThanRho2 = 4;
	meshExporter->SetConfiguration(conf);

	meshExporter->SetInput(vmeMesh);
	meshExporter->Write();


	// Test MATERIAL file
	std::string line;
	std::ifstream inputFile_m(materialsFileName.GetCStr());

	std::getline(inputFile_m, line);
	albaString header = line.c_str();
	CPPUNIT_ASSERT(header.Compare("MAT_N\tEx\tNUxy\tDens") == 0);

	std::getline(inputFile_m, line);
	albaString mat = line.c_str();
	CPPUNIT_ASSERT(mat.Compare("1\t200000\t0.33\t16.0685") == 0);

	albaDEL(meshExporter);
	albaDEL(importerVTK);
	delete dummyVme;
}

void albaOpExporterMeshTest::TestConstructor()
{

  albaOpExporterMesh *meshExporter= new albaOpExporterMesh("mesh exporter");
  meshExporter->TestModeOn();
  CPPUNIT_ASSERT(meshExporter->GetOutput() == NULL);

  albaDEL(meshExporter);
}
