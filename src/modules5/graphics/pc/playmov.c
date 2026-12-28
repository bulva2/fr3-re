/* \modules5\graphics\pc\playmov.c: playing AVI and WMV movies through DirectShow into textures. Names are ours. */

#include <string.h>
#include <d3dwrap.h>
#include <debug.h>
#include <dshow.h>
#include <files.h>
#include <memalloc.h>
#include <rgb.h>
#include <safemem.h>
#include <safestr.h>
#include <screen.h>
#include <vertex.h>
#include <winmain.h>
#include <winsize.h>
#include <wmsdkidl.h>
#include <wstring.h>
#include <d3dinfo.h>

#define NUMBER_OF_MOVIE_SCREENS 4
#define VFW_E_WRONG_STATE 0x80040227
#define CREATE_WMV_16_BIT 0x10
#define CREATE_WMV_32_BIT 0x20
#define D3DFMT_X8R8G8B8 22
#define STREAM_TYPE_VIDEO 0x73646976
#define STREAM_TYPE_AUDIO 0x73647561
#define STREAM_TYPE_STREAM 0xe436eb83

#define RELEASE(object) \
	if (object) \
	{ \
		(object)->lpVtbl->Release(object); \
		(object) = NULL; \
	}

typedef struct
{
	GUID majortype;
	GUID subtype;
	int bFixedSizeSamples;
	int bTemporalCompression;
	unsigned long lSampleSize;
	GUID formattype;
	void *pUnk;
	unsigned long cbFormat;
	unsigned char *pbFormat;
} AM_MEDIA_TYPE;

typedef struct
{
	unsigned long biSize;
	long biWidth;
	long biHeight;
	unsigned short biPlanes;
	unsigned short biBitCount;
	unsigned long biCompression;
	unsigned long biSizeImage;
} BITMAP_INFO_HEADER;

typedef struct
{
	long rcSource[4];
	long rcTarget[4];
	unsigned long dwBitRate;
	unsigned long dwBitErrorRate;
	__int64 AvgTimePerFrame;
	BITMAP_INFO_HEADER bmiHeader;
} VIDEOINFOHEADER;

typedef struct ISampleGrabber ISampleGrabber;

typedef struct
{
	HRESULT (__stdcall *QueryInterface)(ISampleGrabber *self, const GUID *iid, void **object);
	ULONG (__stdcall *AddRef)(ISampleGrabber *self);
	ULONG (__stdcall *Release)(ISampleGrabber *self);
	HRESULT (__stdcall *SetOneShot)(ISampleGrabber *self, int one_shot);
	HRESULT (__stdcall *SetMediaType)(ISampleGrabber *self, const AM_MEDIA_TYPE *type);
	HRESULT (__stdcall *GetConnectedMediaType)(ISampleGrabber *self, AM_MEDIA_TYPE *type);
	HRESULT (__stdcall *SetBufferSamples)(ISampleGrabber *self, int buffer_them);
	HRESULT (__stdcall *GetCurrentBuffer)(ISampleGrabber *self, long *size, long *buffer);
} ISampleGrabberVtbl;

struct ISampleGrabber
{
	const ISampleGrabberVtbl *lpVtbl;
};

typedef struct IEnumMediaTypes IEnumMediaTypes;

typedef struct
{
	HRESULT (__stdcall *QueryInterface)(IEnumMediaTypes *self, const GUID *iid, void **object);
	ULONG (__stdcall *AddRef)(IEnumMediaTypes *self);
	ULONG (__stdcall *Release)(IEnumMediaTypes *self);
	HRESULT (__stdcall *Next)(IEnumMediaTypes *self, ULONG count, AM_MEDIA_TYPE **types, ULONG *fetched);
	HRESULT (__stdcall *Skip)(IEnumMediaTypes *self, ULONG count);
	HRESULT (__stdcall *Reset)(IEnumMediaTypes *self);
} IEnumMediaTypesVtbl;

struct IEnumMediaTypes
{
	const IEnumMediaTypesVtbl *lpVtbl;
};

/* dshow.h has these interfaces without their last methods */
typedef struct
{
	void *methods_0[12];
	HRESULT (__stdcall *EnumMediaTypes)(IPin *self, IEnumMediaTypes **types);
} IPinVtbl2;

typedef struct
{
	void *methods_0[14];
	HRESULT (__stdcall *AddSourceFilter)(IGraphBuilder *self, const wchar_t *filename, const wchar_t *name, IBaseFilter **filter);
} IGraphBuilderVtbl2;

typedef struct
{
	int format_index;
	unsigned short width;
	unsigned short height;
} SCREEN;

extern const GUID CLSID_AviSplitter;
extern const GUID CLSID_Colour;
extern const GUID CLSID_NullRenderer;
extern const GUID CLSID_SampleGrabber;
extern const GUID FORMAT_VideoInfo;
extern const GUID IID_IMediaEvent;
extern const GUID IID_ISampleGrabber;
extern const GUID MEDIATYPE_Video;

/* only movie_subtype_rgb32 is read; names ours */
static const int movie_unread_constant_1 = 14;
static const int movie_unread_constant_2 = 5;
static const int movie_unread_constant_3 = 5;
static const GUID movie_subtype_rgb32 = { 0xe436eb7e, 0x524f, 0x11ce, { 0x9f, 0x53, 0x00, 0x20, 0xaf, 0x0b, 0xa7, 0x70 } };
static const GUID movie_subtype_rgb565 = { 0xe436eb7b, 0x524f, 0x11ce, { 0x9f, 0x53, 0x00, 0x20, 0xaf, 0x0b, 0xa7, 0x70 } };

