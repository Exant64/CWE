#include "stdafx.h"
#include "al_parameter.h"
#include <Chao.h>
#include "al_emotion.h"
#include <al_garden_info.h>
#include <al_behavior/al_intention.h>
#include <al_behavior/albhv.h>
#include <al_behavior/al_social_intention.h>
#include <alo_accessory.h>
#include <ChaoMain.h>
#include <AL_ModAPI.h>
#include <api/api_accessory.h>
#include <api/api_metadata.h>
#include <FunctionHook.h>
#include <memory.h>
#include <al_hold.h>
#include <asmutil.h>

#ifdef PATHFINDING
#include <al_behavior/albhv_navigation.h>
#endif

extern void ALBHV_Life_Init();

ASM_FUNC void AL_SetBehaviorWithTimer(task* a1, BHV_FUNC a2, int a3) {
    // arguments
    ASM_PUSH(      ASM_ESP(3+0+0) ); // a3
    ASM_PUSH(      ASM_ESP(2+1+0) ); // a2
    ASM_MOVE( eax, ASM_ESP(1+2+0) ); // a1

    // call
    ASM_CALL_R( edx, 0x0053D890 );

    // end arguments
    ASM_ESP_ADD( 2 );

    // return
    ASM_RET( 0 );
}

ASM_FUNC void Chao_BehaviourQueue(task* a1, int a2) {
    // arguments
    ASM_MOVE( edx, ASM_ESP(2+0+0) ); // a2
    ASM_MOVE( eax, ASM_ESP(1+0+0) ); // a1

    // call
    ASM_CALL_R( ecx, 0x0053D970 );

    // return
    ASM_RET( 0 );
}

BHV_FUNC AL_GetBehavior(task* a1)
{
	return GET_CHAOWK(a1)->Behavior.BhvFuncList[GET_CHAOWK(a1)->Behavior.CurrBhvFuncNum];
}
void AL_SetBehavior(task* a1, BHV_FUNC a2)
{
	AL_SetBehaviorWithTimer(a1, a2, -1);
}
void AL_SetNextBehavior(task* a1, BHV_FUNC a2)
{
	Chao_BehaviourQueue(a1, (int)a2);
}

void AL_ResetBehavior(AL_BEHAVIOR* bhv) {
    bhv->Mode = 0;
    bhv->SubMode = 0;
    bhv->Timer = 0;
    bhv->SubTimer = 0;
    bhv->LimitTimer = 3600;
}

void* AL_BehaviorGetUserData(task* tp) {
	chaowk* work = GET_CHAOWK(tp);
	AL_BEHAVIOR* bhv = &work->Behavior;

	return GET_CHAOWK_CWE(tp)->BhvUserData[bhv->CurrBhvFuncNum];
}

void AL_SetNextBehaviorWithUserData(task* tp, BHV_FUNC Func, void* pUserData) {
	chaowk* work = GET_CHAOWK(tp);
	AL_BEHAVIOR* bhv = &work->Behavior;

	if (bhv->nbBhvFuncEntry < 15) {
		GET_CHAOWK_CWE(tp)->BhvUserData[bhv->nbBhvFuncEntry] = pUserData;
	}

	Chao_BehaviourQueue(tp, (int)Func);
}

void AL_BehaviorSetFreeWork(task* tp, int info) {
    AL_BEHAVIOR* bhv = &GET_CHAOWK(tp)->Behavior;
    bhv->FreeWork = info;
}

int AL_BehaviorGetFreeWork(task* tp) {
    AL_BEHAVIOR* bhv = &GET_CHAOWK(tp)->Behavior;
    return bhv->FreeWork;
}

void AL_SetBehaviorWithFreeWork(task* tp, BHV_FUNC Func, int info) {
    AL_SetBehavior(tp, Func);
    AL_BehaviorSetFreeWork(tp, info);
}

