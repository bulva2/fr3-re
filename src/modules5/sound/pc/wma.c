/* \modules5\sound\pc\wma.c: plays a WMA file (the music) with a DirectShow filter graph, built in a thread of its own. */

#include <stddef.h>
#include <files.h>
#include <debug.h>
#include <winmain.h>
#include <safestr.h>
#include <wstring.h>
#include <dshow.h>
#include <soundsys.h>
#include <wma.h>

#define WM_WMA_EVENT 0x8001

#define RELEASE(object) \
	if (object) \
	{ \
		(object)->lpVtbl->Release(object); \
		object = 0; \
	}

DWORD WINAPI play_wma_file_thread(LPVOID param);
void start_wma_file_thread(char *filename);
int build_wma_graph(char *filename);
LRESULT wma_event_message_handler(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam);
void remove_all_filters_from_graph(IGraphBuilder *graph, int disconnect);
IBaseFilter *create_wma_source_filter(void);
void add_filter_to_graph(IGraphBuilder *graph, IBaseFilter *filter);
IFileSourceFilter *get_file_source_filter(IBaseFilter *filter);
void render_graph(IGraphBuilder *graph, IPin *pin);
void load_wma_file(char *filename);
IPin *find_filter_output_pin(IBaseFilter *filter);
void restart_wma_graph(void);
void run_wma_graph(void);
void put_wma_volume(int volume);

IGraphBuilder *wma_graph = 0;
IMediaControl *wma_media_control = 0;
IMediaEventEx *wma_media_event = 0;
IGraphConfig *wma_graph_config = 0;
IBasicAudio *wma_basic_audio = 0;
IMediaSeeking *wma_media_seeking = 0;
IBaseFilter *wma_source_filter = 0;
IFileSourceFilter *wma_file_source_filter = 0;
IPin *wma_input_pin = 0;
IPin *wma_output_pin = 0;
int wma_volume = 0;
int wma_event_pending = 0;

wchar_t wma_wide_filename[256];
char wma_filename[256];
void (*wma_finished_callback_function)(void);

// FUNCTION: 0x476d00
void initialise_wma_system(void)
{
	wma_finished_callback_function = 0;
	if (CoCreateInstance(&CLSID_FilterGraph, 0, CLSCTX_INPROC_SERVER, &IID_IGraphBuilder, (void **)&wma_graph) < 0)
	{
		wma_graph = 0;
		return;
	}
	if (wma_graph->lpVtbl->QueryInterface(wma_graph, &IID_IGraphConfig, (void **)&wma_graph_config) < 0
		|| wma_graph->lpVtbl->QueryInterface(wma_graph, &IID_IBasicAudio, (void **)&wma_basic_audio) < 0
		|| wma_graph->lpVtbl->QueryInterface(wma_graph, &IID_IMediaControl, (void **)&wma_media_control) < 0
		|| wma_graph->lpVtbl->QueryInterface(wma_graph, &IID_IMediaEventEx, (void **)&wma_media_event) < 0
		|| wma_graph->lpVtbl->QueryInterface(wma_graph, &IID_IMediaSeeking, (void **)&wma_media_seeking) < 0)
	{
		deinitialise_wma_system();
		return;
	}
	wma_media_event->lpVtbl->SetNotifyWindow(wma_media_event, main_window, WM_WMA_EVENT, 0);
	add_message_handler(WM_WMA_EVENT, wma_event_message_handler);
}

// FUNCTION: 0x476df0
void deinitialise_wma_system(void)
{
	wma_finished_callback_function = 0;
	if (wma_media_control)
		wma_media_control->lpVtbl->Stop(wma_media_control);
	if (wma_graph)
		remove_all_filters_from_graph(wma_graph, 1);
	RELEASE(wma_media_control);
	RELEASE(wma_graph_config);
	RELEASE(wma_basic_audio);
	RELEASE(wma_media_event);
	RELEASE(wma_media_seeking);
	RELEASE(wma_file_source_filter);
	RELEASE(wma_source_filter);
	RELEASE(wma_graph);
}

