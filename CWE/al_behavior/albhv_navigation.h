#pragma once

#include "al_behavior/al_social_intention.h"
#include "stdafx.h"

#include <Chao.h>
#include "move.h"

enum class NAVIGATION_TYPE {
    AIM,
    LOCKON,
    SOCIAL
};

template <NAVIGATION_TYPE type>
int ALBHV_SetNaviTarget(task* tp) {
    auto work = GET_CHAOWK_CWE(tp);

    switch (type) {
        case NAVIGATION_TYPE::AIM:
            work->NaviTargetPos = GET_MOVE_WORK(tp)->AimPos;
            break;
        case NAVIGATION_TYPE::LOCKON:
            work->NaviTargetPos = ALW_GetLockOnTask(tp)->twp->pos;
            break;
        case NAVIGATION_TYPE::SOCIAL:
            work->NaviTargetPos = Social_ChaoGetOther(tp, OTHER0)->twp->pos;
            break;
    }

    return BHV_RET_FINISH;
}

enum {
    MD_NAV_START,
    MD_NAV_WALK_START,
    MD_NAV_WALK,
    MD_NAV_JUMP_TO_POND_START,
    MD_NAV_JUMP_TO_POND,
    MD_NAV_SWIM_START,
    MD_NAV_SWIM,
    MD_NAV_CLIMB_START,
    MD_NAV_CLIMB_1,
    MD_NAV_CLIMB_2
};

int ALBHV_CheckNavigate(task* tp);
int NavigationControl(task* tp);
int ALBHV_Navigation(task* tp);

void CreatePathAtPos(size_t chaoID, NJS_POINT3& endPos);