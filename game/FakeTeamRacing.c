#include <common.h>
#include <fake_team_racing.h>

void FTR_ApplyDriverStats(struct Driver *driver)
{
	if (GAME_CHARACTER_IDS[driver->driverID] != FTR_ADVENTURE_CHARACTER)
	{
		return;
	}

	driver->const_Speed_ClassStat = FTR_SPEED_CLASS_STAT;
	driver->const_AccelSpeed_ClassStat = FTR_ACCEL_SPEED_CLASS_STAT;
	driver->const_Accel_ClassStat = FTR_ACCEL_CLASS_STAT;
	driver->const_TurnRate = FTR_TURN_RATE;
	driver->const_TurnInputDelay = FTR_TURN_INPUT_DELAY;
	driver->const_DriftTurnBase = FTR_DRIFT_TURN_BASE;
	driver->const_TurnDecreaseRate = FTR_TURN_DECREASE_RATE;
	driver->const_CollisionWeight = FTR_COLLISION_WEIGHT;
	driver->const_SingleTurboSpeed = FTR_SINGLE_TURBO_SPEED;
	driver->const_SacredFireSpeed = FTR_SACRED_FIRE_SPEED;
	driver->const_JumpForce = FTR_JUMP_FORCE;
}

int FTR_ReservesDrainMS(struct Driver *driver, int msPerFrame)
{
	if (GAME_CHARACTER_IDS[driver->driverID] != FTR_ADVENTURE_CHARACTER)
	{
		return msPerFrame;
	}

	return msPerFrame * FTR_RESERVES_DRAIN_PERCENT / 100;
}

void FTR_Garage_SilenceOtherBays(void)
{
	int i;

	for (i = 0; i < 8; i++)
	{
		struct GarageFX *garageSounds = &GAME_GARAGE_SOUND_POOL[i];

		if (i == FTR_GARAGE_SLOT)
		{
			continue;
		}

		garageSounds->gsp_curr = GSP_GONE;
		garageSounds->gsp_prev = GSP_GONE;
		garageSounds->volume = 0;
		OtherFX_RecycleMute(&garageSounds->soundIDCount);
	}
}

// Pura sounds
enum
{
	FTR_PURA_SELECT_FX = 0x1c + PURA,
	FTR_PURA_LANDING_FX = 0xf2,
};

u32 FTR_Garage_FilterFX(u32 soundId, int bay)
{
	if (bay != FTR_GARAGE_SLOT)
	{
		return soundId;
	}

	switch (soundId)
	{
	case FTR_PURA_LANDING_FX:
		return 0;
	case FTR_PURA_SELECT_FX:
		return FTR_GARAGE_SELECT_FX;
	default:
		return soundId;
	}
}

void FTR_Garage_LoadVoiceBank(void)
{
	struct Bank bank;
	u16 spuIndex;

	if (GAME_AUDIO_ENABLED == 0)
	{
		return;
	}

	spuIndex = sdata->howl_metaOtherFX[FTR_GARAGE_SELECT_FX].spuIndex;
	if (GAME_HOWL_SPU_ADDRS[spuIndex].spuAddr != 0)
	{
		return;
	}

	if (Bank_Load(FTR_GARAGE_VOICE_BANK, &bank) == 0)
	{
		return;
	}

	while (Bank_AssignSpuAddrs() == 0)
	{
	}
}

////////////////// Garage Anim //////////////////

enum
{
	FTR_DANCE_MODEL_BIG_INDEX = BI_DANCEMODELWIN + FTR_ADVENTURE_CHARACTER * LOAD_PODIUM_MODEL_FILE_STRIDE,
	FTR_PODIUM_VRM_BIG_INDEX = BI_PODIUMVRMS,
	FTR_DANCE_MODEL_BUFFER_BYTES = 0x22000,
	FTR_PODIUM_VRM_BUFFER_BYTES = 0x39000,
	FTR_TPAGE_XY_MASK = 0x1f,
	FTR_COPY_BUFFER_HALFWORDS = 16 * 32,
};

