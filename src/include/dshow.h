/* The parts of DirectShow's dshow.h that are used (the SDK's header isn't in the repository). */
#ifndef DSHOW_H
#define DSHOW_H

#include <stddef.h>
#include <objbase.h>

typedef __int64 REFERENCE_TIME;

#define VFW_E_NO_AUDIO_HARDWARE ((HRESULT)0x80040256)

#define AM_SEEKING_NoPositioning 0
#define AM_SEEKING_AbsolutePositioning 1
#define EC_COMPLETE 1
#define REMFILTERF_LEAVECONNECTED 1
#define State_Running 2

typedef enum
{
	PINDIR_INPUT,
	PINDIR_OUTPUT
} PIN_DIRECTION;

typedef struct IGraphBuilder IGraphBuilder;
typedef struct IGraphConfig IGraphConfig;
typedef struct IBasicAudio IBasicAudio;
typedef struct IMediaControl IMediaControl;
typedef struct IMediaEventEx IMediaEventEx;
typedef struct IMediaSeeking IMediaSeeking;
typedef struct IBaseFilter IBaseFilter;
typedef struct IFileSourceFilter IFileSourceFilter;
typedef struct IEnumFilters IEnumFilters;
typedef struct IEnumPins IEnumPins;
typedef struct IPin IPin;

typedef struct
{
	IBaseFilter *pFilter;
	PIN_DIRECTION dir;
	wchar_t achName[128];
} PIN_INFO;

typedef struct
{
	HRESULT (__stdcall *QueryInterface)(IGraphBuilder *self, const GUID *iid, void **object);
	ULONG (__stdcall *AddRef)(IGraphBuilder *self);
	ULONG (__stdcall *Release)(IGraphBuilder *self);
	HRESULT (__stdcall *AddFilter)(IGraphBuilder *self, IBaseFilter *filter, const wchar_t *name);
	HRESULT (__stdcall *RemoveFilter)(IGraphBuilder *self, IBaseFilter *filter);
	HRESULT (__stdcall *EnumFilters)(IGraphBuilder *self, IEnumFilters **filters);
	HRESULT (__stdcall *FindFilterByName)(IGraphBuilder *self, const wchar_t *name, IBaseFilter **filter);
	HRESULT (__stdcall *ConnectDirect)(IGraphBuilder *self, IPin *output, IPin *input, const void *type);
	HRESULT (__stdcall *Reconnect)(IGraphBuilder *self, IPin *pin);
	HRESULT (__stdcall *Disconnect)(IGraphBuilder *self, IPin *pin);
	HRESULT (__stdcall *SetDefaultSyncSource)(IGraphBuilder *self);
	HRESULT (__stdcall *Connect)(IGraphBuilder *self, IPin *output, IPin *input);
	HRESULT (__stdcall *Render)(IGraphBuilder *self, IPin *output);
} IGraphBuilderVtbl;

struct IGraphBuilder
{
	const IGraphBuilderVtbl *lpVtbl;
};

typedef struct
{
	HRESULT (__stdcall *QueryInterface)(IGraphConfig *self, const GUID *iid, void **object);
	ULONG (__stdcall *AddRef)(IGraphConfig *self);
	ULONG (__stdcall *Release)(IGraphConfig *self);
	HRESULT (__stdcall *Reconnect)(IGraphConfig *self, IPin *output, IPin *input, const void *type,
		IBaseFilter *using, HANDLE abort, DWORD flags);
	HRESULT (__stdcall *Reconfigure)(IGraphConfig *self, void *callback, void *context, DWORD flags, HANDLE abort);
	HRESULT (__stdcall *AddFilterToCache)(IGraphConfig *self, IBaseFilter *filter);
	HRESULT (__stdcall *EnumCacheFilter)(IGraphConfig *self, IEnumFilters **filters);
	HRESULT (__stdcall *RemoveFilterFromCache)(IGraphConfig *self, IBaseFilter *filter);
	HRESULT (__stdcall *GetStartTime)(IGraphConfig *self, REFERENCE_TIME *start);
	HRESULT (__stdcall *PushThroughData)(IGraphConfig *self, IPin *output, void *connection, HANDLE abort);
	HRESULT (__stdcall *SetFilterFlags)(IGraphConfig *self, IBaseFilter *filter, DWORD flags);
	HRESULT (__stdcall *GetFilterFlags)(IGraphConfig *self, IBaseFilter *filter, DWORD *flags);
	HRESULT (__stdcall *RemoveFilterEx)(IGraphConfig *self, IBaseFilter *filter, DWORD flags);
} IGraphConfigVtbl;

