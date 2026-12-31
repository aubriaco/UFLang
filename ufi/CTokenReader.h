
/*

	UFL: Ubriaco's Functional Language
	Author: Alessandro Ubriaco

*/

#ifndef __C_TOKEN_READER_INCLUDED__
#define __C_TOKEN_READER_INCLUDED__
#include <stdio.h>
#include <vector>
#include <sArray.h>
#include <CToken.h>

class CLine
{
public:
	array<CToken*> Tokens;
	unsigned int Pos;

	CLine() : Pos(0) { }

	void setPos(unsigned int pos) { Pos = pos; }
	CToken* next()
	{
		CToken* token = Tokens[Pos];
		Pos++;
		return token;
	}

	CToken* peek()
	{
		return Tokens[Pos];
	}

	CToken* current()
	{
		return Tokens[Pos];
	}

	bool eotl() { return (Pos >= Tokens.size()); }
};

class CLibFunc
{
public:
	HMODULE Lib;
	stringc Cmd;
};

class CTokenReader
{
private:
	array<CToken*> Tokens;
	array<CLine*> Lines;
	array<CLibFunc*> LibFuncs;
	std::vector<HMODULE> Libraries;
	unsigned int TokenPos, LinePos;

	stringc Path, AppPath;

	int VarIncrement;
public:
	CTokenReader(stringc path, stringc appPath) : VarIncrement(100), TokenPos(0), LinePos(0), Path(path), AppPath(appPath) { }
	~CTokenReader();

	bool readFile(FILE* file);
	void parseLines();

	CToken* var(stringc name);

	CLine* operator++()
	{
		return nextLine();
	}

	CToken* nextToken();
	CLine* nextLine();
	void setTokenPos(unsigned int pos) { TokenPos = pos; }
	int getTokenPos() { return TokenPos; }
	void setLinePos(unsigned int pos) { LinePos = pos; }

	unsigned int incVar()
	{
		VarIncrement++;
		return VarIncrement;
	}


	array<CToken*>& getTokens() { return Tokens; }
	array<CLine*>& getLines() { return Lines; }

	bool eotl() { return (TokenPos >= Tokens.size()); }
	bool eols() { return (LinePos >= Lines.size()); }

	void clearTokens();

	bool doCmd(const stringc& cmd, const stringc& arg);
	CTokenCoreCall* getLibFuncToken(const stringc& name);

	void dumpAll();

};

#endif
