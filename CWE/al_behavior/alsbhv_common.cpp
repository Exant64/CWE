#include "al_behavior/al_knowledge.h"
#include "al_behavior/al_social_intention.h"
#include "al_motion.h"
#include "stdafx.h"
#include "..//SA2ModLoader.h"
#include "..//Chao.h"
#include "../al_social.h"
#include "../al_world.h"
#include <ninja_functions.h>
#include <random>
#include "albhv.h"

// todo: cut when replaced
int ALBHV_WaitForSocialArrive(task* tp)
{
	chaowk* work = GET_CHAOWK(tp);
	AL_BEHAVIOR* bhv = &work->Behavior; // esi
	float dist;

	if (ALW_RecieveCommand(tp) == ALW_CMD_CHANGE) 
		return BHV_RET_BREAK;
	
	switch (bhv->Mode) {
	case 0:
		ALW_SendCommand(tp, ALW_CMD_GO);
		if (njRandom() > 0.65f)
			AL_FaceChangeEye(tp, ChaoEyes_ClosedHappy);
		AL_SetMotionLink(tp, 414);
		++bhv->Mode;
		bhv->Timer = 60;
	case 1:
		ALW_TurnToLockOn(tp, 512);

		dist = ALW_CalcDistFromLockOn(tp);
		if (dist >= 0 && dist < 4) {
			return 1;
		}

		break;
	}
	
	return 0;
}

// todo: cut when replaced (or keep around as fallback?)
int ALBHV_GoToSocial(task* a1) {
	chaowk* v1; // esi
	int v2; // eax
	AL_BEHAVIOR* v3; // esi
	float a2; // ST08_4
	double v5; // st7

	v1 = GET_CHAOWK(a1);
	v2 = v1->Behavior.Mode;
	v3 = &v1->Behavior;
	switch (v2) {
		case 0:
			AL_FaceChangeEye(a1, 4);
			v3->LimitTimer = 1800;
			if (++v3->Timer > 30)
			{
				AL_SetMotionLink(a1, ALM_ARUKU);
				++v3->Mode;
			}
			break;
		case 1:
			Social_TurnToOther(a1, OTHER0, 384);
			a2 = ChaoGlobal.WalkAcc * 0.8f;
			AL_ForwardAcc(a1, a2);
			break;
	}

	AL_SetMotionSpd(a1, 1.5f);

	v5 = Social_CalcDistFromOther(a1, OTHER0);
	if (v5 >= 0 && v5 < 4) {
		return BHV_RET_FINISH;
	}

	if (!--v3->LimitTimer) {
		return BHV_RET_BREAK;
	}

	return BHV_RET_CONTINUE;
}

int ALBHV_SocialIdle(task* tp) {
	AL_BEHAVIOR* bhv = &GET_CHAOWK(tp)->Behavior;

	switch (bhv->Mode) {
		case 0:
			AL_SetMotionLink(tp, ALM_STAND);
			bhv->Mode++;
	}
	
	return BHV_RET_CONTINUE;
}

int ALBHV_WaitForSocialToArrive(task* tp) {
	chaowk* work = GET_CHAOWK(tp);
	AL_BEHAVIOR* bhv = &work->Behavior;
	task* pChao = Social_ChaoGetOther(tp, OTHER0);
	float randval;

	const float maxDist = 30.f;

	switch (bhv->Mode) {
		case 0:
			// PostureChangeSit
			switch (AL_GetMotionPosture(tp)) {
			case AL_PST_LIE:
				AL_SetMotionLinkStep(tp, ALM_OKIRU, 40);
				break;
			case AL_PST_STAND:
				AL_SetMotionLinkStep(tp, ALM_GENKI_SUWARI, 40);
				break;
			case AL_PST_FUSE:
			default:
				break;
			}
			bhv->Mode++;
			break;
		case 1:
			if (!AL_IsMotionEnd(tp)) break;
			// copied straight from the albhv_rest.c decomp, all we want is a "spoof" rest action
			randval = njRandom();
			if (randval < 0.2f) {
				AL_SetMotionLinkStep(tp, ALM_HIMA_SIT, 40);
			}
			else if (randval < 0.3f) {
				AL_SetMotionLinkStep(tp, ALM_HIMA_SIT_PATAPATA, 40);
			}
			else if (randval < 0.4f) {
				AL_SetMotionLinkStep(tp, ALM_HIMA_SIT_GUDE, 40);
			}
			else if (randval < 0.5f) {
				AL_SetMotionLinkStep(tp, ALM_HIMA_SIT_PATA, 40);
			}
			else if (randval < 0.6f) {
				AL_SetMotionLinkStep(tp, ALM_HIMA_SIT_PATAPATA, 40);
			}
			else if (randval < 0.7f) {
				AL_SetMotionLinkStep(tp, ALM_HIMA_SIT_SWING, 40);
			}
			else if (randval < 0.8f) {
				if (njRandom() < 0.5f) {
					AL_SetMotionLinkStep(tp, ALM_HIMA_SIT_LOOK_R, 40);
				}
				else {
					AL_SetMotionLinkStep(tp, ALM_HIMA_SIT_LOOK_L, 40);
				}
			}
			else {
				AL_SetMotionLinkStep(tp, ALM_HIMA_SIT_PORI, 40);
			}

			bhv->Mode++;
			break;
		case 2:
			if (njDistanceP2P(&work->pos, &GET_CHAOWK(pChao)->pos) < maxDist) {
				if (AL_KW_GetLikeness(tp, pChao) > 0) {
					AL_FaceChangeEye(tp, ChaoEyes_ClosedUp);
					AL_FaceChangeMouth(tp, ChaoMouth_ClosedSmile);
				}

				AL_IconSet(tp, 1, 90);

				bhv->Mode++;
			}

			break;
		case 3:
			// PostureChangeStand copypasta ik ik pretty nasty
			switch (AL_GetMotionPosture(tp)) {
				case AL_PST_SIT:
					AL_SetMotionLinkStep(tp, ALM_GENKI_TATI, 40);
					break;
				case AL_PST_LIE:
					AL_SetMotionLinkStep(tp, ALM_JUMP_UP, 40);
					break;
				case AL_PST_FUSE:
					AL_SetMotionLinkStep(tp, ALM_KOKEOKI, 35);
					break;
				case AL_PST_STAND:
				default:
					break;
			}
			bhv->Mode++;
			break;
		case 4:
			if (AL_IsMotionEnd(tp)) break;

			AL_SetMotionLink(tp, ALM_ARUKU);
			bhv->Mode++;
			[[fallthrough]];
		case 5:
			const int ang = Social_TurnToOther(tp, OTHER0, 384);
			if (ang < 384) {
				AL_SetMotionLink(tp, ALM_STAND);
				bhv->Mode++;
			}

			break;
	}

	const float dist = Social_CalcDistFromOther(tp, OTHER0);
	if (dist >= 0 && dist < 4) {
		return BHV_RET_FINISH;
	}

	return BHV_RET_CONTINUE;
}

