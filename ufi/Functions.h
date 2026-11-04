
/*

	UFL: Ubriaco's Functional Language
	Author: Alessandro Ubriaco

*/

#ifndef __FUNCTIONS_INCLUDED__
#define __FUNCTIONS_INCLUDED__
#include <sString.h>

namespace func
{
	int exp(int num, int lvl);
	stringc getBaseDirFromPath(stringc path);
	stringc getFileNameFromPath(stringc path);
}

#endif
