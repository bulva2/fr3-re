/* \modules5\sound\pc\seffects.c: puts the effects of a listener on the buffer of a sound. Names are ours. */

#include <string.h>
#include <debug.h>
#include <dxerror.h>
#include <dsound.h>
#include <soundgrp.h>
#include <seffects.h>

#define MAX_SOUND_EFFECTS 4

enum SOUND_EFFECT_TYPES
{
	SOUND_EFFECT_TYPE_ECHO,
	SOUND_EFFECT_TYPE_DISTORTION,
	SOUND_EFFECT_TYPE_REVERB
};

typedef struct
{
	int type;
	DSEFFECTDESC desc;
	union
	{
		DSFXEcho echo;
		DSFXDistortion distortion;
		DSFXI3DL2Reverb reverb;
	} parameters;
} SOUND_EFFECT;

void add_sound_echo_effect(SOUND_SAMPLE *instance);
void add_sound_distortion_effect(SOUND_SAMPLE *instance);
void add_sound_reverb_effect(SOUND_SAMPLE *instance);
void apply_sound_effects(SOUND_SAMPLE *instance);

int number_of_sound_effects = 0;

SOUND_EFFECT sound_effects[MAX_SOUND_EFFECTS];

// FUNCTION: 0x474c30
void update_sound_instance_effects(SOUND_SAMPLE *instance, int effects)
{
	number_of_sound_effects = 0;
	if (effects == instance->effects && !(effects & SOUND_SPECIAL_EFFECT_CHANGED))
		return;
	if (effects & SOUND_SPECIAL_EFFECT_ECHO)
		add_sound_echo_effect(instance);
	if (effects & SOUND_SPECIAL_EFFECT_REVERB)
		add_sound_reverb_effect(instance);
	if (effects & SOUND_SPECIAL_EFFECT_DISTORTION)
		add_sound_distortion_effect(instance);
	apply_sound_effects(instance);
	instance->effects = effects;
	instance->effects &= ~SOUND_SPECIAL_EFFECT_CHANGED;
	instance->group->listener->special_effects &= ~SOUND_SPECIAL_EFFECT_CHANGED;
}

// FUNCTION: 0x474ca0
void add_sound_echo_effect(SOUND_SAMPLE *instance)
{
	memset(&sound_effects[number_of_sound_effects], 0, sizeof(SOUND_EFFECT));
	sound_effects[number_of_sound_effects].desc.dwSize = sizeof(DSEFFECTDESC);
	sound_effects[number_of_sound_effects].desc.guidDSFXClass = GUID_DSFX_STANDARD_ECHO;
	sound_effects[number_of_sound_effects].type = SOUND_EFFECT_TYPE_ECHO;
	sound_effects[number_of_sound_effects].parameters.echo.fWetDryMix = 50.0f;
	sound_effects[number_of_sound_effects].parameters.echo.fFeedback = 50.0f;
	sound_effects[number_of_sound_effects].parameters.echo.fLeftDelay = instance->group->listener->echo_delay;
	sound_effects[number_of_sound_effects].parameters.echo.fRightDelay = instance->group->listener->echo_delay;
	sound_effects[number_of_sound_effects].parameters.echo.lPanDelay = 0;
	number_of_sound_effects++;
}

// FUNCTION: 0x474d60
void add_sound_distortion_effect(SOUND_SAMPLE *instance)
{
	memset(&sound_effects[number_of_sound_effects], 0, sizeof(SOUND_EFFECT));
	sound_effects[number_of_sound_effects].desc.dwSize = sizeof(DSEFFECTDESC);
	sound_effects[number_of_sound_effects].desc.guidDSFXClass = GUID_DSFX_STANDARD_DISTORTION;
	sound_effects[number_of_sound_effects].type = SOUND_EFFECT_TYPE_DISTORTION;
	memset(&sound_effects[number_of_sound_effects].parameters.distortion, 0, sizeof(DSFXDistortion));
	sound_effects[number_of_sound_effects].parameters.distortion.fGain = -18.0f;
	sound_effects[number_of_sound_effects].parameters.distortion.fEdge = 15.0f;
	sound_effects[number_of_sound_effects].parameters.distortion.fPostEQCenterFrequency = 2400.0f;
	sound_effects[number_of_sound_effects].parameters.distortion.fPostEQBandwidth = 2400.0f;
	sound_effects[number_of_sound_effects].parameters.distortion.fPreLowpassCutoff = 8000.0f;
	number_of_sound_effects++;
}

