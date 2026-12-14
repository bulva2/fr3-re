/* GetDXVersion: the DirectX 9 SDK sample (getdxver.cpp, 2004 revision) converted to C. It asks DxDiag through COM
   for the DirectX version and falls back to the file versions of the DirectX system DLLs. The sample's
   _sntprintf is the engine's safe_sprintf. Original range 0x40caa0-0x40dc56; names are the sample's. */

#include <ctype.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>

typedef long HRESULT;
typedef unsigned long ULONG;
typedef wchar_t WCHAR;
typedef WCHAR *BSTR;

#define S_OK 0
#define E_FAIL ((HRESULT)0x80004005L)
#define E_INVALIDARG ((HRESULT)0x80070057L)
#define E_OUTOFMEMORY ((HRESULT)0x8007000EL)
#define SUCCEEDED(hr) ((HRESULT)(hr) >= 0)
#define FAILED(hr) ((HRESULT)(hr) < 0)
#define CP_ACP 0
#define CLSCTX_INPROC_SERVER 1
#define VT_BSTR 8
#define VT_UI4 19
#define DXDIAG_DX9_SDK_VERSION 111

typedef struct
{
	DWORD LowPart;
	DWORD HighPart;
} ULARGE_INTEGER;

typedef struct
{
	DWORD Data1;
	WORD Data2;
	WORD Data3;
	BYTE Data4[8];
} GUID;

typedef struct
{
	WORD vt;
	WORD wReserved1;
	WORD wReserved2;
	WORD wReserved3;
	union
	{
		ULONG ulVal;
		BSTR bstrVal;
		double dblVal;
	} u;
} VARIANT;

typedef struct
{
	DWORD dwFileVersionInfoSignature;
	DWORD dwStrucVersion;
	DWORD dwFileVersionMS;
	DWORD dwFileVersionLS;
} VS_FIXEDFILEINFO;

typedef struct
{
	DWORD dwSize;
	DWORD dwDxDiagHeaderVersion;
	BOOL bAllowWHQLChecks;
	void *pReserved;
} DXDIAG_INIT_PARAMS;

typedef struct IDxDiagContainer IDxDiagContainer;
typedef struct IDxDiagProvider IDxDiagProvider;

typedef struct
{
	HRESULT (WINAPI *QueryInterface)(IDxDiagContainer *This, const GUID *riid, void **ppvObj);
	ULONG (WINAPI *AddRef)(IDxDiagContainer *This);
	ULONG (WINAPI *Release)(IDxDiagContainer *This);
	HRESULT (WINAPI *GetNumberOfChildContainers)(IDxDiagContainer *This, DWORD *pdwCount);
	HRESULT (WINAPI *EnumChildContainerNames)(IDxDiagContainer *This, DWORD dwIndex, WCHAR *pwszContainer,
		DWORD cchContainer);
	HRESULT (WINAPI *GetChildContainer)(IDxDiagContainer *This, const WCHAR *pwszContainer,
		IDxDiagContainer **ppInstance);
	HRESULT (WINAPI *GetNumberOfProps)(IDxDiagContainer *This, DWORD *pdwCount);
	HRESULT (WINAPI *EnumPropNames)(IDxDiagContainer *This, DWORD dwIndex, WCHAR *pwszPropName, DWORD cchPropName);
	HRESULT (WINAPI *GetProp)(IDxDiagContainer *This, const WCHAR *pwszPropName, VARIANT *pvarProp);
} IDxDiagContainerVtbl;

struct IDxDiagContainer
{
	IDxDiagContainerVtbl *lpVtbl;
};

typedef struct
{
	HRESULT (WINAPI *QueryInterface)(IDxDiagProvider *This, const GUID *riid, void **ppvObj);
	ULONG (WINAPI *AddRef)(IDxDiagProvider *This);
	ULONG (WINAPI *Release)(IDxDiagProvider *This);
	HRESULT (WINAPI *Initialize)(IDxDiagProvider *This, DXDIAG_INIT_PARAMS *pParams);
	HRESULT (WINAPI *GetRootContainer)(IDxDiagProvider *This, IDxDiagContainer **ppInstance);
} IDxDiagProviderVtbl;

struct IDxDiagProvider
{
	IDxDiagProviderVtbl *lpVtbl;
};

