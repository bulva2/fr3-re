/* The parts of DirectMusic 8's dmusici.h that are used (the SDK's header isn't in the repository). */
#ifndef DMUSICI_H
#define DMUSICI_H

#include <stddef.h>
#include <objbase.h>

typedef __int64 REFERENCE_TIME;
typedef long MUSIC_TIME;

#define DMUS_APATH_DYNAMIC_STEREO 8
#define DMUS_AUDIOF_ALL 0x3f
#define DMUS_SEGF_DEFAULT 0x4000
#define DMUS_NOTIFICATION_SEGSTART 0
#define DMUS_NOTIFICATION_SEGEND 1
#define DMUS_PPQ 768

typedef struct IDirectMusicPerformance8 IDirectMusicPerformance8;
typedef struct IDirectMusicLoader8 IDirectMusicLoader8;
typedef struct IDirectMusicSegment8 IDirectMusicSegment8;
typedef struct IDirectMusicSegmentState8 IDirectMusicSegmentState8;

typedef struct
{
	DWORD dwSize;
	REFERENCE_TIME rtTime;
	MUSIC_TIME mtTime;
	DWORD dwFlags;
	DWORD dwPChannel;
	DWORD dwVirtualTrackID;
	IUnknown *pTool;
	IUnknown *pGraph;
	DWORD dwType;
	DWORD dwVoiceID;
	DWORD dwGroupID;
	IUnknown *punkUser;
	GUID guidNotificationType;
	DWORD dwNotificationOption;
	DWORD dwField1;
	DWORD dwField2;
} DMUS_NOTIFICATION_PMSG;