struct FtrTexelBlock
{
	s16 srcX, srcY, w, h;
	s16 dstX, dstY;
};

struct FtrClutMove
{
	s16 srcX, srcY;
	s16 dstX, dstY;
};

#if FTR_GARAGE_BEACH_SCENE
static const struct FtrTexelBlock s_ftrTexelBlocks[] = {
    {872, 0, 8, 32, 768, 96},
    {512, 32, 16, 16, 776, 96},
    {700, 48, 4, 32, 792, 96},
    {700, 112, 4, 32, 796, 96},
};

static const struct FtrClutMove s_ftrClutMoves[] = {
    {528, 169, 832, 0}, {528, 253, 832, 1}, {528, 254, 832, 2}, {544, 181, 832, 3}, {544, 182, 832, 4}, {544, 183, 832, 5}, {544, 184, 832, 6},
};

static const struct FtrTexelBlock s_ftrKartTexelBlocks[] = {
    {576, 256, 64, 186, 512, 0},
    {640, 344, 64, 168, 576, 0},
    {960, 272, 64, 240, 640, 0},
    {785, 384, 44, 128, 704, 0},
    {952, 480, 8, 32, 704, 128},
    {742, 432, 16, 16, 704, 160},
    {832, 352, 60, 96, 768, 0},
};
#else
static const struct FtrTexelBlock s_ftrTexelBlocks[] = {
    {872, 0, 8, 32, 960, 256},
    {512, 32, 16, 16, 968, 256},
    {700, 48, 4, 32, 1008, 256},
    {700, 112, 4, 32, 1012, 256},
};

static const struct FtrClutMove s_ftrClutMoves[] = {
    {528, 169, 992, 256}, {528, 253, 992, 257}, {528, 254, 992, 258}, {544, 181, 992, 259},
    {544, 182, 992, 260}, {544, 183, 992, 261}, {544, 184, 992, 262},
};
#endif

#define FTR_ARRAY_COUNT(a) ((int)(sizeof(a) / sizeof((a)[0])))

static u32 s_ftrDanceModelBuffer[FTR_DANCE_MODEL_BUFFER_BYTES / sizeof(u32)];
static u32 s_ftrPodiumVrmBuffer[FTR_PODIUM_VRM_BUFFER_BYTES / sizeof(u32)];
static struct Model *s_ftrGarageModel;

static const struct FtrTexelBlock *FTR_FindTexelBlock(const struct FtrTexelBlock *blocks, int count, int x, int y)
{
	int i;

	for (i = 0; i < count; i++)
	{
		const struct FtrTexelBlock *b = &blocks[i];

		if ((x >= b->srcX) && (x < b->srcX + b->w) && (y >= b->srcY) && (y < b->srcY + b->h))
		{
			return b;
		}
	}

	return NULL;
}

static const struct FtrClutMove *FTR_FindClutMove(u16 clut)
{
	int x = (clut & 0x3f) * 16;
	int y = (clut >> 6) & 0x1ff;
	int i;

	for (i = 0; i < FTR_ARRAY_COUNT(s_ftrClutMoves); i++)
	{
		if ((s_ftrClutMoves[i].srcX == x) && (s_ftrClutMoves[i].srcY == y))
		{
			return &s_ftrClutMoves[i];
		}
	}

	return NULL;
}