void AL_SetAccessory(CHAO_PARAM_CWE* pParamCwe, uint32_t slot, uint32_t kind) {
	char id[METADATA_ID_SIZE];
	if (!ItemMetadata::Get()->GetID(ALW_CATEGORY_ACCESSORY, kind, id)) return;

	auto& accessoryData = pParamCwe->Accessories[slot];

	memset(&accessoryData, 0, sizeof(accessoryData));
	memcpy(accessoryData.ID, id, sizeof(accessoryData.ID));
	memcpy(accessoryData.ColorSlots, GetAccessoryData(kind).DefaultColors, sizeof(accessoryData.ColorSlots));
	accessoryData.ColorFlags = 0;
}

void AL_SetAccessory(CHAO_PARAM_CWE* pParamCwe, int type) {
	char id[METADATA_ID_SIZE];
	if (!ItemMetadata::Get()->GetID(ALW_CATEGORY_ACCESSORY, type, id)) return;

	const auto slotType = GetAccessoryType(type);
	AL_SetAccessory(pParamCwe, slotType, type);
}

extern "C" __declspec(dllexport) void AL_SetAccessory(task * a1, int type) {
	AL_SetAccessory(GET_CWEPARAM(a1), type);
}

void AL_SetAccessory(task* a1, const AccessorySaveInfo* saveInfo, int type) {
	char id[METADATA_ID_SIZE];
	if (!ItemMetadata::Get()->GetID(ALW_CATEGORY_ACCESSORY, type, id)) return;

	const auto slotType = GetAccessoryType(type);
	auto& accessoryData = GET_CWEPARAM(a1)->Accessories[slotType];

	memset(&accessoryData, 0, sizeof(accessoryData));
	memcpy(accessoryData.ID, id, sizeof(accessoryData.ID));
	memcpy(accessoryData.ColorSlots, saveInfo->Colors, sizeof(accessoryData.ColorSlots));
	accessoryData.ColorFlags = saveInfo->UsedColors;
}

extern "C" __declspec(dllexport) int AL_GetAccessory(task * a1, int type)
{
	return GET_CHAOWK_CWE(a1)->AccessoryIndices[type];
}

static ASM_FUNC int AL_CheckObakeHead(task* a1) {
    // save regs
    ASM_PUSH( esi );

    // arguments
    ASM_MOVE( esi, ASM_ESP(1+0+1) ); // a1

    // call
    ASM_CALL_R( edx, 0x5691B0 );

    // restore regs
    ASM_POP( esi );

    // return
    ASM_RET( 0 );
}