typedef struct
{
	HRESULT (__stdcall *QueryInterface)(IDirectMusicPerformance8 *self, const GUID *iid, void **object);
	ULONG (__stdcall *AddRef)(IDirectMusicPerformance8 *self);
	ULONG (__stdcall *Release)(IDirectMusicPerformance8 *self);
	HRESULT (__stdcall *Init)(IDirectMusicPerformance8 *self, void **music, void *sound, HWND window);
	HRESULT (__stdcall *PlaySegment)(IDirectMusicPerformance8 *self, IDirectMusicSegment8 *segment, DWORD flags,
		__int64 start_time, IDirectMusicSegmentState8 **state);
	HRESULT (__stdcall *Stop)(IDirectMusicPerformance8 *self, IDirectMusicSegment8 *segment, IDirectMusicSegmentState8 *state,
		MUSIC_TIME time, DWORD flags);
	HRESULT (__stdcall *GetSegmentState)(IDirectMusicPerformance8 *self, IDirectMusicSegmentState8 **state, MUSIC_TIME time);
	HRESULT (__stdcall *SetPrepareTime)(IDirectMusicPerformance8 *self, DWORD milliseconds);
	HRESULT (__stdcall *GetPrepareTime)(IDirectMusicPerformance8 *self, DWORD *milliseconds);
	HRESULT (__stdcall *SetBumperLength)(IDirectMusicPerformance8 *self, DWORD milliseconds);
	HRESULT (__stdcall *GetBumperLength)(IDirectMusicPerformance8 *self, DWORD *milliseconds);
	HRESULT (__stdcall *SendPMsg)(IDirectMusicPerformance8 *self, void *message);
	HRESULT (__stdcall *MusicToReferenceTime)(IDirectMusicPerformance8 *self, MUSIC_TIME music_time, REFERENCE_TIME *time);
	HRESULT (__stdcall *ReferenceToMusicTime)(IDirectMusicPerformance8 *self, REFERENCE_TIME time, MUSIC_TIME *music_time);
	HRESULT (__stdcall *IsPlaying)(IDirectMusicPerformance8 *self, IDirectMusicSegment8 *segment,
		IDirectMusicSegmentState8 *state);
	HRESULT (__stdcall *GetTime)(IDirectMusicPerformance8 *self, REFERENCE_TIME *time, MUSIC_TIME *music_time);
	HRESULT (__stdcall *AllocPMsg)(IDirectMusicPerformance8 *self, ULONG size, void **message);
	HRESULT (__stdcall *FreePMsg)(IDirectMusicPerformance8 *self, DMUS_NOTIFICATION_PMSG *message);
	HRESULT (__stdcall *GetGraph)(IDirectMusicPerformance8 *self, void **graph);
	HRESULT (__stdcall *SetGraph)(IDirectMusicPerformance8 *self, void *graph);
	HRESULT (__stdcall *SetNotificationHandle)(IDirectMusicPerformance8 *self, HANDLE notification, REFERENCE_TIME minimum);
	HRESULT (__stdcall *GetNotificationPMsg)(IDirectMusicPerformance8 *self, DMUS_NOTIFICATION_PMSG **message);
	HRESULT (__stdcall *AddNotificationType)(IDirectMusicPerformance8 *self, const GUID *type);
	HRESULT (__stdcall *RemoveNotificationType)(IDirectMusicPerformance8 *self, const GUID *type);
	HRESULT (__stdcall *AddPort)(IDirectMusicPerformance8 *self, void *port);
	HRESULT (__stdcall *RemovePort)(IDirectMusicPerformance8 *self, void *port);
	HRESULT (__stdcall *AssignPChannelBlock)(IDirectMusicPerformance8 *self, DWORD block, void *port, DWORD group);
	HRESULT (__stdcall *AssignPChannel)(IDirectMusicPerformance8 *self, DWORD channel, void *port, DWORD group, DWORD midi);
	HRESULT (__stdcall *PChannelInfo)(IDirectMusicPerformance8 *self, DWORD channel, void **port, DWORD *group, DWORD *midi);
	HRESULT (__stdcall *DownloadInstrument)(IDirectMusicPerformance8 *self, void *instrument, DWORD channel,
		void **downloaded, void *ranges, DWORD number_of_ranges, void **port, DWORD *group, DWORD *midi);
	HRESULT (__stdcall *Invalidate)(IDirectMusicPerformance8 *self, MUSIC_TIME time, DWORD flags);
	HRESULT (__stdcall *GetParam)(IDirectMusicPerformance8 *self, const GUID *type, DWORD group, DWORD index, MUSIC_TIME time,
		MUSIC_TIME *next, void *param);
	HRESULT (__stdcall *SetParam)(IDirectMusicPerformance8 *self, const GUID *type, DWORD group, DWORD index, MUSIC_TIME time,
		void *param);
	HRESULT (__stdcall *GetGlobalParam)(IDirectMusicPerformance8 *self, const GUID *type, void *param, DWORD size);
	HRESULT (__stdcall *SetGlobalParam)(IDirectMusicPerformance8 *self, const GUID *type, void *param, DWORD size);
	HRESULT (__stdcall *GetLatencyTime)(IDirectMusicPerformance8 *self, REFERENCE_TIME *time);
	HRESULT (__stdcall *GetQueueTime)(IDirectMusicPerformance8 *self, REFERENCE_TIME *time);
	HRESULT (__stdcall *AdjustTime)(IDirectMusicPerformance8 *self, REFERENCE_TIME amount);
	HRESULT (__stdcall *CloseDown)(IDirectMusicPerformance8 *self);
	HRESULT (__stdcall *GetResolvedTime)(IDirectMusicPerformance8 *self, REFERENCE_TIME time, REFERENCE_TIME *resolved,
		DWORD flags);
	HRESULT (__stdcall *MIDIToMusic)(IDirectMusicPerformance8 *self, BYTE midi, void *chord, BYTE mode, BYTE level, WORD *value);
	HRESULT (__stdcall *MusicToMIDI)(IDirectMusicPerformance8 *self, WORD value, void *chord, BYTE mode, BYTE level, BYTE *midi);
	HRESULT (__stdcall *TimeToRhythm)(IDirectMusicPerformance8 *self, MUSIC_TIME time, void *signature, WORD *measure,
		BYTE *beat, BYTE *grid, short *offset);
	HRESULT (__stdcall *RhythmToTime)(IDirectMusicPerformance8 *self, WORD measure, BYTE beat, BYTE grid, short offset,
		void *signature, MUSIC_TIME *time);
	HRESULT (__stdcall *InitAudio)(IDirectMusicPerformance8 *self, void **music, void **sound, HWND window, DWORD path_type,
		DWORD number_of_channels, DWORD flags, void *params);
	HRESULT (__stdcall *PlaySegmentEx)(IDirectMusicPerformance8 *self, IDirectMusicSegment8 *source, wchar_t *name,
		IUnknown *transition, DWORD flags, __int64 start_time, IDirectMusicSegmentState8 **state, IUnknown *from,
		IUnknown *audio_path);
	HRESULT (__stdcall *StopEx)(IDirectMusicPerformance8 *self, IDirectMusicSegment8 *object, __int64 stop_time, DWORD flags);
} IDirectMusicPerformance8Vtbl;

