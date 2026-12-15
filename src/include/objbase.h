/* The parts of COM's objbase.h that are used (the SDK's header isn't in the repository). */
#ifndef OBJBASE_H
#define OBJBASE_H

#include <windows.h>
#include <guid.h>

typedef long HRESULT;
typedef unsigned long ULONG;

#define S_OK 0

#define CLSCTX_INPROC_SERVER 1
#define CLSCTX_INPROC 3

typedef struct IUnknown IUnknown;

typedef struct
{
	HRESULT (__stdcall *QueryInterface)(IUnknown *self, const GUID *iid, void **object);
	ULONG (__stdcall *AddRef)(IUnknown *self);
	ULONG (__stdcall *Release)(IUnknown *self);
} IUnknownVtbl;

struct IUnknown
{
	const IUnknownVtbl *lpVtbl;
};

HRESULT WINAPI CoCreateInstance(const GUID *clsid, IUnknown *outer, DWORD context, const GUID *iid, void **object);
void WINAPI CoTaskMemFree(LPVOID pv);

#endif
