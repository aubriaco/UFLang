
/*

	UFL: Ubriaco's Functional Language
	Author: Alessandro Ubriaco

*/

#include "CBuilder.h"
#include <exception>

int main(int argc, char *argv[])
{
	if(argc < 2)
	{
		printf("\nUsage:\n\n\t%s filename\n\n", argv[0]);
		return 1;
	}
	try
	{
		CBuilder builder(argv[1]);
		const int result = builder.compile();
		if(result != 0)
		{
			fprintf(stderr, "ERROR: %s: %s\n",
				result == -1 ? "Cannot open script" : "Invalid script", argv[1]);
			return 1;
		}
		builder.execute();
		return 0;
	}
	catch(const std::exception& error)
	{
		fprintf(stderr, "ERROR: %s\n", error.what());
		return 1;
	}
}