extern int texture_formats[];
extern int sound_volume_table[256];
extern LONG WINAPI CoInitialize(LPVOID reserved);
extern char *strlwr(char *string);
extern void flip_screen(void);
extern void add_device_functions(void (*release)(void), void (*restore)(void));
extern SCREEN *create_texture_screen(int width, int height, int format_index, int levels);
extern int destroy_screen(SCREEN *screen);
extern int lock_screen(SCREEN *screen, int level);
extern int unlock_screen(SCREEN *screen, int level);
extern int get_screen_pitch(SCREEN *screen);
extern unsigned char *get_screen_data(SCREEN *screen);
extern int begin_2d_rendering(void);
extern void end_2d_rendering(void);
extern void draw_textured_flat_polygon(VERTEX *polygon, unsigned long colour, unsigned long specular);
extern void set_d3d_flat_texture_shading(SCREEN *texture);
extern void set_d3d_sampler_state(int stage, int state, unsigned long value);
extern void set_d3d_texture_stage_state_without_flush(int stage, int state, unsigned long value);

MEMORY_POOL movie_memory_pool = NO_MEMORY_POOL;
int movie_sound_enabled = 0;
IGraphBuilder *movie_graph = NULL;
IMediaControl *movie_media_control = NULL;
IMediaEventEx *movie_media_event = NULL;
IMediaSeeking *movie_media_seeking = NULL;
IBasicAudio *movie_basic_audio = NULL;
ISampleGrabber *movie_sample_grabber = NULL;
SCREEN *movie_screens[NUMBER_OF_MOVIE_SCREENS] = { NULL, NULL, NULL, NULL };
IBaseFilter *movie_source_filter = NULL;
IBaseFilter *movie_splitter_filter = NULL;
IBaseFilter *movie_grabber_filter = NULL;
IBaseFilter *movie_unused_filter_1 = NULL;
IBaseFilter *movie_colour_filter = NULL;
IBaseFilter *movie_unused_filter_2 = NULL;
IBaseFilter *movie_unused_filter_3 = NULL;
IBaseFilter *movie_renderer_filter = NULL;
int movie_unread_value = 0;
int movie_frame_received = 0;
HMODULE movie_library = NULL;
unsigned char *movie_buffer = NULL;
int movie_initialised = 0;
int movie_screen_split = 0;
float movie_volume = 1.0f;
float movie_volume_set = 1.0f;

wchar_t movie_filename[256];
void (__stdcall *clean_up_movie_graph)(IGraphBuilder *graph);
unsigned int movie_file_pitch;
unsigned int movie_width;
unsigned int movie_y_size;
ISampleGrabber *(__stdcall *movie_create_wmv_graph)(IGraphBuilder *graph, wchar_t *filename, int a, int number_of_bits);
int movie_file_loop;
IPin *movie_out_pin;
IPin *movie_pin_input;
int movie_avi;

void release_movie(void);
void movie_device_restored(void);
void shutdown_movies(void);
void destroy_movie(void);
void create_wmv_movie_graph(void);
void create_avi_movie_graph(void);
void create_movie_screens(void);
int find_output_pin(IBaseFilter *filter, int video);
int find_input_pin(IBaseFilter *filter);
void draw_movie_rectangle(float x1, float y1, float x2, float y2, RGB_COLOUR colour, SCREEN *screen);
void set_movie_volume(float volume);

