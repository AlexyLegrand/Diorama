#ifndef SFX_H
#define SFX_H

#include <stdbool.h>

typedef enum {
    SFX_STEP,
    SFX_CLIMB,
    SFX_PUSH_START,
    SFX_CRANK,
    SFX_VICTORY,
    SFX_BUMP,
    SFX_CRATE_LAND,
    SFX_CRANK_TURN,
    SFX_PLATFORM_STOP,
    SFX_SEED_COLLECT,
    SFX_UI_MOVE,
    SFX_UI_CONFIRM,
    SFX_UI_BACK,
    SFX_UI_VOLUME,
    SFX_UI_KEY_BOUND,
    SFX_UI_ENTRANCE,
    SFX_UI_LOCKED,
    SFX_UI_TRANSITION,
    SFX_UI_RESTART,
    SFX_UI_UNLOCK,
    SFX_ROCKET_LAUNCH,
    SFX_COLLECTIBLE,
    SFX_BIRD,
    SFX_PLATE_DOWN,
    SFX_PLATE_UP,
    SFX_BLOCK_MOVE,
    SFX_HURT,
    SFX_BURR_TURN,
    SFX_BURR_POOF,
    SFX_PETAL,
    SFX_CHALLENGE,
    SFX_COUNT
} Sfx;

typedef enum {
    SFX_LOOP_CRATE,
    SFX_LOOP_PLATFORM,
    SFX_LOOP_SEED,
    SFX_LOOP_ICE_SLIDE,
    SFX_LOOP_COUNT
} SfxLoop;

void sfx_load(void);

void sfx_unload(void);

void sfx_play(Sfx sfx);

/* Same, with a pitch factor (1.0 = normal); used by the petal chime. */
void sfx_play_pitch(Sfx sfx, float pitch);

/* Snow footsteps (step_ice_N.mp3) replace the normal ones while enabled; ignored if the files are missing. */
void sfx_set_snow_steps(bool enabled);

void sfx_loop(SfxLoop loop, float target);

#endif