static void FTR_RemapLayout(struct TextureLayout *t, const struct FtrTexelBlock *blocks, int blockCount, b32 remapClut)
{
	u8 *us[4] = {&t->u0, &t->u1, &t->u2, &t->u3};
	u8 *vs[4] = {&t->v0, &t->v1, &t->v2, &t->v3};
	int tpX = (t->tpage & 0xf) * 64;
	int tpY = (t->tpage & 0x10) ? 256 : 0;
	const struct FtrTexelBlock *block = FTR_FindTexelBlock(blocks, blockCount, tpX + (t->u0 >> 2), tpY + t->v0);
	const struct FtrClutMove *clutMove = remapClut ? FTR_FindClutMove(t->clut) : NULL;
	int newTpX;
	int newTpY;
	int i;

	if (clutMove != NULL)
	{
		t->clut = (u16)((clutMove->dstY << 6) | (clutMove->dstX >> 4));
	}

	if (block == NULL)
	{
		return;
	}

	newTpX = block->dstX & ~63;
	newTpY = block->dstY & ~255;

	for (i = 0; i < 4; i++)
	{
		int x = tpX + (*us[i] >> 2) + (block->dstX - block->srcX);
		int y = tpY + *vs[i] + (block->dstY - block->srcY);
		*us[i] = (u8)(((x - newTpX) << 2) | (*us[i] & 3));
		*vs[i] = (u8)(y - newTpY);
	}

	t->tpage = (u16)((t->tpage & ~FTR_TPAGE_XY_MASK) | (newTpX >> 6) | ((newTpY >> 8) << 4));
}

static void FTR_RemapModel(struct Model *model, const struct FtrTexelBlock *blocks, int blockCount, b32 remapClut)
{
	int h;

	for (h = 0; h < model->numHeaders; h++)
	{
		struct TextureLayout **p = model->headers[h].ptrTexLayout;
		u8 *firstLayout;

		if (p == NULL)
		{
			continue;
		}

		firstLayout = (u8 *)p[0];
		for (; (u8 *)p < firstLayout; p++)
		{
			if ((u8 *)*p < firstLayout)
			{
				firstLayout = (u8 *)*p;
			}
			FTR_RemapLayout(*p, blocks, blockCount, remapClut);
		}
	}
}

static void FTR_Garage_LoadFakeCrashModel(void)
{
	u16 savedSlotFlags;
	u32 size;

	savedSlotFlags = data.currSlot.flags;
	s_ftrGarageModel = LOAD_DramFile(sdata->ptrBigfile1, FTR_DANCE_MODEL_BIG_INDEX, s_ftrDanceModelBuffer, &size, -1);
	LOAD_ReadFile_ex(sdata->ptrBigfile1, LT_GETADDR, FTR_PODIUM_VRM_BIG_INDEX, s_ftrPodiumVrmBuffer, &size, NULL);
	data.currSlot.flags = savedSlotFlags;

	FTR_RemapModel(s_ftrGarageModel, s_ftrTexelBlocks, FTR_ARRAY_COUNT(s_ftrTexelBlocks), 1);

	s_ftrGarageModel->id = STATIC_PURASELECT;
}

static void FTR_CopyVramRect(int srcX, int srcY, int w, int h, int dstX, int dstY)
{
	struct VramHeader *vh = (struct VramHeader *)((u8 *)s_ftrPodiumVrmBuffer + 8);
	const u16 *pixels = (const u16 *)VRAMHEADER_GETPIXLES(vh);
	union
	{
		u32 words[FTR_COPY_BUFFER_HALFWORDS / 2];
		u16 halfwords[FTR_COPY_BUFFER_HALFWORDS];
	} copy;
	RECT rect;
	int row;

	for (row = 0; row < h; row++)
	{
		memcpy(&copy.halfwords[row * w], &pixels[(srcY - vh->rect.y + row) * vh->rect.w + (srcX - vh->rect.x)], (size_t)w * sizeof(u16));
	}

	rect.x = (s16)dstX;
	rect.y = (s16)dstY;
	rect.w = (s16)w;
	rect.h = (s16)h;
	LoadImage(&rect, copy.words);
}

static void FTR_Garage_UploadFakeCrashTextures(void)
{
	int i;

	for (i = 0; i < FTR_ARRAY_COUNT(s_ftrTexelBlocks); i++)
	{
		const struct FtrTexelBlock *b = &s_ftrTexelBlocks[i];
		FTR_CopyVramRect(b->srcX, b->srcY, b->w, b->h, b->dstX, b->dstY);
	}

	for (i = 0; i < FTR_ARRAY_COUNT(s_ftrClutMoves); i++)
	{
		const struct FtrClutMove *c = &s_ftrClutMoves[i];
		FTR_CopyVramRect(c->srcX, c->srcY, 16, 1, c->dstX, c->dstY);
	}
}

