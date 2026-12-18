#include <windows.h>
#include <debug.h>

HMODULE d3dx_library = 0;
FARPROC d3dx_load_surface_from_memory = 0;
FARPROC d3dx_load_surface_from_surface = 0;

// FUNCTION: 0x428e10
void initialise_d3dx_library(void)
{
	d3dx_library = LoadLibraryA("d3dx9d.dll");
	if (d3dx_library)
	{
		d3dx_load_surface_from_memory = GetProcAddress(d3dx_library, "D3DXLoadSurfaceFromMemory");
		d3dx_load_surface_from_surface = GetProcAddress(d3dx_library, "D3DXLoadSurfaceFromSurface");
	}
	if (!d3dx_library || !d3dx_load_surface_from_surface)
	{
#line 39 "\modules5\graphics\pc\d3dxface.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Unable to initialise d3dx library");
	}
}

// FUNCTION: 0x428e90
void shutdown_d3dx_library(void)
{
	d3dx_load_surface_from_surface = 0;
	if (d3dx_library)
	{
		FreeLibrary(d3dx_library);
		d3dx_library = 0;
	}
}