//putting accessory on
extern "C" __declspec(dllexport) signed int __cdecl ALBHV_WearAccessory(task * a1)
{
	chaowk* v1; // esi
	int v2; // eax
	AL_BEHAVIOR* v3; // esi
	int v4; // eax
	ALW_ENTRY_WORK* v6; // eax
	ALW_ENTRY_WORK* v7; // esi
	task* v8; // eax
	void* v9; // eax

	v1 = GET_CHAOWK(a1);
	v2 = v1->Behavior.Mode;
	v3 = &v1->Behavior;
	if (!v2)
	{
		AL_SetMotionLinkStep(a1, 202, 35);
		++v3->Mode;
		v3->Timer = 0;
		return AL_MoveHoldingObject(a1) == 0;
	}
	v4 = v2 - 1;
	if (v4)
	{
		if (v4 == 1 && AL_IsMotionStop(a1))
		{
			return 1;
		}
		return AL_MoveHoldingObject(a1) == 0;
	}
	v3->Timer++;
	if (v3->Timer < 35 || !AL_IsMotionStop(a1))
	{
		return AL_MoveHoldingObject(a1) == 0;
	}
	v6 = ALW_IsCommunication(a1);
	v7 = v6;
	if (v6)
	{
		v8 = v6->tp;
		if (v8)
		{
			auto* accessorySave = (AccessorySaveInfo*)AL_GetItemSaveInfo(v7->tp);
			if (accessorySave) {
				AL_SetAccessory(a1, accessorySave, v8->twp->ang.x);
				AL_ClearItemSaveInfo(accessorySave);
				AL_ClearItemSaveInfoPtr(v7->tp);
			}
			else {
				AL_SetAccessory(a1, v8->twp->ang.x);
			}
			v7->tp->exec = DestroyTask;
		}
	}
	AL_SetMotionLinkStep(a1, 203, 35);
	return AL_MoveHoldingObject(a1) == 0;
}
extern "C" __declspec(dllexport) signed int __cdecl ALBHV_PutOnAccessoryTemp(task * a1)
{
	chaowk* v1; // esi
	int v2; // eax
	AL_BEHAVIOR* v3; // esi
	ALW_ENTRY_WORK* v6; // eax
	ALW_ENTRY_WORK* v7; // esi
	task* v8; // eax
	void* v9; // eax

	v1 = GET_CHAOWK(a1);
	v2 = v1->Behavior.Mode;
	v3 = &v1->Behavior;
	v6 = ALW_IsCommunication(a1);
	v7 = v6;
	if (v6)
	{
		v8 = v6->tp;
		if (v8)
		{
			auto* accessorySave = (AccessorySaveInfo*)AL_GetItemSaveInfo(v7->tp);
			if (accessorySave) {
				AL_SetAccessory(a1, accessorySave, v8->twp->ang.x);
				AL_ClearItemSaveInfo(accessorySave);
				AL_ClearItemSaveInfoPtr(v7->tp);
			}
			else {
				AL_SetAccessory(a1, v8->twp->ang.x);
			}
			v7->tp->exec = DestroyTask;
		}
	}
	return 1;
}
extern "C" __declspec(dllexport) signed int __cdecl ALBHV_TurnToAccessory(task * a1)
{
	chaowk* v1; // edi
	CCL_HIT_INFO* v2; // eax
	task* v3; // ebx
	CHAO_PARAM_GC* v5; // ecx
	signed int result; // eax
	int v7; // eax

	v1 = GET_CHAOWK(a1);
	if (!v1->Behavior.Mode)
	{
		AL_SetMotionLinkStep(a1, 202, 15);
		++v1->Behavior.Mode;
		v1->Behavior.Timer = 60;
	}
	if (MOV_TurnToAim2(a1, 0x600) >= 0xB6)
	{
		return 0;
	}
	v2 = CCL_IsHitKindEx(a1, 0x94);
	if (v2 && (v3 = v2->hit_tp) != 0)
	{
		if (ALW_IsHeld(v3))
		{
			return 0;
		}

		if (playertwp[0]) {
			StopHoldingTaskP_inl(0, playertwp[0]);
		}

		AL_GrabObjectBothHands(a1, v3);
		AL_SetBehaviorWithTimer(a1, (BHV_FUNC)0x569340, -1);

		v5 = GET_CHAOPARAM(a1);
		if (AL_GetAccessory(a1, GetAccessoryType(v3->twp->ang.x)) == -1)
			Chao_BehaviourQueue(a1, (int)ALBHV_PutOnAccessoryTemp);
		else
			Chao_BehaviourQueue(a1, (int)0x569550);

		return 0;
	}
	else
	{
		v7 = v1->Behavior.Timer;
		v1->Behavior.Timer = v7 - 1;
		if (v7 > 0)
		{
			return 0;
		}
		result = 1;
	}
	return result;
}
signed int __cdecl AL_CheckAccessory(task* a1)
{
	signed int(__cdecl * v1)(task*); // eax
	//task* v2; // eax
	task* v3; // esi

	v1 = GET_CHAOWK(a1)->Behavior.BhvFuncList[GET_CHAOWK(a1)->Behavior.CurrBhvFuncNum];
	if ((int)v1 == 0x5607C0)
	{
		return 0;
	}
	if ((int)v1 == 0x54EF10)
	{
		return 0;
	}
	if (v1 == ALBHV_TurnToAccessory)
	{
		return 0;
	}
	CCL_HIT_INFO* v2 = CCL_IsHitKindEx(a1, 0x94);
	if (!v2)
	{
		return 0;
	}
	v3 = v2->hit_tp;
	if (!v3)
	{
		return 0;
	}
	ALW_ENTRY_WORK* v4 = (ALW_ENTRY_WORK*)v3->fwp;
	if (v4)
	{
		if (v4->flag & 2)
		{
			return 0;
		}
	}

	MOV_SetAimPos(a1, &v3->twp->pos);
	AL_SetBehaviorWithTimer(a1, ALBHV_TurnToAccessory, -1);
	return 1;
}
//putting accessory on
extern "C" __declspec(dllexport) bool CanSpecialRun(task * chao, task * special) {
	int type = special->twp->ang.x;
	return specialItemFuncs[type].second &&
		specialItemFuncs[type].second(chao, special);
}
extern "C" __declspec(dllexport) signed int __cdecl ALBHV_PutOnSpecial(task* tp)
{
	ALW_ENTRY_WORK* pSpecialEntry = ALW_IsCommunication(tp);
	if (!pSpecialEntry) return BHV_RET_FINISH;
	
	task* pSpecial = pSpecialEntry->tp;
	if (!pSpecial) return BHV_RET_FINISH;
		
	int type = pSpecial->twp->ang.x;

	if (specialItemFuncs[type].first)
		specialItemFuncs[type].first(tp, pSpecial);

	//not action special
	if (!ModAPI_SpecialAction.contains(type)) {
		if (AL_GetItemSaveInfo(pSpecial)) {
			void* pSave = AL_GetItemSaveInfo(pSpecial);
			AL_ClearItemSaveInfo((ITEM_SAVE_INFO*)pSave);
			AL_ClearItemSaveInfoPtr(pSpecial);
		}

		pSpecial->exec = DestroyTask;
		return BHV_RET_FINISH;
	}	

	return BHV_RET_CONTINUE;
}
extern "C" __declspec(dllexport) int __cdecl ALBHV_TurnToSpecial(task * tp) {
	chaowk* v1 = GET_CHAOWK(tp);
	AL_BEHAVIOR* bhv = &v1->Behavior;

	switch (bhv->Mode) {
	case 0:
		AL_SetMotionLinkStep(tp, 202, 15);
		bhv->Mode++;
		bhv->Timer = 60;
		break;
	}

	if (MOV_TurnToAim2(tp, 0x600) < 0xB6) {
		task* pSpecial;
		CCL_HIT_INFO* v2 = CCL_IsHitKindEx(tp, 0xCE);
		if (v2 && (pSpecial = v2->hit_tp) != 0) {
			if (!ALW_IsHeld(pSpecial)) {
				if (playertwp[0]) {
					StopHoldingTaskP_inl(0, playertwp[0]);
				}

				AL_GrabObjectBothHands(tp, pSpecial);
				AL_SetBehavior(tp, ALBHV_HoldThink);

				int id = pSpecial->twp->ang.x;
				if (specialItemFuncs[id].second && specialItemFuncs[id].second(tp, pSpecial))
					AL_SetNextBehavior(tp, ALBHV_PutOnSpecial);
				else
					AL_SetNextBehavior(tp, (BHV_FUNC)0x569550);
			}
		}
		else if (bhv->Timer-- <= 0) {
			return BHV_RET_FINISH;
		}
	}

	return BHV_RET_CONTINUE;
}
signed int __cdecl AL_CheckSpecial(task* a1)
{
	signed int(__cdecl * v1)(task*); // eax
	//task* v2; // eax
	task* v3; // esi

	v1 = GET_CHAOWK(a1)->Behavior.BhvFuncList[GET_CHAOWK(a1)->Behavior.CurrBhvFuncNum];
	if ((int)v1 == 0x5607C0)
	{
		return 0;
	}
	if ((int)v1 == 0x54EF10)
	{
		return 0;
	}
	if (v1 == ALBHV_TurnToSpecial)
	{
		return 0;
	}
	CCL_HIT_INFO* v2 = CCL_IsHitKindEx(a1, 0xCE);
	if (!v2)
	{
		return 0;
	}
	v3 = v2->hit_tp;
	if (!v3)
	{
		return 0;
	}
	ALW_ENTRY_WORK* v4 = (ALW_ENTRY_WORK*)v3->fwp;
	if (v4)
	{
		if (v4->flag & 2)
		{
			return 0;
		}
	}

	MOV_SetAimPos(a1, &v3->twp->pos);
	AL_SetBehavior(a1, ALBHV_TurnToSpecial);
	return 1;
}
signed int __cdecl AL_CheckObakeHeadAndAccessory(task* a1)
{
	if (!AL_ParameterIsGuest(a1) || !gConfigVal.GuestBlockWearableChanges) {
		if (AL_CheckAccessory(a1) || AL_CheckObakeHead(a1)) {
			return 1;
		}
	}
	
	if (AL_CheckSpecial(a1)) {
		return 1;
	}

	return 0;
}

