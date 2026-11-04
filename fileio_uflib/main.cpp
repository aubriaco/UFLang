
#include <windows.h>
#include <CToken.h>
#include "CTreeNode.h"
#include <UFLCalls.h>



bool APIENTRY DllMain(HANDLE hModule, DWORD dReserved, LPVOID lpReserved)
{

	return true;
}

UFLLIB_API CVariable* file_open(CTreeNode* node, CCallFunc* cf)
{
	if(cf->Params.size() < 2)
		return 0;

	stringc fname = *((stringc*)cf->Params[0]->Value);
	stringc access = *((stringc*)cf->Params[1]->Value);

	FILE* file = fopen(fname.c_str(), access.c_str());

	CVariable* rv = new CVariable(0);
	rv->Type = EVT_INT;
	rv->Value = file;
	return rv;
}

UFLLIB_API CVariable* file_close(CTreeNode* node, CCallFunc* cf)
{
	if(cf->Params.size() < 1)
		return 0;

	FILE* file = (FILE*)cf->Params[0]->Value;
	if(!file)
		return 0;

	fclose(file);
	return 0;
}

UFLLIB_API CVariable* file_readStr(CTreeNode* node, CCallFunc* cf)
{
	if(cf->Params.size() < 2)
		return 0;
	FILE* file = (FILE*)cf->Params[0]->Value;
	if(!file)
		return 0;
	const int sz = *((int*)cf->Params[1]->Value);
	if(sz < 0)
		return 0;

	char* buf = new char[static_cast<size_t>(sz) + 1];
	size_t n = fread(buf, sizeof(char), sz, file);

	buf[n] = 0;

	CVariable* rv = new CVariable(0);
	rv->Type = EVT_STRING;
	rv->Value = new stringc(buf);

	delete[] buf;

	return rv;
}

UFLLIB_API CVariable* file_writeStr(CTreeNode* node, CCallFunc* cf)
{
	if(cf->Params.size() < 2)
		return 0;
	FILE* file = (FILE*)cf->Params[0]->Value;
	if(!file)
		return 0;
	stringc str = *((stringc*)cf->Params[1]->Value);

	fwrite(str.c_str(), sizeof(char), str.size(), file);
	return 0;
}

UFLLIB_API CVariable* file_size(CTreeNode* node, CCallFunc* cf)
{
	if(cf->Params.size() < 1)
		return 0;

	FILE* file = (FILE*)cf->Params[0]->Value;
	if(!file)
		return 0;

	long int pos = ftell(file);

	fseek(file, 0, SEEK_END);
	long int size = ftell(file);
	fseek(file, pos, SEEK_SET);

	CVariable* rv = new CVariable(0);
	rv->Type = EVT_INT;
	rv->Value = new int(size);
	return rv;
}

UFLLIB_API CVariable* file_readNTStr(CTreeNode* node, CCallFunc* cf)
{
	if(cf->Params.size() < 1)
		return 0;

	FILE* file = (FILE*)cf->Params[0]->Value;
	if(!file)
		return 0;

	stringc str;

	int c;
	while((c = fgetc(file)) != EOF && c != 0)
		str += static_cast<char>(c);

	CVariable* rv = new CVariable(0);
	rv->Type = EVT_STRING;
	rv->Value = new stringc(str);
	return rv;
}

UFLLIB_API CVariable* file_readInt(CTreeNode* node, CCallFunc* cf)
{
	if(cf->Params.size() < 1)
		return 0;

	FILE* file = (FILE*)cf->Params[0]->Value;
	if(!file)
		return 0;

	int* n = new int(0);
	fread(n, sizeof(int), 1, file);

	CVariable* rv = new CVariable(0);
	rv->Type = EVT_INT;
	rv->Value = n;
	return rv;
}

UFLLIB_API CVariable* file_readFloat(CTreeNode* node, CCallFunc* cf)
{
	if(cf->Params.size() < 1)
		return 0;

	FILE* file = (FILE*)cf->Params[0]->Value;
	if(!file)
		return 0;

	float* f = new float(0);
	fread(f, sizeof(float), 1, file);

	CVariable* rv = new CVariable(0);
	rv->Type = EVT_FLOAT;
	rv->Value = f;
	return rv;
}
