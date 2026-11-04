
#ifdef _WIN32
#	include <windows.h>
#endif

#include <stdio.h>
#include "md5wrapper.h"
#include <string>

int main(int argc, char *argv[])
{

		system("wget.exe http://uflang.sourceforge.net/update/list.php -O list.tmp -q");

		Sleep(1000);

		FILE* file = fopen("list.tmp", "r");

		if(!file)
		{
			printf("Failed to update.\n");
			return 1;
		}

		md5wrapper md5;

		while(!feof(file))
		{
			char buf[256];
			fgets(buf, 256, file);
			std::string sbuf = buf;
			int n = sbuf.find(":");
			std::string fname = sbuf.substr(0, n);
			std::string ohash = sbuf.substr(n + 1, sbuf.size() - n);

			std::string chash = md5.getHashFromFile(fname);

			if(ohash != chash)
			{
				std::string req = "wget.exe http://uflang.sourceforge.net/update/";
				req += fname;
				req += " -O ";
				req += fname;
				system(req.c_str());
			}

		}

		fclose(file);

		system("del list.tmp");
		
	return 0;
}