static void ASM_FUNC sub_5691B0Hook() {
	ASM_PUSH(esi); // a1

	ASM_PUSH(esi); // a1
	// Call your __cdecl function here:
	ASM_CALL (AL_CheckObakeHeadAndAccessory);
	ASM_ESP_ADD(1); // a1

	ASM_POP(esi); // a1
	ASM_RET(0);
}

static void AccessoryRemoveAll(task* tp) {
	if (AL_ParameterIsGuest(tp) && gConfigVal.GuestBlockWearableChanges) {
		return;
	}

	chaowk* work = GET_CHAOWK(tp);
	auto pParam = GET_CWEPARAM(tp);
	
	for (size_t i = 0; i < _countof(pParam->Accessories); ++i) {
		const auto index = GET_CHAOWK_CWE(tp)->AccessoryIndices[i];
		if (index == -1) continue;

		auto saveinfo = (AccessorySaveInfo*)CWE_GetNewItemSaveInfo(ALW_CATEGORY_ACCESSORY);
		if (saveinfo) {
			const auto& accessoryChaoData = pParam->Accessories[i];
			saveinfo->UsedColors = accessoryChaoData.ColorFlags;
			memcpy(saveinfo->Colors, accessoryChaoData.ColorSlots, sizeof(saveinfo->Colors));
			
			Accessory_Load(index, &work->pos, NJM_DEG_ANG(njRandom() * 360.f), &GET_MOVE_WORK(tp)->Velo, saveinfo);
			AL_ParameterClearAccessory(tp, EAccessoryType(i));
		}
	}
}

