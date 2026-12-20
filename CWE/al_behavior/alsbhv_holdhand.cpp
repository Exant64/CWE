#include "ChaoMain.h"
#include "SA2Structs.h"
#include "al_behavior/al_social_intention.h"
#include "al_motion.h"
#include "move.h"
#include "stdafx.h"
#include "..//SA2ModLoader.h"
#include "..//Chao.h"
#include "../al_social.h"
#include "../al_world.h"
#include "../ninja_functions.h"
#include "alsbhv_common.h"
#include <random>
#include "albhv.h"
#include <al_landmark.h>

#ifdef PATHFINDING
#include "al_behavior/albhv_navigation.h"
#endif

static int ALBHV_HoldHandsR(task* tp) {
	chaowk* work = GET_CHAOWK(tp);
	AL_BEHAVIOR* bhv = &work->Behavior;

	switch (bhv->Mode) {
		case 0:
			{
				NJS_POINT3 AimPos;
				AL_GetRandomAttrPos(LMA_GROUND1, &AimPos);
				MOV_SetAimPos(tp, &AimPos);
			}

			AL_SetMotionLink(tp, ALM_OTETE_R_WALK);

			if (njRandom() > 0.5f) {
				AL_FaceChangeEye(tp, ChaoEyes_ClosedHappy);
			}
			else {
				AL_FaceChangeEye(tp, ChaoEyes_Normal);
			}
			AL_FaceChangeMouth(tp, ChaoMouth_ClosedSmile);

			bhv->Mode++;
			[[fallthrough]];
			
		case 1:
			MOV_TurnToAim2(tp, 384);
			AL_ForwardAcc(tp, ChaoGlobal.WalkAcc * 0.4f);

			const float dist = MOV_DistFromAimXZ(tp);
			if (dist >= 0 && dist < 4) {
				return BHV_RET_FINISH;
			}
			
			break;
	}

	return BHV_RET_CONTINUE;
}

static void CalculateHoldHandsPosition(task* tp, NJS_POINT3* pOut) {
	NJS_VECTOR offsetVec = { 3, 0, 0 };

	njPushUnitMatrix();
	njTranslateEx(&tp->twp->pos);
	njRotateY(NULL, tp->twp->ang.y);
	sub_426CC0(_nj_current_matrix_ptr_, pOut, &offsetVec, 0);
	njPopMatrixEx();
}

int ALBHV_HoldHandsL(task* tp) {
	chaowk* work = GET_CHAOWK(tp);
	AL_BEHAVIOR* bhv = &work->Behavior;

	NJS_POINT3 otherChaoAimPos;
	task* pOtherChao = Social_ChaoGetOther(tp, OTHER0);
	CalculateHoldHandsPosition(pOtherChao, &otherChaoAimPos);

	switch (bhv->Mode) {
		case 0:
			AL_SetMotionLink(tp, ALM_OTETE_L_WALK);

			if (njRandom() > 0.5) {
				AL_FaceChangeEye(tp, ChaoEyes_ClosedHappy);
			}
			else {
				AL_FaceChangeEye(tp, ChaoEyes_Normal);
			}
			
			AL_FaceChangeMouth(tp, ChaoMouth_ClosedSmile);
			bhv->Mode++;
			[[fallthrough]];
		case 1:
			tp->twp->pos.x = (otherChaoAimPos.x - tp->twp->pos.x) * 0.1f + tp->twp->pos.x;
			tp->twp->pos.y = (otherChaoAimPos.y - tp->twp->pos.y) * 0.1f + tp->twp->pos.y;
			tp->twp->pos.z = (otherChaoAimPos.z - tp->twp->pos.z) * 0.1f + tp->twp->pos.z;

			tp->twp->ang.y = AdjustAngle(tp->twp->ang.y, pOtherChao->twp->ang.y, 1024);
			break;
	}

	return BHV_RET_CONTINUE;
}

void ALS_HoldHandSetup(task* pSocialTask) {
	Action& action = Social_GetNewAction(pSocialTask);

	action.Add(ACTOR1, ALBHV_GoNextToSocialRight);
	action.Join(ACTOR2, ACTOR1, ALBHV_SocialIdle);

	action.Add(ACTOR2, ALBHV_HoldHandsR);
	action.Join(ACTOR1, ACTOR2, ALBHV_HoldHandsL);
}
