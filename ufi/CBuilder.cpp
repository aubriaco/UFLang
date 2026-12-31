
/*

	UFL: Ubriaco's Functional Language
	Author: Alessandro Ubriaco

*/

#include "CBuilder.h"
#include "Functions.h"
#include <iostream>
#include <string>
#include <stdexcept>
#include <filesystem>
#ifdef __linux__
#include <dlfcn.h>
#endif

CBuilder::CBuilder(const char* filename)
{
#ifdef _WIN32
	char tmpPath[MAX_PATH];
	const DWORD length = GetModuleFileNameA(nullptr, tmpPath, sizeof(tmpPath));
	if (!length || length >= sizeof(tmpPath))
		throw std::runtime_error("Cannot determine UFI executable path.");
	AppPath = func::getBaseDirFromPath(tmpPath);
#elif defined(__linux__)
	// Resolve the actual interpreter executable, even when invoked via PATH
	// or a symlink, so @lib: works from any current working directory.
	const auto executable = std::filesystem::read_symlink("/proc/self/exe");
	AppPath = executable.parent_path().string().c_str();
#endif
	File = fopen(filename, "r");
	Path = func::getBaseDirFromPath(filename);
	TokenReader = new CTokenReader(Path, AppPath);
	Tree = new CTreeNode(0);
	TreeIncrement = 1;
}

CBuilder::~CBuilder()
{
	if(File) fclose(File);
	delete TokenReader;
	delete Tree;
}

int CBuilder::compile()
{
	if(!File)
		return -1;
	if(TokenReader->readFile(File))
	{

		TokenReader->parseLines();
		TokenReader->setLinePos(0);
		return buildTree();

	}
	return 1;
}

CVariable* CBuilder::execute(CTreeNode* node)
{
	if(!node)
		node = Tree;

	node->setCallPos(0);

	while(!node->eocl())
	{
		CCallFunc* cf = node->nextCall();

		if(cf->CallID != UFLAPI_NULL)
		{
			CVariable* ret = executeCoreCall(node, cf);
			if(cf->CallID == UFLAPI_RET)
				return ret;
		}
		else
		{
			bool logicLoop = false;
			if(cf->Logic)
			{
				if(cf->Logic->getType() == ETLT_IF)
				{
					if(!cf->Logic->result(node))
					{
						if(CTreeNode* child = cf->Logic->getElse())
							execute(child);
						continue;
					}
				}
				else if(cf->Logic->getType() == ETLT_WHILE)
				{
					logicLoop = true;
				}
			}
			CTreeNode* child = node->getChildById(cf->ID);
			if(!child)
			{
				throw std::runtime_error("Undefined function ID " + std::to_string(cf->ID) + ".");
			}
			if(logicLoop)
			{
				while(cf->Logic->result(node))
				{
					execute(child);
				}
				continue;
			}
			child->clearArguments();
			parseArguments(child, cf);
			execute(child);
		}
	}

	return 0;
}

