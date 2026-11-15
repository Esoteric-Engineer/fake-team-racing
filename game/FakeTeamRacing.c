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

#define FTR_ARRAY_COUNT(a) ((int)(sizeof(a) / sizeof((a)[0])))

static u32 s_ftrDanceModelBuffer[FTR_DANCE_MODEL_BUFFER_BYTES / sizeof(u32)];
static u32 s_ftrPodiumVrmBuffer[FTR_PODIUM_VRM_BUFFER_BYTES / sizeof(u32)];
static struct Model *s_ftrGarageModel;

static const struct FtrTexelBlock *FTR_FindTexelBlock(int x, int y)
{
	int i;

	for (i = 0; i < FTR_ARRAY_COUNT(s_ftrTexelBlocks); i++)
	{
		const struct FtrTexelBlock *b = &s_ftrTexelBlocks[i];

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

static void FTR_RemapLayout(struct TextureLayout *t)
{
	u8 *us[4] = {&t->u0, &t->u1, &t->u2, &t->u3};
	u8 *vs[4] = {&t->v0, &t->v1, &t->v2, &t->v3};
	int tpX = (t->tpage & 0xf) * 64;
	int tpY = (t->tpage & 0x10) ? 256 : 0;
	const struct FtrTexelBlock *block = FTR_FindTexelBlock(tpX + (t->u0 >> 2), tpY + t->v0);
	const struct FtrClutMove *clutMove = FTR_FindClutMove(t->clut);
	int newTpX = block->dstX & ~63;
	int newTpY = block->dstY & ~255;
	int i;

	for (i = 0; i < 4; i++)
	{
		int x = tpX + (*us[i] >> 2) + (block->dstX - block->srcX);
		int y = tpY + *vs[i] + (block->dstY - block->srcY);
		*us[i] = (u8)(((x - newTpX) << 2) | (*us[i] & 3));
		*vs[i] = (u8)(y - newTpY);
	}

	t->tpage = (u16)((t->tpage & ~FTR_TPAGE_XY_MASK) | (newTpX >> 6) | ((newTpY >> 8) << 4));
	t->clut = (u16)((clutMove->dstY << 6) | (clutMove->dstX >> 4));
}

static void FTR_Garage_LoadFakeCrashModel(void)
{
	struct TextureLayout **p;
	u8 *firstLayout;
	u16 savedSlotFlags;
	u32 size;

	savedSlotFlags = data.currSlot.flags;
	s_ftrGarageModel = LOAD_DramFile(sdata->ptrBigfile1, FTR_DANCE_MODEL_BIG_INDEX, s_ftrDanceModelBuffer, &size, -1);
	LOAD_ReadFile_ex(sdata->ptrBigfile1, LT_GETADDR, FTR_PODIUM_VRM_BIG_INDEX, s_ftrPodiumVrmBuffer, &size, NULL);
	data.currSlot.flags = savedSlotFlags;

	p = s_ftrGarageModel->headers[0].ptrTexLayout;
	firstLayout = (u8 *)p[0];
	for (; (u8 *)p < firstLayout; p++)
	{
		if ((u8 *)*p < firstLayout)
		{
			firstLayout = (u8 *)*p;
		}
		FTR_RemapLayout(*p);
	}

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