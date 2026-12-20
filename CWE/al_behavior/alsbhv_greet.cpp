#include "al_emotion.h"
#include "al_face.h"
#include "playsound.h"
#include "stdafx.h"
#include "ChaoMain.h"
#include "al_motion.h"
#include "Chao.h"
#include "al_social_intention.h"
#include "alsbhv_common.h"
#include "albhv_navigation.h"
#include "albhv.h"
#include "al_knowledge.h"

template <bool Goodbye>
static void ALBHV_GreetSoundFace(task* tp) {
	AL_BEHAVIOR* bhv = &GET_CHAOWK(tp)->Behavior;

	if (bhv->SubTimer == 10) {
		if(Goodbye) {
			if (njRandom() < 0.5f) {
				AL_SE_CallV2(TONE(6, 150), 0, 0, 0, &tp->twp->pos);
			}
			else {
				AL_SE_CallV2(TONE(6, 151), 0, 0, 0, &tp->twp->pos);
			}
		}
		else {
			if (njRandom() < 0.5f) {
				AL_SE_CallV2(TONE(6, 145), 0, 0, 0, &tp->twp->pos);
			}
			else {
				AL_SE_CallV2(TONE(6, 149), 0, 0, 0, &tp->twp->pos);
			}
		}

		AL_FaceSetMouth(tp, ChaoMouth_Open, 50);
	}

	bhv->SubTimer++;
}

template <bool Goodbye>
static int ALBHV_Hug(task* tp) {
	AL_BEHAVIOR* bhv = &GET_CHAOWK(tp)->Behavior;
	
	switch (bhv->Mode) {
        case 0:
            AL_SetMotionLink(tp, ALM_HOUYOU);

            AL_FaceChangeEye(tp, ChaoEyes_ClosedHappy);
            AL_FaceChangeMouth(tp, ChaoMouth_ClosedSmile);

            AL_IconSet(tp, 4, 90);

            bhv->Timer = 180 + int(njRandom() * 60 * 1.5f);
            bhv->Mode++;
            break;

        case 1:
            Social_TurnToOther(tp, OTHER0, 384);

            if (!--bhv->Timer) {
                return BHV_RET_FINISH;
            }
            break;
	}

	ALBHV_GreetSoundFace<Goodbye>(tp);

	return BHV_RET_CONTINUE;
}

template <bool Goodbye>
static int ALBHV_GenericGreet(task* tp) {
	chaowk* work = GET_CHAOWK(tp);
	AL_BEHAVIOR* bhv = &work->Behavior;

	switch (bhv->Mode) {
        case 0:
			if (GET_CHAOPARAM(tp)->body.APos > 0.5f && AL_EmotionGetValue(tp, EM_PER_CALM) > 0) {
            	AL_SetMotionLink(tp, ALM_OJIGI);
			}
			else if (AL_EmotionGetValue(tp, EM_PER_CHARM) > 0) {
				AL_SetMotionLink(tp, ALM_HELLO);
			}
			else {
				AL_SetMotionLink(tp, ALM_HI);
			}
			
			AL_FaceChangeEye(tp, GET_CHAOPARAM(tp)->body.DefaultEyeNum);
			AL_FaceChangeMouth(tp, GET_CHAOPARAM(tp)->body.DefaultMouthNum);

            bhv->Timer = 60;
            bhv->Mode++;
            break;
        case 1:
            if (!--bhv->Timer) {
                return BHV_RET_FINISH;
            }
            break;
	}

	Social_TurnToOther(tp, OTHER0, 384);
	ALBHV_GreetSoundFace<Goodbye>(tp);

	return BHV_RET_CONTINUE;
}

template <bool Goodbye>
static int ALBHV_HandShake(task* tp) {
	chaowk* work = GET_CHAOWK(tp);
	AL_BEHAVIOR* bhv = &work->Behavior;

	switch (bhv->Mode) {
        case 0:
            AL_SetMotionLink(tp, ALM_AKUSYU);

			AL_FaceChangeEye(tp, GET_CHAOPARAM(tp)->body.DefaultEyeNum);
			AL_FaceChangeMouth(tp, GET_CHAOPARAM(tp)->body.DefaultMouthNum);

            bhv->Timer = 60;
            bhv->Mode++;
            break;
        case 1:
            if (!--bhv->Timer) {
                return BHV_RET_FINISH;
            }
            break;
	}

	Social_TurnToOther(tp, OTHER0, 384);
	ALBHV_GreetSoundFace<Goodbye>(tp);
	
	return BHV_RET_CONTINUE;
}