struct IDirectMusicPerformance8
{
	const IDirectMusicPerformance8Vtbl *lpVtbl;
};

typedef struct
{
	HRESULT (__stdcall *QueryInterface)(IDirectMusicLoader8 *self, const GUID *iid, void **object);
	ULONG (__stdcall *AddRef)(IDirectMusicLoader8 *self);
	ULONG (__stdcall *Release)(IDirectMusicLoader8 *self);
	HRESULT (__stdcall *GetObject)(IDirectMusicLoader8 *self, void *desc, const GUID *iid, void **object);
	HRESULT (__stdcall *SetObject)(IDirectMusicLoader8 *self, void *desc);
	HRESULT (__stdcall *SetSearchDirectory)(IDirectMusicLoader8 *self, const GUID *type, wchar_t *path, BOOL clear);
	HRESULT (__stdcall *ScanDirectory)(IDirectMusicLoader8 *self, const GUID *type, wchar_t *extension, wchar_t *cache_file);
	HRESULT (__stdcall *CacheObject)(IDirectMusicLoader8 *self, void *object);
	HRESULT (__stdcall *ReleaseObject)(IDirectMusicLoader8 *self, void *object);
	HRESULT (__stdcall *ClearCache)(IDirectMusicLoader8 *self, const GUID *type);
	HRESULT (__stdcall *EnableCache)(IDirectMusicLoader8 *self, const GUID *type, BOOL enable);
	HRESULT (__stdcall *EnumObject)(IDirectMusicLoader8 *self, const GUID *type, DWORD index, void *desc);
	void (__stdcall *CollectGarbage)(IDirectMusicLoader8 *self);
	HRESULT (__stdcall *ReleaseObjectByUnknown)(IDirectMusicLoader8 *self, IUnknown *object);
	HRESULT (__stdcall *LoadObjectFromFile)(IDirectMusicLoader8 *self, const GUID *clsid, const GUID *iid, wchar_t *path,
		void **object);
} IDirectMusicLoader8Vtbl;

struct IDirectMusicLoader8
{
	const IDirectMusicLoader8Vtbl *lpVtbl;
};

