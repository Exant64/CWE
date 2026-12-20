#include "move.h"
#include "stdafx.h"
#include "ninja_functions.h"
#include "Chao.h"
#include "al_world.h"
#include "al_behavior/al_behavior.h"
#include "al_behavior/al_knowledge.h"
#include "al_behavior/alsbhv_gossip.h"
#include "al_behavior/alsbhv_holdhand.h"
#include "al_social_intention.h"
#include "memory.h"
#include "alsbhv_greet.h"

void Action::Add(size_t actorIndex, BHV_FUNC pFunc) {
	const size_t slotIndex = SlotCount[actorIndex]++;
	auto& slot = Slots[actorIndex][slotIndex];

	slot.Type = ACTION_BHV;
	slot.BhvFunc = pFunc;
}

void Action::Join(size_t actorIndex, size_t joinActor, BHV_FUNC pFunc) {
	const size_t slotIndex = SlotCount[actorIndex]++;
	auto& slot = Slots[actorIndex][slotIndex];

	slot.Type = ACTION_JOIN;
	slot.JoinInfo = {
		.ActorIndex = joinActor,
		.ActionSlotIndex = SlotCount[joinActor]
	};
	slot.BhvFunc = pFunc;
}

void Action::AddWait(size_t actorIndex, BHV_FUNC pFunc, BHV_FUNC pIdle) {
	Add(actorIndex, pFunc);

	for(size_t other = 0; other < NB_ACTOR; ++other) {
		if (other == actorIndex) continue;
		Join(other, actorIndex, pIdle);
	}
}

struct socialintentionwk {
    Action Actions[64];
	size_t ActionCount;
	size_t ActionIndex;

	struct ActorState {
		task* pActorTask;
		size_t ActionSlot;

		void AdvanceActionSlot() {
			AL_ResetBehavior(&GET_CHAOWK(pActorTask)->Behavior);
			ActionSlot++;
		}
	} ActorStates[NB_ACTOR];
	size_t ActorCount;

	bool EndFlag;
};

#define GET_SOCIAL_WK(tp) ((socialintentionwk*)tp->awp)

static size_t Social_GetActorCount(task* tp) {
	/* we plan for potentially having more actors in the future
	   in that case it may be necessary to dynamically account for it,
	   using ActorCount.
	   since this is not in scope rn, hardcoding the value should aid
	   compiler optimization */
	return NB_ACTOR;
}

Action& Social_GetNewAction(task* tp) {
	auto work = GET_SOCIAL_WK(tp);
	return work->Actions[work->ActionCount++];
}

Action& Social_GetCurrAction(task* tp) {
	auto work = GET_SOCIAL_WK(tp);
	return work->Actions[work->ActionIndex];
}

task* Social_GetOtherActor(task* tp, size_t actorIndex, size_t otherIndex) {
	auto work = GET_SOCIAL_WK(tp);
	const size_t actorCount = Social_GetActorCount(tp);
	size_t count = 0;

	for(size_t i = 0; i < actorCount; ++i) {
		if (i == actorIndex) continue;

		if (++count == otherIndex + 1) {
			return work->ActorStates[i].pActorTask;
		}
	}

	return NULL;
}

task* Social_GetActorTask(task* tp, size_t actorIndex) {
	return GET_SOCIAL_WK(tp)->ActorStates[actorIndex].pActorTask;
}

// todo: better name
size_t Social_ChaoGetActorIndex(task* pChaoTask) {
	task* pSocialTask = GET_CHAOWK_CWE(pChaoTask)->pSocialTask;
	auto work = GET_SOCIAL_WK(pSocialTask);
	const size_t actorCount = Social_GetActorCount(pSocialTask);

	for(size_t i = 0; i < actorCount; ++i) {
		if (work->ActorStates[i].pActorTask == pChaoTask) {
			return i;
		}
	}

	return -1;
}

