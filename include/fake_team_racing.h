#ifndef FAKE_TEAM_RACING_H
#define FAKE_TEAM_RACING_H

#include <common.h>



//////////////// GARAGE ////////////////

#define FTR_ADVENTURE_CHARACTER FAKE_CRASH

#define FTR_GARAGE_SLOT 7

#define FTR_GARAGE_STAT_BAR_LENGTH 13 // 13x6. Could try lower

#define FTR_GARAGE_CLASS_TEXT "CNK"

#define FTR_GARAGE_FAKE_CRASH_MODEL 1

#define FTR_GARAGE_BEACH_SCENE 1

// Beach coords
#define FTR_GARAGE_CRASH_POS   {-19553, 110, -386}
#define FTR_GARAGE_CRASH_ROT_Y 1743

#define FTR_GARAGE_KART_POS    {-19738, 110, -395}
#define FTR_GARAGE_KART_ROT_Y  2028

#define FTR_GARAGE_CAMERA_POS  {-19364, 260, -683}
#define FTR_GARAGE_CAMERA_ROT  {1960, 1604, 0} // x 0x800 = level

#define FTR_GARAGE_SELECT_FX   (0x1c + FTR_ADVENTURE_CHARACTER)
#define FTR_GARAGE_VOICE_BANK  (0x37 + FTR_ADVENTURE_CHARACTER)



//////////////// STATS ////////////////

#define FTR_SPEED_CLASS_STAT 10455 // 12300 x 0.85

#define FTR_ACCEL_SPEED_CLASS_STAT (FTR_SPEED_CLASS_STAT + 1275) // speed with 10 wumpa, not accel (13800 x 0.85)

#define FTR_ACCEL_CLASS_STAT 400 // actual accel

#define FTR_TURN_RATE 20

#define FTR_TURN_INPUT_DELAY 3500

#define FTR_DRIFT_TURN_BASE 4 // steering while drifting?

#define FTR_TURN_DECREASE_RATE 9080 // speed lost while steering

#define FTR_COLLISION_WEIGHT 200

#define FTR_SINGLE_TURBO_SPEED 512 // 1/4 of the default

#define FTR_SACRED_FIRE_SPEED 1024

#define FTR_JUMP_FORCE 4111 // default 4596

#define FTR_RESERVES_DRAIN_PERCENT 50

void FTR_ApplyDriverStats(struct Driver *driver);
int FTR_ReservesDrainMS(struct Driver *driver, int msPerFrame);
void FTR_Garage_SilenceOtherBays(void);
u32 FTR_Garage_FilterFX(u32 soundId, int bay);
void FTR_Garage_LoadVoiceBank(void);
void FTR_Garage_SwapInFakeCrash(struct Instance *instance);
void FTR_Garage_AnimateFakeCrash(struct Instance *instance);
struct Level *FTR_Garage_BuildBeachLevel(struct Level *garage);
void FTR_Garage_OverrideVisInstances(struct CameraDC *cDC);
void FTR_Garage_OverrideCamera(SVec3 *pos, SVec3 *rot);
int FTR_Garage_OwnsLevelSpan(u32 ptr, u32 size);

#endif