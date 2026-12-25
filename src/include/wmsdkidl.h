/* The attribute names of the Windows Media Format SDK's wmsdkidl.h: every file that includes it gets them (the SDK's header isn't in the
   repository). */
#ifndef WMSDKIDL_H
#define WMSDKIDL_H

#include <stddef.h>

static const wchar_t *g_wszWMDuration = L"Duration";
static const wchar_t *g_wszWMBitrate = L"Bitrate";
static const wchar_t *g_wszWMSeekable = L"Seekable";
static const wchar_t *g_wszWMStridable = L"Stridable";
static const wchar_t *g_wszWMBroadcast = L"Broadcast";
static const wchar_t *g_wszWMProtected = L"Is_Protected";
static const wchar_t *g_wszWMTrusted = L"Is_Trusted";
static const wchar_t *g_wszWMSignature_Name = L"Signature_Name";
static const wchar_t *g_wszWMHasAudio = L"HasAudio";
static const wchar_t *g_wszWMHasImage = L"HasImage";
static const wchar_t *g_wszWMHasScript = L"HasScript";
static const wchar_t *g_wszWMHasVideo = L"HasVideo";
static const wchar_t *g_wszWMCurrentBitrate = L"CurrentBitrate";
static const wchar_t *g_wszWMOptimalBitrate = L"OptimalBitrate";
static const wchar_t *g_wszWMTitle = L"Title";
static const wchar_t *g_wszWMAuthor = L"Author";
static const wchar_t *g_wszWMDescription = L"Description";
static const wchar_t *g_wszWMRating = L"Rating";
static const wchar_t *g_wszWMCopyright = L"Copyright";
static const wchar_t *g_wszWMUse_DRM = L"Use_DRM";
static const wchar_t *g_wszWMDRM_Flags = L"DRM_Flags";
static const wchar_t *g_wszWMDRM_Level = L"DRM_Level";
static const wchar_t *g_wszWMAlbumTitle = L"WM/AlbumTitle";
static const wchar_t *g_wszWMTrack = L"WM/Track";
static const wchar_t *g_wszWMPromotionURL = L"WM/PromotionURL";
static const wchar_t *g_wszWMAlbumCoverURL = L"WM/AlbumCoverURL";
static const wchar_t *g_wszWMGenre = L"WM/Genre";
static const wchar_t *g_wszWMYear = L"WM/Year";
static const wchar_t *g_wszWMGenreID = L"WM/GenreID";
static const wchar_t *g_wszWMMCDI = L"WM/MCDI";
static const wchar_t *g_wszWMBannerImageType = L"BannerImageType";
static const wchar_t *g_wszWMBannerImageData = L"BannerImageData";
static const wchar_t *g_wszWMBannerImageURL = L"BannerImageURL";
static const wchar_t *g_wszWMCopyrightURL = L"CopyrightURL";
static const wchar_t *g_wszWMNSCName = L"NSC_Name";
static const wchar_t *g_wszWMNSCAddress = L"NSC_Address";
static const wchar_t *g_wszWMNSCPhone = L"NSC_Phone";
static const wchar_t *g_wszWMNSCEmail = L"NSC_Email";
static const wchar_t *g_wszWMNSCDescription = L"NSC_Description";
static const wchar_t *g_wszEarlyDataDelivery = L"EarlyDataDelivery";
static const wchar_t *g_wszJustInTimeDecode = L"JustInTimeDecode";
static const wchar_t *g_wszSingleOutputBuffer = L"SingleOutputBuffer";
static const wchar_t *g_wszSoftwareScaling = L"SoftwareScaling";
static const wchar_t *g_wszDeliverOnReceive = L"DeliverOnReceive";
static const wchar_t *g_wszDeinterlaceMode = L"DeinterlaceMode";
static const wchar_t *g_wszWMSourceFormatTag = L"_SOURCEFORMATTAG";

#endif
