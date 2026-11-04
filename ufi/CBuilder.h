
/*

	UFL: Ubriaco's Functional Language
	Author: Alessandro Ubriaco

*/


#ifndef __C_BUILDER_INCLUDED__
#define __C_BUILDER_INCLUDED__
#include <stdio.h>
#include "CTokenReader.h"
#include "CTreeNode.h"

class CBuilder
{
private:
	FILE* File;
	CTokenReader* TokenReader;
	CTreeNode* Tree;
	int TreeIncrement;
	stringc AppPath;
	stringc Path;
public:
	CBuilder(const char* filename);
	~CBuilder();

	int compile();
	void checkArray(CTreeNode* node, CCallFunc* cf, CLine* line);
	void checkArrayV(CTreeNode* node, CVariable* var, CLine* line);
	void readParams(CTreeNode* node, CCallFunc* cf, CLine* line, int step = 0);
	void readLogic(CTreeNode* node, CLogic* logic, CLine* line);
	void readArithmetic(CTreeNode* node, CArithmetic* arithmetic, CLine* line);
	unsigned int buildTree(CTreeNode* parent = 0, CCallFunc* cf = 0);
	CVariable* execute(CTreeNode* node = 0);
	CVariable* executeCoreCall(CTreeNode* node, CCallFunc* cf);
	void parseArguments(CTreeNode* node, CCallFunc* cf);

	CVariable* getVarResult(CTreeNode* node, CVariable* v);

	void dumpTree(CTreeNode* parent = 0, unsigned int shift = 0);
	void dumpNode(CTreeNode* node, unsigned int shift = 0);

	void printShift(unsigned int shift);
	void printError(const char* msg);

};

#endif