// FUNCTION: 0x476f00
void play_wma_file(char *filename)
{
	if (!wma_graph)
		return;
	if (!file_exists(filename))
	{
#line 329 "\modules5\sound\pc\wma.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Could not find %s", filename);
	}
	stop_wma_file();
	start_wma_file_thread(filename);
}

// FUNCTION: 0x476f50
void stop_wma_file(void)
{
	if (!wma_media_control)
		return;
	wma_media_control->lpVtbl->Stop(wma_media_control);
}

// FUNCTION: 0x476f70
void pause_wma_file(void)
{
	if (!wma_media_control)
		return;
	wma_media_control->lpVtbl->Pause(wma_media_control);
}

// FUNCTION: 0x476f90
void resume_wma_file(void)
{
	if (!wma_media_control)
		return;
	run_wma_graph();
}

// FUNCTION: 0x476fa0
int get_wma_file_playing(void)
{
	long state;

	if (!wma_media_control)
		return 0;
	if (wma_media_control->lpVtbl->GetState(wma_media_control, 0, &state) < 0)
		return 0;
	if (state != State_Running)
		return 0;
	return 1;
}

// FUNCTION: 0x476fe0
void set_wma_volume(float volume)
{
	if (!wma_basic_audio)
		return;
	wma_volume = sound_volume_table[(int)(volume * 255.0f)];
	wma_basic_audio->lpVtbl->put_Volume(wma_basic_audio, wma_volume);
}

// FUNCTION: 0x477040
void start_wma_file_thread(char *filename)
{
	safe_strcpy(wma_filename, sizeof(wma_filename), filename);
	CreateThread(0, 0, play_wma_file_thread, 0, 0, 0);
}

// FUNCTION: 0x477070
DWORD WINAPI play_wma_file_thread(LPVOID param)
{
	remove_all_filters_from_graph(wma_graph, 1);
	build_wma_graph(wma_filename);
	restart_wma_graph();
	run_wma_graph();
	put_wma_volume(wma_volume);
	return 0;
}

// FUNCTION: 0x4770b0
int build_wma_graph(char *filename)
{
	wma_source_filter = create_wma_source_filter();
	add_filter_to_graph(wma_graph, wma_source_filter);
	wma_file_source_filter = get_file_source_filter(wma_source_filter);
	load_wma_file(filename);
	wma_output_pin = find_filter_output_pin(wma_source_filter);
	render_graph(wma_graph, wma_output_pin);
	return wma_graph != 0;
}

// FUNCTION: 0x477120
LRESULT wma_event_message_handler(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam)
{
	wma_event_pending = 1;
	return 0;
}

// FUNCTION: 0x477130
void update_wma_system(void)
{
	long code;
	long param1;
	long param2;

	if (!wma_event_pending || !wma_finished_callback_function)
		return;
	wma_event_pending = 0;

	while (wma_media_event->lpVtbl->GetEvent(wma_media_event, &code, &param1, &param2, 0) >= 0)
	{
		wma_media_event->lpVtbl->FreeEventParams(wma_media_event, code, param1, param2);
		if (code == EC_COMPLETE)
		{
			stop_wma_file();
			wma_finished_callback_function();
		}
	}
}

// FUNCTION: 0x4771b0
void register_wma_finished_callback_function(void (*function)(void))
{
	wma_finished_callback_function = function;
}

// FUNCTION: 0x4771c0
void remove_all_filters_from_graph(IGraphBuilder *graph, int disconnect)
{
	IEnumFilters *filters;
	IBaseFilter *filter;
	HRESULT result;

	result = graph->lpVtbl->EnumFilters(graph, &filters);
	if (result >= 0)
	{
		while ((result = filters->lpVtbl->Next(filters, 1, &filter, 0)) == S_OK)
		{
			filter->lpVtbl->Release(filter);
			graph->lpVtbl->RemoveFilter(graph, filter);
			filters->lpVtbl->Release(filters);
			result = graph->lpVtbl->EnumFilters(graph, &filters);
			if (result < 0)
			{
#line 692 "\modules5\sound\pc\wma.c"
				set_error_location(__FILE__, __LINE__, 0);
				error_printf("MUSIC: Failed to EnumFilters from within the Next loop (0x%lx)", result);
			}
		}
	}
	if (result < 0)
	{
#line 699 "\modules5\sound\pc\wma.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("music: Failed to enumerate filters (0x%lx)", result);
	}
	filters->lpVtbl->Release(filters);
}