// todo: better name
task* Social_ChaoGetOther(task* pChaoTask, size_t otherIndex) {
	task* pSocialTask = GET_CHAOWK_CWE(pChaoTask)->pSocialTask;
	auto work = GET_SOCIAL_WK(pSocialTask);

	const size_t actorIndex = Social_ChaoGetActorIndex(pChaoTask);
	if(actorIndex == -1) return NULL;

	return Social_GetOtherActor(
		pSocialTask, 
		actorIndex, 
		otherIndex
	);
}

float Social_CalcDistFromOther(task* pChaoTask, size_t otherIndex) {
	task* pOther = Social_ChaoGetOther(pChaoTask, otherIndex);
	return njDistanceP2P(&pChaoTask->twp->pos, &pOther->twp->pos);
}

Angle Social_TurnToOther(task* pChaoTask, size_t otherIndex, int adjust) {
	taskwk* wk = pChaoTask->twp;
	task* pOther = Social_ChaoGetOther(pChaoTask, otherIndex);

	const Angle ang = njArcTan2(
		pOther->twp->pos.x - wk->pos.x, 
		pOther->twp->pos.z - wk->pos.z
	);
    wk->ang.y = AdjustAngle(wk->ang.y, ang, adjust);
	
	return DiffAngle(ang, wk->ang.y);
}

void Social_SignalEnd(task* tp) {
	GET_SOCIAL_WK(tp)->EndFlag = true;
}

// todo: parameter system (same as userdata for gossip?)
// todo: userdata access
// todo: debug
static void SocialExecutor(task* tp) {
	auto work = GET_SOCIAL_WK(tp);
	const size_t actorCount = Social_GetActorCount(tp);
	auto& action = work->Actions[work->ActionIndex];
	bool allActionSlotDone = true;

	if (work->EndFlag) {
		DestroyTask(tp);
		return;
	}

	for(size_t actorIndex = 0; actorIndex < actorCount; ++actorIndex) {
		auto& actorState = work->ActorStates[actorIndex];
		const size_t slotCount = action.SlotCount[actorIndex];

		if (actorState.ActionSlot >= slotCount) {
			continue;
		}

		auto& slot = action.Slots[actorIndex][actorState.ActionSlot];
		allActionSlotDone = false;

		switch (slot.Type) {
			case ACTION_BHV:
				if (slot.BhvFunc) {
					switch (slot.BhvFunc(actorState.pActorTask)) {
						case BHV_RET_FINISH:
							actorState.AdvanceActionSlot();
							break;

						case BHV_RET_BREAK:
							DestroyTask(tp);
							return;
					}
				}
				break;

			case ACTION_JOIN: {
				const auto& otherActor = work->ActorStates[slot.JoinInfo.ActorIndex];
				if (slot.BhvFunc) {
					slot.BhvFunc(actorState.pActorTask);
				}

				if (otherActor.ActionSlot >= slot.JoinInfo.ActionSlotIndex) {
					actorState.AdvanceActionSlot();
				}
				break;
			} 
		}
	}

	if (allActionSlotDone) {
		if(++work->ActionIndex >= work->ActionCount) {
			DestroyTask(tp);
			return;
		}

		// we still have actions left, prepare state
		// behavior props should already be reset by the time we got here
		for(size_t actorIndex = 0; actorIndex < actorCount; ++actorIndex) {
			work->ActorStates[actorIndex].ActionSlot = 0;
		}
	}
}

static void SocialDestructor(task* tp) {
	auto work = GET_SOCIAL_WK(tp);
	const size_t actorCount = Social_GetActorCount(tp);

	for (size_t i = 0; i < work->ActionCount; ++i) {
		auto& action = work->Actions[i];
		
		if(action.pUserData) {
			FREE(action.pUserData);
			action.pUserData = NULL;
		}
	}

	for(size_t actorIndex = 0; actorIndex < actorCount; ++actorIndex) {
		auto& actorState = work->ActorStates[actorIndex];
		GET_CHAOWK_CWE(actorState.pActorTask)->pSocialTask = NULL;
	}
}

static int ALBHV_LockUp(task* tp) {
	if (!GET_CHAOWK_CWE(tp)->pSocialTask) {
		return BHV_RET_BREAK;
	}
	
	return BHV_RET_CONTINUE;
}

