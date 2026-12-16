/*=========================================================================

 Program: ALBA (Agile Library for Biomedical Applications)
 Module: albaHTMLTemplateParserBlock
 Authors: Gianluigi Crimi
 
 Copyright (c) BIC
 All rights reserved. See Copyright.txt or


 This software is distributed WITHOUT ANY WARRANTY; without even
 the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR
 PURPOSE.  See the above copyright notice for more information.

=========================================================================*/

#ifndef __albaHTMLTemplateParserBlock_H__
#define __albaHTMLTemplateParserBlock_H__

//----------------------------------------------------------------------------
// Include:
//----------------------------------------------------------------------------
#include "albaDefines.h" //important: albaDefines should always be included as first
#include "albaString.h"
#include <vector>

//----------------------------------------------------------------------------
// forward references :
//----------------------------------------------------------------------------
enum HTMLBLOCK_TYPES
{
  alba_HTML_TEMPLATE_MAIN,
  alba_HTML_TEMPLATE_LOOP,
  alba_HTML_TEMPLATE_IF,
};

enum HTML_SUBSTITUTION_TYPES
{
alba_HTML_SUBSTITUTION_VARIABLE,
alba_HTML_SUBSTITUTION_VARIABLE_ARRAY,
alba_HTML_SUBSTITUTION_BLOCK,
alba_HTML_SUBSTITUTION_BLOCK_ARRAY,
alba_HTML_SUBSTITUTION_FORWARD_UP,
};

class albaView;
class albaString;
class vtkImageData;

/**
 class name: albaHTMLTemplateParserBlock
    sub-class for Template parsing used by albaHTMLTemplateParser
*/
class ALBA_EXPORT albaHTMLTemplateParserBlock
{

  
public:
  typedef struct vars{
    albaString Name;
    int Type;
    int Pos;
  } HTMLTemplateSubstitution;

public:
  typedef struct parsedItems{
    int TextPos;
    int SubsTablePos;    
  } HTMLTemplateParsedItems;

  /** constructor*/
	albaHTMLTemplateParserBlock(int blockType, albaString name);
  /** destructor*/
	~albaHTMLTemplateParserBlock(); 

  /** Add the variable specified in the name string to the list of variables */
  void AddVar(albaString name, double varValue);
  /** Add the variable specified in the name string to the list of variables */
  void AddVar(albaString name, int varValue);
  /** Add the variable specified in the name string to the list of variables */
  void AddVar(albaString name, albaString varValue);
	/** Add the variable specified in the name string to the list of variables */
	void AddImageVar(albaString name, albaString imagePath = "", albaString label = "");
	/** Add the variable specified in the name string to the list of variables */
	void AddImageVar(albaString name, albaView *view, albaString label = "");
	/** Add the variable specified in the name string to the list of variables */
	void AddImageVar(albaString name, vtkImageData *imageData, albaString label = "", int flipAxis = -1);
	/** Push the variable specified in the name string to the list of variables */
	void PushImageVar(albaString name, albaString imagePath, albaString label = "");
	/** Push the variable specified in the name string to the list of variables */
	void PushImageVar(albaString name, albaView *view, albaString label = "");
	/** Push the variable specified in the name string to the list of variables */
	void PushImageVar(albaString name, vtkImageData *imageData, albaString label = "");
	/** Push the variable specified in the name string to the list of variables */
  void PushVar(albaString name, double varValue);
  /** Push the variable specified in the name string to the list of variables */
  void PushVar(albaString name, int varValue);
  /** Push the variable specified in the name string to the list of variables */
  void PushVar(albaString name, albaString varValue);
  
  /** Return the string of the Variable 
      used for added vars*/
  albaString GetVar(albaString name);

  /** Return the string of the Variable
      Used for variable-arrays, if pos=-1 last pushed variable will be returned
      used for pushed vars*/
  albaString GetNthVar(albaString name, int arrayPos=-1);


  /** Add the Block specified in the list of Blocks*/
  void AddBlock(albaString name, int blockType);

