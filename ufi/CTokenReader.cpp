
/*

	UFL: Ubriaco's Functional Language
	Author: Alessandro Ubriaco

*/

#include "CTokenReader.h"
#include "Functions.h"
#include <cstring>
#include <cstdlib>
#ifdef __linux__
#include <dlfcn.h>
#endif

CTokenReader::~CTokenReader()
{
	for (unsigned int n = 0; n < LibFuncs.size(); ++n)
		delete LibFuncs[n];
	LibFuncs.clear();

#if defined(_WIN32) || defined(__linux__)
	for (auto it = Libraries.rbegin(); it != Libraries.rend(); ++it)
	{
#ifdef _WIN32
		FreeLibrary(*it);
#else
		dlclose(*it);
#endif
	}
#endif
}

bool CTokenReader::readFile(FILE *file)
{
	int c;
	while((c = fgetc(file)) != EOF)
	{

		if(c == '!' || c == '%' || c == '=' || c == '+' || c == '*' || c == '/' ||
			c == '(' || c == ')' || c == '[' || c == ']' || c == '{' || c == '}' || c == '!' ||
			c == '>' || c == '<')
		{
			char ch = c;
			c = getc(file);
			CTokenOperator* top = new CTokenOperator(ch);
			if(c == '=' && (ch == '>' || ch == '<' || ch == '!' || ch == '='))
			{
				if(ch == '>')
					top->OpCode = 'g';
				else if(ch == '<')
					top->OpCode = 'l';
				else if(ch == '!')
					top->OpCode = 'n';
			}
			else if(c != EOF)
				ungetc(c, file);
			Tokens.push_back(top);
			continue;
		}

		if(c == '#')
		{
			while(c != '\n' && c != EOF)
			{
				c = fgetc(file);
			}
		}
		else if(c == '@')
		{
			array<char> letters;
			c = fgetc(file);
			while(c != ':' && c != ';' && c != EOF)
			{
				letters.push_back(c);
				c = fgetc(file);
			}
			stringc wCmd;
			stringc wArg;
			for(unsigned int n = 0;n < letters.size();n++)
				wCmd += letters[n];
			letters.clear();
			if(c == ':')
			{
				c = fgetc(file);
				while(c != ';' && c != EOF)
				{
					letters.push_back(c);
					c = fgetc(file);
				}
				for(unsigned int n = 0;n < letters.size();n++)
					wArg += letters[n];
			}
			if(c == EOF || !doCmd(wCmd, wArg))
				return false;
			continue;
		}
		else if(c == '$')
		{
			array<char> digits;
			c = fgetc(file);
			while(c >= '0' && c <= '9')
			{
				digits.push_back(c);
				c = fgetc(file);
			}
			unsigned int number = 0;
			for(unsigned int n = 0; n < digits.size();n++)
			{
				number += (digits[n] - '0') * func::exp(10, digits.size() - n - 1);
			}
			Tokens.push_back(new CTokenArg(number));
			if(c != EOF) ungetc(c, file);
			continue;
		}
		else if((c >= '0' && c <= '9') || c == '-')
		{
			bool flt = false;
			bool neg = false;
			if(c == '-')
			{
				neg = true;
				c = fgetc(file);
			}
			array<char> digits;
			while((c >= '0' && c <= '9') || c == '.')
			{
				if(c == '.')
					flt = true;
				digits.push_back(c);
				c = fgetc(file);
			}
			if(flt)
			{
				// CHEAT lol
				float number;
				stringc w;
				for(unsigned int n = 0;n < digits.size();n++)
				{
					w += digits[n];
				}
				number = (float)atof(w.c_str());
				if(neg)
					number = -number;
				Tokens.push_back(new CTokenFloat(number));
			}
			else
			{
				int number = 0;
				for(unsigned int n = 0; n < digits.size();n++)
				{
					number += (digits[n] - '0') * func::exp(10, digits.size() - n - 1);
				}
				if(neg)
					number = -number;
				Tokens.push_back(new CTokenNumber(number));
			}
			if(c != EOF) ungetc(c, file);
			continue;
		}
		else if(c == '"')
		{
			array<char> letters;
			c = fgetc(file);
			while(c != '"' && c != EOF)
			{
				if(c == '\\')
				{
					c = fgetc(file);
					if(c == EOF)
						return false;
					if(c == 'n')
						letters.push_back('\n');
					else
						letters.push_back(c);
					c = fgetc(file);
					continue;
				}
				letters.push_back(c);
				c = fgetc(file);
			}
			if(c == EOF)
				return false;
			{
				stringc w;
				for(unsigned int n = 0;n < letters.size();n++)
				{
					w += letters[n];
				}
				Tokens.push_back(new CTokenString(w));
			}
			continue;
			if(c != EOF) ungetc(c, file);
			continue;
		}
		else if((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || c == '_')
		{
			E_TOKEN_VARIABLE_TYPE vtype = ETVT_CALLFUNC;
			if(c == '$')
				vtype = ETVT_V;
			array<char> letters;
			while((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || c == '_' || (c >= '0' && c <= '9'))
			{
				letters.push_back(c);
				c = fgetc(file);
			}
			stringc w;
			for(unsigned int n = 0;n < letters.size();n++)
			{
				w += letters[n];
			}

			if(w == "func")
				Tokens.push_back(new CTokenFunc());
			else if(w == "end")
				Tokens.push_back(new CTokenEnd());


			// Native extension calls
			else if(CTokenCoreCall* tcc = getLibFuncToken(w))
				Tokens.push_back(tcc);


			// LOGIC
			else if(w == "if")
				Tokens.push_back(new CTokenLogic(ETLT_IF));
			else if(w == "else")
				Tokens.push_back(new CTokenLogic(ETLT_ELSE));
			else if(w == "while")
				Tokens.push_back(new CTokenLogic(ETLT_WHILE));


			// CORE CALLS
			else if(w == "def")
				Tokens.push_back(new CTokenDef());
			else if(w == "ret")
				Tokens.push_back(new CTokenCoreCall(UFLAPI_RET));
			else if(w == "print")
				Tokens.push_back(new CTokenCoreCall(UFLAPI_PRINT));
			else if(w == "pause")
				Tokens.push_back(new CTokenCoreCall(UFLAPI_PAUSE));
			else if(w == "readinput")
				Tokens.push_back(new CTokenCoreCall(UFLAPI_READINPUT));


			else
			{
				CTokenVariable* tv = (CTokenVariable*)var(w);
				tv->VarType = vtype;
				Tokens.push_back(tv);
			}
			if(c != EOF) ungetc(c, file);
			continue;
		}

		if(c == '.')
		{
			Tokens.push_back(new CTokenSub());
		}

		if(c == ';')
		{
			Tokens.push_back(new CTokenEOL());
		}
	}
	return !ferror(file);
}

void CTokenReader::parseLines()
{
	CLine* line = new CLine();
	for(unsigned int n = 0;n < Tokens.size();n++)
	{
		if(Tokens[n]->getType() == ETT_EOL)
		{
			if(line->Tokens.size() > 0)
			{
				Lines.push_back(line);
				line = new CLine();
			}
		}
		else
			line->Tokens.push_back(Tokens[n]);
	}
	delete line;
}

CToken* CTokenReader::var(stringc name)
{
	for(unsigned int n = 0; n < Tokens.size(); n++)
	{
		if(Tokens[n]->getType() == ETT_VARIABLE)
		{
			CTokenVariable* token = (CTokenVariable*)Tokens[n];
			if(name == token->Name)
				return token;
		}
	}
	CTokenVariable* nToken;
	nToken = new CTokenVariable(name, VarIncrement);
	VarIncrement++;
	return nToken;
}

CToken* CTokenReader::nextToken()
{
	CToken* token = Tokens[TokenPos];
	TokenPos++;
	return token;
}

CLine* CTokenReader::nextLine()
{
	CLine* line = Lines[LinePos];
	LinePos++;
	return line;
}

void CTokenReader::clearTokens()
{
	for(unsigned int n = 0; n < Tokens.size();n++)
	{
		delete Tokens[n];
	}
	Tokens.clear();
}

bool CTokenReader::doCmd(const stringc& cmd, const stringc& arg)
{
	if(cmd == "include")
	{
		stringc fname = Path + "/";
		fname += arg;
		FILE* file = fopen(fname.c_str(), "r");

		if(!file)
		{
			printf("INCLUDE ERROR: Cannot find file %s.\n", arg.c_str());
			return false;
		}

		const bool ok = readFile(file);
		fclose(file);
		return ok;
	}
	else if(cmd == "xinclude")
	{
		stringc fname = AppPath + "/include/";
		fname += arg;
		FILE* file = fopen(fname.c_str(), "r");

		if(!file)
		{
			printf("INCLUDE ERROR: Cannot find file %s.\n", arg.c_str());
			return false;
		}

		const bool ok = readFile(file);
		fclose(file);
		return ok;
	}
	else if(cmd == "lib")
	{
#if defined(_WIN32) || defined(__linux__)
		if(arg.size() > 0)
		{
			stringc fcname = AppPath + "/lib/";
			fcname += arg;
			fcname += ".ufdir";
			FILE* fcalls = fopen(fcname.c_str(), "r");

			if(!fcalls)
			{
				printf("LIB ERROR: Failed to find library %s.\n",arg.c_str());
				return false;
			}

			stringc flname = AppPath + "/lib/";
			flname += arg;
			flname += ".uflib";

#ifdef _WIN32
			HMODULE lib = LoadLibraryA(flname.c_str());
#else
			HMODULE lib = dlopen(flname.c_str(), RTLD_NOW | RTLD_LOCAL);
#endif
			if(!lib)
			{
				fclose(fcalls);
#ifdef _WIN32
				printf("LIB ERROR: Failed to load library %s.\n",arg.c_str());
#else
				const char* detail = dlerror();
				printf("LIB ERROR: Failed to load library %s: %s\n",arg.c_str(),
					detail ? detail : "unknown loader error");
#endif
				return false;
			}

			Libraries.push_back(lib);
			char buf[128];
			while(fgets(buf, sizeof(buf), fcalls))
			{
				buf[strcspn(buf, "\r\n")] = 0;
				stringc sbuf = buf;
				if(sbuf.size() > 0)
				{
					sbuf.replace('\n',0);
					CLibFunc* lf = new CLibFunc();
					lf->Lib = lib;
					lf->Cmd = sbuf;
					LibFuncs.push_back(lf);
				}
			}

			fclose(fcalls);
			return true;
		}
		else
			printf("LIB ERROR: Argument missing.\n");
#else
		printf("LIB ERROR: Libraries not supported on this system.\n");
#endif
	}
	return false;
}

CTokenCoreCall* CTokenReader::getLibFuncToken(const stringc& name)
{
	for(unsigned int n = 0;n < LibFuncs.size();n++)
	{
		if(LibFuncs[n]->Cmd == name.c_str())
		{
			CTokenCoreCall* tcc = new CTokenCoreCall(UFLAPI_EXTERN);
			tcc->Lib = LibFuncs[n]->Lib;
			tcc->ExternalCall = LibFuncs[n]->Cmd;
			return tcc;
		}
	}
	return 0;
}

void CTokenReader::dumpAll()
{
	int holdPos = TokenPos;
	setTokenPos(0);

	while(!eotl())
	{
		CToken* token = nextToken();
		E_TOKEN_TYPE type = token->getType();

		if(type == ETT_EOL)
		{
			printf("--EOL\n");
		}
		else if(type == ETT_CORECALL)
		{
			CTokenCoreCall* tCC = (CTokenCoreCall*)token;
			printf("[%i] CORECALL: %i ", TokenPos, (int)tCC->CallID);
		}
		else if(type == ETT_VARIABLE)
		{
			CTokenVariable* tVar = (CTokenVariable*)token;
			printf("[%i] VARIABLE (ID:%i): %s ", TokenPos, tVar->ID, tVar->Name.c_str());
		}
		else if(type == ETT_OPERATOR)
		{
			CTokenOperator* tOp = (CTokenOperator*)token;
			printf("[%i] OPERATOR: %c ", TokenPos, tOp->OpCode);
		}
		else if(type == ETT_NUMBER)
		{
			CTokenNumber* tNum = (CTokenNumber*)token;
			printf("[%i] NUMBER: %i ", TokenPos, tNum->Number);
		}
		else if(type == ETT_FLOAT)
		{
			CTokenFloat* tFlt = (CTokenFloat*)token;
			printf("[%i] FLOAT: %f ", TokenPos, tFlt->Number);
		}
		else if(type == ETT_STRING)
		{
			CTokenString* tStr = (CTokenString*)token;
			printf("[%i] STRING: \"%s\"", TokenPos, tStr->Str.c_str());
		}
		else if(type == ETT_LOGIC)
		{
			CTokenLogic* tL = (CTokenLogic*)token;
			printf("[%i] LOGIC ", TokenPos);
		}
		else if(type == ETT_FUNC)
		{
			printf("{FUNC} ");
		}
		else if(type == ETT_END)
		{
			printf("{END} ");
		}
	}

	TokenPos = holdPos;
}