CVariable* CBuilder::executeCoreCall(CTreeNode* node, CCallFunc* cf)
{
	cf->setParamPos(0);
	if(cf->CallID == UFLAPI_EXTERN)
	{
#if defined(_WIN32) || defined(__linux__)
		if(cf->Lib)
		{
#ifdef _WIN32
			LIBPROC proc = reinterpret_cast<LIBPROC>(GetProcAddress(cf->Lib, cf->ExternalCall.c_str()));
#else
			LIBPROC proc = reinterpret_cast<LIBPROC>(dlsym(cf->Lib, cf->ExternalCall.c_str()));
#endif
			if(!proc)
			{
				throw std::runtime_error(std::string("External function not found: ") + cf->ExternalCall.c_str());
			}
			CCallFunc resolved(cf->ID);
			CVariable* v = nullptr;
			try
			{
				for(unsigned int n = 0; n < cf->Params.size();n++)
					resolved.Params.push_back(getVarResult(node, cf->Params[n]));
				v = proc(node, &resolved);
			}
			catch (...)
			{
				// These resolved parameters borrow interpreter-owned values.
				// Do not let CCallFunc's destructor delete them on error.
				resolved.Params.clear();
				throw;
			}
			resolved.Params.clear();
			if(v)
			{
				v->ID = TokenReader->incVar();
				return v;
			}
			else
				return 0;
		}
#endif
	}
	else if(cf->CallID == UFLAPI_DEF)
	{
		if(cf->Offset)
		{
			CVariable* var = node->getVariableById(cf->ID);
			CVariable* voff = getVarResult(node, cf->Offset);
			CVariable* val = getVarResult(node,cf->nextParam());
			if(var && var->Type == EVT_ARRAY)
			{
				if(voff && voff->Type == EVT_INT && val)
				{
					const int offset = *static_cast<int*>(voff->Value);
					if(offset < 0 || static_cast<unsigned int>(offset) >= var->Array.size())
						throw std::runtime_error("Array index out of bounds.");
					var->Array[offset]->Type = val->Type;
					var->Array[offset]->Value = val->Value;
				}
				else
					printError("Invalid offset.");
			}
			else
				printError("Variable not an array.");
		}
		else if(cf->Params.size() == 1)
		{
			CVariable* var = node->getVariableById(cf->ID);
			CVariable* val = getVarResult(node,cf->nextParam());
			if(val->Type != EVT_EXPRESSION)
			{
				var->Value = val->Value;
				var->Type = val->Type;
			}
			else
			{
				val->Arithmetic->result(node,var);
			}
		}
		else if(cf->Params.size() > 1)
		{
			CVariable* var = node->getVariableById(cf->ID);
			var->Type = EVT_ARRAY;
			while(!cf->eopl())
			{
				CVariable* tmp = cf->nextParam();
				CVariable* val = getVarResult(node, tmp);
				CVariable* dup = new CVariable(TokenReader->incVar());
				if(val->Type != EVT_EXPRESSION)
				{
					dup->Value = val->Value;
					dup->Type = val->Type;
				}
				else
				{
					val->Arithmetic->result(node, dup);
				}
				var->Array.push_back(dup);
			}
		}
		else
			printError("Wrong parameter count for definition.");
	}
	else if(cf->CallID == UFLAPI_RET)
	{
		return getVarResult(node,cf->nextParam());
	}
	else if(cf->CallID == UFLAPI_PRINT)
	{
		if(cf->Params.size() == 1)
		{
			CVariable* var = getVarResult(node,cf->nextParam());

			if(var->Type == EVT_STRING)
				UFLCALL_PRINT("%s", ((stringc*)var->Value)->c_str());
			else if(var->Type == EVT_INT)
				UFLCALL_PRINT("%i", *((int*)var->Value));
			else if(var->Type == EVT_FLOAT)
				UFLCALL_PRINT("%f", *((float*)var->Value));
		}
		else
			printError("Invalid parameter count for core function [print], expecting 1 parameter.");
	}
	else if(cf->CallID == UFLAPI_PAUSE)
	{
		std::string input;
		std::getline(std::cin, input);
	}
	else if(cf->CallID == UFLAPI_READINPUT)
	{
		std::string input;
		std::getline(std::cin, input);
		CVariable* var = new CVariable(TokenReader->incVar(), EVT_STRING);
		var->Value = new stringc(input.c_str());
		return var;
	}
	return 0;
}

void CBuilder::parseArguments(CTreeNode* node, CCallFunc* cf)
{
	cf->setParamPos(0);
	while(!cf->eopl())
	{
		CVariable* var = cf->nextParam();
		node->addArgument(getVarResult(node,var));
	}
}

CVariable* CBuilder::getVarResult(CTreeNode* node, CVariable* v)
{
	if(!v)
		throw std::runtime_error("Missing value.");
	if(v->Func)
	{
		if(v->Func->CallID != UFLAPI_NULL)
		{
			CVariable* result = executeCoreCall(node, v->Func);
			if (!result)
				throw std::runtime_error("Function did not return a value.");
			return result;
		}
		CTreeNode* child = node->getChildById(v->Func->ID);
		if(!child)
			throw std::runtime_error("Undefined function ID " + std::to_string(v->Func->ID) + ".");
		child->clearArguments();
		parseArguments(child, v->Func);
		return execute(child);
	}
	else if(v->Offset)
	{
		CVariable* voff = getVarResult(node, v->Offset);
		if(!voff || voff->Type != EVT_INT)
			throw std::runtime_error("Array index must be an integer.");
		const int offset = *static_cast<int*>(voff->Value);
		CVariable* var = node->getVariableById(v->ID);
		if(!var || var->Type != EVT_ARRAY)
			throw std::runtime_error("Variable is not an array.");
		if(offset < 0 || static_cast<unsigned int>(offset) >= var->Array.size())
			throw std::runtime_error("Array index out of bounds.");
		return var->Array[offset];
	}
	CVariable* result = v;
	if(v->Type == EVT_ARG)
		result = node->getArgumentByIndex(v->ID);
	else if(v->Type == EVT_UNKNOWN)
		result = node->getVariableById(v->ID);
	if(!result || result->Type == EVT_UNKNOWN)
		throw std::runtime_error("Undefined variable or argument.");
	return result;
}

