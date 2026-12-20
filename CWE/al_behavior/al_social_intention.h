#pragma once

#include "stdafx.h"
#include "Chao.h"
#include "memory.h"

enum ActionType {
	ACTION_BHV,
	ACTION_JOIN
};

enum ActorSlot {
	ACTOR1,
	ACTOR2,
	NB_ACTOR
};

enum OtherActor {
    OTHER0
};

struct ActionSlot {
	ActionType Type;

	union {
		struct {
			size_t ActorIndex;
			size_t ActionSlotIndex;
		} JoinInfo;
	};
	BHV_FUNC BhvFunc;
};

struct Action {
	ActionSlot Slots[NB_ACTOR][32];
	size_t SlotCount[NB_ACTOR];
	void* pUserData;

	void Add(size_t actorIndex, BHV_FUNC pFunc);
	void Join(size_t actorIndex, size_t joinActor, BHV_FUNC pFunc);
	void AddWait(size_t actorIndex, BHV_FUNC pFunc, BHV_FUNC pIdle); // todo: better name

	template <typename T>
	T& GetUserData() {
		return *(T*)pUserData;
	}
};

Action& Social_GetCurrAction(task* tp);
Action& Social_GetNewAction(task* tp);

template <typename T>
T& Social_GetCurrUserData(task* tp) {
	return Social_GetCurrAction(tp).GetUserData<T>();
}

template <typename T>
Action& Social_GetNewActionWithData(task* tp) {
	Action& action = Social_GetNewAction(tp);

	action.pUserData = (void*)ALLOC(T);
	memset(action.pUserData, 0, sizeof(T));

	return action;
}

task* Social_GetActorTask(task* tp, size_t actorIndex);
task* Social_GetOtherActor(task* tp, size_t actorIndex, size_t otherIndex);
task* Social_ChaoGetOther(task* pChaoTask, size_t otherIndex);
float Social_CalcDistFromOther(task* pChaoTask, size_t otherIndex);
Angle Social_TurnToOther(task* pChaoTask, size_t otherIndex, int adjust);
void Social_SignalEnd(task* tp);
size_t Social_ChaoGetActorIndex(task* pChaoTask);

void SocialTest(task* pChao1, task* pChao2);