// FUNCTION: 0x425a60
char *get_directshow_error_name(unsigned long code)
{
	switch (code)
	{
		case 0x00000000:
			return "Success";
		case 0x8000ffff:
			return "Unexpected error.";
		case 0x80004004:
			return "Operation aborted";
		case 0x80004005:
			return "Failure";
		case 0x80070057:
			return "Argument is invalid";
		case 0x8007000e:
			return "Insufficient memory";
		case 0x80004003:
			return "NULL pointer argument";
		case 0x80004001:
			return "Method is not supported.";
		case 0x00000001:
			return "Pin is currently flushing; sample was rejected.";
		case 0x80040200:
			return "The specified media type is invalid. 0x80040200 512";
		case 0x80040201:
			return "The specified media subtype is invalid. 0x80040201 513";
		case 0x80040202:
			return "This object can only be created as an aggregated object. 0x80040202 514";
		case 0x80040203:
			return "The state of the enumerated object has changed and is now inconsistent with the state of the enumerator. Discard any data obtained from previous calls to the enumerator and then update the enumerator by calling the enumerator's Reset method.";
		case 0x80040204:
			return "Already Connected.";
		case 0x80040205:
			return "This operation cannot be performed because the filter is active. 0x80040205 517";
		case 0x80040206:
			return "One of the specified pins supports no media types. 0x80040206 518";
		case 0x80040207:
			return "There is no common media type between these pins. 0x80040207 519";
		case 0x80040208:
			return "Two pins of the same direction cannot be connected. 0x80040208 520";
		case 0x80040209:
			return "The operation cannot be performed because the pins are not connected. 0x80040209 521";
		case 0x8004020a:
			return "No sample buffer allocator is available. 0x8004020A 522";
		case 0x8004020b:
			return "A run-time error occurred. 0x8004020B 523";
		case 0x8004020c:
			return "No buffer space has been set. 0x8004020C 524";
		case 0x8004020d:
			return "The buffer is not big enough. 0x8004020D 525";
		case 0x8004020e:
			return "An invalid alignment was specified. 0x8004020E 526";
		case 0x8004020f:
			return "Cannot change allocated memory while the filter is active. 0x8004020F 527";
		case 0x80040210:
			return "One or more buffers are still active. 0x80040210 528";
		case 0x80040211:
			return "Cannot allocate a sample when the allocator is not active. 0x80040211 529";
		case 0x80040212:
			return "Cannot allocate memory because no size has been set. 0x80040212 530";
		case 0x80040213:
			return "Cannot lock for synchronization because no clock has been defined. 0x80040213 531";
		case 0x80040214:
			return "Quality messages could not be sent because no quality sink has been defined. 0x80040214 532";
		case 0x80040215:
			return "A required interface has not been implemented. 0x80040215 533";
		case 0x80040216:
			return "An object or name was not found. 0x80040216 534";
		case 0x80040217:
			return "No combination of intermediate filters could be found to make the connection. 0x80040217 535";
		case 0x80040218:
			return "No combination of filters could be found to render the stream. 0x80040218 536";
		case 0x80040219:
			return "Could not change formats dynamically. 0x80040219 537";
		case 0x8004021a:
			return "No color key has been set. 0x8004021A 538";
		case 0x8004021b:
			return "Current pin connection is not using the IOverlay transport. 0x8004021B 539";
		case 0x8004021c:
			return "Current pin connection is not using the IMemInputPin transport. 0x8004021C 540";
		case 0x8004021d:
			return "Setting a color key would conflict with the palette already set. 0x8004021D 541";
		case 0x8004021e:
			return "Setting a palette would conflict with the color key already set. 0x8004021E 542";
		case 0x8004021f:
			return "No matching color key is available. 0x8004021F 543";
		case 0x80040220:
			return "No palette is available. 0x80040220 544";
		case 0x80040221:
			return "Display does not use a palette. 0x80040221 545";
		case 0x80040222:
			return "Too many colors for the current display settings. 0x80040222 546";
		case 0x80040223:
			return "The state changed while waiting to process the sample. 0x80040223 547";
		case 0x80040224:
			return "The operation could not be performed because the filter is not stopped. 0x80040224 548";
		case 0x80040225:
			return "The operation could not be performed because the filter is not paused. 0x80040225 549";
		case 0x80040226:
			return "The operation could not be performed because the filter is not running. 0x80040226 550";
		case 0x80040227:
			return "The operation could not be performed because the filter is in the wrong state. 0x80040227 551";
		case 0x80040228:
			return "The sample start time is after the sample end time. 0x80040228 552";
		case 0x80040229:
			return "The supplied rectangle is invalid. 0x80040229 553";
		case 0x8004022a:
			return "This pin cannot use the supplied media type. 0x8004022A 554";
		case 0x8004022b:
			return "This sample cannot be rendered. 0x8004022B 555";
		case 0x8004022c:
			return "This sample cannot be rendered because the end of the stream has been reached. 0x8004022C 556";
		case 0x8004022d:
			return "An attempt to add a filter with a duplicate name failed. 0x8004022D 557";
		case 0x0004022d:
			return "An attempt to add a filter with a duplicate name succeeded with a modified name. 0x0004022D 557";
		case 0x8004022e:
			return "A time-out has expired. 0x8004022E 558";
		case 0x8004022f:
			return "The file format is invalid. 0x8004022F 559";
		case 0x80040230:
			return "The list has already been exhausted. 0x80040230 560";
		case 0x80040231:
			return "The filter graph is circular. 0x80040231 561";
		case 0x80040232:
			return "Updates are not allowed in this state. 0x80040232 562";
		case 0x80040233:
			return "An attempt was made to queue a command for a time in the past. 0x80040233 563";
		case 0x80040234:
			return "The queued command was already canceled. 0x80040234 564";
		case 0x80040235:
			return "Cannot render the file because it is corrupt. 0x80040235 565";
		case 0x80040236:
			return "An IOverlay advise link already exists. 0x80040236 566";
		case 0x00040237:
			return "The state transition is not complete. 0x00040237 567";
		case 0x80040238:
			return "No full-screen modes are available. 0x80040238 568";
		case 0x80040239:
			return "This advise cannot be canceled because it was not successfully set. 0x80040239 569";
		case 0x8004023a:
			return "Full-screen mode is not available. 0x8004023A 570";
		case 0x8004023b:
			return "Cannot call IVideoWindow methods while in full-screen mode. 0x8004023B 571";
		case 0x80040240:
			return "The media type of this file is not recognized. 0x80040240 576";
		case 0x80040241:
			return "The source filter for this file could not be loaded. 0x80040241 577";
		case 0x00040242:
			return "Some of the streams in this movie are in an unsupported format. 0x00040242 578";
		case 0x80040243:
			return "A file appeared to be incomplete. 0x80040243 579";
		case 0x80040244:
			return "The file's version number is invalid. 0x80040244 580";
		case 0x00040245:
			return "The file contained some property settings that were not used. 0x00040245 581";
		case 0x00040246:
			return "Some connections failed and were deferred. 0x00040246 582";
		case 0x80040247:
			return "This file is corrupt: it contains an invalid class identifier. 0x80040247 583";
		case 0x80040248:
			return "This file is corrupt: it contains an invalid media type. 0x80040248 584";
		case 0x80040249:
			return "No time stamp has been set for this sample. 0x80040249 585";
		case 0x00040250:
			return "The resource specified is no longer needed. 0x00040250 592";
		case 0x80040251:
			return "No media time was set for this sample. 0x80040251 593";
		case 0x80040252:
			return "No media time format was selected. 0x80040252 594";
		case 0x80040253:
			return "Cannot change balance because audio device is monoaural only. 0x80040253 595";
		case 0x00040254:
			return "Could not connect with the media type in the persistent graph. 0x00040254 596";
		case 0x80040255:
			return "Cannot play back the video stream: could not find a suitable decompressor. 0x80040255 597";
		case 0x80040256:
			return "Cannot play back the audio stream: no audio hardware is available, or the hardware is not supported. 0x80040256 598";
		case 0x00040257:
			return "Cannot play back the video stream: could not find a suitable renderer. 0x00040257 599";
		case 0x00040258:
			return "Cannot play back the audio stream: could not find a suitable renderer. 0x00040258 600";
		case 0x80040259:
			return "Cannot play back the video stream: format 'RPZA' is not supported. 0x80040259 601";
		case 0x0004025a:
			return "Cannot play back the video stream: format 'RPZA' is not supported. 0x0004025A 602";
		case 0x8004025b:
			return "DirectShow cannot play MPEG movies on this processor. 0x8004025B 603";
		case 0x8004025c:
			return "Cannot play back the audio stream: the audio format is not supported. 0x8004025C 604";
		case 0x8004025d:
			return "Cannot play back the video stream: the video format is not supported. 0x8004025D 605";
		case 0x8004025e:
			return "DirectShow cannot play this video stream because it falls outside the constrained standard. 0x8004025E 606";
		case 0x8004025f:
			return "Cannot perform the requested function on an object that is not in the filter graph. 0x8004025F 607";
		case 0x00040260:
			return "The value returned had to be estimated. Its accuracy can't be guaranteed. 0x00040260 608";
		case 0x80040261:
			return "Cannot access the time format on an object. 0x80040261 609";
		case 0x80040262:
			return "Could not make the connection because the stream is read-only and the filter alters the data. 0x80040262 610";
		case 0x00040263:
			return "This success code is reserved for internal purposes within DirectShow. 0x00040263 611";
		case 0x80040264:
			return "The buffer is not full enough. 0x80040264 612";
		case 0x80040265:
			return "Cannot play back the file: the format is not supported. 0x80040265 613";
		case 0x80040266:
			return "Pins cannot connect because they don't support the same transport. 0x80040266 614";
		case 0x00040267:
			return "The stream was turned off. 0x00040267 615";
		case 0x00040268:
			return "The filter is active, but cannot deliver data. See IMediaFilter::GetState. 0x00040268 616";
		case 0x80040269:
			return "The Video CD can't be read correctly by the device or the data is corrupt. 0x80040269 617";
		case 0x00040270:
			return "The sample had a start time but not a stop time. In this case, the stop time that is returned is set to the start time plus one. 0x80040270 624";
		case 0x80040271:
			return "There is not enough video memory at this display resolution and number of colors. Reducing resolution might help. 0x80040271 625";
		case 0x80040272:
			return "The video port connection negotiation process has failed. 0x80040272 626";
		case 0x80040273:
			return "Either Microsoft® DirectDraw® has not been installed or the video card capabilities are not suitable. Make sure the display is not in 16-color mode. 0x80040273 627";
		case 0x80040274:
			return "No video port hardware is available, or the hardware is not responding. 0x80040274 628";
		case 0x80040275:
			return "No capture hardware is available, or the hardware is not responding. 0x80040275 629";
		case 0x80040276:
			return "This user operation is inhibited by DVD content at this time. 0x80040276 630";
		case 0x80040277:
			return "This operation is not permitted in the current domain. 0x80040277 631";
		case 0x80040278:
			return "Requested button is not available. 0x80040278 632";
		case 0x80040279:
			return "DVD-Video playback graph has not been built yet. 0x80040279 633";
		case 0x8004027a:
			return "DVD-Video playback graph building failed. 0x8004027A 634";
		case 0x8004027b:
			return "DVD-Video playback graph could not be built due to insufficient decoders. 0x8004027B 635";
		case 0x8004028b:
			return "The DVD Navigator is not in karaoke mode. 0x8004028B 651";
		case 0x8004028e:
			return "Frame stepping is not supported. 0x8004028E 654";
		case 0x80040293:
			return "Pin is already blocked on the calling thread. 0x80040293 659";
		case 0x80040294:
			return "Pin is already blocked on another thread. 0x80040294 660";
		case 0x80040295:
			return "Use of this filter is restricted by a software key. The application must unlock the filter. 0x80040295 661";
		case 0x800403f2:
			return "A registry entry is corrupt. 0x800403F2 1010";
		default:
			return "OTHER";
	}
}