struct IGraphConfig
{
	const IGraphConfigVtbl *lpVtbl;
};

typedef struct
{
	HRESULT (__stdcall *QueryInterface)(IBasicAudio *self, const GUID *iid, void **object);
	ULONG (__stdcall *AddRef)(IBasicAudio *self);
	ULONG (__stdcall *Release)(IBasicAudio *self);
	HRESULT (__stdcall *GetTypeInfoCount)(IBasicAudio *self, UINT *count);
	HRESULT (__stdcall *GetTypeInfo)(IBasicAudio *self, UINT index, DWORD locale, void **info);
	HRESULT (__stdcall *GetIDsOfNames)(IBasicAudio *self, const GUID *iid, wchar_t **names, UINT count, DWORD locale,
		LONG *ids);
	HRESULT (__stdcall *Invoke)(IBasicAudio *self, LONG id, const GUID *iid, DWORD locale, WORD flags, void *params,
		void *result, void *exception, UINT *error);
	HRESULT (__stdcall *put_Volume)(IBasicAudio *self, long volume);
	HRESULT (__stdcall *get_Volume)(IBasicAudio *self, long *volume);
} IBasicAudioVtbl;

struct IBasicAudio
{
	const IBasicAudioVtbl *lpVtbl;
};

typedef struct
{
	HRESULT (__stdcall *QueryInterface)(IMediaControl *self, const GUID *iid, void **object);
	ULONG (__stdcall *AddRef)(IMediaControl *self);
	ULONG (__stdcall *Release)(IMediaControl *self);
	HRESULT (__stdcall *GetTypeInfoCount)(IMediaControl *self, UINT *count);
	HRESULT (__stdcall *GetTypeInfo)(IMediaControl *self, UINT index, DWORD locale, void **info);
	HRESULT (__stdcall *GetIDsOfNames)(IMediaControl *self, const GUID *iid, wchar_t **names, UINT count,
		DWORD locale, LONG *ids);
	HRESULT (__stdcall *Invoke)(IMediaControl *self, LONG id, const GUID *iid, DWORD locale, WORD flags, void *params,
		void *result, void *exception, UINT *error);
	HRESULT (__stdcall *Run)(IMediaControl *self);
	HRESULT (__stdcall *Pause)(IMediaControl *self);
	HRESULT (__stdcall *Stop)(IMediaControl *self);
	HRESULT (__stdcall *GetState)(IMediaControl *self, LONG timeout, long *state);
} IMediaControlVtbl;

struct IMediaControl
{
	const IMediaControlVtbl *lpVtbl;
};

