/* Minimal Winsock 2 declarations: only what the game's sources use (see windows.h). */
#ifndef _WINSOCK2_H
#define _WINSOCK2_H

#include <windows.h>

typedef unsigned int SOCKET;

#define INVALID_SOCKET (SOCKET)(~0)
#define SOCKET_ERROR (-1)
#define INADDR_NONE 0xffffffff
#define AF_INET 2
#define SOCK_DGRAM 2
#define IPPROTO_UDP 17
#define SD_BOTH 2
#define FIONBIO 0x8004667e
#define SIO_GET_INTERFACE_LIST 0x4004747f
#define IFF_LOOPBACK 4
#define WSAEWOULDBLOCK 10035
#define FD_SETSIZE 64

#define MAKEWORD(a, b) ((unsigned short)(((unsigned char)(a)) | ((unsigned short)((unsigned char)(b))) << 8))
#define LOBYTE(w) ((unsigned char)(w))
#define HIBYTE(w) ((unsigned char)(((unsigned short)(w) >> 8) & 0xff))

typedef struct
{
	unsigned short wVersion; unsigned short wHighVersion; char szDescription[257]; char szSystemStatus[129];
	unsigned short iMaxSockets; unsigned short iMaxUdpDg; char *lpVendorInfo;
} WSADATA;
typedef struct { unsigned long s_addr; } IN_ADDR;
typedef struct { short sin_family; unsigned short sin_port; IN_ADDR sin_addr; char sin_zero[8]; } SOCKADDR_IN;
typedef struct { SOCKADDR_IN AddressIn; char filler[8]; } SOCKADDR_GEN;
typedef struct
{
	unsigned long iiFlags; SOCKADDR_GEN iiAddress; SOCKADDR_GEN iiBroadcastAddress; SOCKADDR_GEN iiNetmask;
} INTERFACE_INFO;
typedef struct { char *h_name; char **h_aliases; short h_addrtype; short h_length; char **h_addr_list; } HOSTENT;
typedef struct { unsigned int fd_count; SOCKET fd_array[FD_SETSIZE]; } FD_SET;
typedef struct { long tv_sec; long tv_usec; } TIMEVAL;

int __stdcall WSAStartup(unsigned short version, WSADATA *data);
int __stdcall WSACleanup(void);
int __stdcall WSAGetLastError(void);
SOCKET __stdcall WSASocketA(int af, int type, int protocol, void *info, unsigned int group, unsigned long flags);
int __stdcall WSAIoctl(SOCKET s, unsigned long code, void *in, unsigned long in_size, void *out, unsigned long out_size,
	unsigned long *returned, void *overlapped, void *routine);
int __stdcall __WSAFDIsSet(SOCKET s, FD_SET *set);
SOCKET __stdcall socket(int af, int type, int protocol);
int __stdcall bind(SOCKET s, const void *name, int namelen);
int __stdcall connect(SOCKET s, const void *name, int namelen);
int __stdcall shutdown(SOCKET s, int how);
int __stdcall closesocket(SOCKET s);
int __stdcall ioctlsocket(SOCKET s, long cmd, unsigned long *argp);
int __stdcall select(int nfds, FD_SET *readfds, FD_SET *writefds, FD_SET *exceptfds, const TIMEVAL *timeout);
int __stdcall send(SOCKET s, const char *buf, int len, int flags);
int __stdcall sendto(SOCKET s, const char *buf, int len, int flags, const void *to, int tolen);
int __stdcall recv(SOCKET s, char *buf, int len, int flags);
int __stdcall recvfrom(SOCKET s, char *buf, int len, int flags, void *from, int *fromlen);
unsigned long __stdcall inet_addr(const char *cp);
char *__stdcall inet_ntoa(IN_ADDR in);
HOSTENT *__stdcall gethostbyname(const char *name);
int __stdcall gethostname(char *name, int namelen);

#endif
