
#include <windows.h>
#include <Functions.h>
#include <sString.h>
#include <shlobj.h>

#define SECURITY_ACCESS_MASK 983103

int main(int argc, char *argv[])
{

	char tmpPath[MAX_PATH];
	GetModuleFileName(0, tmpPath, sizeof(tmpPath)-1);
	stringc AppPath = func::getBaseDirFromPath(tmpPath);

	stringc cmd = AppPath + "\\ufi.exe %1";
	stringc icon = AppPath + "\\ufi.exe";

	const char* exed = "ufi";

	HKEY result = 0;
	LPDWORD dispo = 0;
	const char* kv = "UFLang";
	RegCreateKeyEx(HKEY_CLASSES_ROOT, exed, 0, "REG_SZ", 0, SECURITY_ACCESS_MASK, 0, &result, dispo);
	RegSetValueEx(result, "", 0, 1, (const BYTE *)kv, 6);
	RegCloseKey(result);

	result = 0;
	dispo = 0;
	RegCreateKeyEx(HKEY_CLASSES_ROOT, ".ufl", 0, "REG_SZ", 0, SECURITY_ACCESS_MASK, 0, &result, dispo);
	RegSetValueEx(result, "", 0, 1, (const BYTE *)exed, 3);
	RegCloseKey(result);

	result = 0;
	dispo = 0;
	RegCreateKeyEx(HKEY_CLASSES_ROOT, "ufi\\shell\\open\\command", 0, "REG_SZ", 0, SECURITY_ACCESS_MASK, 0, &result, dispo);
	RegSetValueEx(result, "", 0, 1, (const BYTE *)cmd.c_str(), cmd.size());
	RegCloseKey(result);

	result = 0;
	dispo = 0;
	RegCreateKeyEx(HKEY_CLASSES_ROOT, "ufi\\DefaultIcon", 0, "REG_SZ", 0, SECURITY_ACCESS_MASK, 0, &result, dispo);
	RegSetValueEx(result, "", 0, 1, (const BYTE *)icon.c_str(), icon.size());
	RegCloseKey(result);

	SHChangeNotify(SHCNE_ASSOCCHANGED, SHCNF_IDLIST, 0, 0);

	return 0;
}
