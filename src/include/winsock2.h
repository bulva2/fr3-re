/* Minimal Winsock 2 declarations: only what the game's sources use (see windows.h). */
#ifndef _WINSOCK2_H
#define _WINSOCK2_H

typedef unsigned int SOCKET;

#define INVALID_SOCKET (SOCKET)(~0)
#define SOCKET_ERROR (-1)

int __stdcall sendto(SOCKET s, const char *buf, int len, int flags, const void *to, int tolen);

#endif