unsigned int CBuilder::buildTree(CTreeNode* parent, CCallFunc* cf)
{
	if(!parent)
		parent = Tree;

	while(!TokenReader->eols())
	{
		CLine* line = TokenReader->nextLine();

		line->setPos(0);

		if(line->Tokens.size() < 1)
			return 0;

		CToken* head = line->next();

		if(head->getType() == ETT_END)
		{
			return 0;
		}
		else if(head->getType() == ETT_VARIABLE)
		{
			CTokenVariable* tvar = (CTokenVariable*)head;
			CCallFunc* cf = new CCallFunc(tvar->ID);
			readParams(parent, cf, line);
			parent->addCallFunc(cf);
		}
		else if(head->getType() == ETT_FUNC)
		{
			if(line->eotl())
				return 1;
			CToken* t = line->next();
			if(t->getType() == ETT_VARIABLE)
			{
				CTokenVariable* tvar = (CTokenVariable*)t;
				CTreeNode* node = new CTreeNode(tvar->ID);
				parent->addChild(node);
				int r = buildTree(node);
				if(r != 0)
					return r;
			}
			else
				return 1;
		}
		else if(head->getType() == ETT_LOGIC)
		{
			CTokenLogic* tl = (CTokenLogic*)head;
			unsigned int i = TokenReader->incVar();
			if(cf && cf->Logic && tl->LogicType == ETLT_ELSE)
			{
				CTreeNode* node = new CTreeNode(i);
				parent->addChild(node);
				cf->Logic->setElse(node);
				int r = buildTree(node);
				return r;
			}
			else
			{
				CCallFunc* cf = new CCallFunc(i);
				CLogic* logic = new CLogic(tl->LogicType);
				readLogic(parent, logic, line);
				cf->Logic = logic;
				parent->addCallFunc(cf);
				CTreeNode* node = new CTreeNode(i);
				parent->addChild(node);
				int r = buildTree(node, cf);
				if(r != 0)
					return r;
			}
		}
		else if(head->getType() == ETT_CORECALL)
		{
			CTokenCoreCall* tcc = (CTokenCoreCall*)head;
			CCallFunc* cf = new CCallFunc(0);
			cf->CallID = tcc->CallID;
			cf->Lib = tcc->Lib;
			cf->ExternalCall = tcc->ExternalCall;
			readParams(parent, cf, line);
			parent->addCallFunc(cf);
		}
		else if(head->getType() == ETT_DEF)
		{
			if(line->eotl())
				return 1;
			CToken* t = line->next();
			if(t->getType() == ETT_VARIABLE)
			{
				CTokenVariable* tvar = (CTokenVariable*)t;
				CVariable* var = parent->getVariableById(tvar->ID);
				if(!var)
				{
					var = new CVariable(tvar->ID);
					parent->addVariable(var);
				}
				CCallFunc* cf = new CCallFunc(0);
				cf->ID = tvar->ID;
				cf->CallID = UFLAPI_DEF;
				checkArray(parent, cf, line);
				readParams(parent, cf, line);
				parent->addCallFunc(cf);
			}
		}

	}

	return 0;
}

void CBuilder::checkArray(CTreeNode* node, CCallFunc* cf, CLine* line)
{
	if(line->eotl())
		return;
	if(line->peek()->getType() == ETT_SUB)
	{
		line->next();
		if(line->eotl())
			printError("Missing array index.");
		CToken* t = line->next();
		if(t->getType() == ETT_VARIABLE)
		{
			CTokenVariable* tvar2 = (CTokenVariable*)t;
			cf->Offset = new CVariable(tvar2->ID);
		}
		else if(t->getType() == ETT_NUMBER)
		{
			CTokenNumber* tnum = (CTokenNumber*)t;
			CVariable* var = new CVariable(TokenReader->incVar(), EVT_INT);
			var->Value = &tnum->Number;
			cf->Offset = var;
		}
	}
}

