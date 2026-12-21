#include "ninja.h"
#include <Chao.h>
#include <ninja_functions.h>
#include <al_texlist.h>
#include <d3d9.h>
#include "BrightFix/structs.h"
#include "BrightFix/brightfixapi.h"
#include <usercall.h>
#include <d3d9.h>
#include <al_modelcontainer.h>
#include <al_sandhole.h>
#include <ui/al_tween.h>
#include <al_speechbubble.h>
#include <al_draw.h>
#include <ui/al_ortho.h>
#include <al_parts.h>
#include <rendertarget.h>
#include "util.h"

enum {
	SPEECH_MD_SPAWN = 0,
	SPEECH_MD_TIMER,
	SPEECH_MD_DIE,
};

struct speechwk {
	Uint32 Flags;
	Uint8 Mode;

	task* pChao;
	NJS_CNK_OBJECT* pCnkObj;
	NJS_TEXLIST* pTexlist;
	NJS_POINT3 Center;
	float Radius;

	float Scale;
	int SpawnTimer;
	int AliveTimer;
	eSpeechPos Position;
};

#define GET_SPEECHWK(tp) ((speechwk*)(tp->awp))

enum {
	SPEECH_BUBBLE_TRANSLATE = BIT_0,
	SPEECH_BUBBLE_ROTATION = BIT_1,
	SPEECH_BUBBLE_SCALE = BIT_2,
	SPEECH_BUBBLE_SKIP_PER_INDEX = BIT_3, // 2 * index
	SPEECH_BUBBLE_USE_TEXPAIR = BIT_4
};

// bit hacked on, but if some entries require a different texlist i use this pair thing
struct speech_bubble_entry_objtex_pair {
	NJS_CNK_OBJECT* pObj;
	NJS_TEXLIST* pTex;
};

struct speech_bubble_entry {
	Uint32 Category;

	// if these are not specified, use ObjectRegistry (fruits, hats, accessories, etc)
	NJS_CNK_OBJECT** pObjList; // optional
	NJS_TEXLIST* pTexlist; // optional

	speech_bubble_entry_objtex_pair* pPairs;

	Uint32 Flags;

	NJS_CNK_OBJECT* GetObj(size_t kind) const {
		if (Flags & SPEECH_BUBBLE_SKIP_PER_INDEX) kind *= 2;

		if (pObjList) {
			return pObjList[kind];
		}
		
		return ObjectRegistry::Get(Category)->GetObj(kind);
	}

	NJS_TEXLIST* GetTexlist(size_t kind) const {
		if (pTexlist) {
			return pTexlist;
		}
		
		if (Flags & SPEECH_BUBBLE_SKIP_PER_INDEX) kind *= 2;

		return ObjectRegistry::Get(Category)->GetTex(kind);
	}
};

static NJS_CNK_OBJECT DrumFix = {
	NJD_EVAL_UNIT_POS | NJD_EVAL_UNIT_ANG | NJD_EVAL_UNIT_SCL,
	((NJS_CNK_OBJECT*)0x11C62C4)->model
};

extern NJS_CNK_OBJECT object_alo_accordion;
extern NJS_CNK_OBJECT object_alo_guitar;
static NJS_CNK_OBJECT* MusicObjList[] = {
	(NJS_CNK_OBJECT*)0x11C5B3C, // bell
	(NJS_CNK_OBJECT*)0x11C7A9C, // castanas or whatever they're called
	(NJS_CNK_OBJECT*)0x11C8964, // cymbal
	&DrumFix,				// drum
	(NJS_CNK_OBJECT*)0x11C73A4, // flute
	(NJS_CNK_OBJECT*)0x11C505C, // maracas
	(NJS_CNK_OBJECT*)0x11C830C, // trumpet
	(NJS_CNK_OBJECT*)0x11C9AE4, // 
};

static speech_bubble_entry_objtex_pair MusicObjListCWE[] = {
	{&object_alo_guitar, texlist_cwe_object},
	{&object_alo_accordion, &AL_TOY_TEXLIST}
};