void ALS_GreetSetup(task* tp) {
	Action& action = Social_GetNewAction(tp);

	action.Add(ACTOR1, ALBHV_PostureChangeStand);
	if(!gConfigVal.PathfindingEnabled) {
		action.Add(ACTOR1, ALBHV_GoToSocial);
	}
	else {
		action.Add(ACTOR1, ALBHV_SetNaviTarget<NAVIGATION_TYPE::SOCIAL>);
		action.Add(ACTOR1, ALBHV_CheckNavigate);
		action.Add(ACTOR1, ALBHV_Navigation);
	}

	action.Join(ACTOR2, ACTOR1, ALBHV_WaitForSocialToArrive);

	action.Add(ACTOR2, ALBHV_TurnToSocial);
	action.Join(ACTOR1, ACTOR2, NULL);

	const auto pChao1 = Social_GetActorTask(tp, ACTOR1);
	const auto pChao2 = Social_GetActorTask(tp, ACTOR2);
	const auto like = AL_KW_GetLikeness(pChao1, pChao2);
	const auto meet = AL_KW_GetMeetChao(pChao1, pChao2);

	if (like < 0) {
		return;
	}

	if (like < 50) {
		if (meet >= 2 && njRandom() < 0.5f) {
			action.Add(ACTOR1, ALBHV_GenericGreet<false>);
			action.Add(ACTOR2, ALBHV_GenericGreet<false>);
		}
		else {
			action.Add(ACTOR1, ALBHV_HandShake<false>);
			action.Add(ACTOR2, ALBHV_HandShake<false>);
		}
	}
	else {
		action.Add(ACTOR1, ALBHV_ApproachCloser);
		action.Join(ACTOR2, ACTOR1, NULL);
		action.Add(ACTOR1, ALBHV_Hug<false>);
		action.Add(ACTOR2, ALBHV_Hug<false>);
	}
}

static int ALBHV_SassyBye(task* tp) {
	AL_BEHAVIOR* bhv = &GET_CHAOWK(tp)->Behavior;
	task* pOtherChao = Social_ChaoGetOther(tp, OTHER0);

	const Angle targetAngle = njArcTan2(
		-(pOtherChao->twp->pos.x - tp->twp->pos.x),
		-(pOtherChao->twp->pos.z - tp->twp->pos.z)
	);

	switch (bhv->Mode) {
		case 0:
			AL_SetMotionLink(tp, ALM_PUI);

			AL_FaceChangeEye(tp, ChaoEyes_Mean);
			AL_FaceChangeMouth(tp, ChaoMouth_None);

			AL_SE_CallV2(TONE(6, 55), 0, 0, 110, &tp->twp->pos);
			
			bhv->Mode++;
			bhv->Timer = 30;
			break;
			
		case 1:
			tp->twp->ang.y = AdjustAngle(tp->twp->ang.y, targetAngle, 512);
			
			if (DiffAngle(tp->twp->ang.y, targetAngle) <= 512) {
				if (!--bhv->Timer) {
					AL_SetMotionLink(tp, ALM_ARUKU);

					bhv->Mode++;
					bhv->Timer = 160;
				}
			}
			break;

		case 2:
			AL_ForwardSpd(tp, 0.015f);

			if (!--bhv->Timer) {
				return BHV_RET_FINISH;
			}
			break;
	}

	return BHV_RET_CONTINUE;
}


void ALS_GoodbyeSetup(task* tp) {
	const auto pChao1 = Social_GetActorTask(tp, ACTOR1);
	const auto pChao2 = Social_GetActorTask(tp, ACTOR2);
	const auto like = AL_KW_GetLikeness(pChao1, pChao2);
	const auto meet = AL_KW_GetMeetChao(pChao1, pChao2);

	Action& action = Social_GetNewAction(tp);

	action.Add(ACTOR1, ALBHV_PostureChangeStand);
	action.Add(ACTOR2, ALBHV_PostureChangeStand);
	action.Join(ACTOR1, ACTOR2, NULL);

	if (like < 0) {
		if (AL_EmotionGetValue(pChao1, EM_PER_CHARM) > 0 && njRandom() < 0.5f) {
			action.Add(ACTOR1, ALBHV_SassyBye);
		}

		if (AL_EmotionGetValue(pChao2, EM_PER_CHARM) > 0 && njRandom() < 0.5f) {
			action.Add(ACTOR2, ALBHV_SassyBye);
		}
	}
	else if (like < 50) {
		if (meet >= 2 && njRandom() < 0.5f) {
			action.Add(ACTOR1, ALBHV_GenericGreet<true>);
			action.Add(ACTOR2, ALBHV_GenericGreet<true>);
		}
		else {
			action.Add(ACTOR1, ALBHV_HandShake<true>);
			action.Add(ACTOR2, ALBHV_HandShake<true>);
		}
	}
	else {
		action.Add(ACTOR1, ALBHV_ApproachCloser);
		action.Join(ACTOR2, ACTOR1, NULL);
		action.Add(ACTOR1, ALBHV_Hug<true>);
		action.Add(ACTOR2, ALBHV_Hug<true>);
	}
}