void CBuilder::checkArrayV(CTreeNode* node, CVariable* var, CLine* line)
{
	if(line->eotl())
		return;
	if(line->peek()->getType() == ETT_SUB)
	{
		line->next();
		if(line->eotl())
			printError("Missing array index.");
		CToken* t = line->next();
		if(t->getType() == ETT_VARIABLE)
		{
			CTokenVariable* tvar2 = (CTokenVariable*)t;
			var->Offset = new CVariable(tvar2->ID);
		}
		else if(t->getType() == ETT_NUMBER)
		{
			CTokenNumber* tnum = (CTokenNumber*)t;
			CVariable* voff = new CVariable(TokenReader->incVar(), EVT_INT);
			voff->Value = &tnum->Number;
			var->Offset = voff;
		}
	}
}

void CBuilder::readParams(CTreeNode* node, CCallFunc* cf, CLine* line, int step)
{
	while(!line->eotl())
	{
		CToken* t = line->next();
		if(t->getType() == ETT_VARIABLE)
		{
			CTokenVariable* tvar2 = (CTokenVariable*)t;
			CVariable* var = new CVariable(tvar2->ID);
			checkArrayV(node, var, line);
			cf->Params.push_back(var);
		}
		else if(t->getType() == ETT_STRING)
		{
			CTokenString* tstr = (CTokenString*)t;
			CVariable* var = new CVariable(TokenReader->incVar(), EVT_STRING);
			var->Value = &tstr->Str;
			cf->Params.push_back(var);
		}
		else if(t->getType() == ETT_NUMBER)
		{
			CTokenNumber* tnum = (CTokenNumber*)t;
			CVariable* var = new CVariable(TokenReader->incVar(), EVT_INT);
			var->Value = &tnum->Number;
			cf->Params.push_back(var);
		}
		else if(t->getType() == ETT_FLOAT)
		{
			CTokenFloat* tnum = (CTokenFloat*)t;
			CVariable* var = new CVariable(TokenReader->incVar(), EVT_FLOAT);
			var->Value = &tnum->Number;
			cf->Params.push_back(var);
		}
		else if(t->getType() == ETT_ARG)
		{
			CTokenArg* targ = (CTokenArg*)t;
			CVariable* var = new CVariable(targ->ArgID, EVT_ARG);
			cf->Params.push_back(var);
		}
		else if(t->getType() == ETT_OPERATOR)
		{
			CTokenOperator* top = (CTokenOperator*)t;
			if(top->OpCode == '(')
			{
				if(line->eotl())
				{
					printError("Unexpected end of line.");
					return;
				}
				t = line->next();
				if(t->getType() == ETT_VARIABLE)
				{
					CTokenVariable* tvar = (CTokenVariable*)t;
					CCallFunc* ncf = new CCallFunc(tvar->ID);
					readParams(node, ncf, line, step+1);
					CVariable* var = new CVariable(tvar->ID);
					var->Func = ncf;
					cf->Params.push_back(var);
				}
				else if(t->getType() == ETT_CORECALL)
				{
					CTokenCoreCall* tcc = (CTokenCoreCall*)t;
					CCallFunc* ncf = new CCallFunc(0);
					ncf->CallID = tcc->CallID;
					ncf->Lib = tcc->Lib;
					ncf->ExternalCall = tcc->ExternalCall;
					readParams(node, ncf, line, step+1);
					CVariable* var = new CVariable(TokenReader->incVar());
					var->Func = ncf;
					cf->Params.push_back(var);
				}
				else
				{
					printError("Unexpected non-variable type.");
					return;
				}
			}
			else if(top->OpCode == ')' && step > 0)
			{
				return;
			}
			else if(top->OpCode == '{')
			{
				if(line->eotl())
				{
					printError("Unexpected end of line.");
					return;
				}
				CArithmetic* arithmetic = new CArithmetic();
				readArithmetic(node, arithmetic, line);
				CVariable* var = new CVariable(TokenReader->incVar());
				var->Arithmetic = arithmetic;
				var->Type = EVT_EXPRESSION;
				cf->Params.push_back(var);
			}
		}
	}
}

