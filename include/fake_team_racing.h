#ifndef FAKE_TEAM_RACING_H
#define FAKE_TEAM_RACING_H

#include <common.h>



//////////////// GARAGE ////////////////

#define FTR_ADVENTURE_CHARACTER FAKE_CRASH

#define FTR_GARAGE_SLOT 7

#define FTR_GARAGE_STAT_BAR_LENGTH 13 // 13x6. Could try lower

#define FTR_GARAGE_CLASS_TEXT "CNK"

#define FTR_GARAGE_FAKE_CRASH_MODEL 1



//////////////// STATS ////////////////

#define FTR_SPEED_CLASS_STAT 12300

#define FTR_ACCEL_SPEED_CLASS_STAT (FTR_SPEED_CLASS_STAT + 1500) // speed with 10 wumpa, not accel

#define FTR_ACCEL_CLASS_STAT 400 // actual accel

#define FTR_TURN_RATE 20

#define FTR_TURN_INPUT_DELAY 3500

#define FTR_DRIFT_TURN_BASE 4 // steering while drifting?

#define FTR_TURN_DECREASE_RATE 9080 // speed lost while steering

#define FTR_COLLISION_WEIGHT 200

void FTR_ApplyDriverStats(struct Driver *driver);
void FTR_Garage_SilenceOtherBays(void);
void FTR_Garage_SwapInFakeCrash(struct Instance *instance);
void FTR_Garage_AnimateFakeCrash(struct Instance *instance);

#endif