typedef struct
{
	HRESULT (__stdcall *QueryInterface)(IDirectMusicSegment8 *self, const GUID *iid, void **object);
	ULONG (__stdcall *AddRef)(IDirectMusicSegment8 *self);
	ULONG (__stdcall *Release)(IDirectMusicSegment8 *self);
	HRESULT (__stdcall *GetLength)(IDirectMusicSegment8 *self, MUSIC_TIME *length);
	HRESULT (__stdcall *SetLength)(IDirectMusicSegment8 *self, MUSIC_TIME length);
	HRESULT (__stdcall *GetRepeats)(IDirectMusicSegment8 *self, DWORD *repeats);
	HRESULT (__stdcall *SetRepeats)(IDirectMusicSegment8 *self, DWORD repeats);
	HRESULT (__stdcall *GetDefaultResolution)(IDirectMusicSegment8 *self, DWORD *resolution);
	HRESULT (__stdcall *SetDefaultResolution)(IDirectMusicSegment8 *self, DWORD resolution);
	HRESULT (__stdcall *GetTrack)(IDirectMusicSegment8 *self, const GUID *type, DWORD group, DWORD index, void **track);
	HRESULT (__stdcall *GetTrackGroup)(IDirectMusicSegment8 *self, void *track, DWORD *group);
	HRESULT (__stdcall *InsertTrack)(IDirectMusicSegment8 *self, void *track, DWORD group);
	HRESULT (__stdcall *RemoveTrack)(IDirectMusicSegment8 *self, void *track);
	HRESULT (__stdcall *InitPlay)(IDirectMusicSegment8 *self, void **state, void *performance, DWORD flags);
	HRESULT (__stdcall *GetGraph)(IDirectMusicSegment8 *self, void **graph);
	HRESULT (__stdcall *SetGraph)(IDirectMusicSegment8 *self, void *graph);
	HRESULT (__stdcall *AddNotificationType)(IDirectMusicSegment8 *self, const GUID *type);
	HRESULT (__stdcall *RemoveNotificationType)(IDirectMusicSegment8 *self, const GUID *type);
	HRESULT (__stdcall *GetParam)(IDirectMusicSegment8 *self, const GUID *type, DWORD group, DWORD index, MUSIC_TIME time,
		MUSIC_TIME *next, void *param);
	HRESULT (__stdcall *SetParam)(IDirectMusicSegment8 *self, const GUID *type, DWORD group, DWORD index, MUSIC_TIME time,
		void *param);
	HRESULT (__stdcall *Clone)(IDirectMusicSegment8 *self, MUSIC_TIME start, MUSIC_TIME end, IDirectMusicSegment8 **segment);
	HRESULT (__stdcall *SetStartPoint)(IDirectMusicSegment8 *self, MUSIC_TIME start);
	HRESULT (__stdcall *GetStartPoint)(IDirectMusicSegment8 *self, MUSIC_TIME *start);
	HRESULT (__stdcall *SetLoopPoints)(IDirectMusicSegment8 *self, MUSIC_TIME start, MUSIC_TIME end);
	HRESULT (__stdcall *GetLoopPoints)(IDirectMusicSegment8 *self, MUSIC_TIME *start, MUSIC_TIME *end);
	HRESULT (__stdcall *SetPChannelsUsed)(IDirectMusicSegment8 *self, DWORD number_of_channels, DWORD *channels);
	HRESULT (__stdcall *SetTrackConfig)(IDirectMusicSegment8 *self, const GUID *clsid, DWORD group, DWORD index, DWORD on,
		DWORD off);
	HRESULT (__stdcall *GetAudioPathConfig)(IDirectMusicSegment8 *self, IUnknown **config);
	HRESULT (__stdcall *Compose)(IDirectMusicSegment8 *self, MUSIC_TIME time, IDirectMusicSegment8 *from,
		IDirectMusicSegment8 *to, IDirectMusicSegment8 **composed);
	HRESULT (__stdcall *Download)(IDirectMusicSegment8 *self, IDirectMusicPerformance8 *audio_path);
	HRESULT (__stdcall *Unload)(IDirectMusicSegment8 *self, IDirectMusicPerformance8 *audio_path);
} IDirectMusicSegment8Vtbl;

struct IDirectMusicSegment8
{
	const IDirectMusicSegment8Vtbl *lpVtbl;
};

typedef struct
{
	HRESULT (__stdcall *QueryInterface)(IDirectMusicSegmentState8 *self, const GUID *iid, void **object);
	ULONG (__stdcall *AddRef)(IDirectMusicSegmentState8 *self);
	ULONG (__stdcall *Release)(IDirectMusicSegmentState8 *self);
	HRESULT (__stdcall *GetRepeats)(IDirectMusicSegmentState8 *self, DWORD *repeats);
	HRESULT (__stdcall *GetSegment)(IDirectMusicSegmentState8 *self, void **segment);
	HRESULT (__stdcall *GetStartTime)(IDirectMusicSegmentState8 *self, MUSIC_TIME *start);
	HRESULT (__stdcall *GetSeek)(IDirectMusicSegmentState8 *self, MUSIC_TIME *seek);
	HRESULT (__stdcall *GetStartPoint)(IDirectMusicSegmentState8 *self, MUSIC_TIME *start);
} IDirectMusicSegmentState8Vtbl;

struct IDirectMusicSegmentState8
{
	const IDirectMusicSegmentState8Vtbl *lpVtbl;
};

extern const GUID CLSID_DirectMusicPerformance;
extern const GUID CLSID_DirectMusicLoader;
extern const GUID CLSID_DirectMusicSegment;
extern const GUID IID_IDirectMusicPerformance8;
extern const GUID IID_IDirectMusicLoader8;
extern const GUID IID_IDirectMusicSegment8;
extern const GUID IID_IDirectMusicSegmentState8;
extern const GUID GUID_NOTIFICATION_SEGMENT;
extern const GUID GUID_PerfMasterVolume;

/* kernel32, kept here: every declaration added to windows.h shifts the BSS layout of files that include it */
HANDLE WINAPI CreateEventA(void *lpEventAttributes, BOOL bManualReset, BOOL bInitialState, LPCSTR lpName);
DWORD WINAPI WaitForSingleObject(HANDLE hHandle, DWORD dwMilliseconds);
BOOL WINAPI CloseHandle(HANDLE hObject);

#endif
