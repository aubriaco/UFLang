
/*

	UFL: Ubriaco's Functional Language
	Author: Alessandro Ubriaco

*/

#ifndef __UFL_CALLS_INCLUDED__
#define __UFL_CALLS_INCLUDED__

#ifdef _WIN32
#include <windows.h>
#else
using HMODULE = void*;
#endif

enum UFL_APICALLID
{
	UFLAPI_NULL = 0,
	UFLAPI_EXTERN,
	UFLAPI_DEF,
	UFLAPI_RET,
	UFLAPI_PRINT,
	UFLAPI_PAUSE,
	UFLAPI_READINPUT,
	UFLAPI_COUNT
};

#define UFLCALL_PRINT(x,y) printf(x,y)

#if defined(_WIN32) && defined(UFLLIB_EXPORTS)
#	define UFLLIB_API extern "C" __declspec(dllexport)
#elif defined(UFLLIB_EXPORTS) && (defined(__GNUC__) || defined(__clang__))
#	define UFLLIB_API extern "C" __attribute__((visibility("default")))
#else
#	define UFLLIB_API extern "C"
#endif

class CVariable;
class CTreeNode;
class CCallFunc;
using LIBPROC = CVariable* (*)(CTreeNode*, CCallFunc*);

#endif
