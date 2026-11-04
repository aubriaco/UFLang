
/*

	UFL: Ubriaco's Functional Language
	Author: Alessandro Ubriaco

*/

#include "Functions.h"
#include <filesystem>

namespace func
{
	int exp(int num, int lvl)
	{
		if(lvl == 0)
			return 1;
		int result = 1;
		for(int n = 0; n < lvl; n++)
		{
			result *= num;
		}
		return result;
	}

	stringc getBaseDirFromPath(stringc path)
	{
		const auto parent = std::filesystem::path(path.c_str()).parent_path();
		return parent.empty() ? "." : parent.string().c_str();
	}

	stringc getFileNameFromPath(stringc path)
	{
		int n = path.findLast('\\');
		if(n == 0)
			return path;
		else
			return path.subString(n+1,path.size()-n-1);
	}
}