// FUNCTION: 0x477290
IBaseFilter *create_wma_source_filter(void)
{
	IBaseFilter *filter;

	if (CoCreateInstance(&CLSID_WMAsfReader, 0, CLSCTX_INPROC_SERVER, &IID_IBaseFilter, (void **)&filter) < 0)
	{
#line 720 "\modules5\sound\pc\wma.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Failed to create the wma_source_filter");
	}
	return filter;
}

// FUNCTION: 0x4772f0
void add_filter_to_graph(IGraphBuilder *graph, IBaseFilter *filter)
{
	if (graph->lpVtbl->AddFilter(graph, filter, L"WMA Source Filter") < 0)
	{
#line 738 "\modules5\sound\pc\wma.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Failed to add source_filter to graph");
	}
}

// FUNCTION: 0x477330
void remove_filter_from_graph(IGraphBuilder *graph, IBaseFilter *filter, int disconnect)
{
	if (disconnect)
	{
		if (graph->lpVtbl->RemoveFilter(graph, filter) < 0)
		{
#line 756 "\modules5\sound\pc\wma.c"
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("Failed to remove filter from graph");
		}
	}
	else
	{
		if (wma_graph_config->lpVtbl->RemoveFilterEx(wma_graph_config, filter, REMFILTERF_LEAVECONNECTED) < 0)
		{
#line 764 "\modules5\sound\pc\wma.c"
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("Failed to remove filter from graph");
		}
	}
}

// FUNCTION: 0x4773a0
IFileSourceFilter *get_file_source_filter(IBaseFilter *filter)
{
	IFileSourceFilter *file_source_filter;

	if (filter->lpVtbl->QueryInterface(filter, &IID_IFileSourceFilter, (void **)&file_source_filter) < 0)
	{
#line 784 "\modules5\sound\pc\wma.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Failed to get file source filter");
	}
	return file_source_filter;
}

// FUNCTION: 0x4773f0
void render_graph(IGraphBuilder *graph, IPin *pin)
{
	HRESULT result;

	result = graph->lpVtbl->Render(graph, pin);
	if (result < 0)
	{
		if (result == VFW_E_NO_AUDIO_HARDWARE)
			deinitialise_wma_system();
		else
		{
#line 809 "\modules5\sound\pc\wma.c"
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("Failed to render the music graph (0x%lx)", result);
		}
	}
}

// FUNCTION: 0x477440
void load_wma_file(char *filename)
{
	char_to_wchar(wma_wide_filename, (unsigned char *)filename);
	if (wma_file_source_filter->lpVtbl->Load(wma_file_source_filter, wma_wide_filename, 0) < 0)
	{
#line 827 "\modules5\sound\pc\wma.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Failed to load music track (%s)", filename);
	}
}

// FUNCTION: 0x4774a0
IPin *find_filter_output_pin(IBaseFilter *filter)
{
	IEnumPins *pins = 0;
	IPin *found_pin;
	wchar_t *id;
	IPin *pin;
	char name[256];
	PIN_INFO info;
	HRESULT result;

	filter->lpVtbl->EnumPins(filter, &pins);
	pins->lpVtbl->Reset(pins);

	while (pins->lpVtbl->Next(pins, 1, &pin, 0) == S_OK)
	{
		pin->lpVtbl->QueryId(pin, &id);
		wchar_to_char(name, id);
		pin->lpVtbl->QueryPinInfo(pin, &info);
		if (info.dir == PINDIR_OUTPUT)
		{
			result = filter->lpVtbl->FindPin(filter, id, &found_pin);
			found_pin->lpVtbl->Release(found_pin);
			CoTaskMemFree(id);
			info.pFilter->lpVtbl->Release(info.pFilter);
			pin->lpVtbl->Release(pin);
			pins->lpVtbl->Release(pins);
			if (result < 0)
			{
#line 882 "\modules5\sound\pc\wma.c"
				set_error_location(__FILE__, __LINE__, 0);
				error_printf("Failed to find output pin");
			}
			return found_pin;
		}
		CoTaskMemFree(id);
		info.pFilter->lpVtbl->Release(info.pFilter);
		pin->lpVtbl->Release(pin);
	}

	pins->lpVtbl->Release(pins);
#line 896 "\modules5\sound\pc\wma.c"
	set_error_location(__FILE__, __LINE__, 0);
	error_printf("Failed to find output pin");
	return 0;
}

