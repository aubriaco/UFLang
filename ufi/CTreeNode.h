
/*

	UFL: Ubriaco's Functional Language
	Author: Alessandro Ubriaco

*/

#ifndef __C_TREE_NODE_INCLUDED__
#define __C_TREE_NODE_INCLUDED__

#include <sArray.h>
#include "CToken.h"

enum E_TREE_NODE_TYPE
{
	ETNT_SUB = 0,
	ETNT_LOGIC,
	ETNT_COUNT
};

enum E_VARIABLE_TYPE
{
	EVT_UNKNOWN = 0,
	EVT_INT,
	EVT_FLOAT,
	EVT_BOOL,
	EVT_STRING,
	EVT_EXPRESSION,
	EVT_ARG,
	EVT_ARRAY,
	EVT_COUNT
};

enum E_LOGIC_OP
{
	ELO_AND = 0,
	ELO_OR,
	ELO_COUNT
};

enum E_ARITHMETIC_OP
{
	EAO_ADD = 0,
	EAO_SUB,
	EAO_MULT,
	EAO_DIVI,
	EAO_COUNT
};

class CCallFunc;
class CArithmetic;
class CVariable;

class CTreeNode
{
protected:
	E_TREE_NODE_TYPE Type;
	unsigned int ID;
	CTreeNode* Parent;
	array<CTreeNode*> Children;
	array<CVariable*> Variables;
	array<CCallFunc*> Calls;
	array<CVariable*> Arguments;
	unsigned int CallPos;
public:
	CTreeNode(unsigned int id) : Parent(0), Type(ETNT_SUB), ID(id), CallPos(0) { }
	CTreeNode(CTreeNode* parent, unsigned int id) : Parent(parent), Type(ETNT_SUB), ID(id)
	{
		parent->addChild(this);
	}

	CTreeNode(CTreeNode* parent, unsigned int id, E_TREE_NODE_TYPE type) : Parent(parent), Type(type), ID(id)
	{
		parent->addChild(this);
	}

	void addChild(CTreeNode* node)
	{
		Children.push_back(node);
		node->setParent(this);
	}

	void setParent(CTreeNode* node)
	{
		Parent = node;
	}

	array<CTreeNode*>& getChildren()
	{
		return Children;
	}

	CTreeNode* getChildById(unsigned int id)
	{
		for(unsigned int n = 0;n < Children.size();n++)
		{
			if(Children[n]->getID() == id)
				return Children[n];
		}
		if(Parent)
			return Parent->getChildById(id);
		else
			return 0;
	}

	unsigned int getID() { return ID; }

	E_TREE_NODE_TYPE getType() { return Type; }

	void addCallFunc(CCallFunc* cf)
	{
		Calls.push_back(cf);
	}

	array<CCallFunc*>& getCalls()
	{
		return Calls;
	}

	void setCallPos(unsigned int pos)
	{
		CallPos = pos;
	}

	CCallFunc* nextCall()
	{
		CCallFunc* cf = Calls[CallPos];
		CallPos++;
		return cf;
	}

	CCallFunc* currentCall()
	{
		return Calls[CallPos];
	}

	bool eocl()
	{
		return (CallPos >= Calls.size());
	}

	void addVariable(CVariable* var)
	{
		Variables.push_back(var);
	}

	CVariable* getVariableById(unsigned int id);

	void addArgument(CVariable* var)
	{
		Arguments.push_back(var);
	}

	void clearArguments()
	{
		Arguments.clear();
	}

	CVariable* getArgumentByIndex(unsigned int index);

};

class CVariable
{
public:
	unsigned int ID;
	E_VARIABLE_TYPE Type;
	void* Value;

	array<CVariable*> Array;
	CVariable* Offset;

	CCallFunc* Func;
	CArithmetic* Arithmetic;


	CVariable(int id, E_VARIABLE_TYPE type = EVT_UNKNOWN) : ID(id), Type(type), Offset(0), Func(0), Arithmetic(0) { }