int ALBHV_TurnToSocial(task* tp) {
	AL_BEHAVIOR* bhv = &GET_CHAOWK(tp)->Behavior;

	const int ang = Social_TurnToOther(tp, OTHER0, 384);
	if (ang < 384) {
		return BHV_RET_FINISH;
	}

	switch (bhv->Mode) {
		case 0:
			AL_SetMotionLink(tp, ALM_ARUKU);
			bhv->Mode++;
			break;
	}

	return BHV_RET_CONTINUE;
}

int ALBHV_ApproachCloser(task* tp) {
	AL_BEHAVIOR* bhv = &GET_CHAOWK(tp)->Behavior;

	switch (bhv->Mode) {
		case 0:
            AL_SetMotionLink(tp, ALM_ARUKU);
            ++bhv->Mode;
		case 1:
			Social_TurnToOther(tp, OTHER0, 384);
			AL_ForwardAcc(tp, ChaoGlobal.WalkAcc * 0.8f);
			break;
	}

	AL_SetMotionSpd(tp, 1.5);

	const float dist = Social_CalcDistFromOther(tp, OTHER0);
	if (dist >= 0 && dist < 3) {
		return BHV_RET_FINISH;
	}

	return BHV_RET_CONTINUE;
}

static void GoNextToSocialSetAim(task* tp, const task* pOtherChao) {
	NJS_VECTOR finalPos = { 3,0,0 };
	NJS_POINT3 aim;

	njPushUnitMatrix();
	njTranslateEx(&pOtherChao->twp->pos);
	RotateY(pOtherChao->twp->ang.y);
	sub_426CC0(_nj_current_matrix_ptr_, &aim, &finalPos, 0);
	njPopMatrixEx();

	MOV_SetAimPos(tp, &aim);
}

int ALBHV_GoNextToSocialRight(task* tp) {
	chaowk* work = GET_CHAOWK(tp);
	AL_BEHAVIOR* bhv = &work->Behavior;

	const task* pOtherChao = Social_ChaoGetOther(tp, OTHER0);
	const int ANGLE_SPD = 512;

	switch (bhv->Mode) {
		case 0:
			AL_SetMotionLink(tp, ALM_ARUKU);

			bhv->LimitTimer = 60 * 30;
			bhv->Timer = 0;
			bhv->Mode++;

			[[fallthrough]];
		case 1:
			GoNextToSocialSetAim(tp, pOtherChao);

			MOV_TurnToAim2(tp, ANGLE_SPD);
			AL_ForwardAcc(tp, GET_GLOBAL()->WalkAcc * 0.8f);

			if (MOV_DistFromAimXZ(tp) < 0.5f) {
				bhv->Mode++;
			}
			break;
		case 2:
			work->ang.y = AdjustAngle(work->ang.y, pOtherChao->twp->ang.y, ANGLE_SPD);

			if (DiffAngle(pOtherChao->twp->ang.y, work->ang.y) <= ANGLE_SPD) {
				return BHV_RET_FINISH;
			}
			break;
	}

	if (bhv->LimitTimer-- <= 0) {
		return BHV_RET_FINISH;
	}

	return BHV_RET_CONTINUE;
}