// FUNCTION: 0x477610
HRESULT find_filter_input_pin(IBaseFilter *filter)
{
	IEnumPins *pins = 0;
	wchar_t *id;
	IPin *pin;
	char name[256];
	PIN_INFO info;
	HRESULT result;

	filter->lpVtbl->EnumPins(filter, &pins);
	pins->lpVtbl->Reset(pins);

	while (pins->lpVtbl->Next(pins, 1, &pin, 0) == S_OK)
	{
		pin->lpVtbl->QueryId(pin, &id);
		wchar_to_char(name, id);
		pin->lpVtbl->QueryPinInfo(pin, &info);
		if (info.dir == PINDIR_INPUT)
		{
			result = filter->lpVtbl->FindPin(filter, id, &wma_input_pin);
			wma_input_pin->lpVtbl->Release(wma_input_pin);
			CoTaskMemFree(id);
			info.pFilter->lpVtbl->Release(info.pFilter);
			pin->lpVtbl->Release(pin);
			pins->lpVtbl->Release(pins);
			return result;
		}
		CoTaskMemFree(id);
		info.pFilter->lpVtbl->Release(info.pFilter);
		pin->lpVtbl->Release(pin);
	}

	pins->lpVtbl->Release(pins);
	return 1;
}

// FUNCTION: 0x477730
void restart_wma_graph(void)
{
	__int64 position = 0;

	if (wma_media_seeking->lpVtbl->SetPositions(wma_media_seeking, &position, AM_SEEKING_AbsolutePositioning, 0,
		AM_SEEKING_NoPositioning) < 0)
	{
#line 978 "\modules5\sound\pc\wma.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Failed to restart graph");
	}
}

// FUNCTION: 0x477790
void run_wma_graph(void)
{
	HRESULT result;

	result = wma_media_control->lpVtbl->Run(wma_media_control);
	if (result < 0)
	{
#line 994 "\modules5\sound\pc\wma.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Unable to run: %ld", result);
	}
}

// FUNCTION: 0x4777d0
void put_wma_volume(int volume)
{
	HRESULT result;

	result = wma_basic_audio->lpVtbl->put_Volume(wma_basic_audio, volume);
	if (result < 0)
	{
#line 1010 "\modules5\sound\pc\wma.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Unable to put_Volume: %d", result);
	}
}

// FUNCTION: 0x477810
IPin *get_connected_pin(IPin *pin)
{
	IPin *connected_pin;

	if (pin->lpVtbl->ConnectedTo(pin, &connected_pin) < 0)
	{
#line 1029 "\modules5\sound\pc\wma.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Failed to get connect to pin");
	}
	return connected_pin;
}

// FUNCTION: 0x477860
void connect_pins(IGraphBuilder *graph, IPin *output, IPin *input)
{
	if (graph->lpVtbl->ConnectDirect(graph, output, input, 0) < 0)
	{
#line 1051 "\modules5\sound\pc\wma.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Failed to connect pins");
	}
}

// FUNCTION: 0x4778a0
void disconnect_pin(IPin *pin)
{
	if (pin->lpVtbl->Disconnect(pin) < 0)
	{
#line 1069 "\modules5\sound\pc\wma.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Failed to disconnect pins");
	}
}