// FUNCTION: 0x426210
void initialise_movie_system(void)
{
	movie_memory_pool = create_memory_pool("Movie System");
	add_shutdown_function(shutdown_movies);
	movie_library = LoadLibraryA("getkey.dll");
	movie_create_wmv_graph = (void *)GetProcAddress(movie_library, "create_wmv_graph");
	clean_up_movie_graph = (void *)GetProcAddress(movie_library, "clean_up");
	add_device_functions(release_movie, movie_device_restored);
}

// FUNCTION: 0x426280
void release_movie(void)
{
	destroy_movie();
}

// FUNCTION: 0x426290
void movie_device_restored(void)
{
}

// FUNCTION: 0x4262a0
int open_movie(char *filename, int loop)
{
	char name[256];
	FILE *file;

	movie_frame_received = 0;
	movie_file_loop = loop;
	CoInitialize(NULL);
	file = safe_fopen(filename, "r");
	if (!file)
	{
#line 515 "\modules5\graphics\pc\playmov.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("failed to open %s", filename);
		return 0;
	}
	safe_fclose(file);
	char_to_wchar(movie_filename, (unsigned char *)filename);
	if (!movie_graph)
		CoCreateInstance(&CLSID_FilterGraph, NULL, CLSCTX_INPROC_SERVER, &IID_IGraphBuilder, (void **)&movie_graph);
	if (d3d.maximum_texture_width == 256 && d3d.maximum_texture_height == 256)
		movie_screen_split = 1;
	safe_strcpy(name, sizeof(name), filename);
	if (strcmp(strlwr(&name[strlen(name) - 3]), "avi") == 0)
	{
		movie_avi = 1;
		create_avi_movie_graph();
	}
	else if (strcmp(strlwr(&name[strlen(name) - 3]), "wmv") == 0)
	{
		movie_avi = 0;
		create_wmv_movie_graph();
	}
	else
	{
#line 567 "\modules5\graphics\pc\playmov.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("unknown movie type");
		return 0;
	}
	movie_graph->lpVtbl->QueryInterface(movie_graph, &IID_IMediaControl, (void **)&movie_media_control);
	movie_graph->lpVtbl->QueryInterface(movie_graph, &IID_IMediaEvent, (void **)&movie_media_event);
	movie_graph->lpVtbl->QueryInterface(movie_graph, &IID_IBasicAudio, (void **)&movie_basic_audio);
	movie_graph->lpVtbl->QueryInterface(movie_graph, &IID_IMediaSeeking, (void **)&movie_media_seeking);
	movie_media_control->lpVtbl->Run(movie_media_control);
	movie_sample_grabber->lpVtbl->SetBufferSamples(movie_sample_grabber, 1);
	create_movie_screens();
	{
		AM_MEDIA_TYPE type;
		VIDEOINFOHEADER *header;

		memset(&type, 0, sizeof(type));
		movie_sample_grabber->lpVtbl->GetConnectedMediaType(movie_sample_grabber, &type);
		header = (VIDEOINFOHEADER *)type.pbFormat;
		movie_file_pitch = header->bmiHeader.biSizeImage / header->bmiHeader.biHeight;
		movie_width = header->bmiHeader.biWidth;
		movie_y_size = header->bmiHeader.biHeight;
	}
	movie_buffer = safe_malloc_aligned_memory(movie_memory_pool, movie_y_size * movie_file_pitch, 0);
	movie_initialised = 1;
	set_movie_volume(movie_volume);
	return 1;
}

