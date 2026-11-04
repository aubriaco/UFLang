
#include <windows.h>
#include <CToken.h>
#include "CTreeNode.h"
#include <UFLCalls.h>
#include <sArray.h>

#include <stdio.h>
#include <winsock.h>
#include <conio.h>
#include <io.h>

typedef int		SOCK;
WSADATA WSAData;


class UFLSock
{
public:
	SOCK Socket;
	sockaddr_in Local;
	sockaddr_in Remote;
	int Protocol;

};

array<UFLSock> Sockets;


UFLSock * getSocketById(int id)
{
	for(unsigned int n = 0; n < Sockets.size();n++)
	{
		if(Sockets[n].Socket == id)
			return &Sockets[n];
	}
	return 0;
}


bool APIENTRY DllMain(HANDLE hModule, DWORD dReserved, LPVOID lpReserved)
{
	WSAStartup(MAKEWORD(2,2),&WSAData);
	return true;
}

UFLLIB_API CVariable* sock_open(CTreeNode* node, CCallFunc* cf)
{
	if(cf->Params.size() < 1)
		return 0;

	int arg1 = *((int*)cf->Params[0]->Value);

	int protocol = IPPROTO_TCP;

	if(arg1 == 1)
		protocol = IPPROTO_UDP;

	int sock = socket(AF_INET, SOCK_DGRAM, protocol);
	if(sock > 0)
	{
		UFLSock s;
		s.Socket = sock;
		s.Protocol = protocol;
		Sockets.push_back(s);
	}
	CVariable* rv = new CVariable(0);
	rv->Value = new int(sock);
	rv->Type = EVT_INT;
	return rv;
}

UFLLIB_API CVariable* sock_close(CTreeNode* node, CCallFunc* cf)
{
	if(cf->Params.size() < 1)
		return 0;
	int arg1 = *((int*)cf->Params[0]->Value);

	closesocket(arg1);
	return 0;
}

UFLLIB_API CVariable* sock_bind(CTreeNode* node, CCallFunc* cf)
{
	if(cf->Params.size() < 2)
		return 0;
	int arg1 = *((int*)cf->Params[0]->Value);
	int port = *((int*)cf->Params[1]->Value);
	sockaddr_in	 local;
	local.sin_family = AF_INET;
	local.sin_addr.s_addr = INADDR_ANY;
	local.sin_port = htons(port);

	bind(arg1,(struct sockaddr *)&local,sizeof(local));

	UFLSock* ps = getSocketById(arg1);
	if(!ps)
		return 0;
	ps->Local = local;

	return 0;
}

UFLLIB_API CVariable* sock_setRemoteHost(CTreeNode* node, CCallFunc* cf)
{
	if(cf->Params.size() < 3)
		return 0;
	int arg1 = *((int*)cf->Params[0]->Value);
	stringc host = *((stringc*)cf->Params[1]->Value);
	int port = *((int*)cf->Params[2]->Value);

	sockaddr_in remote;
	struct hostent* hp;

	hp = gethostbyname(host.c_str());
	if(hp == 0)
		return 0;
	memcpy(&remote.sin_addr.s_addr, hp->h_addr, sizeof(remote.sin_addr.s_addr));
	remote.sin_family = AF_INET;
	remote.sin_port = htons(port);

	UFLSock* ps = getSocketById(arg1);
	if(!ps)
		return 0;
	ps->Remote = remote;

	return 0;
}

UFLLIB_API CVariable* sock_sendStr(CTreeNode* node, CCallFunc* cf)
{
	if(cf->Params.size() < 2)
		return 0;

	int arg1 = *((int*)cf->Params[0]->Value);
	stringc str  = *((stringc*)cf->Params[1]->Value);

	UFLSock* ps = getSocketById(arg1);
	if(!ps)
		return 0;

	if(ps->Protocol == IPPROTO_UDP)
		sendto(arg1, str.c_str(), str.size(), 0, (struct sockaddr *)&ps->Remote, sizeof(ps->Remote));
	else
		send(arg1, str.c_str(), str.size(), 0);
	return 0;
}

UFLLIB_API CVariable* sock_recvStr(CTreeNode* node, CCallFunc* cf)
{
	if(cf->Params.size() < 1)
		return 0;

	int arg1 = *((int*)cf->Params[0]->Value);

	UFLSock* ps = getSocketById(arg1);
	if(!ps)
		return 0;

	char buf[257];

	int addrLen = sizeof(ps->Remote);

	int rlen = 0;

	if(ps->Protocol == IPPROTO_UDP)
		rlen = recvfrom(arg1, buf, 256, 0, (struct sockaddr *)&ps->Remote, &addrLen);
	else
		rlen = recv(arg1, buf, 256, 0);

	if(rlen < 0)
		rlen = 0;
	buf[rlen] = 0;

	CVariable* rv = new CVariable(0);
	rv->Type = EVT_STRING;
	rv->Value = new stringc(buf);
	return rv;
}