static speech_bubble_entry SpeechEntries[NB_SPEECH_ENTRY] = {
	[SPEECH_BUBBLE_CHAO] = {0,  NULL, NULL, NULL, 0},
	[SPEECH_BUBBLE_FRUIT] = {ALW_CATEGORY_FRUIT, NULL, NULL, NULL, 0},
	[SPEECH_BUBBLE_ACCESSORY] = {ALW_CATEGORY_ACCESSORY, NULL, NULL, NULL, 0},
	[SPEECH_BUBBLE_MASK] = {ALW_CATEGORY_MASK, NULL, NULL, NULL, 0},
	[SPEECH_BUBBLE_SPECIAL] = {ALW_CATEGORY_SPECIAL, NULL, NULL, NULL, 0},
	[SPEECH_BUBBLE_MEDAL] = {0, pLargeMedalObjectList, (NJS_TEXLIST*)0x1366AD4, NULL, 0},
	[SPEECH_BUBBLE_LTOY] = {0, (NJS_CNK_OBJECT**)0x0136184C, &AL_TOY_TEXLIST, NULL, 0},
	[SPEECH_BUBBLE_STOY] = {0, (NJS_CNK_OBJECT**)0x1361888, &AL_TOY_TEXLIST, NULL, SPEECH_BUBBLE_SKIP_PER_INDEX},
	[SPEECH_BUBBLE_MUSIC] = {0, MusicObjList, &AL_TOY_TEXLIST, NULL, 0},
	[SPEECH_BUBBLE_MUSIC_CWE] = {0, NULL, NULL, MusicObjListCWE, 0},
	[SPEECH_BUBBLE_COCOON] = {0, (NJS_CNK_OBJECT**)GetDataDllProcAddr("MayuObjectList"), &AL_BODY, NULL, 0}
};

#pragma region Mock Chao

// This is a very "minimal" chao task, set up to have just enough to render a chao without issues

FunctionPointer(void, AL_ShapeInit, (task* tp), 0x0056C9D0);

static ASM_FUNC void AL_FaceInit(task* tp) {
	ASM_PUSH( ebx );
	ASM_MOVE( ebx, ASM_ESP(1+0+1) ); // a1

    // call
    ASM_CALL_R( edx, 0x539F90 );

	ASM_POP(ebx);

    // return
    ASM_RET( 0 );
}

static ASM_FUNC void AL_MotionInit(task* tp) {
	ASM_MOVE( eax, ASM_ESP(1+0+0) ); // a1

    // call
    ASM_CALL_R( edx, 0x0055C370 );

    // return
    ASM_RET( 0 );
}

static ASM_FUNC void MotionControl(MOTION_CTRL* motion) {
	ASM_PUSH( esi );

    // arguments
    ASM_MOVE( esi, ASM_ESP(1+0+1) ); // a1

	 // call
    ASM_CALL_R( edx, 0x007938D0 );

    // restore regs
    ASM_POP( esi );

    // return
    ASM_RET( 0 );
}

static task* AL_SpeechBubble_CreateMockChao(CHAO_SAVE_INFO* chaoData) {
	task* pChao = CreateElementalTask(0, LEV_4, [](task*) {}, "MockChao");

	pChao->dest = ChaoDestructor;

	chaowk* work = (chaowk*)syMalloc(sizeof(chaowk) + sizeof(chaowk_cwe), __FILE__, __LINE__);
	memset(work, 0, sizeof(chaowk) + sizeof(chaowk_cwe));

	pChao->twp = (taskwk*)work;

	work->pParamGC = (CHAO_PARAM_GC*)ALLOC(CHAO_SAVE_INFO);
	work->IsParamCopy = TRUE;
	memcpy(work->pParamGC, chaoData, sizeof(CHAO_SAVE_INFO));

	AL_MotionInit(pChao);
	AL_ShapeInit(pChao);
	AL_FaceInit(pChao);
	sub_566B80(pChao);
	AL_ChaoAccessoryConversion(GET_CWEPARAM(pChao));
	AL_ChaoAccessoryMainCheck(pChao);
	
	AL_SetMotionLink(pChao, 0);
	MotionControl(&work->MotionCtrl);

	return pChao;
}
#pragma endregion