// FUNCTION: 0x426500
void close_movie(void)
{
	movie_frame_received = 0;
}

// FUNCTION: 0x426510
void shutdown_movies(void)
{
	if (!movie_initialised)
		return;
	if (movie_media_control)
		movie_media_control->lpVtbl->Stop(movie_media_control);
	if (movie_library)
	{
		clean_up_movie_graph(movie_graph);
		FreeLibrary(movie_library);
		movie_library = NULL;
	}
	destroy_movie();
}

// FUNCTION: 0x426570
void destroy_movie(void)
{
	int loop;

	for (loop = 0; loop < NUMBER_OF_MOVIE_SCREENS; loop++)
	{
		if (movie_screens[loop])
		{
			destroy_screen(movie_screens[loop]);
			movie_screens[loop] = NULL;
		}
	}
	if (movie_media_control)
		movie_media_control->lpVtbl->Stop(movie_media_control);
	if (movie_library && movie_graph)
		clean_up_movie_graph(movie_graph);
	RELEASE(movie_sample_grabber)
	RELEASE(movie_source_filter)
	RELEASE(movie_splitter_filter)
	RELEASE(movie_grabber_filter)
	RELEASE(movie_unused_filter_1)
	RELEASE(movie_colour_filter)
	RELEASE(movie_unused_filter_2)
	RELEASE(movie_unused_filter_3)
	RELEASE(movie_renderer_filter)
	RELEASE(movie_media_control)
	RELEASE(movie_media_event)
	RELEASE(movie_basic_audio)
	RELEASE(movie_media_seeking)
	RELEASE(movie_graph)
	if (movie_buffer)
	{
		safe_free(movie_memory_pool, movie_buffer);
		movie_buffer = NULL;
	}
	movie_initialised = 0;
}

// FUNCTION: 0x426750
void reopen_movie(void)
{
	char filename[256];

	wchar_to_char(filename, movie_filename);
	close_movie();
	open_movie(filename, movie_file_loop);
}

// FUNCTION: 0x426790
void create_wmv_movie_graph(void)
{
	movie_sample_grabber = movie_create_wmv_graph(movie_graph, movie_filename, movie_sound_enabled,
		texture_formats[10] == D3DFMT_X8R8G8B8 ? CREATE_WMV_32_BIT : CREATE_WMV_16_BIT);
	if (!movie_sample_grabber)
		exit_application();
}

