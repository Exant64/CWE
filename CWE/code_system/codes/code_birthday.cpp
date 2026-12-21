#include "ChaoMain.h"
#include "al_behavior/albhv_navigation.h"
#include "move.h"
#include "ninja_functions.h"
#include "stdafx.h"

#include <vector>
#include <al_behavior/al_behavior.h>
#include <al_behavior/albhv_birthday.h>

#include "include/code_birthday.h"
#include <al_world.h>
#include <Chao.h>

static void GetCelebrateAimPos(task* pBirthdayChao, NJS_POINT3* pPos) {
	taskwk* work = pBirthdayChao->twp;

	const float rad = 16.f;
	const Angle ang = work->ang.y + 0x8000 + NJM_DEG_ANG(njRandom() * 180);
	pPos->x = njCos(ang) * rad + work->pos.x;
	pPos->y = work->pos.y;
	pPos->z = njSin(ang) * rad + work->pos.z;
}

void BirthdayParty::OnALControl(task* tp) {
	if (tp->twp->mode != 1) {
		return;
	}

	std::vector<task*> otherChao;

	// ball usable being set to 0 to prevent getting distracted
	*(int*)0x01DBE574 = 0;

	pBirthdayChao = nullptr;

	//should only run for one frame, around second frame of chao world
	for (size_t i = 0; i < ALW_CountEntry(ALW_CATEGORY_CHAO); i++) {
		task* pChao = ALW_GetTaskCount(ALW_CATEGORY_CHAO, i);

		if (!pChao) continue;
		if (pChao->twp->pos.y + 2 < GET_MOVE_WORK(pChao)->WaterY) continue;

		CHAO_PARAM_GC* param = GET_CHAOPARAM(pChao);
		
		if (!pBirthdayChao &&
			param->age > 0 &&
			GET_CWEPARAM(pChao)->Birthday > 0 &&
			(param->age % GET_CWEPARAM(pChao)->Birthday) == 0)
		{
			param->age++;
			pBirthdayChao = pChao;
		}
		else {
			otherChao.push_back(pChao);
		}
	}

	if (!pBirthdayChao) return;
	if (njRandom() < 0.5f) return;

	AL_SetBehavior(pBirthdayChao, ALBHV_Birthday);

	for (task* chao : otherChao) {
		if (AL_GetBehavior(chao) == (BHV_FUNC)0x54EF10) continue;
		if (AL_GetBehavior(chao) == (BHV_FUNC)0x54F7A0) continue;
		if (chao == pBirthdayChao) continue;

		NJS_POINT3 AimPos;
		GetCelebrateAimPos(pBirthdayChao, &AimPos);
		MOV_SetAimPos(chao, &AimPos);

		ALW_LockOn(chao, pBirthdayChao);

		AL_SetBehavior(chao, ALBHV_SetNaviTarget<NAVIGATION_TYPE::AIM>);
		AL_SetNextBehavior(chao, ALBHV_CheckNavigate);
		AL_SetNextBehavior(chao, ALBHV_Navigation);
		AL_SetNextBehavior(chao, ALBHV_Celebrate);
	}
}