// FUNCTION: 0x474e40
void add_sound_reverb_effect(SOUND_SAMPLE *instance)
{
	memset(&sound_effects[number_of_sound_effects], 0, sizeof(SOUND_EFFECT));
	sound_effects[number_of_sound_effects].desc.dwSize = sizeof(DSEFFECTDESC);
	sound_effects[number_of_sound_effects].desc.guidDSFXClass = GUID_DSFX_STANDARD_I3DL2REVERB;
	sound_effects[number_of_sound_effects].type = SOUND_EFFECT_TYPE_REVERB;
	sound_effects[number_of_sound_effects].parameters.reverb.lRoom = -1000;
	sound_effects[number_of_sound_effects].parameters.reverb.lRoomHF = -100;
	sound_effects[number_of_sound_effects].parameters.reverb.flRoomRolloffFactor = 0.0f;
	sound_effects[number_of_sound_effects].parameters.reverb.flDecayTime = 1.49f;
	sound_effects[number_of_sound_effects].parameters.reverb.flDecayHFRatio = 2.0f;
	sound_effects[number_of_sound_effects].parameters.reverb.lReflections = -2602;
	sound_effects[number_of_sound_effects].parameters.reverb.flReflectionsDelay = 0.007f;
	sound_effects[number_of_sound_effects].parameters.reverb.lReverb = 200;
	sound_effects[number_of_sound_effects].parameters.reverb.flReverbDelay = 0.1f;
	sound_effects[number_of_sound_effects].parameters.reverb.flDiffusion = 100.0f;
	sound_effects[number_of_sound_effects].parameters.reverb.flDensity = 100.0f;
	sound_effects[number_of_sound_effects].parameters.reverb.flHFReference = 5000.0f;
	number_of_sound_effects++;
}