extern const GUID CLSID_DxDiagProvider;
extern const GUID IID_IDxDiagProvider;

HRESULT WINAPI CoInitialize(void *pvReserved);
void WINAPI CoUninitialize(void);
HRESULT WINAPI CoCreateInstance(const GUID *rclsid, void *pUnkOuter, DWORD dwClsContext, const GUID *riid, void **ppv);
void WINAPI VariantInit(VARIANT *pvarg);
HRESULT WINAPI VariantClear(VARIANT *pvarg);
int WINAPI WideCharToMultiByte(UINT CodePage, DWORD dwFlags, const WCHAR *lpWideCharStr, int cchWideChar,
	LPSTR lpMultiByteStr, int cbMultiByte, LPCSTR lpDefaultChar, BOOL *lpUsedDefaultChar);
UINT WINAPI GetSystemDirectoryA(LPSTR lpBuffer, UINT uSize);
DWORD WINAPI GetFileVersionInfoSizeA(LPSTR lptstrFilename, LPDWORD lpdwHandle);
BOOL WINAPI GetFileVersionInfoA(LPSTR lptstrFilename, DWORD dwHandle, DWORD dwLen, LPVOID lpData);
BOOL WINAPI VerQueryValueA(const LPVOID pBlock, LPSTR lpSubBlock, LPVOID *lplpBuffer, UINT *puLen);

extern int safe_sprintf(char *dst, int size, const char *fmt, ...);

HRESULT GetDirectXVersionViaDxDiag(DWORD *pdwDirectXVersionMajor, DWORD *pdwDirectXVersionMinor,
	char *pcDirectXVersionLetter);
HRESULT GetDirectXVerionViaFileVersions(DWORD *pdwDirectXVersionMajor, DWORD *pdwDirectXVersionMinor,
	char *pcDirectXVersionLetter);
HRESULT GetFileVersion(char *szPath, ULARGE_INTEGER *pllFileVersion);
ULARGE_INTEGER MakeInt64(WORD a, WORD b, WORD c, WORD d);
int CompareLargeInts(ULARGE_INTEGER ullParam1, ULARGE_INTEGER ullParam2);

// FUNCTION: 0x40caa0
HRESULT GetDXVersion(DWORD *pdwDirectXVersion, char *strDirectXVersion, int cchDirectXVersion)
{
	BOOL bGotDirectXVersion = FALSE;
	DWORD dwDirectXVersionMajor = 0;
	DWORD dwDirectXVersionMinor = 0;
	char cDirectXVersionLetter = ' ';

	if (pdwDirectXVersion)
		*pdwDirectXVersion = 0;
	if (strDirectXVersion && cchDirectXVersion > 0)
		strDirectXVersion[0] = 0;

	if (SUCCEEDED(GetDirectXVersionViaDxDiag(&dwDirectXVersionMajor, &dwDirectXVersionMinor, &cDirectXVersionLetter)))
		bGotDirectXVersion = TRUE;

	if (!bGotDirectXVersion)
	{
		if (SUCCEEDED(GetDirectXVerionViaFileVersions(&dwDirectXVersionMajor, &dwDirectXVersionMinor,
			&cDirectXVersionLetter)))
			bGotDirectXVersion = TRUE;
	}

	if (!bGotDirectXVersion)
		return E_FAIL;

	cDirectXVersionLetter = (char)tolower(cDirectXVersionLetter);

	if (pdwDirectXVersion)
	{
		DWORD dwDirectXVersion = dwDirectXVersionMajor;
		dwDirectXVersion <<= 8;
		dwDirectXVersion += dwDirectXVersionMinor;
		dwDirectXVersion <<= 8;
		if (cDirectXVersionLetter >= 'a' && cDirectXVersionLetter <= 'z')
			dwDirectXVersion += (cDirectXVersionLetter - 'a') + 1;

		*pdwDirectXVersion = dwDirectXVersion;
	}

	if (strDirectXVersion && cchDirectXVersion > 0)
	{
		if (cDirectXVersionLetter == ' ')
			safe_sprintf(strDirectXVersion, cchDirectXVersion, "%d.%d", dwDirectXVersionMajor, dwDirectXVersionMinor);
		else
			safe_sprintf(strDirectXVersion, cchDirectXVersion, "%d.%d%c", dwDirectXVersionMajor,
				dwDirectXVersionMinor, cDirectXVersionLetter);
		strDirectXVersion[cchDirectXVersion - 1] = 0;
	}

	return S_OK;
}

