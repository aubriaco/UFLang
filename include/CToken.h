
/*

	UFL: Ubriaco's Functional Language
	Author: Alessandro Ubriaco

*/

#ifndef __C_TOKEN_INCLUDED__
#define __C_TOKEN_INCLUDED__
#include <sString.h>
#include "UFLCalls.h"
#include <stdio.h>

enum E_TOKEN_TYPE
{
	ETT_NULL = 0,
	ETT_EOL,
	ETT_OPERATOR,
	ETT_NUMBER,
	ETT_FLOAT,
	ETT_VARIABLE,
	ETT_STRING,
	ETT_LOGIC,
	ETT_FUNC,
	ETT_END,
	ETT_CORECALL,
	ETT_DEF,
	ETT_ARG,
	ETT_SUB,
	ETT_COUNT
};

enum E_TOKEN_VARIABLE_TYPE
{
	ETVT_V = 0,
	ETVT_CALLFUNC,
	ETVT_COUNT
};

enum E_TOKEN_LOGIC_TYPE
{
	ETLT_IF = 0,
	ETLT_ELSEIF,
	ETLT_ELSE,
	ETLT_WHILE,
	ETLT_COUNT
};

class CToken
{
protected:
	E_TOKEN_TYPE Type;
public:
	CToken(E_TOKEN_TYPE type) : Type(type) { }

	E_TOKEN_TYPE getType() { return Type; }

	virtual void dump()
	{
		printf("NULL");
	}
};

class CTokenFunc : public CToken
{
public:
	CTokenFunc() : CToken(ETT_FUNC) {}
};

class CTokenEnd : public CToken
{
public:
	CTokenEnd() : CToken(ETT_END) {}
};


class CTokenEOL : public CToken
{
public:
	CTokenEOL() : CToken(ETT_EOL) {}

	virtual void dump()
	{
		printf("-- EOL");
	}
};

class CTokenOperator : public CToken
{
public:
	char OpCode;

	CTokenOperator(char op) : CToken(ETT_OPERATOR)
	{
		OpCode = op;
	}

	virtual void dump()
	{
		printf("OPCO: %c", OpCode);
	}
};

class CTokenNumber : public CToken
{
public:
	signed int Number;

	CTokenNumber(signed int number) : CToken(ETT_NUMBER)
	{
		Number = number;
	}

	virtual void dump()
	{
		printf("NUMB: %i", Number);
	}
};

class CTokenFloat : public CToken
{
public:
	float Number;

	CTokenFloat(float number) : CToken(ETT_FLOAT)
	{
		Number = number;
	}
};

class CTokenVariable : public CToken
{
public:
	int ID;
	stringc Name;
	E_TOKEN_VARIABLE_TYPE VarType;

	CTokenVariable(stringc name, int id) : CToken(ETT_VARIABLE), VarType(ETVT_V)
	{
		Name = name;
		ID = id;
	}

	virtual void dump()
	{
		printf("VARI: %i", ID);
	}
};


class CTokenCoreCall : public CToken
{
public:
	UFL_APICALLID CallID;
#ifdef _WIN32
	HINSTANCE Lib;
#else
	int Lib;
#endif
	stringc ExternalCall;

	CTokenCoreCall(UFL_APICALLID call) : CToken(ETT_CORECALL), Lib(0)
	{
		CallID = call;
	}

	virtual void dump()
	{
		printf("APICALL: %i", (int)CallID);
	}
};

class CTokenString : public CToken
{
public:
	stringc Str;

	CTokenString(stringc str) : CToken(ETT_STRING)
	{
		Str = str;
	}
};

class CTokenLogic : public CToken
{
public:
	E_TOKEN_LOGIC_TYPE LogicType;

	CTokenLogic(E_TOKEN_LOGIC_TYPE lt) : CToken(ETT_LOGIC), LogicType(lt) { }
};

class CTokenDef : public CToken
{
public:
	CTokenDef() : CToken(ETT_DEF) { }
};

class CTokenArg : public CToken
{
public:
	unsigned int ArgID;

	CTokenArg(unsigned int id) : CToken(ETT_ARG), ArgID(id) { }
};

class CTokenSub : public CToken
{
public:

	CTokenSub() : CToken(ETT_SUB) {}
};

#endif