void FTR_Garage_SwapInFakeCrash(struct Instance *instance)
{
#if FTR_GARAGE_FAKE_CRASH_MODEL
	if ((instance->model->id != STATIC_PURASELECT) || (instance->model == s_ftrGarageModel))
	{
		return;
	}

	if (s_ftrGarageModel == NULL)
	{
		FTR_Garage_LoadFakeCrashModel();
	}

	FTR_Garage_UploadFakeCrashTextures();

	instance->model = s_ftrGarageModel;
	instance->animIndex = 0;
	instance->animFrame = 0;
#else
	(void)instance;
#endif
}

void FTR_Garage_AnimateFakeCrash(struct Instance *instance)
{
	static int danceFrame;

	if ((s_ftrGarageModel == NULL) || (instance->model != s_ftrGarageModel))
	{
		return;
	}

	danceFrame = (danceFrame + 1) % INSTANCE_GetNumAnimFrames(instance, 0);
	instance->animIndex = 0;
	instance->animFrame = (s16)danceFrame;
}

////////////////// Garage Beach //////////////////

#if FTR_GARAGE_BEACH_SCENE

static u8 *s_ftrBeachLevBuffer;
static u32 s_ftrBeachLevBytes;
static u8 *s_ftrBeachPtrBuffer;
static u8 *s_ftrBeachVrmBuffer;
static struct InstDef *s_ftrCrashInstDef;
static struct InstDef *s_ftrKartInstDef;
static struct Instance *s_ftrVisibleInstances[3];

static void *FTR_ReadBigfile(int index, u8 **buffer)
{
	struct BigEntry *entry = BIG_GETENTRY((struct BigHeader *)((char *)sdata->ptrBigfile1 + index * sizeof(struct BigEntry)));
	u32 bytes = ((u32)entry->size + 0x7ff) & ~0x7ffu;

	free(*buffer);
	*buffer = (u8 *)malloc(bytes);
	return *buffer;
}

static struct InstDef *FTR_FindInstDef(struct Level *level, const char *name)
{
	u32 i;

	for (i = 0; i < level->numInstances; i++)
	{
		if (strcmp(level->ptrInstDefs[i].name, name) == 0)
		{
			return &level->ptrInstDefs[i];
		}
	}

	return NULL;
}

static void FTR_PlaceInstDef(struct InstDef *instDef, const s16 *pos, s16 rotY)
{
	if (instDef == NULL)
	{
		return;
	}

	instDef->pos.x = pos[0];
	instDef->pos.y = pos[1];
	instDef->pos.z = pos[2];
	instDef->rot.x = 0;
	instDef->rot.y = rotY;
	instDef->rot.z = 0;
}

struct Level *FTR_Garage_BuildBeachLevel(struct Level *garage)
{
	static const s16 crashPos[3] = FTR_GARAGE_CRASH_POS;
	static const s16 kartPos[3] = FTR_GARAGE_KART_POS;
	struct DramPointerMap *ptrMap;
	struct Level *beach;
	u16 savedSlotFlags;
	u32 size;
	int levIndex = LOAD_GetBigfileIndex(N_SANITY_BEACH, sdata->levelLOD, LVI_LEV);
	int ptrIndex = LOAD_GetBigfileIndex(N_SANITY_BEACH, sdata->levelLOD, LVI_PTR);
	int vrmIndex = LOAD_GetBigfileIndex(N_SANITY_BEACH, sdata->levelLOD, LVI_VRAM);
	int i;

	savedSlotFlags = data.currSlot.flags;
	beach = LOAD_DramFile(sdata->ptrBigfile1, levIndex, FTR_ReadBigfile(levIndex, &s_ftrBeachLevBuffer), &size, -1);
	s_ftrBeachLevBytes = size;
	ptrMap = LOAD_ReadFile_ex(sdata->ptrBigfile1, LT_SETADDR, ptrIndex, FTR_ReadBigfile(ptrIndex, &s_ftrBeachPtrBuffer), &size, NULL);
	LOAD_RunPtrMap((char *)beach, DRAM_GETOFFSETS(ptrMap), ptrMap->numBytes >> DRAM_POINTER_MAP_WORD_SHIFT);