	void copy(CVariable* dest)
	{
		dest->Type = Type;
		if(Type == EVT_INT)
		{
			int v = *((int*)Value);
			dest->Value = new int(v);
		}
	}

	void setunk(CVariable* dest, bool one = false)
	{
		if(dest->Type == EVT_UNKNOWN)
		{
			dest->Type = Type;
			if(dest->Type == EVT_INT)
				dest->Value = new int(0);
			else if(dest->Type == EVT_FLOAT)
				dest->Value = new float(0);
		}
	}

	void add(CVariable* dest)
	{
		setunk(dest);
		if(Type == dest->Type)
		{
			if(Type == EVT_INT)
				*((int*)dest->Value) += *((int*)Value);
			else if(Type == EVT_FLOAT)
				*((float*)dest->Value) += *((float*)Value);
		}
	}

	void sub(CVariable* dest)
	{
		setunk(dest);

		if(Type == dest->Type)
		{
			if(Type == EVT_INT)
			{
				*((int*)dest->Value) -= *((int*)Value);
			}
			else if(Type == EVT_FLOAT)
				*((float*)dest->Value) -= *((float*)Value);
		}
	}

	void mult(CVariable* dest)
	{
		setunk(dest, true);
		if(Type == dest->Type)
		{
			if(Type == EVT_INT)
				*((int*)dest->Value) *= *((int*)Value);
			else if(Type == EVT_FLOAT)
				*((float*)dest->Value) *= *((float*)Value);
		}
	}
};

typedef array<CVariable*> ParamList;

class CLogicNode
{
private:
	CLogicNode* Next;
	bool Negation;
	CVariable* A;
	CVariable* B;
	char Op;
	E_LOGIC_OP L;
public:

	CLogicNode(CVariable* a, CVariable* b, char op, bool neg = false) : A(a), B(b), Op(op), Negation(neg)
	{
		Next = 0;
	}

	~CLogicNode() { }

	void setNext(CLogicNode* next, E_LOGIC_OP l)
	{
		Next = next;
		L = l;
	}

	CLogicNode* getNext() { return Next; }

	bool eol() {  return (!Next); }

	bool result(CTreeNode* parent)
	{
		bool r = false;
		CVariable* a = A;
		CVariable* b = B;
		if(a->Type == EVT_ARG)
			a = parent->getArgumentByIndex(A->ID);
		if(b->Type == EVT_ARG)
			b = parent->getArgumentByIndex(B->ID);
		if(Op == '=')
		{
			if(a && b && a->Type == b->Type)
			{
				if(a->Type == EVT_INT)
					r = (*((int*)a->Value) == *((int*)b->Value));
				else if(b->Type == EVT_FLOAT)
					r = (*((float*)a->Value) == *((float*)b->Value));
			}
		}
		else if(Op == 'n')
		{
			if(a && b)
			{
				if(a->Type != b->Type)
					r = true;
				else if(a->Type == EVT_INT)
					r = (*((int*)a->Value) != *((int*)b->Value));
				else if(a->Type == EVT_FLOAT)
					r = (*((float*)a->Value) != *((float*)b->Value));
			}
		}
		else if(Op == '>')
		{
			if(a && b && a->Type == b->Type)
			{
				if(a->Type == EVT_INT)
					r = (*((int*)a->Value) > *((int*)b->Value));
				else if(a->Type == EVT_FLOAT)
					r = (*((float*)a->Value) > *((float*)b->Value));
			}
		}
		else if(Op == '<')
		{
			if(a && b && a->Type == b->Type)
			{
				if(a->Type == EVT_INT)
					r = (*((int*)a->Value) < *((int*)b->Value));
				else if(a->Type == EVT_FLOAT)
					r = (*((float*)a->Value) < *((float*)b->Value));
			}
		}
		else if(Op == 'g')
		{
			if(a && b && a->Type == b->Type)
			{
				if(a->Type == EVT_INT)
					r = (*((int*)a->Value) >= *((int*)b->Value));
				else if(a->Type == EVT_FLOAT)
					r = (*((float*)a->Value) >= *((float*)b->Value));
			}
		}
		else if(Op == 'l')
		{
			if(a && b && a->Type == b->Type)
			{
				if(a->Type == EVT_INT)
					r = (*((int*)a->Value) <= *((int*)b->Value));
				else if(a->Type == EVT_FLOAT)
					r = (*((float*)a->Value) <= *((float*)b->Value));
			}
		}

		if(Next)
			return (r && Next->result(parent));
		else
			return r;
	}
};