// FUNCTION: 0x4267e0
void create_avi_movie_graph(void)
{
	AM_MEDIA_TYPE type;

	CoCreateInstance(&CLSID_AviSplitter, NULL, CLSCTX_INPROC_SERVER, &IID_IBaseFilter, (void **)&movie_splitter_filter);
	CoCreateInstance(&CLSID_Colour, NULL, CLSCTX_INPROC_SERVER, &IID_IBaseFilter, (void **)&movie_colour_filter);
	CoCreateInstance(&CLSID_SampleGrabber, NULL, CLSCTX_INPROC_SERVER, &IID_IBaseFilter, (void **)&movie_grabber_filter);
	CoCreateInstance(&CLSID_NullRenderer, NULL, CLSCTX_INPROC_SERVER, &IID_IBaseFilter, (void **)&movie_renderer_filter);
	movie_grabber_filter->lpVtbl->QueryInterface(movie_grabber_filter, &IID_ISampleGrabber, (void **)&movie_sample_grabber);
	memset(&type, 0, sizeof(type));
	type.majortype = MEDIATYPE_Video;
	type.formattype = FORMAT_VideoInfo;
	type.subtype = movie_subtype_rgb32;
	movie_sample_grabber->lpVtbl->SetMediaType(movie_sample_grabber, &type);
	((IGraphBuilderVtbl2 *)movie_graph->lpVtbl)->AddSourceFilter(movie_graph, movie_filename, L"SOURCE", &movie_source_filter);
	movie_graph->lpVtbl->AddFilter(movie_graph, movie_splitter_filter, NULL);
	movie_graph->lpVtbl->AddFilter(movie_graph, movie_colour_filter, NULL);
	movie_graph->lpVtbl->AddFilter(movie_graph, movie_grabber_filter, L"Grabber");
	movie_graph->lpVtbl->AddFilter(movie_graph, movie_renderer_filter, NULL);
	find_output_pin(movie_source_filter, 1);
	find_input_pin(movie_splitter_filter);
	movie_graph->lpVtbl->Connect(movie_graph, movie_out_pin, movie_pin_input);
	find_output_pin(movie_splitter_filter, 1);
	find_input_pin(movie_colour_filter);
	movie_graph->lpVtbl->Connect(movie_graph, movie_out_pin, movie_pin_input);
	find_output_pin(movie_colour_filter, 1);
	find_input_pin(movie_grabber_filter);
	movie_graph->lpVtbl->Connect(movie_graph, movie_out_pin, movie_pin_input);
	find_output_pin(movie_grabber_filter, 1);
	find_input_pin(movie_renderer_filter);
	movie_graph->lpVtbl->Connect(movie_graph, movie_out_pin, movie_pin_input);
	if (find_output_pin(movie_splitter_filter, 0) < 0)
		return;
	movie_graph->lpVtbl->Render(movie_graph, movie_out_pin);
}

// FUNCTION: 0x426a10
int is_video_pin(IPin *pin)
{
	IEnumMediaTypes *types = NULL;
	AM_MEDIA_TYPE *type;

	((IPinVtbl2 *)pin->lpVtbl)->EnumMediaTypes(pin, &types);
	types->lpVtbl->Reset(types);
	while (types->lpVtbl->Next(types, 1, &type, NULL) == S_OK)
	{
		switch (type->majortype.Data1)
		{
			case STREAM_TYPE_VIDEO:
			case STREAM_TYPE_STREAM:
				types->lpVtbl->Release(types);
				return 1;
			case STREAM_TYPE_AUDIO:
				types->lpVtbl->Release(types);
				return 0;
		}
	}
	types->lpVtbl->Release(types);
	return 0;
}

// FUNCTION: 0x426ab0
int find_output_pin(IBaseFilter *filter, int video)
{
	IEnumPins *pins = NULL;
	IPin *pin;
	wchar_t *id;
	PIN_INFO info;
	char name[256];

	filter->lpVtbl->EnumPins(filter, &pins);
	pins->lpVtbl->Reset(pins);
	while (pins->lpVtbl->Next(pins, 1, &pin, NULL) == S_OK)
	{
		pin->lpVtbl->QueryId(pin, &id);
		wchar_to_char(name, id);
		pin->lpVtbl->QueryPinInfo(pin, &info);
		if (info.dir == PINDIR_OUTPUT)
		{
			int is_video = is_video_pin(pin);

			if ((video && is_video) || (!video && !is_video))
			{
				HRESULT result = filter->lpVtbl->FindPin(filter, id, &movie_out_pin);

				movie_out_pin->lpVtbl->Release(movie_out_pin);
				CoTaskMemFree(id);
				info.pFilter->lpVtbl->Release(info.pFilter);
				pin->lpVtbl->Release(pin);
				pins->lpVtbl->Release(pins);
				return result;
			}
		}
		CoTaskMemFree(id);
		info.pFilter->lpVtbl->Release(info.pFilter);
		pin->lpVtbl->Release(pin);
	}
	pins->lpVtbl->Release(pins);
	return 1;
}