static void AL_SpeechBubble_CalculateChaoBounds(task* pChao, NJS_POINT3& center, float& radius) {
	radius = CalcMaxRadiusMesh(
		(NJS_CNK_OBJECT*)GET_CHAOWK(pChao)->Shape.CurrObjectList[AL_PART_HEAD], 
		center
	);
}

static void AL_SpeechBubble_RenderChao(task* tp) {
	auto work = GET_SPEECHWK(tp);
	task* pChao = work->pChao;

	OrthoScreenTranslate(
		320 - work->Center.x,
		240 - work->Center.y,
		20.f / work->Radius
	);

	OnlyDrawHeadChao(pChao);
}

static void AL_SpeechBubble_RenderItem(task* tp) {
	auto work = GET_SPEECHWK(tp);

	OrthoScreenTranslate(
		320 - work->Center.x, 
		240 - work->Center.y, 
		8.f / work->Radius
	);

	njSetTexture(work->pTexlist);
	chCnkDrawObject(work->pCnkObj);
}

// the 2D rendering function I use for the speechbox sets the rendering texture inside of it
// so this is a hacky way to set the necessary parameter to a dummy struct
// the TextureData is a MagicSDK texture, the only thing read by the rendering function is the directx texture pointer
static void SetTextureRenderTargetHack() {
	static NJS2_TEXSURFACE texsurface = { 0 };
	static TextureData texData = { 0 };

	texData.D3DTexture = GetRenderTarget();
	texsurface.Type = 0x0;
	texsurface.pSurface = (Uint32*)&texData;

	_nj_curr_ctx_->texsurface = &texsurface;
}

static NJS_POINT3 AL_SpeechBubble_GetPosition(task* pChao, eSpeechPos position) {
	NJS_POINT3 viewPosition;

	switch (position) {
		case SPEECH_POS_LEFT:
			sub_426CC0(_nj_current_matrix_ptr_, &viewPosition, &GET_CHAOWK(pChao)->Shape.HeadPos, 0);
			viewPosition.x += -3;
			break;
		case SPEECH_POS_RIGHT:
			sub_426CC0(_nj_current_matrix_ptr_, &viewPosition, &GET_CHAOWK(pChao)->Shape.HeadPos, 0);
			viewPosition.x += 3;
			break;
		case SPEECH_POS_TOP:
			sub_426CC0(_nj_current_matrix_ptr_, &viewPosition, &GET_CHAOWK(pChao)->Icon.Pos, 0);
			break;
	}
	
	viewPosition.y += 1.5f;

	return viewPosition;
}

static void AL_SpeechBubbleDisplayRenderTarget(task *tp) {
	auto work = GET_SPEECHWK(tp);

	auto backupLight = LightsGC[10];
	LightsGC[10].SomeFlag = 1;
	LightsGC[10].ambientReg = { 0.75f, 0.75f, 0.75f };
	LightsGC[10].lightColor = { 1, 1, 1 };
	LightsGC[10].direction = { 0,0,-1 };

	SetShaderType(1);
	SetMaterial(1, 1, 1, 1);

	StartRenderTarget();
	
	njPushUnitMatrix();

	DoLighting(10);
	LoadNewShaders();
	OrthoDrawBegin();

	if (work->pChao) {
		AL_SpeechBubble_RenderChao(tp);
	}
	else {
		AL_SpeechBubble_RenderItem(tp);
	}

	OrthoDrawEnd();
	CancelNewShaders();
	njPopMatrixEx();
	StopRenderTarget();

	SetMaterial(0, 0, 0, 0);
	LightsGC[10] = backupLight;
}

const static NJS_TEXTURE_VTX SpeechBubbleTex[4] = {
	{ -1,  1.0, 0, 0, 0, 0xFFFFFFFF },
	{ -1, -1.0, 0, 0, 1, 0xFFFFFFFF },
	{  1,  1.0, 0, 1, 0, 0xFFFFFFFF },
	{  1, -1.0, 0, 1, 1, 0xFFFFFFFF }
};