typedef struct
{
	HRESULT (__stdcall *QueryInterface)(IMediaEventEx *self, const GUID *iid, void **object);
	ULONG (__stdcall *AddRef)(IMediaEventEx *self);
	ULONG (__stdcall *Release)(IMediaEventEx *self);
	HRESULT (__stdcall *GetTypeInfoCount)(IMediaEventEx *self, UINT *count);
	HRESULT (__stdcall *GetTypeInfo)(IMediaEventEx *self, UINT index, DWORD locale, void **info);
	HRESULT (__stdcall *GetIDsOfNames)(IMediaEventEx *self, const GUID *iid, wchar_t **names, UINT count,
		DWORD locale, LONG *ids);
	HRESULT (__stdcall *Invoke)(IMediaEventEx *self, LONG id, const GUID *iid, DWORD locale, WORD flags, void *params,
		void *result, void *exception, UINT *error);
	HRESULT (__stdcall *GetEventHandle)(IMediaEventEx *self, HANDLE *event);
	HRESULT (__stdcall *GetEvent)(IMediaEventEx *self, long *code, long *param1, long *param2, long timeout);
	HRESULT (__stdcall *WaitForCompletion)(IMediaEventEx *self, long timeout, long *code);
	HRESULT (__stdcall *CancelDefaultHandling)(IMediaEventEx *self, long code);
	HRESULT (__stdcall *RestoreDefaultHandling)(IMediaEventEx *self, long code);
	HRESULT (__stdcall *FreeEventParams)(IMediaEventEx *self, long code, long param1, long param2);
	HRESULT (__stdcall *SetNotifyWindow)(IMediaEventEx *self, HWND window, long message, long instance_data);
} IMediaEventExVtbl;

struct IMediaEventEx
{
	const IMediaEventExVtbl *lpVtbl;
};

typedef struct
{
	HRESULT (__stdcall *QueryInterface)(IMediaSeeking *self, const GUID *iid, void **object);
	ULONG (__stdcall *AddRef)(IMediaSeeking *self);
	ULONG (__stdcall *Release)(IMediaSeeking *self);
	HRESULT (__stdcall *GetCapabilities)(IMediaSeeking *self, DWORD *capabilities);
	HRESULT (__stdcall *CheckCapabilities)(IMediaSeeking *self, DWORD *capabilities);
	HRESULT (__stdcall *IsFormatSupported)(IMediaSeeking *self, const GUID *format);
	HRESULT (__stdcall *QueryPreferredFormat)(IMediaSeeking *self, GUID *format);
	HRESULT (__stdcall *GetTimeFormat)(IMediaSeeking *self, GUID *format);
	HRESULT (__stdcall *IsUsingTimeFormat)(IMediaSeeking *self, const GUID *format);
	HRESULT (__stdcall *SetTimeFormat)(IMediaSeeking *self, const GUID *format);
	HRESULT (__stdcall *GetDuration)(IMediaSeeking *self, __int64 *duration);
	HRESULT (__stdcall *GetStopPosition)(IMediaSeeking *self, __int64 *stop);
	HRESULT (__stdcall *GetCurrentPosition)(IMediaSeeking *self, __int64 *current);
	HRESULT (__stdcall *ConvertTimeFormat)(IMediaSeeking *self, __int64 *target, const GUID *target_format,
		__int64 source, const GUID *source_format);
	HRESULT (__stdcall *SetPositions)(IMediaSeeking *self, __int64 *current, DWORD current_flags, __int64 *stop,
		DWORD stop_flags);
} IMediaSeekingVtbl;

struct IMediaSeeking
{
	const IMediaSeekingVtbl *lpVtbl;
};

typedef struct
{
	HRESULT (__stdcall *QueryInterface)(IBaseFilter *self, const GUID *iid, void **object);
	ULONG (__stdcall *AddRef)(IBaseFilter *self);
	ULONG (__stdcall *Release)(IBaseFilter *self);
	HRESULT (__stdcall *GetClassID)(IBaseFilter *self, GUID *clsid);
	HRESULT (__stdcall *Stop)(IBaseFilter *self);
	HRESULT (__stdcall *Pause)(IBaseFilter *self);
	HRESULT (__stdcall *Run)(IBaseFilter *self, REFERENCE_TIME start);
	HRESULT (__stdcall *GetState)(IBaseFilter *self, DWORD timeout, int *state);
	HRESULT (__stdcall *SetSyncSource)(IBaseFilter *self, void *clock);
	HRESULT (__stdcall *GetSyncSource)(IBaseFilter *self, void **clock);
	HRESULT (__stdcall *EnumPins)(IBaseFilter *self, IEnumPins **pins);
	HRESULT (__stdcall *FindPin)(IBaseFilter *self, const wchar_t *id, IPin **pin);
} IBaseFilterVtbl;