//removing accessory
void __cdecl AccessoryRemove1(task* a1)
{
	AL_SetBehavior(a1, (BHV_FUNC)0x563EB0);
	AccessoryRemoveAll(a1);
}

static void ASM_FUNC AccessoryRemoveHook() {
	ASM_PUSH(eax); // a1

	// Call your __cdecl function here:
	ASM_CALL (AccessoryRemove1);

	ASM_POP(eax); // a1
	ASM_RET(0);
}

void __cdecl AccessoryRemove2(task* tp, int a2, int a3) {
	AL_SetBehavior(tp, (BHV_FUNC)0x564320);
	AccessoryRemoveAll(tp);
}

static void ASM_FUNC AccessoryRemove2Hook() {
	ASM_PUSH(edi); // a1

	// Call your __cdecl function here:
	ASM_CALL (AccessoryRemove2);

	ASM_ESP_ADD( 1 ); // a1
	ASM_RET(0);
}

static void AL_Behavior_PostureFix() {
	// the posture behaviors don't handle transitioning from FUSE (lie face down) anims
	// they do, but they just use the same anim as LIE which looks horrible
	// this is an attempt to fix them
	// PostureChangeSit now doesn't do anything for FUSE (todo: use Stand anim as base)
	// PostureChangeStand now uses the tripping get up animation (ALM_KOKEOKE)

	// PostureChangeSit is only used in garden, so we can hook it directly
	WriteJump((void*)0x55C430, (void*)ALBHV_PostureChangeSit);
	
	// PostureChangeStand is used in race too, and i don't wanna affect the timings
	// so ill manually change all garden references to it
	// GoToTV, GoToRadicase and GoToHorse are already handled in albhv_ltoy.cpp
	// (todo: why didn't we fix the Box?)
	WriteData((int*)(0x00561551 - 4), int(ALBHV_PostureChangeStand)); // GoToEat
	WriteData((int*)(0x005997DD - 4), int(ALBHV_PostureChangeStand)); // GoToBox
	WriteData((int*)(0x005999C2 - 4), int(ALBHV_PostureChangeStand)); // ListenRadicase
	WriteData((int*)(0x00599B12 - 4), int(ALBHV_PostureChangeStand)); // WatchTV
	WriteData((int*)(0x005A36D2 - 4), int(ALBHV_PostureChangeStand)); // WalkSelect
}