void CBuilder::readLogic(CTreeNode* node, CLogic* logic, CLine* line)
{
	CVariable* a = 0;
	CVariable* b = 0;
	char op = 0;
	E_LOGIC_OP l = ELO_AND;
	CLogicNode* ln;

	while(!line->eotl())
	{
		CToken* t = line->next();

		if(t->getType() == ETT_VARIABLE)
		{
			CTokenVariable* tvar = (CTokenVariable*)t;
			if(a)
				b = node->getVariableById(tvar->ID);
			else
				a = node->getVariableById(tvar->ID);
		}
		else if(t->getType() == ETT_ARG)
		{
			CTokenArg* targ = (CTokenArg*)t;
			CVariable* v = new CVariable(targ->ArgID, EVT_ARG);
			if(a)
				b = v;
			else
				a = v;
		}
		else if(t->getType() == ETT_NUMBER)
		{
			CTokenNumber* tnum = (CTokenNumber*)t;
			CVariable* v = new CVariable(TokenReader->incVar(), EVT_INT);
			v->Value = &tnum->Number;
			if(a)
				b = v;
			else
				a = v;
		}
		else if(t->getType() == ETT_OPERATOR)
		{
			CTokenOperator* top = (CTokenOperator*)t;
			if(a && b)
			{
				if(top->OpCode == '&')
					l = ELO_AND;
				else if(top->OpCode == '|')
					l = ELO_OR;
			}
			else if(a && !b)
			{
				op = top->OpCode;
			}
		}

		if(a && b && op != 0)
		{
			ln = new CLogicNode(a, b, op, false);
			logic->addNode(ln, l);
			a = 0;
			b = 0;
			op = 0;
		}


	}
}

void CBuilder::readArithmetic(CTreeNode* node,CArithmetic* arithmetic, CLine* line)
{
	char op = '=';
	while(!line->eotl())
	{
		CToken* t = line->next();
		if(t->getType() == ETT_OPERATOR)
		{
			CTokenOperator* top = (CTokenOperator*)t;
			if(top->OpCode == '}')
				return;
			op = top->OpCode;
		}

		if(t->getType() == ETT_VARIABLE)
		{
			CTokenVariable* tvar = (CTokenVariable*)t;
			CVariable* var = node->getVariableById(tvar->ID);
			CArithmeticNode* anode = new CArithmeticNode();
			anode->V = var;
			anode->Op = op;
			arithmetic->addNode(anode);
		}
		else if(t->getType() == ETT_NUMBER)
		{
			CTokenNumber* tnum = (CTokenNumber*)t;
			CVariable* var = new CVariable(TokenReader->incVar(), EVT_INT);
			var->Value = &tnum->Number;
			CArithmeticNode* anode = new CArithmeticNode();
			anode->V = var;
			anode->Op = op;
			arithmetic->addNode(anode);
		}
		else if(t->getType() == ETT_FLOAT)
		{
			CTokenFloat* tflt = (CTokenFloat*)t;
			CVariable* var = new CVariable(TokenReader->incVar(), EVT_FLOAT);
			var->Value = &tflt->Number;
			CArithmeticNode* anode = new CArithmeticNode();
			anode->V = var;
			anode->Op = op;
			arithmetic->addNode(anode);
		}
	}
}

void CBuilder::dumpTree(CTreeNode* parent, unsigned int shift)
{
	if(!parent)
		parent = Tree;

	printShift(shift);
	printf("{ %i\n", parent->getID());
	dumpNode(parent, shift);

	array<CTreeNode*> children = parent->getChildren();

	if(children.size() > 0)
	{

		for(unsigned int n = 0; n < children.size(); n++)
		{
			CTreeNode* node = children[n];
			dumpTree(node, shift + 1);
		}
	}
	printShift(shift);
	printf("{\n");
}

void CBuilder::dumpNode(CTreeNode* node, unsigned int shift)
{

	while(!node->eocl())
	{
		CCallFunc* cf = node->nextCall();
		printShift(shift);
		printf("CALL %i\n", cf->ID);
	}
}

void CBuilder::printShift(unsigned int shift)
{
	if(shift != 0)
	{
		for(unsigned int j = 0; j < shift; j++)
			printf("\t");
	}
}

void CBuilder::printError(const char* msg)
{
	throw std::runtime_error(msg);
}