class CLogic
{
private:
	E_TOKEN_LOGIC_TYPE Type;
	CLogicNode* First;
	CLogicNode* Last;
	CTreeNode* Else;
public:
	CLogic(E_TOKEN_LOGIC_TYPE type) : Type(type), First(0), Last(0) { }
	~CLogic() { }

	void setElse(CTreeNode* node)
	{
		Else = node;
	}

	CTreeNode* getElse()
	{
		return Else;
	}

	bool result(CTreeNode* parent)
	{
		if(!First)
			return true;
		else
			return First->result(parent);
	}

	void addNode(CLogicNode* node, E_LOGIC_OP l)
	{
		if(!First)
			First = node;
		else
			Last->setNext(node,l);
		Last = node;
	}

	E_TOKEN_LOGIC_TYPE getType() { return Type; }

};

class CArithmeticNode
{
public:
	CVariable* V;
	CArithmeticNode* Next;
	char Op;
	
	CArithmeticNode() : Next(0) { }

	void result(CTreeNode* node, CVariable* dest)
	{

		if(Op == '=')
			V->copy(dest);
		else if(Op == '+')
			V->add(dest);
		else if(Op == '*')
			V->mult(dest);

		if(Next)
			Next->result(node, dest);
	}
};

class CArithmetic
{
private:
	CArithmeticNode* First;
	CArithmeticNode* Last;
public:

	CArithmetic() : First(0), Last(0) { }

	void addNodeToStart(CArithmeticNode* node)
	{
		if(!First)
			Last = node;
		else
			node->Next = First;
		First = node;
	}

	void addNodeToEnd(CArithmeticNode* node)
	{
		if(!First)
			First = node;
		else
			Last->Next = node;
		Last = node;
	}

	void addNodeToLower(CArithmeticNode* node)
	{
		if(!First)
		{
			First = node;
			Last = node;
		}
		else
		{
			if(First->Op == '*' || First->Op == '/')
			{
				addNodeToStart(node);
				return;
			}
			CArithmeticNode* n = First;
			while(n->Next)
			{
				if(n->Next->Op == '*' || n->Next->Op == '/')
				{
					node->Next = n->Next;
					n->Next = node;
					return;
				}
				n = n->Next;
			}
			addNodeToEnd(node);
		}
	}

	void addNode(CArithmeticNode* node)
	{
		if(node->Op == '+' || node->Op == '-' || node->Op == '=')
			addNodeToEnd(node);
		else if(node->Op == '*' || node->Op == '/')
			addNodeToStart(node);
	}

	void result(CTreeNode* node, CVariable* dest)
	{
		if(First)
			First->result(node,dest);
	}

};


class CCallFunc
{
public:
	unsigned int ID;
	CVariable* Offset;
	UFL_APICALLID CallID;
	ParamList Params;
	unsigned int ParamPos;
	CLogic* Logic;
#ifdef _WIN32
	HINSTANCE Lib;
#else
	int Lib;
#endif
	stringc ExternalCall;

	CCallFunc(int id) : ID(id), Offset(0), CallID(UFLAPI_NULL), ParamPos(0), Logic(0), Lib(0) { }

	~CCallFunc()
	{
		for(unsigned int n = 0; n < Params.size(); n++)
		{
			delete Params[n];
		}
	}

	CVariable* nextParam()
	{
		CVariable* var = Params[ParamPos];
		ParamPos++;
		return var;
	}

	void setParamPos(unsigned int pos) { ParamPos = pos; }

	bool eopl() { return (ParamPos >= Params.size()); }



};

#endif