static void AL_CheckBikkuri_SetBehavior_r(task* tp, BHV_FUNC Func, int ReserveTimer) {
	if(njRandom() < 0.3f) {
		AL_SetBehavior(tp, ALBHV_BikkuriReact);
		return;
	}

	AL_SetBehaviorWithTimer(tp, Func, ReserveTimer);
}

static void ASM_FUNC AL_CheckBikkuri_SetBehavior_t() {
	ASM_PUSH(ASM_ESP(2)); // a3
	ASM_PUSH(ASM_ESP(2)); // a2
	ASM_PUSH(eax);

	// Call your __cdecl function here:
	ASM_CALL(AL_CheckBikkuri_SetBehavior_r);

	ASM_POP(eax);
	ASM_ESP_ADD(1);
	ASM_ESP_ADD(1);
	
	ASM_RET(0);
}

// AL_BehaviorResetParameter hook on bottom to free navigation points when not needed anymore
// we make sure to free it in Chao_Delete_r aswell, incase the player leaves the garden mid-navigation behavior chain
static void AL_BehaviorResetParameter_r(task* tp) {
	// original behavior of the instructions we overwrite with our call
	GET_CHAOWK(tp)->ChaoFlag |= 2; 
	
	auto work = GET_CHAOWK_CWE(tp);

	if (work->pNaviPoints) {
		FREE(work->pNaviPoints);
		work->pNaviPoints = NULL;
	}

	if (work->pSocialTask) {
		Social_SignalEnd(work->pSocialTask);
		work->pSocialTask = NULL;
	}
}

static void ASM_FUNC AL_BehaviorResetParameter_t() {
	ASM_PUSH(edi); // a1

	// Call your __cdecl function here:
	ASM_CALL (AL_BehaviorResetParameter_r);

	ASM_ESP_ADD( 1 ); // a1
	ASM_RET(0);
}

static ASM_FUNC void AL_BehaviorControl(task* tp) {
    // arguments
    ASM_MOVE( eax, ASM_ESP(1+0+0) ); // a1

    // call
    ASM_CALL_R( edx, 0x53DC40 );

    // return
    ASM_RET( 0 );
}

static void AL_BehaviorControl_r(task* tp) {
	AL_BehaviorControl(tp);

	if(AL_ParameterIsGuest(tp) && gConfigVal.GuestBlockBodyChanges) {
		GET_CHAOWK(tp)->Shape.Flag &= ~2;
	}
}

static void ASM_FUNC AL_BehaviorControl_t() {
	ASM_PUSH(eax); // obj

	// Call your __cdecl function here:
	ASM_CALL (AL_BehaviorControl_r);

	ASM_ESP_ADD( 1 ); // obj<eax> is also used for return value
	ASM_RET(0);
}

void AL_Behavior_Init() {
	WriteCall((void*)0x54FE49, (void*)AL_BehaviorControl_t);

	// writecall onto existing instructions on the bottom of behaviorresetparameter
	WriteCall((void*)0x0053D881, (void*)AL_BehaviorResetParameter_t);
	WriteData<0xB-0x6>((uint8_t*)0x0053D886, (uint8_t)0x90);

	AL_Behavior_PostureFix();

	AL_IntentionInit();
	ALBHV_Life_Init();

	if (gConfigVal.MoreAnimation) {
		WriteCall((void*)0x0056479F, (void*)AL_CheckBikkuri_SetBehavior_t);
	}

	//accessories
	WriteCall((void*)0x0053DB87, (void*)sub_5691B0Hook);
	WriteCall((void*)0x00563DE7, (void*)AccessoryRemoveHook);
	WriteCall((void*)0x00565F0B, (void*)AccessoryRemove2Hook);

	if (gConfigVal.BhvSandCastle) {
		//shovel action 
		WriteData((int*)0x012FE9A0, (int)&ALBHV_SandHole);
	}

	WriteJump((void*)0x566DF0, (void*)ALBHV_Capture);
}