static void AL_SpeechBubbleDisplayer(task* tp) {
	auto work = GET_SPEECHWK(tp);
	const float scl = work->Scale;
	NJS_POINT3 position = AL_SpeechBubble_GetPosition(tp->ptp, work->Position);

	AL_SpeechBubbleDisplayRenderTarget(tp);

	SetShaderType(0);

	njPushUnitMatrix();
	njSetTexture(texlist_cwe_social);

	njTranslateEx(&position);
	njScale(NULL, scl, scl, 1);

	njPushMatrixEx();
	float flip = 1;
	if (work->Position == SPEECH_POS_RIGHT) {
		flip = -1;
	}
	njScale(NULL, flip * 1.1f, 1.1f, 1.1f);
	njSetTextureNum(0);
	njDrawTexture3DExSetData(SpeechBubbleTex, 4);
	njPopMatrixEx();

	SetTextureRenderTargetHack();

	njPushMatrixEx();
	// preserve aspect ratio of rendertarget + extra downscaling
	const float sizeMul = 1.25f;
	njScale(NULL, sizeMul, sizeMul * DisplayResolutionY / DisplayResolutionX, 1);
	njDrawTexture3DExSetData(SpeechBubbleTex, 4);
	njPopMatrixEx();

	if (work->Flags & SPEECH_BUBBLE_FLAG_DISLIKE) {
		njTranslate(NULL, 0, 0.25f, 0);
		njScale(NULL, 0.4f, 0.4f, 1);
		njSetTextureNum(1);
		njDrawTexture3DExSetData(SpeechBubbleTex, 4);
	}

	njPopMatrixEx();
}

static void AL_SpeechBubbleExecutor(task* tp) {
	auto work = GET_SPEECHWK(tp);

	switch (work->Mode) {
		case SPEECH_MD_TIMER:
			if (--work->AliveTimer <= 0) {
				CreateTween(tp, EASE_OUT, INTERP_EXPO, &work->Scale, 0.0f, work->SpawnTimer, DestroyTask);

				work->Mode = SPEECH_MD_DIE;
			}
			break;
	}
}

static void AL_SpeechBubbleDestructor(task* tp) {
	task* chao = GET_SPEECHWK(tp)->pChao;
	if (chao) {
		DestroyTask(chao);
	}
}

void AL_SpeechBubbleSetFlags(task* tp, Uint32 flags) {
	auto work = GET_SPEECHWK(tp);
	work->Flags = flags;
}

task* AL_SpeechBubbleCreate(task* pChao, Uint32 type, Uint32 kind, void* pSaveInfo, eSpeechPos position, Uint32 spawnTimer, Uint32 aliveTimer) {
	task* obj = CreateChildTask(0, AL_SpeechBubbleExecutor, pChao);

	obj->disp_dely = AL_SpeechBubbleDisplayer;
	obj->dest = AL_SpeechBubbleDestructor;

	speechwk* work = ALLOC(speechwk);
	obj->awp = (anywk*)work;

	work->Flags = 0;
	work->Mode = SPEECH_MD_SPAWN;
	work->pChao = NULL;
	work->Scale = 0.f;
	work->Position = position;
	work->SpawnTimer = spawnTimer;
	work->AliveTimer = aliveTimer;

	if (type == SPEECH_BUBBLE_CHAO && pSaveInfo) {
		work->pChao = AL_SpeechBubble_CreateMockChao((CHAO_SAVE_INFO*)pSaveInfo);
		AL_SpeechBubble_CalculateChaoBounds(work->pChao, work->Center, work->Radius);
	}
	else {
		const auto& entry = SpeechEntries[type];
		work->pCnkObj = entry.GetObj(kind);
		work->pTexlist = entry.GetTexlist(kind);
		work->Radius = CalcMaxRadius(work->pCnkObj, work->Center);
	}

	CreateTween(obj, EASE_IN, INTERP_EXPO, &work->Scale, 1.35f, spawnTimer, [](task* pParent) {
		GET_SPEECHWK(pParent)->Mode = SPEECH_MD_TIMER;
	});

	return obj;
}