	beach->numInstances = garage->numInstances;
	beach->ptrInstDefs = garage->ptrInstDefs;
	beach->ptrInstDefPtrArray = garage->ptrInstDefPtrArray;
	beach->numModels = garage->numModels;
	beach->ptrModelsPtrArray = garage->ptrModelsPtrArray;
	beach->ptrSpawnType1 = garage->ptrSpawnType1;

	s_ftrCrashInstDef = FTR_FindInstDef(garage, "puraselect");
	s_ftrKartInstDef = FTR_FindInstDef(garage, "selectkartpura");
	FTR_PlaceInstDef(s_ftrCrashInstDef, crashPos, FTR_GARAGE_CRASH_ROT_Y);
	FTR_PlaceInstDef(s_ftrKartInstDef, kartPos, FTR_GARAGE_KART_ROT_Y);

	// the beach VRM overwrites the kart's texels, so move them first
	if (s_ftrKartInstDef != NULL)
	{
		for (i = 0; i < FTR_ARRAY_COUNT(s_ftrKartTexelBlocks); i++)
		{
			const struct FtrTexelBlock *b = &s_ftrKartTexelBlocks[i];
			RECT16 rect = {b->srcX, b->srcY, b->w, b->h};
			MoveImage(&rect, b->dstX, b->dstY);
		}
		FTR_RemapModel(s_ftrKartInstDef->model, s_ftrKartTexelBlocks, FTR_ARRAY_COUNT(s_ftrKartTexelBlocks), 0);
	}

	LOAD_VramFile(sdata->ptrBigfile1, vrmIndex, FTR_ReadBigfile(vrmIndex, &s_ftrBeachVrmBuffer), &size, -1);
	data.currSlot.flags = savedSlotFlags;

	return beach;
}

void FTR_Garage_OverrideVisInstances(struct CameraDC *cDC)
{
	int n = 0;

	if ((GAME_TRACKER->levelID != ADVENTURE_GARAGE) || (s_ftrCrashInstDef == NULL) || (s_ftrKartInstDef == NULL))
	{
		return;
	}

	if (s_ftrCrashInstDef->ptrInstance != NULL)
	{
		s_ftrVisibleInstances[n++] = s_ftrCrashInstDef->ptrInstance;
	}
	if (s_ftrKartInstDef->ptrInstance != NULL)
	{
		s_ftrVisibleInstances[n++] = s_ftrKartInstDef->ptrInstance;
	}
	s_ftrVisibleInstances[n] = NULL;

	cDC->visInstSrc = s_ftrVisibleInstances;
}

int FTR_Garage_OwnsLevelSpan(u32 ptr, u32 size)
{
	u32 start = (u32)s_ftrBeachLevBuffer;

	return (GAME_TRACKER->levelID == ADVENTURE_GARAGE) && (start != 0) && (ptr >= start) && (ptr + size <= start + s_ftrBeachLevBytes);
}

void FTR_Garage_OverrideCamera(SVec3 *pos, SVec3 *rot)
{
	static const s16 camPos[3] = FTR_GARAGE_CAMERA_POS;
	static const s16 camRot[3] = FTR_GARAGE_CAMERA_ROT;

	pos->x = camPos[0];
	pos->y = camPos[1];
	pos->z = camPos[2];
	rot->x = camRot[0];
	rot->y = camRot[1];
	rot->z = camRot[2];
}

#else

struct Level *FTR_Garage_BuildBeachLevel(struct Level *garage)
{
	return garage;
}

int FTR_Garage_OwnsLevelSpan(u32 ptr, u32 size)
{
	(void)ptr;
	(void)size;
	return 0;
}

void FTR_Garage_OverrideVisInstances(struct CameraDC *cDC)
{
	(void)cDC;
}

void FTR_Garage_OverrideCamera(SVec3 *pos, SVec3 *rot)
{
	(void)pos;
	(void)rot;
}

#endif