// FUNCTION: 0x40cbc0
HRESULT GetDirectXVersionViaDxDiag(DWORD *pdwDirectXVersionMajor, DWORD *pdwDirectXVersionMinor,
	char *pcDirectXVersionLetter)
{
	HRESULT hr;
	BOOL bCleanupCOM = FALSE;
	BOOL bSuccessGettingMajor = FALSE;
	BOOL bSuccessGettingMinor = FALSE;
	BOOL bSuccessGettingLetter = FALSE;
	BOOL bGotDirectXVersion = FALSE;
	IDxDiagProvider *pDxDiagProvider = NULL;

	hr = CoInitialize(NULL);
	bCleanupCOM = SUCCEEDED(hr);

	hr = CoCreateInstance(&CLSID_DxDiagProvider, NULL, CLSCTX_INPROC_SERVER, &IID_IDxDiagProvider,
		(void **)&pDxDiagProvider);
	if (SUCCEEDED(hr))
	{
		DXDIAG_INIT_PARAMS dxDiagInitParam;

		memset(&dxDiagInitParam, 0, sizeof(DXDIAG_INIT_PARAMS));
		dxDiagInitParam.dwSize = sizeof(DXDIAG_INIT_PARAMS);
		dxDiagInitParam.dwDxDiagHeaderVersion = DXDIAG_DX9_SDK_VERSION;
		dxDiagInitParam.bAllowWHQLChecks = FALSE;
		dxDiagInitParam.pReserved = NULL;

		hr = pDxDiagProvider->lpVtbl->Initialize(pDxDiagProvider, &dxDiagInitParam);
		if (SUCCEEDED(hr))
		{
			IDxDiagContainer *pDxDiagRoot = NULL;
			IDxDiagContainer *pDxDiagSystemInfo = NULL;

			hr = pDxDiagProvider->lpVtbl->GetRootContainer(pDxDiagProvider, &pDxDiagRoot);
			if (SUCCEEDED(hr))
			{
				hr = pDxDiagRoot->lpVtbl->GetChildContainer(pDxDiagRoot, L"DxDiag_SystemInfo", &pDxDiagSystemInfo);
				if (SUCCEEDED(hr))
				{
					VARIANT var;

					VariantInit(&var);

					hr = pDxDiagSystemInfo->lpVtbl->GetProp(pDxDiagSystemInfo, L"dwDirectXVersionMajor", &var);
					if (SUCCEEDED(hr) && var.vt == VT_UI4)
					{
						if (pdwDirectXVersionMajor)
							*pdwDirectXVersionMajor = var.u.ulVal;
						bSuccessGettingMajor = TRUE;
					}
					VariantClear(&var);

					hr = pDxDiagSystemInfo->lpVtbl->GetProp(pDxDiagSystemInfo, L"dwDirectXVersionMinor", &var);
					if (SUCCEEDED(hr) && var.vt == VT_UI4)
					{
						if (pdwDirectXVersionMinor)
							*pdwDirectXVersionMinor = var.u.ulVal;
						bSuccessGettingMinor = TRUE;
					}
					VariantClear(&var);

					hr = pDxDiagSystemInfo->lpVtbl->GetProp(pDxDiagSystemInfo, L"szDirectXVersionLetter", &var);
					if (SUCCEEDED(hr) && var.vt == VT_BSTR && var.u.bstrVal != NULL)
					{
						char strDestination[10];

						WideCharToMultiByte(CP_ACP, 0, var.u.bstrVal, -1, strDestination, 10 * sizeof(char), NULL,
							NULL);
						if (pcDirectXVersionLetter)
							*pcDirectXVersionLetter = strDestination[0];
						bSuccessGettingLetter = TRUE;
					}
					VariantClear(&var);

					if (bSuccessGettingMajor && bSuccessGettingMinor && bSuccessGettingLetter)
						bGotDirectXVersion = TRUE;

					pDxDiagSystemInfo->lpVtbl->Release(pDxDiagSystemInfo);
				}

				pDxDiagRoot->lpVtbl->Release(pDxDiagRoot);
			}
		}

		pDxDiagProvider->lpVtbl->Release(pDxDiagProvider);
	}

	if (bCleanupCOM)
		CoUninitialize();

	if (bGotDirectXVersion)
		return S_OK;
	else
		return E_FAIL;
}

