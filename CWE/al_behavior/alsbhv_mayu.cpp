#include "SA2Structs.h"
#include "al_behavior/albhv_navigation.h"
#include "al_emotion.h"
#include "al_face.h"
#include "al_motion.h"
#include "chaoenum.h"
#include "move.h"
#include "playsound.h"
#include "..//Chao.h"
#include "../ninja_functions.h"
#include "al_knowledge.h"
#include "..//AL_ModAPI.h"
#include <al_behavior/al_intention.h>
#include "albhv.h"

static int ALBHV_MayuPleasure(task* tp) {
	AL_BEHAVIOR* bhv = &GET_CHAOWK(tp)->Behavior;
	float randval;

	switch (bhv->Mode) {
		case 0:		
			if (njRandom() < 0.5f) {
				AL_SetMotionLink(tp, ALM_HASYAGU_JUMP);
			}
			else {
				AL_SetMotionLink(tp, ALM_GLAD_STAND);
			}
			
			if (njRandom() < 0.5f) {
				AL_FaceChangeEye(tp, 1);
			}
			else {
				AL_FaceChangeEye(tp, 4);
			}

			randval = njRandom();
			if (randval < 0.4f) {
				AL_FaceChangeMouth(tp, ChaoMouth_ClosedSmile);
			}
			else if (randval < 0.8f) {
				AL_FaceChangeMouth(tp, ChaoMouth_OpenSmile);
			}
			else {
				AL_FaceChangeMouth(tp, ChaoMouth_Open);
			}
			
			bhv->Timer = (200 + (int)(njRandom() * 100.f));
			bhv->Mode++;

			break;
		case 1:
			if (--bhv->Timer <= 0) {
				bhv->Mode = 2;
			}
			break;
		case 2:
			if (njRandom() < 0.5f) {
				return BHV_RET_FINISH;
			}

			bhv->Mode = 0;
			break;
	}

	return BHV_RET_CONTINUE;
}

static int ALBHV_MayuDance(task *tp) {
	AL_BEHAVIOR* bhv = &GET_CHAOWK(tp)->Behavior;

	switch (bhv->Mode) {
		case 0:
			Chao_RegAnimation(tp, "alm_dance_n");
			AL_FaceChangeEye(tp, ChaoEyes_Painful);
			AL_FaceChangeMouth(tp, ChaoMouth_ClosedSmile);
			bhv->Timer = (300 + (int)(njRandom() * 300));
			bhv->Mode++;
			break;
		case 1:
			if (--bhv->Timer <= 0)
				return BHV_RET_FINISH;

			break;
	}

	return BHV_RET_CONTINUE;
}

static int ALBHV_GoToMayu(task* tp) {
    AL_BEHAVIOR* bhv = &GET_CHAOWK(tp)->Behavior;

    switch (bhv->Mode) {
        case MD_NAV_WALK_START:
			if(AL_ParameterGetSkill(tp, SKILL_RUN) < GET_GLOBAL()->SkillWalk) {
				AL_SetMotionLink(tp, ALM_HAIHAI);
			}
			else if (true || AL_EmotionGetValue(tp, EM_PER_SLEEPY_HEAD) > 0) {
				AL_SetMotionLink(tp, ALM_ATAFUTA);

				AL_FaceChangeEye(tp, ChaoEyes_ClosedHappy);
				AL_FaceChangeMouth(tp, ChaoMouth_None);
			}
			else {
				AL_SetMotionLink(tp, ALM_ARUKU);
			}

            break;

        case MD_NAV_SWIM_START:
            if(AL_ParameterGetSkill(tp, SKILL_SWIM) < GET_GLOBAL()->SkillSwimCrawl) {
                AL_SetMotionLink(tp, ALM_BATAASHI_B);
            }
            else {
                AL_SetMotionLink(tp, ALM_CRAWL);
            }

            AL_SE_CallV2(TONE(1, 0x20), 0, 0, 0, &GET_CHAOWK(tp)->pos);
            break;

        case MD_NAV_CLIMB_START:
            AL_SetMotionLink(tp, ALM_NOBORU);
            break;
    }

	if (MOV_DistFromAim(tp) < 6) {
		return BHV_RET_FINISH;
	}

    return NavigationControl(tp);
}

static int ALBHV_SetMayuIntentionTimer(task* tp) {
	AL_SetIntervalTimer(tp, INT_TIMER_COCOONREACT, 1800);
	return BHV_RET_FINISH;
}

static void GetMayuReactAimPos(const task* tp, NJS_POINT3* pPos) {
	const taskwk* work = tp->twp;
	
	const float rad = 9.f + njRandom() * 4.f;
	const Angle ang = NJM_DEG_ANG(njRandom() * 360);

	pPos->x = njCos(ang) * rad + work->pos.x;
	pPos->y = work->pos.y;
	pPos->z = njSin(ang) * rad + work->pos.z;
}

void AL_CalcIntentionScore_MayuReact(task* tp, float* pMaxScore) {
	task* pField;

	if (GET_CHAOWK(tp)->Behavior.IntervalTimer[INT_TIMER_COCOONREACT]) return;

	BHV_FUNC pReactionFunc = NULL;

	if ((pField = AL_IsHitKindWithNum(tp, 1, CI_KIND_AL_MAYU_GROW_FIELD))) {
		AL_KW_MeetEachother(tp, pField->ptp, KW_MEET_EVOLVE);
		pReactionFunc = ALBHV_MayuPleasure;
	}
	else if ((pField = AL_IsHitKindWithNum(tp, 1, CI_KIND_AL_MAYU_DEATH_FIELD))) {
		AL_EmotionAdd(tp, EM_MD_SORROW, 50);
		pReactionFunc = ALBHV_Cry;
	}
	else if ((pField = AL_IsHitKindWithNum(tp, 1, CI_KIND_AL_MAYU_SUCCEED_FIELD))) {
		AL_KW_MeetEachother(tp, pField->ptp, KW_MEET_REBIRTH);
		pReactionFunc = ALBHV_MayuDance;
	}

	if (pReactionFunc) {
		MOV_SetAimPos(tp, &pField->ptp->twp->pos);

		AL_SetBehavior(tp, ALBHV_SetNaviTarget<NAVIGATION_TYPE::AIM>);
		AL_SetNextBehavior(tp, ALBHV_CheckNavigate);
		AL_SetNextBehavior(tp, ALBHV_GoToMayu);
		AL_SetNextBehavior(tp, ALBHV_TurnToAim);
		AL_SetNextBehavior(tp, pReactionFunc);
		AL_SetNextBehavior(tp, ALBHV_SetMayuIntentionTimer);

		*pMaxScore = 1.0f;
	}
}