// FUNCTION: 0x474f50
void apply_sound_effects(SOUND_SAMPLE *instance)
{
	DSEFFECTDESC descs[MAX_SOUND_EFFECTS];
	DWORD results[MAX_SOUND_EFFECTS];
	DWORD status;
	HRESULT result;
	int effect;
	int loop;

	if (instance->buffer->lpVtbl->GetStatus(instance->buffer, &status) < 0)
	{
#line 806 "\modules5\sound\pc\seffects.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Failed to get sound buffer status");
	}
	if (status & DSBSTATUS_PLAYING)
	{
		if (instance->buffer->lpVtbl->Stop(instance->buffer) < 0)
		{
#line 814 "\modules5\sound\pc\seffects.c"
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("Failed to stop sound buffer");
		}
	}
	if (!number_of_sound_effects)
	{
		result = instance->buffer->lpVtbl->SetFX(instance->buffer, 0, 0, 0);
		if (result < 0)
		{
#line 831 "\modules5\sound\pc\seffects.c"
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("Failed to remove effects (%s)", get_dx_error_name(result));
		}
		if (status & DSBSTATUS_PLAYING)
		{
			if (instance->flags & SOUND_SAMPLE_LOOPING)
				result = instance->buffer->lpVtbl->Play(instance->buffer, 0, 0, DSBPLAY_LOOPING);
			else
				result = instance->buffer->lpVtbl->Play(instance->buffer, 0, 0, 0);
			if (result < 0)
			{
#line 851 "\modules5\sound\pc\seffects.c"
				set_error_location(__FILE__, __LINE__, 0);
				error_printf("Failed to play sound buffer (%s)", get_dx_error_name(result));
			}
		}
		return;
	}

	for (loop = 0; loop < number_of_sound_effects; loop++)
		memcpy(&descs[loop], &sound_effects[loop].desc, sizeof(DSEFFECTDESC));

	result = instance->buffer->lpVtbl->SetFX(instance->buffer, number_of_sound_effects, descs, results);
	if (result < 0)
	{
#line 874 "\modules5\sound\pc\seffects.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Failed to set sound effects (%s)", get_dx_error_name(result));
	}
	if (status & DSBSTATUS_PLAYING)
	{
		if (instance->flags & SOUND_SAMPLE_LOOPING)
			result = instance->buffer->lpVtbl->Play(instance->buffer, 0, 0, DSBPLAY_LOOPING);
		else
			result = instance->buffer->lpVtbl->Play(instance->buffer, 0, 0, 0);
		if (result < 0)
		{
#line 894 "\modules5\sound\pc\seffects.c"
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("Failed to play sound buffer (%s)", get_dx_error_name(result));
		}
	}

	for (effect = 0; effect < number_of_sound_effects; effect++)
	{
		switch (sound_effects[effect].type)
		{
			case SOUND_EFFECT_TYPE_ECHO:
			{
				IDirectSoundFXEcho8 *echo;

				result = instance->buffer->lpVtbl->GetObjectInPath(instance->buffer, &GUID_DSFX_STANDARD_ECHO, 0,
					&IID_IDirectSoundFXEcho8, (void **)&echo);
				if (result < 0)
				{
#line 915 "\modules5\sound\pc\seffects.c"
					set_error_location(__FILE__, __LINE__, 0);
					error_printf("Failed to get echo object from sound buffer (%s)", get_dx_error_name(result));
				}
				result = echo->lpVtbl->SetAllParameters(echo, &sound_effects[effect].parameters.echo);
				if (result < 0)
				{
#line 925 "\modules5\sound\pc\seffects.c"
					set_error_location(__FILE__, __LINE__, 0);
					error_printf("Failed to set sound echo parameters (%s)", get_dx_error_name(result));
				}
				break;
			}
			case SOUND_EFFECT_TYPE_DISTORTION:
			{
				IDirectSoundFXDistortion8 *distortion;

				result = instance->buffer->lpVtbl->GetObjectInPath(instance->buffer, &GUID_DSFX_STANDARD_DISTORTION, 0,
					&IID_IDirectSoundFXDistortion8, (void **)&distortion);
				if (result < 0)
				{
#line 939 "\modules5\sound\pc\seffects.c"
					set_error_location(__FILE__, __LINE__, 0);
					error_printf("Failed to get distortion object from sound buffer (%s)", get_dx_error_name(result));
				}
				result = distortion->lpVtbl->SetAllParameters(distortion, &sound_effects[effect].parameters.distortion);
				if (result < 0)
				{
#line 949 "\modules5\sound\pc\seffects.c"
					set_error_location(__FILE__, __LINE__, 0);
					error_printf("Failed to set sound distortion parameters (%s)", get_dx_error_name(result));
				}
				break;
			}
			case SOUND_EFFECT_TYPE_REVERB:
			{
				IDirectSoundFXI3DL2Reverb8 *reverb;

				result = instance->buffer->lpVtbl->GetObjectInPath(instance->buffer, &GUID_DSFX_STANDARD_I3DL2REVERB, 0,
					&IID_IDirectSoundFXI3DL2Reverb8, (void **)&reverb);
				if (result < 0)
				{
#line 963 "\modules5\sound\pc\seffects.c"
					set_error_location(__FILE__, __LINE__, 0);
					error_printf("Failed to get reverberation object from sound buffer (%s)", get_dx_error_name(result));
				}
				result = reverb->lpVtbl->SetAllParameters(reverb, &sound_effects[effect].parameters.reverb);
				if (result < 0)
				{
#line 973 "\modules5\sound\pc\seffects.c"
					set_error_location(__FILE__, __LINE__, 0);
					error_printf("Failed to set sound reverberation parameters (%s)", get_dx_error_name(result));
				}
				break;
			}
		}
	}
}