// FUNCTION: 0x40cdd0
HRESULT GetDirectXVerionViaFileVersions(DWORD *pdwDirectXVersionMajor, DWORD *pdwDirectXVersionMinor,
	char *pcDirectXVersionLetter)
{
	ULARGE_INTEGER llFileVersion;
	char szPath[512];
	char szFile[512];
	BOOL bFound = FALSE;

	if (GetSystemDirectoryA(szPath, MAX_PATH) != 0)
	{
		szPath[MAX_PATH - 1] = 0;
		strcpy(szFile, szPath);
		strcat(szFile, "\\ddraw.dll");
		if (SUCCEEDED(GetFileVersion(szFile, &llFileVersion)))
		{
			if (CompareLargeInts(llFileVersion, MakeInt64(4, 2, 0, 95)) >= 0)
			{
				if (pdwDirectXVersionMajor)
					*pdwDirectXVersionMajor = 1;
				if (pdwDirectXVersionMinor)
					*pdwDirectXVersionMinor = 0;
				if (pcDirectXVersionLetter)
					*pcDirectXVersionLetter = ' ';
				bFound = TRUE;
			}

			if (CompareLargeInts(llFileVersion, MakeInt64(4, 3, 0, 1096)) >= 0)
			{
				if (pdwDirectXVersionMajor)
					*pdwDirectXVersionMajor = 2;
				if (pdwDirectXVersionMinor)
					*pdwDirectXVersionMinor = 0;
				if (pcDirectXVersionLetter)
					*pcDirectXVersionLetter = ' ';
				bFound = TRUE;
			}

			if (CompareLargeInts(llFileVersion, MakeInt64(4, 4, 0, 68)) >= 0)
			{
				if (pdwDirectXVersionMajor)
					*pdwDirectXVersionMajor = 3;
				if (pdwDirectXVersionMinor)
					*pdwDirectXVersionMinor = 0;
				if (pcDirectXVersionLetter)
					*pcDirectXVersionLetter = ' ';
				bFound = TRUE;
			}
		}

		strcpy(szFile, szPath);
		strcat(szFile, "\\d3drg8x.dll");
		if (SUCCEEDED(GetFileVersion(szFile, &llFileVersion)))
		{
			if (CompareLargeInts(llFileVersion, MakeInt64(4, 4, 0, 70)) >= 0)
			{
				if (pdwDirectXVersionMajor)
					*pdwDirectXVersionMajor = 3;
				if (pdwDirectXVersionMinor)
					*pdwDirectXVersionMinor = 0;
				if (pcDirectXVersionLetter)
					*pcDirectXVersionLetter = 'a';
				bFound = TRUE;
			}
		}

		strcpy(szFile, szPath);
		strcat(szFile, "\\ddraw.dll");
		if (SUCCEEDED(GetFileVersion(szFile, &llFileVersion)))
		{
			if (CompareLargeInts(llFileVersion, MakeInt64(4, 5, 0, 155)) >= 0)
			{
				if (pdwDirectXVersionMajor)
					*pdwDirectXVersionMajor = 5;
				if (pdwDirectXVersionMinor)
					*pdwDirectXVersionMinor = 0;
				if (pcDirectXVersionLetter)
					*pcDirectXVersionLetter = ' ';
				bFound = TRUE;
			}

			if (CompareLargeInts(llFileVersion, MakeInt64(4, 6, 0, 318)) >= 0)
			{
				if (pdwDirectXVersionMajor)
					*pdwDirectXVersionMajor = 6;
				if (pdwDirectXVersionMinor)
					*pdwDirectXVersionMinor = 0;
				if (pcDirectXVersionLetter)
					*pcDirectXVersionLetter = ' ';
				bFound = TRUE;
			}

			if (CompareLargeInts(llFileVersion, MakeInt64(4, 6, 0, 436)) >= 0)
			{
				if (pdwDirectXVersionMajor)
					*pdwDirectXVersionMajor = 6;
				if (pdwDirectXVersionMinor)
					*pdwDirectXVersionMinor = 1;
				if (pcDirectXVersionLetter)
					*pcDirectXVersionLetter = ' ';
				bFound = TRUE;
			}
		}

		strcpy(szFile, szPath);
		strcat(szFile, "\\dplayx.dll");
		if (SUCCEEDED(GetFileVersion(szFile, &llFileVersion)))
		{
			if (CompareLargeInts(llFileVersion, MakeInt64(4, 6, 3, 518)) >= 0)
			{
				if (pdwDirectXVersionMajor)
					*pdwDirectXVersionMajor = 6;
				if (pdwDirectXVersionMinor)
					*pdwDirectXVersionMinor = 1;
				if (pcDirectXVersionLetter)
					*pcDirectXVersionLetter = 'a';
				bFound = TRUE;
			}
		}

		strcpy(szFile, szPath);
		strcat(szFile, "\\ddraw.dll");
		if (SUCCEEDED(GetFileVersion(szFile, &llFileVersion)))
		{
			if (CompareLargeInts(llFileVersion, MakeInt64(4, 7, 0, 700)) >= 0)
			{
				if (pdwDirectXVersionMajor)
					*pdwDirectXVersionMajor = 7;
				if (pdwDirectXVersionMinor)
					*pdwDirectXVersionMinor = 0;
				if (pcDirectXVersionLetter)
					*pcDirectXVersionLetter = ' ';
				bFound = TRUE;
			}
		}

		strcpy(szFile, szPath);
		strcat(szFile, "\\dinput.dll");
		if (SUCCEEDED(GetFileVersion(szFile, &llFileVersion)))
		{
			if (CompareLargeInts(llFileVersion, MakeInt64(4, 7, 0, 716)) >= 0)
			{
				if (pdwDirectXVersionMajor)
					*pdwDirectXVersionMajor = 7;
				if (pdwDirectXVersionMinor)
					*pdwDirectXVersionMinor = 0;
				if (pcDirectXVersionLetter)
					*pcDirectXVersionLetter = 'a';
				bFound = TRUE;
			}
		}

		strcpy(szFile, szPath);
		strcat(szFile, "\\ddraw.dll");
		if (SUCCEEDED(GetFileVersion(szFile, &llFileVersion)))
		{
			if ((HIWORD(llFileVersion.HighPart) == 4 && CompareLargeInts(llFileVersion, MakeInt64(4, 8, 0, 400)) >= 0) ||
				(HIWORD(llFileVersion.HighPart) == 5 && CompareLargeInts(llFileVersion, MakeInt64(5, 1, 2258, 400)) >= 0))
			{
				if (pdwDirectXVersionMajor)
					*pdwDirectXVersionMajor = 8;
				if (pdwDirectXVersionMinor)
					*pdwDirectXVersionMinor = 0;
				if (pcDirectXVersionLetter)
					*pcDirectXVersionLetter = ' ';
				bFound = TRUE;
			}
		}

		strcpy(szFile, szPath);
		strcat(szFile, "\\d3d8.dll");
		if (SUCCEEDED(GetFileVersion(szFile, &llFileVersion)))
		{
			if ((HIWORD(llFileVersion.HighPart) == 4 && CompareLargeInts(llFileVersion, MakeInt64(4, 8, 1, 881)) >= 0) ||
				(HIWORD(llFileVersion.HighPart) == 5 && CompareLargeInts(llFileVersion, MakeInt64(5, 1, 2600, 881)) >= 0))
			{
				if (pdwDirectXVersionMajor)
					*pdwDirectXVersionMajor = 8;
				if (pdwDirectXVersionMinor)
					*pdwDirectXVersionMinor = 1;
				if (pcDirectXVersionLetter)
					*pcDirectXVersionLetter = ' ';
				bFound = TRUE;
			}

			if ((HIWORD(llFileVersion.HighPart) == 4 && CompareLargeInts(llFileVersion, MakeInt64(4, 8, 1, 901)) >= 0) ||
				(HIWORD(llFileVersion.HighPart) == 5 && CompareLargeInts(llFileVersion, MakeInt64(5, 1, 2600, 901)) >= 0))
			{
				if (pdwDirectXVersionMajor)
					*pdwDirectXVersionMajor = 8;
				if (pdwDirectXVersionMinor)
					*pdwDirectXVersionMinor = 1;
				if (pcDirectXVersionLetter)
					*pcDirectXVersionLetter = 'a';
				bFound = TRUE;
			}
		}

		strcpy(szFile, szPath);
		strcat(szFile, "\\mpg2splt.ax");
		if (SUCCEEDED(GetFileVersion(szFile, &llFileVersion)))
		{
			if (CompareLargeInts(llFileVersion, MakeInt64(6, 3, 1, 885)) >= 0)
			{
				if (pdwDirectXVersionMajor)
					*pdwDirectXVersionMajor = 8;
				if (pdwDirectXVersionMinor)
					*pdwDirectXVersionMinor = 1;
				if (pcDirectXVersionLetter)
					*pcDirectXVersionLetter = 'b';
				bFound = TRUE;
			}
		}

		strcpy(szFile, szPath);
		strcat(szFile, "\\dpnet.dll");
		if (SUCCEEDED(GetFileVersion(szFile, &llFileVersion)))
		{
			if ((HIWORD(llFileVersion.HighPart) == 4 && CompareLargeInts(llFileVersion, MakeInt64(4, 9, 0, 134)) >= 0) ||
				(HIWORD(llFileVersion.HighPart) == 5 && CompareLargeInts(llFileVersion, MakeInt64(5, 2, 3677, 134)) >= 0))
			{
				if (pdwDirectXVersionMajor)
					*pdwDirectXVersionMajor = 8;
				if (pdwDirectXVersionMinor)
					*pdwDirectXVersionMinor = 2;
				if (pcDirectXVersionLetter)
					*pcDirectXVersionLetter = ' ';
				bFound = TRUE;
			}
		}

		strcpy(szFile, szPath);
		strcat(szFile, "\\d3d9.dll");
		if (SUCCEEDED(GetFileVersion(szFile, &llFileVersion)))
		{
			if (pdwDirectXVersionMajor)
				*pdwDirectXVersionMajor = 9;
			if (pdwDirectXVersionMinor)
				*pdwDirectXVersionMinor = 0;
			if (pcDirectXVersionLetter)
				*pcDirectXVersionLetter = ' ';
			bFound = TRUE;
		}
	}

	if (!bFound)
	{
		if (pdwDirectXVersionMajor)
			*pdwDirectXVersionMajor = 0;
		if (pdwDirectXVersionMinor)
			*pdwDirectXVersionMinor = 0;
		if (pcDirectXVersionLetter)
			*pcDirectXVersionLetter = ' ';
	}

	return S_OK;
}