task* AL_SocialCreate(task* pChao1, task* pChao2) {
	task* tp = CreateElementalTask(0, LEV_4, SocialExecutor, "SocialExecutor");
	tp->dest = SocialDestructor;

	socialintentionwk* work = ALLOC(socialintentionwk);
	memset(work, 0, sizeof(*work));
	tp->awp = (anywk*)work;

	work->ActorStates[ACTOR1].pActorTask = pChao1;
	work->ActorStates[ACTOR2].pActorTask = pChao2;
	work->ActorCount = 2;

	AL_SetBehavior(pChao1, ALBHV_LockUp);
	AL_SetBehavior(pChao2, ALBHV_LockUp);

	AL_FixPosition(pChao1);
	AL_FixPosition(pChao2);

	GET_CHAOWK_CWE(pChao1)->pSocialTask = tp;
	GET_CHAOWK_CWE(pChao2)->pSocialTask = tp;

	return tp;
}

void SocialTest(task* pChao1, task* pChao2) {
	task* pSocial = AL_SocialCreate(pChao1, pChao2);
	ALS_GreetSetup(pSocial);
	// ALS_HoldHandSetup(pSocial);
	ALS_GossipSetup(pSocial);
	ALS_GoodbyeSetup(pSocial);
}

task* AL_Social_SelectOtherChao(task* tp) {
    static const BHV_FUNC SocialInterruptAllowed[] = {
        (BHV_FUNC)0x5A3580, (BHV_FUNC)0x5A3460, (BHV_FUNC)0x5A3380, (BHV_FUNC)0x5A3280, //walking bhavs
        (BHV_FUNC)0x05A1BA0 //resting
    };

    chaowk* work = GET_CHAOWK(tp);
    task* pSelectedChao = NULL;

    for (int i = 0; i < ALW_CountEntry(ALW_CATEGORY_CHAO); i++) {
		task* pChao = ALW_GetTaskCount(ALW_CATEGORY_CHAO, i);
		if (!pChao || pChao == tp) continue;
		
		const BHV_FUNC func = AL_GetBehavior(pChao);

		//not in water 
		if (pChao->twp->pos.y + 2.0 < ((MOVE_WORK*)pChao->mwp)->WaterY) continue;

        const float dist = njDistanceP2P(&work->pos, &pChao->twp->pos);
		for (size_t j = 0; j < _countof(SocialInterruptAllowed); j++) {
			if (func != SocialInterruptAllowed[j]) {
                continue;
            }

            if (dist < 50.0f && njRandom() < 0.5f) {
                pSelectedChao = pChao;
            }

            break;
		}
		
		//found one, exit
		if (pSelectedChao) {
			break;
        }
	}

	return pSelectedChao;
}

void AL_CalcIntentionScore_Social(task* tp, float* pMaxScore) {
    task* pSelectedChao = AL_Social_SelectOtherChao(tp);

    if(!pSelectedChao) return;

    const int IntentionChatTrigger = 8500;
    const float IntentionChatMaxScore = 0.99f;
    const int chattyVal = NJM_MAX(0, AL_EmotionGetValue(tp, EM_PER_CHATTY));

	//chatValue formula = loneliness + (chatty clamped at 0) * 10;
	//max chatty (100) would result in 1000 being added to it for example
	const int chatValue = NJM_MIN(10000, AL_EmotionGetValue(tp, EM_ST_LONELY) + chattyVal * 10);

	if (chatValue > IntentionChatTrigger) {
		float score = IntentionChatMaxScore
			* AL_CalcScoreTypeA(chatValue, IntentionChatTrigger);
		AL_ScoreRandomize(&score);

		if (score > *pMaxScore) {
			AL_KW_MeetEachother(tp, pSelectedChao, KW_MEET_CHAT);

			AL_EmotionAdd(tp, EM_ST_LONELY, -6000);
			AL_EmotionAdd(pSelectedChao, EM_ST_LONELY, -6000);

			ALW_LockOn(tp, pSelectedChao);

			*pMaxScore = score;
		}
	}
}