struct IBaseFilter
{
	const IBaseFilterVtbl *lpVtbl;
};

typedef struct
{
	HRESULT (__stdcall *QueryInterface)(IFileSourceFilter *self, const GUID *iid, void **object);
	ULONG (__stdcall *AddRef)(IFileSourceFilter *self);
	ULONG (__stdcall *Release)(IFileSourceFilter *self);
	HRESULT (__stdcall *Load)(IFileSourceFilter *self, const wchar_t *filename, const void *type);
} IFileSourceFilterVtbl;

struct IFileSourceFilter
{
	const IFileSourceFilterVtbl *lpVtbl;
};

typedef struct
{
	HRESULT (__stdcall *QueryInterface)(IEnumFilters *self, const GUID *iid, void **object);
	ULONG (__stdcall *AddRef)(IEnumFilters *self);
	ULONG (__stdcall *Release)(IEnumFilters *self);
	HRESULT (__stdcall *Next)(IEnumFilters *self, ULONG count, IBaseFilter **filters, ULONG *fetched);
	HRESULT (__stdcall *Skip)(IEnumFilters *self, ULONG count);
	HRESULT (__stdcall *Reset)(IEnumFilters *self);
} IEnumFiltersVtbl;

struct IEnumFilters
{
	const IEnumFiltersVtbl *lpVtbl;
};

typedef struct
{
	HRESULT (__stdcall *QueryInterface)(IEnumPins *self, const GUID *iid, void **object);
	ULONG (__stdcall *AddRef)(IEnumPins *self);
	ULONG (__stdcall *Release)(IEnumPins *self);
	HRESULT (__stdcall *Next)(IEnumPins *self, ULONG count, IPin **pins, ULONG *fetched);
	HRESULT (__stdcall *Skip)(IEnumPins *self, ULONG count);
	HRESULT (__stdcall *Reset)(IEnumPins *self);
} IEnumPinsVtbl;

struct IEnumPins
{
	const IEnumPinsVtbl *lpVtbl;
};

typedef struct
{
	HRESULT (__stdcall *QueryInterface)(IPin *self, const GUID *iid, void **object);
	ULONG (__stdcall *AddRef)(IPin *self);
	ULONG (__stdcall *Release)(IPin *self);
	HRESULT (__stdcall *Connect)(IPin *self, IPin *receive, const void *type);
	HRESULT (__stdcall *ReceiveConnection)(IPin *self, IPin *connector, const void *type);
	HRESULT (__stdcall *Disconnect)(IPin *self);
	HRESULT (__stdcall *ConnectedTo)(IPin *self, IPin **pin);
	HRESULT (__stdcall *ConnectionMediaType)(IPin *self, void *type);
	HRESULT (__stdcall *QueryPinInfo)(IPin *self, PIN_INFO *info);
	HRESULT (__stdcall *QueryDirection)(IPin *self, PIN_DIRECTION *direction);
	HRESULT (__stdcall *QueryId)(IPin *self, wchar_t **id);
} IPinVtbl;

struct IPin
{
	const IPinVtbl *lpVtbl;
};

extern const GUID CLSID_FilterGraph;
extern const GUID CLSID_WMAsfReader;
extern const GUID IID_IGraphBuilder;
extern const GUID IID_IGraphConfig;
extern const GUID IID_IBasicAudio;
extern const GUID IID_IMediaControl;
extern const GUID IID_IMediaEventEx;
extern const GUID IID_IMediaSeeking;
extern const GUID IID_IBaseFilter;
extern const GUID IID_IFileSourceFilter;

#endif
