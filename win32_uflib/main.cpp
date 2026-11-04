
#include <windows.h>
#include <CToken.h>
#include "CTreeNode.h"
#include <UFLCalls.h>

bool APIENTRY DllMain(HANDLE hModule, DWORD dReserved, LPVOID lpReserved)
{

	return true;
}

UFLLIB_API CVariable* showMessageBox(CTreeNode*, CCallFunc* cf)
{
	if(cf->Params.size() < 2)
		return 0;
	MessageBoxA(0, (*((stringc*)cf->Params[0]->Value)).c_str(), (*((stringc*)cf->Params[1]->Value)).c_str(), 0);
	return 0;
}