// FUNCTION: 0x426bf0
int find_input_pin(IBaseFilter *filter)
{
	IEnumPins *pins = NULL;
	IPin *pin;
	PIN_INFO info;
	wchar_t *id;
	char name[256];

	filter->lpVtbl->EnumPins(filter, &pins);
	pins->lpVtbl->Reset(pins);
	while (pins->lpVtbl->Next(pins, 1, &pin, NULL) == S_OK)
	{
		pin->lpVtbl->QueryId(pin, &id);
		wchar_to_char(name, id);
		pin->lpVtbl->QueryPinInfo(pin, &info);
		if (info.dir == PINDIR_INPUT)
		{
			HRESULT result = filter->lpVtbl->FindPin(filter, id, &movie_pin_input);

			movie_pin_input->lpVtbl->Release(movie_pin_input);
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

// FUNCTION: 0x426d10
int update_movie(void)
{
	int width[NUMBER_OF_MOVIE_SCREENS];
	unsigned char *data[NUMBER_OF_MOVIE_SCREENS];
	unsigned int pitch[NUMBER_OF_MOVIE_SCREENS];
	unsigned int height[NUMBER_OF_MOVIE_SCREENS];
	__int64 start;
	long event;
	long size = 0;
	long result;
	int loop;
	unsigned int row;
	unsigned char *source;

	if (!movie_media_event)
		return 0;
	result = movie_media_event->lpVtbl->WaitForCompletion(movie_media_event, 0, &event);
	if (result >= 0 && event == EC_COMPLETE)
	{
		start = 0;
		if (!movie_file_loop)
			return 0;
		movie_media_seeking->lpVtbl->SetPositions(movie_media_seeking, &start, AM_SEEKING_AbsolutePositioning, NULL,
			AM_SEEKING_NoPositioning);
	}
	if (movie_screen_split)
	{
		for (loop = 0; loop < NUMBER_OF_MOVIE_SCREENS; loop++)
		{
			lock_screen(movie_screens[loop], 0);
			pitch[loop] = get_screen_pitch(movie_screens[loop]);
			data[loop] = get_screen_data(movie_screens[loop]);
			width[loop] = get_screen_width(movie_screens[loop]);
			height[loop] = get_screen_height(movie_screens[loop]);
		}
	}
	else
	{
		lock_screen(movie_screens[0], 0);
		pitch[0] = get_screen_pitch(movie_screens[0]);
		data[0] = get_screen_data(movie_screens[0]);
		width[0] = get_screen_width(movie_screens[0]);
		height[0] = get_screen_height(movie_screens[0]);
	}
	result = movie_sample_grabber->lpVtbl->GetCurrentBuffer(movie_sample_grabber, &size, NULL);
	if (result < 0 && result != VFW_E_WRONG_STATE)
	{
#line 1174 "\modules5\graphics\pc\playmov.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Failed to GetCurrentBuffer when attempting to get the buffer size (0x%lx)", result);
	}
	result = movie_sample_grabber->lpVtbl->GetCurrentBuffer(movie_sample_grabber, &size, (long *)movie_buffer);
	if (result >= 0)
	{
		movie_frame_received = 1;
		if (movie_screen_split)
		{
			source = movie_buffer;
			source += pitch[0] * height[0] * 2;
			for (row = 0; row < height[0]; row++)
			{
				memcpy(data[0], source, pitch[0]);
				data[0] += pitch[0];
				source += movie_file_pitch;
			}
			source = movie_buffer;
			source += pitch[1];
			source += pitch[1] * height[1] * 2;
			for (row = 0; row < height[1]; row++)
			{
				memcpy(data[1], source, pitch[1]);
				data[1] += pitch[1];
				source += movie_file_pitch;
			}
			source = movie_buffer;
			for (row = 0; row < height[2]; row++)
			{
				memcpy(data[2], source, pitch[2]);
				data[2] += pitch[2];
				source += movie_file_pitch;
			}
			source = movie_buffer;
			source += pitch[3];
			for (row = 0; row < height[3]; row++)
			{
				memcpy(data[3], source, pitch[3]);
				data[3] += pitch[3];
				source += movie_file_pitch;
			}
		}
		else
		{
			source = movie_buffer;
			for (row = 0; row < movie_y_size; row++)
			{
				memcpy(data[0], source, movie_file_pitch);
				data[0] += pitch[0];
				source += movie_file_pitch;
			}
		}
	}
	if (movie_screen_split)
	{
		unlock_screen(movie_screens[0], 0);
		unlock_screen(movie_screens[1], 0);
		unlock_screen(movie_screens[2], 0);
		unlock_screen(movie_screens[3], 0);
	}
	else
		unlock_screen(movie_screens[0], 0);
	if (result == VFW_E_WRONG_STATE && movie_frame_received)
		return 0;
	return 1;
}

// FUNCTION: 0x427090
void create_movie_screens(void)
{
	AM_MEDIA_TYPE type;
	VIDEOINFOHEADER *header;
	int height;
	int width;
	int y_size;
	int x_size;

	memset(&type, 0, sizeof(type));
	movie_sample_grabber->lpVtbl->GetConnectedMediaType(movie_sample_grabber, &type);
	header = (VIDEOINFOHEADER *)type.pbFormat;
	x_size = header->bmiHeader.biWidth;
	y_size = header->bmiHeader.biHeight;
	if (x_size <= 32)
		width = 32;
	else if (x_size <= 64)
		width = 64;
	else if (x_size <= 128)
		width = 128;
	else if (x_size <= 256)
		width = 256;
	else if (x_size <= 512)
		width = 512;
	else if (x_size <= 1024)
		width = 1024;
	else if (x_size <= 2048)
		width = 2048;
	if (y_size <= 32)
		height = 32;
	else if (y_size <= 64)
		height = 64;
	else if (y_size <= 128)
		height = 128;
	else if (y_size <= 256)
		height = 256;
	else if (y_size <= 512)
		height = 512;
	else if (y_size <= 1024)
		height = 1024;
	else if (y_size <= 2048)
		height = 2048;
	if (movie_screen_split)
	{
		width /= 2;
		height /= 2;
		movie_screens[0] = create_texture_screen(width, height, 10, 0);
		movie_screens[1] = create_texture_screen(width, height, 10, 0);
		movie_screens[2] = create_texture_screen(width, height, 10, 0);
		movie_screens[3] = create_texture_screen(width, height, 10, 0);
	}
	else
		movie_screens[0] = create_texture_screen(width, height, 10, 0);
}

// FUNCTION: 0x427260
void draw_movie(float x1, float y1, float x2, float y2, RGB_COLOUR colour)
{
	if (movie_screen_split)
	{
		float x_centre = x2 * 0.5f;
		float y_centre = y2 * 0.5f;

		draw_movie_rectangle(x1, y1, x_centre, y_centre, colour, movie_screens[0]);
		draw_movie_rectangle(x_centre, y1, x2, y_centre, colour, movie_screens[1]);
		draw_movie_rectangle(x1, y_centre, x_centre, y2, colour, movie_screens[2]);
		draw_movie_rectangle(x_centre, y_centre, x2, y2, colour, movie_screens[3]);
	}
	else
		draw_movie_rectangle(x1, y1, x2, y2, colour, movie_screens[0]);
}

// FUNCTION: 0x427330
void draw_movie_rectangle(float x1, float y1, float x2, float y2, RGB_COLOUR colour, SCREEN *screen)
{
	RGB_COLOUR specular;
	VERTEX vertices[4];
	float u;
	float v;

	u = (float)movie_width / (float)screen->width;
	v = (float)movie_y_size / (float)screen->height;
	vertices[0].z = 10.0f;
	vertices[0].i = x1;
	vertices[0].j = y1;
	vertices[0].u = 0.0f;
	vertices[0].v = v;
	vertices[0].q = 0.1f;
	vertices[1].z = 10.0f;
	vertices[1].i = x2;
	vertices[1].j = y1;
	vertices[1].u = u;
	vertices[1].v = v;
	vertices[1].q = 0.1f;
	vertices[2].z = 10.0f;
	vertices[2].i = x2;
	vertices[2].j = y2;
	vertices[2].u = u;
	vertices[2].v = 0.0f;
	vertices[2].q = 0.1f;
	vertices[3].z = 10.0f;
	vertices[3].i = x1;
	vertices[3].j = y2;
	vertices[3].u = 0.0f;
	vertices[3].v = 0.0f;
	vertices[3].q = 0.1f;
	vertices[0].next_vertex = &vertices[1];
	vertices[1].next_vertex = &vertices[2];
	vertices[2].next_vertex = &vertices[3];
	vertices[3].next_vertex = NULL;
	specular.r = 0;
	specular.g = 0;
	specular.b = 0;
	specular.a = 0xff;
	set_d3d_flat_texture_shading(screen);
	set_d3d_texture_stage_state_without_flush(0, 1, 4);
	set_d3d_texture_stage_state_without_flush(0, 2, 2);
	set_d3d_texture_stage_state_without_flush(0, 3, 0);
	set_d3d_texture_stage_state_without_flush(0, 4, 4);
	set_d3d_texture_stage_state_without_flush(0, 5, 2);
	set_d3d_texture_stage_state_without_flush(0, 6, 0);
	set_d3d_texture_stage_state_without_flush(1, 1, 1);
	set_d3d_texture_stage_state_without_flush(1, 4, 1);
	set_d3d_sampler_state(0, 1, 3);
	set_d3d_sampler_state(0, 2, 3);
	set_d3d_sampler_state(0, 5, 2);
	set_d3d_sampler_state(0, 6, 2);
	set_d3d_sampler_state(0, 7, 0);
	draw_textured_flat_polygon(vertices, *(unsigned long *)&colour, *(unsigned long *)&specular);
}

// FUNCTION: 0x427570
void draw_movie_fade_out(float time, float length)
{
	RGB_COLOUR colour;
	float remaining;
	float scale;

	if (!movie_media_event)
		return;
	remaining = length - time;
	scale = 1.0f / length;
	colour.b = colour.g = colour.r = (unsigned char)(remaining * (scale * 255.0f));
	colour.a = 0xff;
	if (begin_2d_rendering())
	{
		draw_movie_rectangle(0.0f, 0.0f, (float)application_video_width, (float)application_video_height, colour, movie_screens[0]);
		set_movie_volume(remaining * scale * movie_volume);
		end_2d_rendering();
	}
	flip_screen();
}

// FUNCTION: 0x427630
void set_movie_playback_volume(float volume)
{
	movie_volume = volume;
	movie_volume_set = volume;
	set_movie_volume(volume);
}

// FUNCTION: 0x427650
void set_movie_volume(float volume)
{
	int level;
	int hardware_volume;

	if (!movie_basic_audio)
		return;
	level = (int)(volume * 255.0f);
	hardware_volume = sound_volume_table[level];
	movie_basic_audio->lpVtbl->put_Volume(movie_basic_audio, hardware_volume);
}