// FUNCTION: 0x40db10
HRESULT GetFileVersion(char *szPath, ULARGE_INTEGER *pllFileVersion)
{
	DWORD dwHandle;
	UINT cb;
	BYTE *pFileVersionBuffer;

	if (szPath == NULL || pllFileVersion == NULL)
		return E_INVALIDARG;

	cb = GetFileVersionInfoSizeA(szPath, &dwHandle);
	if (cb > 0)
	{
		pFileVersionBuffer = malloc(cb);

		if (pFileVersionBuffer == NULL)
			return E_OUTOFMEMORY;

		if (GetFileVersionInfoA(szPath, 0, cb, pFileVersionBuffer))
		{
			VS_FIXEDFILEINFO *pVersion = NULL;

			if (VerQueryValueA(pFileVersionBuffer, "\\", (void **)&pVersion, &cb) && pVersion != NULL)
			{
				pllFileVersion->HighPart = pVersion->dwFileVersionMS;
				pllFileVersion->LowPart = pVersion->dwFileVersionLS;
				free(pFileVersionBuffer);
				return S_OK;
			}
		}

		free(pFileVersionBuffer);
	}

	return E_FAIL;
}

// FUNCTION: 0x40dbe0
ULARGE_INTEGER MakeInt64(WORD a, WORD b, WORD c, WORD d)
{
	ULARGE_INTEGER ull;

	ull.HighPart = MAKELONG(b, a);
	ull.LowPart = MAKELONG(d, c);
	return ull;
}

// FUNCTION: 0x40dc20
int CompareLargeInts(ULARGE_INTEGER ullParam1, ULARGE_INTEGER ullParam2)
{
	if (ullParam1.HighPart > ullParam2.HighPart)
		return 1;
	if (ullParam1.HighPart < ullParam2.HighPart)
		return -1;
	if (ullParam1.LowPart > ullParam2.LowPart)
		return 1;
	if (ullParam1.LowPart < ullParam2.LowPart)
		return -1;
	return 0;
}