  /** Push the Block specified in the list of Blocks*/
  void PushBlock(albaString name, int blockType);

  /** Return the pointer to the block specified in name 
     if the block is part of an block-array last pushed block will be returned */
  albaHTMLTemplateParserBlock *GetBlock(albaString name);

  /** Return the pointer to the block specified in name and pos.
     Used for block-arrays, if pos=-1 last pushed block will be returned*/
  albaHTMLTemplateParserBlock *GetNthBlock(albaString name,int pos=-1);

  /** Set the verity value for the "if" blocks*/
  void SetIfCondition(int condition);

  /** Set the verity value for the "if" blocks*/
  int GetIfCondition();

  /** Set the number of loops for the "if" blocks*/
  void SetNLoops(int nloops);

  /** Set the number of loops for the "if" blocks*/
  int GetNLoops();
	
	/*mode 0 = none, mode 1 = horizontal, 2 = vertical*/
	void SetImageRTFProps(int widthGoal = 8640, int heightGoal = 12960, int mode = 1);
protected:
  /** Return the position of the variable in the Variable Table.
     Returns -1 if variable is not found */
  int SubstitutionPos(albaString *name);
    
  /** Finds a variable starting from his name */
  HTMLTemplateSubstitution GetSubstitution(albaString name);

  /** Write a specified Var to the output */
  void  WriteSubstitution(HTMLTemplateSubstitution var, albaString *outputHTML);

  /** Generate PreParsing structures from input template 
      for this block and return the number of parsed chars */
  void PreParse(albaString *inputTemplate, int &parsingPos);

  /** Parse the input starting from a tag */
  int PreParseTag(albaString *inputTemplate, int &parsingPos);

  /** Utility function that skip spaces on input template */
  void SkipInputSpaces(albaString *inputTemplate, int &parsingPos);

  /** AddSubstitution to m_Subistitution if necessary search the correspondent variable
      to the block root, returns the position of the added substitution*/
  int AddSubstitution(albaString *tagName, int SubstitutionType); 

  /** This function is called when a substitution is not found in local scope in order to search
      it upward to the blocks root.
      Returns the father substitution pos and generates a path to the substitution if is necessary */
  int AddForward(albaString *tagName, int substitutionType);

  /** Return true if input contains subString starting from inputPos */
  int SubStringCompare(albaString *input, char *subString, int inputPos);

  /** Clean the structures generated on PreParse phase */
  void CleanPreParsingInfo();
  
  /** Generate HTML output */
  void GenerateOutput(albaString *outputHTML);

  /** Reads the name of the tag from the input template and save it to varName.
      This function skips spaces and the closing char ']'*/
  void ReadTagName(albaString *inputTemplate, int &parsingPos, albaString &tagName);

  /** Check the consistence of the generated structure*/
  int ConsistenceCheck();

  /** Sets the father for the block */
  void SetFather(albaHTMLTemplateParserBlock *father);
    
	albaString CalculateImageRTF(albaString imagePath, int width, int height);
	
	int m_ImageRTF_WidthGoal;
	int m_ImageRTF_HeightGoal;
	int m_ImageRTF_Mode;

  //VARIABLES
  albaHTMLTemplateParserBlock *m_Father;

  albaString m_BlockName;
  int m_BlockType; 
  
  int m_IfChars;
  bool m_IfCondition;
  
  albaString m_DoubleFormat;
  int m_CurrentLoop;
  int m_LoopsNumber;

  std::vector<HTMLTemplateSubstitution>	m_SubstitutionTable;

  std::vector < albaString > m_Variables;
  std::vector < std::vector<albaString> > m_VariablesArray;

  std::vector < albaHTMLTemplateParserBlock * > m_SubBlocks;
  std::vector < std::vector< albaHTMLTemplateParserBlock * > > m_SubBlocksArray;

  albaString m_PreParsedHTML;
  std::vector < HTMLTemplateParsedItems > m_Substitutions;

};
#endif
