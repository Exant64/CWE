#include "stdafx.h"
#include <imgui/imgui_impl_win32.h>
#include <imgui/imgui_impl_dx9.h>
#include "imgui/imgui.h"
#include <FunctionHook.h>
#include <d3d9.h>
#include <al_world.h>
#include <Chao.h>
#include "chaofile.h"
#include "al_emotion.h"
#include <al_behavior/albhv.h>
#include <al_behavior/alsbhv_common.h>
#include <al_daynight.h>
#include <ChaoMain.h>
#include <al_draw.h>
#include <imgui_debug_motionstrings.h>
#include <al_draw.h>
#include <api/api_accessory.h>
#include <al_behavior/al_behavior.h>
#include <al_behavior/albhv_bully.h>
#include <al_daynight_rain.h>
#include <al_speechbubble.h>
#include "al_chao_info.h"
#include "al_behavior/al_social_intention.h"
#include <al_guest.h>

#include <data/more_faces.h>
#include <libloaderapi.h>
#include <windows.h>
#include <commdlg.h>
#include <cstddef>
#include <cstdint>

#include "navigation/navsys.h"
#include "navigation/navsys_generator.h"
#include "navigation/navsys_internal.h"

static bool ShowParamMenu = false;
static int ParamIndex = 0;
static CHAO_PARAM_GC* ParamPointer = NULL;

static int SelectedChaoIndex;
static int SelectedOtherChaoIndex;
static bool ShowGardenInfo = false;
static bool ShowChaoInfo = false;
static bool ShowDNC = false;
static bool ShowLight = false;
static bool ShowTaskList = false;
static bool ShowChaoSoundMenu = false;
static bool ShowItemsMenu = false;
static bool ShowAccessoryMenu = false;
static bool ShowMarketMenu = false;
static bool ShowSoundsMenu = false;
static bool ShowMoreFacesMenu = false;
static bool ShowNavSysMenu = false;
static bool ShowGuestMenu = false;

static void ConvertName(char* pName, char* pOut) {
    FastcallFunctionPointer(void, sub_57A6F0, (char* a1, int a2), 0x57A6F0);

    wchar_t namebuf[128];

    sub_57A6F0(pName, (int)namebuf);
    WcConvFromCStr((int)pOut, (int)namebuf, Language == 0);
}

static task* GetSelectedChao() {
    return ALW_GetTaskCount(0, SelectedChaoIndex);
}

static task* GetSelectedOtherChao() {
    return ALW_GetTaskCount(0, SelectedOtherChaoIndex);
}

static int SetMusicBhv(task* tp) {
    ((task_exec)0x0059D410)(tp);

    return BHV_RET_CONTINUE;
}

static int SetSToyBhv(task* tp) {
    ((task_exec)0x55E7A0)(tp);

    return BHV_RET_CONTINUE;
}

static void MoreFacesMenu() {
    if(!ShowMoreFacesMenu) return;
    if(!playerpwp[0]) return;

    task* pHeld = playerpwp[0]->htp;
    if(!pHeld) return;
    if(pHeld->exec != ChaoExecutor) return;
    
    static int index = 0;

    static const char* PersonalityStrings[] = {
        "CURIOSITY",
        "KINDNESS",
        "AGRESSIVE",
        "Naive/SLEEPY_HEAD",
        "SOLITUDE",
        "VITALITY",
        "GLUTTON",
        "REGAIN",
        "SKILLFUL",
        "CHARM",
        "CHATTY",
        "Carefree/CALM",
        "FICKLE"
    };

    static const char* RangeStrings[] = {
        "Low",
        "Mid",
        "High"
    };

    if(ShowMoreFacesMenu && ImGui::Begin("More Faces Debug", &ShowMoreFacesMenu)) {
        ImGui::SliderInt("Select", &index, 0, _countof(NewFaceEntries) - 1);

        const auto& entry = NewFaceEntries[index];

        AL_FaceChangeEye(pHeld, entry.Eye);
        AL_FaceChangeMouth(pHeld, entry.Mouth);
        
        for(size_t i = 0; i < entry.PersonalityCount; ++i) {
            ImGui::Text("%s %s", RangeStrings[entry.PersonalityCheckRanges[i]], PersonalityStrings[entry.PersonalityKinds[i] - EM_PER_CURIOSITY]);
        }

        ImGui::End();
    }
}

static void ChaoParamMenu() {
    if(!ShowParamMenu) return;

    if(ImGui::Begin("ChaoParam", &ShowParamMenu)) {
        ImGui::SliderInt("Index", &ParamIndex, 0, 23);

        if(ParamPointer) {
            ImGui::PushStyleColor(ImGuiCol_Text, ImColor(128,128,255,255).Value);

            ImGui::Text("Selected param pointer: %p", ParamPointer);
            ImGui::SameLine();
            if(ImGui::Button("Deselect")) {
                ParamPointer = nullptr;
            }

            ImGui::PopStyleColor();
        }

        CHAO_PARAM_GC* pParam = !ParamPointer ? &ChaoInfo::Instance()[ParamIndex] : ParamPointer;

        if (ImGui::BeginTabBar("param_tab_bar")) {
            if (ImGui::BeginTabItem("General")) {
                if(ImGui::Button("Load .chao File")) {
                    OPENFILENAMEW ofn {0 };
                    wchar_t filename[MAX_PATH] {};

                    ofn.lStructSize = sizeof(ofn);
                    ofn.hwndOwner = NULL;
                    ofn.lpstrFilter = L"Chao Files (*.chao)\0*.chao\0\0";
                    ofn.lpstrFile = filename;
                    ofn.nMaxFile = sizeof(filename);
                    ofn.Flags = OFN_READONLY | OFN_NOCHANGEDIR | OFN_EXPLORER | OFN_FILEMUSTEXIST;
                    ofn.lpstrDefExt = L"chao";

                    if(GetOpenFileNameW(&ofn)) {
                        LoadChaoFile(filename, *(CHAO_SAVE_INFO*)pParam);
                    }
                }

                {
                    char namebuf[256];

                    ConvertName(pParam->name, namebuf);
                    ImGui::Text("Vanilla Name: %s", namebuf);

                    ConvertName(GET_CWEPARAM(pParam)->Name, namebuf);
                    ImGui::Text("CWE Name: %s", namebuf);
                }

                Sint8 step = 1;
                ImGui::InputScalar("Type", ImGuiDataType_U8, &pParam->type, &step);
                ImGui::InputScalar("Place", ImGuiDataType_S8, &pParam->place);

                {
                    Sint16 min = -100, max = 100;
                    ImGui::SliderScalar("Like", ImGuiDataType_S16, &pParam->like, &min, &max);
                }

                ImGui::InputScalar("ClassNum", ImGuiDataType_S8, &pParam->ClassNum);
                if(ImGui::Button("Remove from class")) {
                    pParam->ClassNum = -1;
                }
                
                ImGui::InputScalar("age", ImGuiDataType_S16, &pParam->age);
                ImGui::InputScalar("old", ImGuiDataType_S16, &pParam->old);
                ImGui::InputScalar("life", ImGuiDataType_S16, &pParam->life);
                ImGui::InputScalar("LifeMax", ImGuiDataType_S16, &pParam->LifeMax);

                if(ImGui::TreeNode("ID")) {
                    ImGui::Text("gid[2] = { %x, %x }", pParam->ChaoID.gid[0], pParam->ChaoID.gid[1]);
                    ImGui::Text("id[2] = { %x, %x }", pParam->ChaoID.id[0], pParam->ChaoID.id[1]);

                    ImGui::Text("num = %d", pParam->ChaoID.num);

                    ImGui::TreePop();
                }

                ImGui::InputInt("LifeTimer", &pParam->LifeTimer);

                ImGui::EndTabItem();
            }

            if (ImGui::BeginTabItem("BodyInfo")) {
                Sint8 step = 1;

                ImGui::SliderFloat("growth", &pParam->body.growth, 0, 1.2f);
                ImGui::SliderFloat("HPos", &pParam->body.HPos, -1, 1);
                ImGui::SliderFloat("VPos", &pParam->body.VPos, -1, 1);
                ImGui::Separator();
                ImGui::InputScalar("DefaultEyeNum", ImGuiDataType_U8, &pParam->body.DefaultEyeNum, &step);
                ImGui::InputScalar("DefaultMouthNum", ImGuiDataType_U8, &pParam->body.DefaultMouthNum, &step);
                ImGui::InputScalar("HonbuNum", ImGuiDataType_U8, &pParam->body.HonbuNum);
                ImGui::InputScalar("ObakeHead", ImGuiDataType_U8, &pParam->body.ObakeHead, &step);
                ImGui::InputScalar("ObakeBody", ImGuiDataType_U8, &pParam->body.ObakeBody);
                ImGui::InputScalar("MedalNum", ImGuiDataType_U8, &pParam->body.MedalNum, &step);
                ImGui::InputScalar("ColorNum", ImGuiDataType_U8, &pParam->body.ColorNum, &step);
                ImGui::Checkbox("NonTex", (bool*)&pParam->body.NonTex);
                ImGui::InputScalar("JewelNum", ImGuiDataType_U8, &pParam->body.JewelNum, &step);

                {
                    uint8_t min = 0;
                    uint8_t max = 2;
                    ImGui::SliderScalar("MultiNum", ImGuiDataType_U8, &pParam->body.MultiNum, &min, &max);
                }

                ImGui::InputScalar("EggColor", ImGuiDataType_S8, &pParam->body.EggColor);

                ImGui::InputScalar("FormNum", ImGuiDataType_U8, &pParam->body.FormNum);
                ImGui::InputScalar("FormSubNum", ImGuiDataType_U8, &pParam->body.FormSubNum);

                static_assert(sizeof(bool) == sizeof(uint8_t));
                ImGui::EndTabItem();
            }

            if (ImGui::BeginTabItem("Emotion")) {
                static const char* EmotionStrings[] = {
                    "PLEASURE",
                    "ANGER",
                    "SORROW",
                    "FEAR",
                    "SURPRISE",
                    "PAIN",
                    "RELAX",
                    "TOTAL",
                    "SLEEPY",
                    "SLPDPTH",
                    "HUNGER",
                    "BREED",
                    "TEDIOUS",
                    "LONELY",
                    "TIRE",
                    "STRESS",
                    "NOURISH",
                    "CONDITN",
                    "THIRSTY",
                    "CURIOSITY",
                    "KINDNESS",
                    "AGRESSIVE",
                    "SLEEPY_HEAD",
                    "SOLITUDE",
                    "VITALITY",
                    "GLUTTON",
                    "REGAIN",
                    "SKILLFUL",
                    "CHARM",
                    "CHATTY",
                    "CALM",
                    "FICKLE"
                };

                for(size_t i = 0; i < _countof(EmotionStrings); ++i) {
                    if(i < EM_ST_SLEEPY) {
                        static Uint8 sliderMin = 0;
                        static Uint8 sliderMax = 200;
                        ImGui::SliderScalar(EmotionStrings[i], ImGuiDataType_U8, &pParam->emotion.Mood[i], &sliderMin, &sliderMax);
                    }
                    else if (i < EM_PER_CURIOSITY) {
                        static Uint16 sliderMin = 0;
                        static Uint16 sliderMax = 10000;
                        ImGui::SliderScalar(EmotionStrings[i], ImGuiDataType_U16, &pParam->emotion.State[i - EM_ST_SLEEPY], &sliderMin, &sliderMax);
                    }
                    else {
                        static Sint8 sliderMin = -100;
                        static Sint8 sliderMax = 100;
                        ImGui::SliderScalar(EmotionStrings[i], ImGuiDataType_S8, &pParam->emotion.Personality[i - EM_PER_CURIOSITY], &sliderMin, &sliderMax);
                    }
                }

                ImGui::EndTabItem();
            }

            if (ImGui::BeginTabItem("CWE")) {
                CHAO_PARAM_CWE* pParamCwe = GET_CWEPARAM(pParam);

                for (size_t i = 0; i < 4; ++i) {
                    const char* paramFlagNames[] = {
                        "NAME_NEW",
                        "OLD_GUEST_CHECK",
                        "PARTS_CONVERSION",
                        "ACCESSORIES_NEW",
                    };
                    
                    ImGui::CheckboxFlags(paramFlagNames[i], &pParamCwe->Flags, (1 << i));
                }

                ImGui::Checkbox("ShinyJewelMonotone", (bool*)&pParamCwe->ShinyJewelMonotone);
                ImGui::InputScalar("LobbyTextureValue", ImGuiDataType_S8, &pParamCwe->LobbyTextureValue);
                ImGui::InputScalar("EyeAlignment", ImGuiDataType_S8, &pParamCwe->EyeAlignment);
                ImGui::InputScalar("EyeColor", ImGuiDataType_S8, &pParamCwe->EyeColor);
                ImGui::InputScalar("UpgradeCounter", ImGuiDataType_S8, &pParamCwe->UpgradeCounter);
                ImGui::InputScalar("XGradeValue", ImGuiDataType_S8, &pParamCwe->XGradeValue);
                ImGui::Checkbox("DCWings", &pParamCwe->DCWings);
                ImGui::Checkbox("Negative", &pParamCwe->Negative);
                Sint16 step = 1;
                ImGui::InputScalar("Birthday", ImGuiDataType_S16, &pParamCwe->Birthday, &step);
                ImGui::Checkbox("ForceReincarnate", &pParamCwe->ForceReincarnate);

                ImGui::InputText("TypeID", pParamCwe->TypeID, sizeof(pParamCwe->TypeID));

                ImGui::InputScalar("MusicFlag_CWE", ImGuiDataType_U8, &pParamCwe->MusicFlag_CWE);
                ImGui::InputScalar("DanceFlag_CWE", ImGuiDataType_U8, &pParamCwe->DanceFlag_CWE);

                ImGui::EndTabItem();
            }

            ImGui::EndTabBar();
        }

        ImGui::End();
    }
}

static void ChaoInfoMenu() {
    if (ShowChaoInfo && ImGui::Begin("Chao Info", &ShowChaoInfo)) {
        ImGui::SliderInt("ID", &SelectedChaoIndex, 0, ALW_CountEntry(0));

        task* pChao = GetSelectedChao();
        if (!pChao) {
            ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1, 0, 0, 1));
            ImGui::Text("Chao with selected ID not found!");
            ImGui::PopStyleColor();
            ImGui::End();
            return;
        }

        chaowk* work = GET_CHAOWK(pChao);
        auto pParamCwe = GET_CWEPARAM(pChao);
        auto* move_work = GET_MOVE_WORK(pChao);

        if (ImGui::Button("Show Param")) {
            const CHAO_SAVE_INFO* pInfo = (CHAO_SAVE_INFO*)work->pParamGC;
            const CHAO_SAVE_INFO* pInfoList = GardenInfoList[0].chao;
            if(pInfo >= pInfoList && pInfo <= &pInfoList[23]) {
                ParamPointer = NULL;
                ParamIndex = int(pInfo - pInfoList);
            }
            else {
                ParamPointer = work->pParamGC;
            }

            ShowParamMenu = true;
        }

        if (ImGui::BeginTabBar("chao_tab_bar")) {
            if (ImGui::BeginTabItem("General")) {
                ImGui::InputScalarN("Position", ImGuiDataType_Float, &work->pos, 3);

                static bool ChaoDebugDistEnabled = false;
                ImGui::Checkbox("Distance Debug", &ChaoDebugDistEnabled);
                if (ChaoDebugDistEnabled) {
                    ChaoDebugDistSelected = pChao;
                    ImGui::SliderFloat("Distance", &ChaoDebugDist, 1, 1000);
                }
                else {
                    ChaoDebugDistSelected = NULL;
                }

                ImGui::EndTabItem();
            }

            if (ImGui::BeginTabItem("Face")) {
                ImGui::Text("EyeDefaultNum: %d", work->Face.EyeDefaultNum);
                ImGui::Text("EyeCurrNum: %d", work->Face.EyeCurrNum);
                ImGui::Text("MouthDefaultNum: %d", work->Face.MouthDefaultNum);
                ImGui::Text("MouthCurrNum: %d", work->Face.MouthCurrNum);

                ImGui::EndTabItem();
            }


            if (ImGui::BeginTabItem("World")) {
                ImGui::Text("IsCommunication: %p", ALW_IsCommunication(pChao));
                ImGui::Text("command: %d", GET_ALW_ENTRY_WORK(pChao)->command);
                ImGui::Text("command: %d", GET_ALW_ENTRY_WORK(pChao)->command);
                ImGui::Text("command_value: %d", GET_ALW_ENTRY_WORK(pChao)->command_value);

                ImGui::EndTabItem();
            }

            if (ImGui::BeginTabItem("Accessories")) {
                const auto& items = ItemMetadata::Get()->GetIDs(ALW_CATEGORY_ACCESSORY);

                static const char* AccessoryStrings[3000];
                static size_t AccessoryIndices[3000];
                int setID[4] = { -1, -1, -1, -1 };

                const char* slotNames[] = {
                    "Head",
                    "Face",
                    "Generic1",
                    "Generic2"
                };

                for (size_t i = 0; i < 4; ++i) {
                    ImGui::Text(
                        "%s (internal data ParamID:%s Data1ID:%s Index: %d)", 
                        slotNames[i],
                        pParamCwe->Accessories[i].ID, 
                        GET_CHAOWK_CWE(pChao)->AccessoryCalculatedID[i], 
                        GET_CHAOWK_CWE(pChao)->AccessoryIndices[i]
                    );

                    size_t count = 0;
                    for (size_t id = 0; id < items.size(); ++id) {
                        if (GetAccessoryData(id).SlotType != i) continue;
                        AccessoryIndices[count] = id;
                        AccessoryStrings[count++] = items[id].data();
                    }
                    AccessoryStrings[count] = NULL;

                    ImGui::PushID(i);
                    if (ImGui::Combo("Set ID", &setID[i], AccessoryStrings, count)) {
                        strcpy_s(pParamCwe->Accessories[i].ID, AccessoryStrings[setID[i]]);
                        AL_SetAccessory(pChao, AccessoryIndices[setID[i]]);
                    }
                    ImGui::PopID();

                    if (GET_CHAOWK_CWE(pChao)->AccessoryIndices[i] == -1) continue;
                    
                    for (size_t j = 0; j < GetAccessoryColorCount(GET_CHAOWK_CWE(pChao)->AccessoryIndices[i]); ++j) {
                        NJS_COLOR* pCol = (NJS_COLOR*) & pParamCwe->Accessories[i].ColorSlots[j];
                        ImGui::PushID(i * 10 + j);
                        float col[3];
                        col[0] = pCol->argb.r / 255.f;
                        col[1] = pCol->argb.g / 255.f;
                        col[2] = pCol->argb.b / 255.f;
                        if (ImGui::ColorEdit3("color", col)) {
                            pCol->argb.r = Uint8(col[0] * 255.f);
                            pCol->argb.g = Uint8(col[1] * 255.f);
                            pCol->argb.b = Uint8(col[2] * 255.f);
                            pParamCwe->Accessories[i].ColorFlags |= (1 << j);
                        }
                        ImGui::PopID();
                    }
                }

                ImGui::EndTabItem();
            }

            if (ImGui::BeginTabItem("Behavior")) {
                AL_BEHAVIOR* bhv = &GET_CHAOWK(pChao)->Behavior;
                ImGui::Text("Mode %d SubMode %d Timer %d SubTimer %d", bhv->Mode, bhv->SubMode, bhv->Timer, bhv->SubTimer);
                
                if (ImGui::TreeNode("Start behaviors")) {
                    if (ImGui::Button("TV")) {
                        int ALBHV_GoToTV(task* tp);
                        
                        AL_SetBehavior(pChao, ALBHV_GoToTV);
                    }
                    if (ImGui::Button("Piano")) {
                        AL_SetBehavior(pChao, ALBHV_GoToPiano);
                    }
                    if (ImGui::Button("Boat")) {
                        AL_SetBehavior(pChao, ALBHV_GoToBoat);
                    }
                    if (ImGui::Button("Float")) {
                        AL_SetBehavior(pChao, ALBHV_GoToFloat);
                    }
                    if (ImGui::Button("Music")) {
                        AL_SetBehavior(pChao, SetMusicBhv);
                    }
                    if (ImGui::Button("SToy")) {
                        AL_SetBehavior(pChao, SetSToyBhv);
                    }

                    ImGui::TreePop();
                }

                if (ImGui::TreeNode("Start Social Behaviors")) {
                    ImGui::SliderInt("Other Chao ID", &SelectedOtherChaoIndex, 0, ALW_CountEntry(0));

                    task* pOtherChao = GetSelectedOtherChao();
                    if (pOtherChao) {
                        ALW_LockOn(pChao, pOtherChao);

                        if (ImGui::Button("NSocial")) {
                            SocialTest(pChao, pOtherChao);
                        }

                        if (ImGui::Button("Talk")) {
                            AL_SetBehavior(pChao, ALBHV_Talk);
                        }
                    }
                    ImGui::TreePop();
                }

                for(size_t b = 0; b < 16; ++b) {
                    if(b == work->Behavior.CurrBhvFuncNum) {
                        ImGui::PushStyleColor(ImGuiCol_Text, ImColor(100,255,100).Value);
                    }

                    ImGui::Text("%p", work->Behavior.BhvFuncList[b]);

                    if(b == work->Behavior.CurrBhvFuncNum) {
                        ImGui::PopStyleColor();
                    }
                }
                ImGui::EndTabItem();
            }

            if (ImGui::BeginTabItem("Perception")) {
                const AL_PERCEPTION_INFO* perceptionList[] = {
                    &work->Perception.Player,
                    &work->Perception.Chao,
                    &work->Perception.Fruit,
                    &work->Perception.Tree,
                    &work->Perception.Toy
                };

                const char* const perceptionDropDownNames[] = {
                    "Players",
                    "Chao",
                    "Fruit",
                    "Tree",
                    "Toy"
                };

                static_assert(_countof(perceptionList) == _countof(perceptionDropDownNames));

                task* pToy = AL_GetFoundToyTask(pChao);
                if (pToy) {
                    ImGui::Text("Toy Name: %s", pToy->name);
                    ImGui::Separator();
                }
                
                ImGui::Text("SightRange: %f", work->Perception.SightRange);
                ImGui::Text("SightAngle: %d (%f deg)", work->Perception.SightAngle, NJM_ANG_DEG(work->Perception.SightAngle));
                ImGui::Text("SightAngleHalf: %d (%f deg)", work->Perception.SightAngleHalf, NJM_ANG_DEG(work->Perception.SightAngleHalf));
                ImGui::Text("HearRange: %f", work->Perception.HearRange);
                ImGui::Text("SmellRange: %f", work->Perception.SmellRange);

                for (size_t i = 0; i < _countof(perceptionList); i++) {
                    const AL_PERCEPTION_INFO* perception = perceptionList[i];
                    if (ImGui::TreeNode(perceptionDropDownNames[i])) {
                        ImGui::Text("InSightFlag: %d", perception->InSightFlag);
                        ImGui::Text("HeardFlag: %d", perception->HeardFlag);
                        ImGui::Text("SmellFlag: %d", perception->SmellFlag);
                        ImGui::Text("NearestDist: %f", perception->NearestDist);
                        ImGui::Text("NearestNum: %d", perception->NearestNum);

                        char buf[40];
                        sprintf_s(buf, "%s_%d", perceptionDropDownNames[i], i);

                        if (ImGui::TreeNode(buf, "Entries (%d)", perception->nbPerception)) {
                            for (size_t j = 0; j < perception->nbPerception; j++) {
                                sprintf_s(buf, "%s_%d_%d", perceptionDropDownNames[i], i, j);
                                if (!ImGui::TreeNode(buf, "Entry %d", int(j))) continue;

                                auto* link = &perception->field_18[j];
                                ImGui::Text("Info: %d %d %d %d", int(link->info[0]), int(link->info[1]), int(link->info[2]), int(link->info[3]));
                                ImGui::Text("dist: %f", link->dist);
                                ImGui::Text("InSightFlag: %d", link->InSightFlag);
                                ImGui::Text("HearFlag: %d", link->HearFlag);
                                ImGui::Text("SmellFlag: %d", link->SmellFlag);

                                // todo: pEntry view opener
                                if (!link->pEntry) {
                                    ImGui::Text("No al_entry_work?");
                                }
                                else if (!link->pEntry->tp) {
                                    ImGui::Text("No al_entry_work->tp?");
                                }
                                else {
                                    const char* taskName = link->pEntry->tp->name;
                                    ImGui::Text("Name: %s", !taskName ? "(no name)" : taskName);
                                }

                                ImGui::TreePop();
                            }
                            ImGui::TreePop();
                        }
                        ImGui::TreePop();
                    }
                }

                ImGui::EndTabItem();
            }

            if (ImGui::BeginTabItem("Flags")) {
                const Uint32 bits[] = {
                    BIT_1,
                    BIT_2,
                    BIT_3,
                    BIT_4,
                    BIT_5,
                    BIT_9,
                    BIT_10,
                    BIT_11,
                    BIT_12,
                    BIT_13
                };

                const char* const flagsStrings[] = {
                    "Move",
                    "Motion",
                    "CCL",
                    "BHV",
                    "Buyo",
                    "Draw",
                    "Hold Left",
                    "Hold Right", 
                    "Is Visible",
                    "Race BHV"
                };
                
                static_assert(_countof(flagsStrings) == _countof(bits));

                for (size_t i = 0; i < _countof(flagsStrings); i++) {
                    bool flagEnabled = (work->ChaoFlag & bits[i]);
                    ImGui::Checkbox(flagsStrings[i], &flagEnabled);
                    if (!flagEnabled) {
                        work->ChaoFlag &= ~bits[i];
                    }
                    else {
                        work->ChaoFlag |= bits[i];
                    }
                }

                ImGui::EndTabItem();
            }

            if (ImGui::BeginTabItem("MotionTable")) {
                const char* const poseNames[] = {
                    "None",
                    "AL_PST_STAND",
                    "AL_PST_SIT",
                    "AL_PST_LIE",
                    "AL_PST_FUSE",
                    "AL_PST_OTHERS"
                };

                static int poseFilter = 0;

                ImGui::Text("Pose: %s (%d)", poseNames[work->MotionCtrl.posture + 1], work->MotionCtrl.posture);

                static int animID = 0;
                int currentAnimID = work->MotionCtrl.curr_num;
                ImGui::Text("Current Animation: %s (%d)", MotionNames[currentAnimID], currentAnimID);
                ImGui::Text("Speed: %f %f", work->MotionCtrl.minfo[0].spd, work->MotionCtrl.minfo[1].spd);

                ImGui::Combo("Filter for pose: %s (%d)", &poseFilter, poseNames, IM_ARRAYSIZE(poseNames));
                if (poseFilter > 0) {
                    int pose = poseFilter - 1;
                    if (ImGui::TreeNode("Filter results")) {
                        MotionTableAction* entries = (MotionTableAction*)GetDataDllProcAddr("al_motion_table");
                        for (size_t i = 0; i <= ALM_TAIL; i++) {
                            if (entries[i].field_6 != pose) continue;
                            ImGui::Text("%s (%d)", MotionNames[i], i);
                        }
                        ImGui::TreePop();
                    }
                }

                ImGui::Combo("Animation", &animID, MotionNames, IM_ARRAYSIZE(MotionNames));

                ImGui::InputInt("Anim ID", &animID);
                ImGui::SameLine();
                if (ImGui::Button("Link")) {
                    AL_SetMotionLink(pChao, animID);
                }

                static float motionSpd = 1.0f;
                ImGui::SliderFloat("Motion Spd", &motionSpd, 0, 2);
                ImGui::SameLine();
                if (ImGui::Button("Set")) {
                    AL_SetMotionSpd(pChao, motionSpd);
                }
                ImGui::EndTabItem();
            }
            
            if (ImGui::BeginTabItem("Move")) {
                ImGui::Text("Aim: %f %f %f", move_work->AimPos.x, move_work->AimPos.y, move_work->AimPos.z);
                ImGui::Text("DistFromAim: %f", MOV_DistFromAim(pChao));
                ImGui::Text("DistFromAimXZ: %f", MOV_DistFromAimXZ(pChao));

                ImGui::EndTabItem();
            }

            if (ImGui::BeginTabItem("Shape")) {
                static const char* PartNodeNames[] = {
                    "AL_PART_ROOT",
                    "AL_PART_BODY",
                    "AL_PART_ARM_L_POS",
                    "AL_PART_ARM_L",
                    "AL_PART_HAND_L",
                    "AL_PART_REG_L_POS",
                    "AL_PART_REG_L",
                    "AL_PART_TAIL_POS",
                    "AL_PART_TAIL",
                    "AL_PART_ARM_R_POS",
                    "AL_PART_ARM_R",
                    "AL_PART_HAND_R",
                    "AL_PART_REG_R_POS",
                    "AL_PART_REG_R",
                    "AL_PART_NECK",
                    "AL_PART_HEAD_POS",
                    "AL_PART_HEAD",
                    "AL_PART_EYE_L_POS",
                    "AL_PART_EYE_L",
                    "AL_PART_EYELID_L",
                    "AL_PART_EYE_R_POS",
                    "AL_PART_EYE_R",
                    "AL_PART_EYELID_R",
                    "AL_PART_FEELER_L",
                    "AL_PART_EAR_L",
                    "AL_PART_FEELER_R",
                    "AL_PART_EAR_R",
                    "AL_PART_MOUTH",
                    "AL_PART_TONGUE_POS",
                    "AL_PART_FOREHEAD",
                    "AL_PART_HORN_L",
                    "AL_PART_HORN_R",
                    "AL_PART_OFFICE_POS",
                    "AL_PART_OFFICE",
                    "AL_PART_BACK",
                    "AL_PART_NAVEL",
                    "AL_PART_WING_L_POS",
                    "AL_PART_WING_L",
                    "AL_PART_WING_R_POS",
                    "AL_PART_WING_R",
                };     

                if (ImGui::TreeNode("Objects")) {
                    for(size_t i = 0; i < 40; ++i) {
                        AL_OBJECT* pObj = work->Shape.CurrObjectList[i];
                        if(pObj && ImGui::TreeNode(pObj, "%d (%s)", int(i), PartNodeNames[i])) {
                            auto pMdl = pObj->pModel;
                            if (pMdl) {
                                if (ImGui::TreeNode("VertInfo")) {
                                    for(size_t v = 0; v < pMdl->nbVertex; ++v) {
                                        const auto& vert = pMdl->pVertexInfo[v];
                                        ImGui::Text(
                                            "%d: Velo(%f %f %f), Weight(%f), Spring(%f), Frict(%f)",
                                            int(v),
                                            vert.Velo.x, vert.Velo.y, vert.Velo.z,
                                            vert.Weight,
                                            vert.Spring,
                                            vert.Friction
                                        );
                                    }

                                    ImGui::TreePop();
                                }
                            }

                            if (ImGui::TreeNode("Buyo")) {
                                ImGui::InputFloat3("GlobalAimPos", &pObj->GlobalAimPos.x);
                                ImGui::InputFloat3("OrgPos", &pObj->OrgPos.x);
                                ImGui::InputFloat3("Velo", &pObj->Velo.x);
                                ImGui::InputFloat3("OrgAng", &pObj->OrgAng.x);
                                ImGui::InputFloat3("AngSpd", &pObj->AngSpd.x);

                                ImGui::Text(
                                    "Weight(%f), Spring(%f), Friction(%f)",
                                    pObj->Weight,
                                    pObj->Spring,
                                    pObj->Friction
                                );

                                ImGui::Checkbox("NoBuyoFlag", (bool*)&pObj->NoBuyoFlag);
                                ImGui::Checkbox("CalcBuyoPosFlag", (bool*)&pObj->CalcBuyoPosFlag);

                                ImGui::TreePop();
                            }

                            if (ImGui::TreeNode("OldMatrix")) {
                                float* pf = pObj->pOldMatrix->f;

                                ImGui::Text(
                                    "%f %f %f %f\n%f %f %f %f\n%f %f %f %f", 
                                    pf[0], pf[1], pf[2], pf[3],
                                    pf[4], pf[5], pf[6], pf[7],
                                    pf[8], pf[9], pf[10], pf[11]
                                );

                                ImGui::TreePop();
                            }

                            ImGui::TreePop();
                        }
                    }

                    ImGui::TreePop();
                }

                int flags = work->Shape.Flag;
                ImGui::CheckboxFlags("Deform", &flags, 2);
                ImGui::CheckboxFlags("Shadow", &flags, 8);
                work->Shape.Flag = uint16_t(flags);

                ImGui::Text("pLeftHandItemObject: %p", work->Shape.pLeftHandItemObject);
                ImGui::Text("pLeftHandItemObject: %p", work->Shape.pLeftHandItemObject);
                ImGui::Text("pLeftHandItemTexlist: %p", work->Shape.pLeftHandItemTexlist);
                ImGui::Text("LeftHandItemScale: %f", work->Shape.LeftHandItemScale);
                ImGui::Text("LeftHandItemActiveFlag: %f", work->Shape.LeftHandItemActiveFlag);

                ImGui::Text("pRightHandItemObject: %p", work->Shape.pRightHandItemObject);
                ImGui::Text("pRightHandItemTexlist: %p", work->Shape.pRightHandItemTexlist);
                ImGui::Text("RightHandItemScale: %f", work->Shape.RightHandItemScale);
                ImGui::Text("RightHandItemActiveFlag: %f", work->Shape.RightHandItemActiveFlag);

                ImGui::InputFloat3("LeftHandPos", &work->Shape.LeftHandPos.x);
                ImGui::InputFloat3("RightHandPos", &work->Shape.RightHandPos.x);

                ImGui::EndTabItem();
            }

            if (ImGui::BeginTabItem("Vertices")) {
                AL_OBJECT* pHead = work->Shape.CurrObjectList[1];
                if(pHead) {
                    AL_MODEL* pModel = (AL_MODEL*)pHead->pModel;

                    for(size_t i = 0; i < pModel->nbVertex; ++i) {
                        CNK_VN_VERTEX* pVert = (CNK_VN_VERTEX*)(pModel->VList + 2) + i;
                        ImGui::Text(
                            "%d: Pos %f %f %f Nrm %f %f %f Mag %f",
                            int(i),
                            pVert->Pos.x, pVert->Pos.y, pVert->Pos.z,
                            pVert->Normal.x, pVert->Normal.y, pVert->Normal.z,
                            njScalor(&pVert->Normal)
                        );
                    }
                }

                ImGui::EndTabItem();
            }

            ImGui::EndTabBar();
        }

        ImGui::End();
    }
}

static void DayNightMenu() {
    if (!pDayNightTask) return;
   
    if (ShowDNC && ImGui::Begin("DayNight Cycle", &ShowDNC)) {
        auto& work = *reinterpret_cast<DAYNIGHT_WORK*>(pDayNightTask->awp);
        ImGui::SliderInt("Timer", (int*) & work.timer, 0, 24 * gConfigVal.DayNightCycleHourFrame);
        ImGui::Text("Phase: %d", work.phase);
        ImGui::Text("Day: %d", work.day);
        ImGui::Text("NextCloudyFlag: %d", work.nextDayCloudy);
        ImGui::Text("Timer: %d", work.timer);
        ImGui::Text("Hour: %d", work.timer / gConfigVal.DayNightCycleHourFrame);
        ImGui::Text("PhaseA %d", work.phaseA);
        ImGui::Text("PhaseB %d", work.phaseB);
        ImGui::Text("Lerp %f", work.lerpValue);
        ImGui::End();
    }
}

static void LightMenu() {
    if (ShowLight && ImGui::Begin("Light", &ShowLight)) {
        if (ImGui::TreeNode("DC Lights")) {
            for (size_t i = 0; i < 12; i++) {
                char buf[40];
                sprintf_s(buf, "Light %d", int(i));

                if (ImGui::TreeNode(buf)) {
                    auto& light = Lights[i];

                    ImGui::InputFloat("Ambient", &light.ambient);
                    ImGui::InputFloat("Intensity", &light.intensity);
                    ImGui::ColorEdit3("Color", &light.color.x);
                    ImGui::InputScalarN("Direction", ImGuiDataType_Float, &light.direction, 3);

                    ImGui::TreePop();
                }
            }
            ImGui::TreePop();
        }

        if (ImGui::TreeNode("GC Lights")) {
            for (size_t i = 0; i < 12; i++) {
                char buf[40];
                sprintf_s(buf, "Light %d", int(i));

                if (ImGui::TreeNode(buf)) {
                    auto& light = LightsGC[i];

                    ImGui::Checkbox("Use GC", (bool*) & light.SomeFlag);
                    ImGui::ColorEdit3("Ambient", &light.ambientReg.x);
                    ImGui::ColorEdit3("Color", &light.lightColor.x);
                    ImGui::InputScalarN("Direction", ImGuiDataType_Float, &light.direction, 3);

                    ImGui::TreePop();
                }
            }
            ImGui::TreePop();
        }

        ImGui::End();
    }
}

static void ChaoSoundMenu() {
    static int SoundID = 0x6000;
    if (ShowChaoSoundMenu && ImGui::Begin("Sound", &ShowChaoSoundMenu)) {
        ImGui::Text("%x", SoundID);
        if (ImGui::Button("+")) {
            SoundID++;
        }
        ImGui::SameLine();
        if (ImGui::Button("++")) {
            SoundID += 0x10;
        }
        ImGui::SameLine();
        if (ImGui::Button("+++")) {
            SoundID += 0x1000;
        }
        ImGui::SameLine();
        if (ImGui::Button("-")) {
            SoundID--;
        }
        ImGui::SameLine();
        if (ImGui::Button("--")) {
            SoundID-= 0x10;
        }
        ImGui::SameLine();
        if (ImGui::Button("---")) {
            SoundID-= 0x1000;
        }

        if (ImGui::Button("Play")) {
            SE_CallV2(SoundID, 0, 0, 110, &playertwp[0]->pos);
        }

        if (ImGui::Button("Stop Music")) {
            BGM_Stop();
        }

        ImGui::End();
    }
}

static void TaskListMenu() {
    if (ShowTaskList && ImGui::Begin("Tasks", &ShowTaskList)) {
        for (size_t i = 0; i < btp_Length; i++) {
            char path[40];
            sprintf_s(path, "List %d", int(i));

            if (ImGui::TreeNode(path)) {
                auto* obj = btp[i];
                if (obj) {
                    do {
                        ImGui::Text("%s", !obj->name ? "" : obj->name);
                        obj = obj->last;
                    } while (obj != btp[i]);
                }

                ImGui::TreePop();
            }
        }
        ImGui::End();
    }
}

static void ItemSaveInfoMenu(ITEM_SAVE_INFO& info) {
    Sint16 step = 1;

    ImGui::InputScalar("kind", ImGuiDataType_S16, &info.kind, &step);
    ImGui::InputScalar("place", ImGuiDataType_S16, &info.place, &step);
    ImGui::InputScalar("status", ImGuiDataType_S16, &info.status, &step);
    ImGui::InputScalar("nbVisit", ImGuiDataType_S16, &info.nbVisit, &step);

    ImGui::InputFloat3("Pos", &info.pos.x);
}

static void ItemsMenu() {
    if (ShowItemsMenu && ImGui::Begin("Items", &ShowItemsMenu)) {
        auto pGardenInfo = AL_GetCurrGardenInfo();

        if (ImGui::TreeNode("Fruits")) {
            for (size_t i = 0; i < _countof(pGardenInfo->fruit); ++i) {
                auto& info = pGardenInfo->fruit[i];

                ImGui::PushID(i);
                if (ImGui::TreeNode(&info, "%d", int(i))) {
                    ItemSaveInfoMenu(info);

                    ImGui::TreePop();
                }
                ImGui::PopID();
            }

            ImGui::TreePop();
        }

        if (ImGui::TreeNode("Accessories")) {
            for (size_t i = 0; i < AccessoryItemList.size(); ++i) {
                ImGui::PushID(i);

                if (ImGui::TreeNode(&AccessoryItemList[i], "%d", int(i))) {
                    ImGui::InputInt("IndexID", &AccessoryItemList[i].IndexID);
                    ImGui::InputInt("Garden", &AccessoryItemList[i].Garden);
                    ImGui::InputText("ID", AccessoryItemList[i].ID, 20);
                    ImGui::InputFloat3("Position", &AccessoryItemList[i].Position.x);
                    ImGui::InputInt("Angle", &AccessoryItemList[i].Angle);

                    ImGui::TreePop();
                }

                ImGui::PopID();
            }

            ImGui::TreePop();
        }

        ImGui::End();
    }
}

static void AccessoryInternals() {
    if(ShowAccessoryMenu && ImGui::Begin("Accessory Internals", &ShowAccessoryMenu)) {
        for(size_t i = 0; i < GetAccessoryCount(); ++i) {
            auto& data = GetAccessoryData(i);
            
            if(ImGui::TreeNode(data.ID)) {
                bool isNoRf = data.Flags & CWE_API_ACCESSORY_FLAGS_NO_RF_NORMALDRAW_SUPPORT;
                if(ImGui::Checkbox("NoRFNormalDraw", &isNoRf)) {
                    if(!isNoRf) {
                        data.Flags &= ~CWE_API_ACCESSORY_FLAGS_NO_RF_NORMALDRAW_SUPPORT;
                    }
                    else {
                        data.Flags |= CWE_API_ACCESSORY_FLAGS_NO_RF_NORMALDRAW_SUPPORT;
                    }
                }
                
                ImGui::TreePop();
            }
        }
        ImGui::End();
    }
}

static task* raintp = NULL;
static void RainDelete(task* tp) {
    raintp = NULL;
}

static void MarketMenu() {
    if(ShowMarketMenu && ImGui::Begin("Market", &ShowMarketMenu)) {
        for(size_t i = 0; i < BlackMarketCategories_Length; ++i) {
            if(!BlackMarketCategories[i].Count) {
                continue;
            }

            if(ImGui::TreeNode(&BlackMarketCategories[i].attrib, "Category %d", int(i))) {
                for(size_t j = 0; j < BlackMarketCategories[i].Count; ++j) {
                    const auto& entry = BlackMarketCategories[i].attrib[j];

                    if(ImGui::TreeNode(&entry, "Entry %d", int(j))) {
                        ImGui::Text("Name: %s", MsgAlItem[entry.Name]);
                        ImGui::Text("Description: %s", MsgAlItem[entry.Descriptions]);
                        ImGui::Text("Purchase/Sale: %d %d", entry.PurchasePrice, entry.SalePrice);
                        ImGui::Text("Emblems: %d", entry.RequiredEmblems);

                        ImGui::TreePop();
                    }
                }

                ImGui::TreePop();
            }
        }

        ImGui::End();
    }
}

static void SoundsMenu() {
    typedef struct {
        int8_t      mbank;
        int8_t      index;

        int8_t      pri;            /* priority */
        int8_t      angle;          /* sound panning */

        int8_t      volcur;
        int8_t      vol;
        int8_t      volmax;

        uint8_t      bflag;
        uint16_t    mode;

        int16_t     pitch;
        int16_t     timer;
        uint16_t    sctimer;

        void*       idp;            /* play id              */
        uint16_t    tone;           /* sound number         */

        NJS_VECTOR* pPos;
        NJS_VECTOR  pos;

        float       distmax;
        float       distcur;
    } SEENTRY;

    #define SEWK_FXFLAG_ON       (1<<0) /* enable forced reverb value                   */
    #define SEWK_FXFLAG_GAME     (1<<1) /* set reverb value on sound pause/resume       */

    typedef struct {
        uint8_t          fxflag;
        uint8_t          fxlev_stop;         /* reverb level when paused          [-127~127] */
        uint8_t          fxlev_game;         /* reverb level when playing         [-127~127] */

        uint8_t          next_snd;           /* next sound buffer entry               [0~38] */
        uint8_t          next_seq;           /* next seq buffer entry                [39~42] */

        uint8_t          unk1[3];

        float            unkBankVal;         /* unknown, always -1                           */

        uint8_t           unk2[4];

        SEENTRY             sebuf[43];           /* sound call buffer                            */

        uint8_t          unk3[32];

        void*   bank[8];            /* bank lists                                   */
    } SEWORK;

    DataPointer(SEWORK*, sework, 0x01A55874);
    if (ShowSoundsMenu && ImGui::Begin("SoundSystem", &ShowSoundsMenu)) {
        if(ImGui::BeginTable("sndtbl", 16, ImGuiTableFlags_ScrollY | ImGuiTableFlags_RowBg | ImGuiTableFlags_BordersOuter)) {
            ImGui::TableSetupColumn("mbank");
            ImGui::TableSetupColumn("index");
            ImGui::TableSetupColumn("pri");
            ImGui::TableSetupColumn("angle");
            ImGui::TableSetupColumn("volcur");
            ImGui::TableSetupColumn("vol");
            ImGui::TableSetupColumn("volmax");
            ImGui::TableSetupColumn("bflag");
            ImGui::TableSetupColumn("mode");
            ImGui::TableSetupColumn("pitch");
            ImGui::TableSetupColumn("timer");
            ImGui::TableSetupColumn("sctimer");
            ImGui::TableSetupColumn("idp");
            ImGui::TableSetupColumn("tone");
            ImGui::TableSetupColumn("distmax");
            ImGui::TableSetupColumn("distcur");
            ImGui::TableHeadersRow();

            for(size_t i = 0; i < _countof(sework->sebuf); ++i) {
                const auto& entry = sework->sebuf[i];

                ImGui::TableNextRow();
                ImGui::TableNextColumn();

                ImGui::Text("%d", entry.mbank);
                ImGui::TableNextColumn();

                ImGui::Text("%d", entry.index);
                ImGui::TableNextColumn();

                ImGui::Text("%d", entry.pri);
                ImGui::TableNextColumn();

                ImGui::Text("%d", entry.angle);
                ImGui::TableNextColumn();

                ImGui::Text("%d", entry.volcur);
                ImGui::TableNextColumn();

                ImGui::Text("%d", entry.vol);
                ImGui::TableNextColumn();

                ImGui::Text("%d", entry.volmax);
                ImGui::TableNextColumn();

                ImGui::Text("%x", uint32_t(entry.bflag));
                ImGui::TableNextColumn();

                ImGui::Text("%d", entry.mode);
                ImGui::TableNextColumn();

                ImGui::Text("%d", entry.pitch);
                ImGui::TableNextColumn();

                ImGui::Text("%d", entry.timer);
                ImGui::TableNextColumn();

                ImGui::Text("%d", entry.sctimer);
                ImGui::TableNextColumn();

                ImGui::Text("%x", Uint32(entry.idp));
                ImGui::TableNextColumn();

                ImGui::Text("%d", entry.tone);
                ImGui::TableNextColumn();

                ImGui::Text("%f", entry.distmax);
                ImGui::TableNextColumn();

                ImGui::Text("%f", entry.distcur);
            }
            ImGui::EndTable();
        }
    
        ImGui::End();
    }
}

static void NavSysMenu() {
    if(ShowNavSysMenu && ImGui::Begin("NavSys", &ShowNavSysMenu)) {
        if(ImGui::BeginTabBar("NavSysTabs")) {
            task* pNavSys = GetNavSysTask();
            if(ImGui::BeginTabItem("Generator")) {
                gNavSysGenerator.ImGuiDebug();
                ImGui::EndTabItem();
            }

            if(pNavSys && ImGui::BeginTabItem("Task")) {
                GET_NAV_SYS(pNavSys)->ImGuiDebug();
                ImGui::EndTabItem();
            }

            ImGui::EndTabBar();
        }

        ImGui::End();
    }
}

static void GardenInfoMenu() {
    if(ShowGardenInfo && ImGui::Begin("Garden Info", &ShowGardenInfo)) {
        if(ImGui::TreeNode("Toys")) {
            static const char* ToyStrings[] = {
                "AL_LTOY_TV",
	            "AL_LTOY_RADICASE",
	            "AL_LTOY_BOX",
	            "AL_LTOY_BALL_N",
	            "AL_LTOY_BALL_H",
	            "AL_LTOY_BALL_D",
	            "AL_LTOY_HORSE",
	            "AL_LTOY_UKIWA",
	            "AL_LTOY_DUCK",
	            "AL_LTOY_KANOKE",
	            "AL_LTOY_PIANO",
	            "AL_LTOY_ORGAN",
            };

            for(size_t i = 0; i < _countof(ToyStrings); ++i) {
                ImGui::CheckboxFlags(ToyStrings[i], &AL_GetCurrGardenInfo()->ToyGetFlag, int(1 << i));
            }

            ImGui::TreePop();
        }

        ImGui::End();
    }
}

static void ImGuiMenu() {
    if (ImGui::BeginMainMenuBar()) {
        if (ImGui::BeginMenu("Menus")) {
            ImGui::MenuItem("Chao", NULL, &ShowChaoInfo);
            ImGui::MenuItem("ChaoParam", NULL, &ShowParamMenu);
            ImGui::MenuItem("Garden", NULL, &ShowGardenInfo);
            ImGui::MenuItem("Light", NULL, &ShowLight);
            // ImGui::MenuItem("DayNight Cycle", NULL, &ShowDNC);
            ImGui::MenuItem("Sound", NULL, &ShowChaoSoundMenu);
            ImGui::MenuItem("Tasks", NULL, &ShowTaskList);
            ImGui::MenuItem("Items", NULL, &ShowItemsMenu);
            ImGui::MenuItem("Accessory Internals", NULL, &ShowAccessoryMenu);
            ImGui::MenuItem("Market", NULL, &ShowMarketMenu);
            ImGui::MenuItem("Sound System", NULL, &ShowSoundsMenu);
            ImGui::MenuItem("More Chao Faces", NULL, &ShowMoreFacesMenu);
            ImGui::MenuItem("Navi System", NULL, &ShowNavSysMenu);
            ImGui::MenuItem("Guest", NULL, &ShowGuestMenu);
            
            ImGui::EndMenu();
        }

        GardenInfoMenu();
        ChaoSoundMenu();
        ChaoInfoMenu();
        ChaoParamMenu();
        // DayNightMenu();
        LightMenu();
        ItemsMenu();
        TaskListMenu();
        AccessoryInternals();
        MarketMenu();
        SoundsMenu();
        MoreFacesMenu();
        NavSysMenu();
        
        Guest_Debug(ShowGuestMenu);

        ImGui::EndMainMenuBar();
    }

    if (ImGui::Begin("speech test")) {
        static int speechID = 0;
        static int speechSubID;
        static int chaoID = 0;

        ImGui::SliderInt("Type", &speechID, 0, NB_SPEECH_ENTRY - 1);
        ImGui::SliderInt("SubType", &speechSubID, 0, 24);
        ImGui::SliderInt("chao id", &chaoID, 0, 24);

        if (ImGui::Button("create bubble")) {
            task* pChao = ALW_GetTaskCount(0, 0);
            if (pChao) {
                task* renderedChao = ALW_GetTaskCount(0, chaoID);
                CHAO_SAVE_INFO* renderedData = NULL;
                if (renderedChao) {
                    renderedData = (CHAO_SAVE_INFO*)GET_CHAOWK(renderedChao)->pParamGC;
                }
                // AL_SpeechBubbleCreate(pChao, renderedData, speechID, speechSubID, SPEECH_POS_TOP, 35, 120);
            }
        }
        ImGui::End();
    }

    if (false && ImGui::Begin("rain test")) {
        static int timer = 4000;
        ImGui::SliderInt("timer", &timer, 0, 10000);

        if (ImGui::Button("spawn")) {
            raintp = AL_CreateDayNightRain(timer, 0xA0A0A0FF);
            raintp->dest = RainDelete;
        }

        if (raintp) {
            auto* work = (RAIN_WORK*)raintp->awp;
            
            for (size_t i = 0; i < DROP_COUNT; i++) {
                if (!work->drops[i].lifeCount) {
                    char num[20];
                    sprintf_s(num, "inactive %d", int(i));
                    if (ImGui::TreeNode(num)) {
                        ImGui::TreePop();
                    }
                    continue;
                }

                char num[10];
                sprintf_s(num, "drop %d", int(i));

                if (ImGui::TreeNode(num)) {
                    ImGui::Text("pos %f %f %f", work->drops[i].startPos.x, work->drops[i].startPos.y, work->drops[i].startPos.z);
                    ImGui::Text("scale %d", int(work->drops[i].scale));
                    ImGui::Text("progress %f", work->drops[i].progress);
                    ImGui::TreePop();
                }
                
            }
        }

        ImGui::End();
    }
}

// imgui implementation below, keep cwe logic above here

extern IDirect3DDevice9* cwe_device;

FunctionHook<void> BeginScene(0x00424740);
FunctionHook<void> FuncBeforeEndScene(0x44C260);
StdcallFunctionHook<LRESULT, HWND, UINT, WPARAM, LPARAM>* WndProcFunc;

extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

LRESULT __stdcall WndProcHook(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam) {
    ImGui_ImplWin32_WndProcHandler(hWnd, uMsg, wParam, lParam);

    switch(uMsg) {
        case WM_KEYDOWN:
        case WM_KEYUP:
        case WM_SYSKEYDOWN:
        case WM_SYSKEYUP:
        case WM_CHAR:
        case WM_INPUT:
            if(ImGui::GetIO().WantCaptureKeyboard) {
                return DefWindowProcA(hWnd, uMsg, wParam, lParam);
            }
    }

    return WndProcFunc->Original(hWnd, uMsg, wParam, lParam);
}

ImGuiKey ImGui_ImplWin32_KeyEventToImGuiKey(WPARAM wParam, LPARAM lParam);
static void ImGuiDraw() {
    // Start the Dear ImGui frame
    ImGui_ImplDX9_NewFrame();
    ImGui_ImplWin32_NewFrame();
    ImGui::NewFrame();

    ImGuiMenu();

    ImGui::EndFrame();
}

static void BeginSceneHook() {
    ImGuiDraw();
    BeginScene.Original();
}

static void BeforeEndSceneHook() {
    FuncBeforeEndScene.Original();

    ImGui::Render();
    ImGui_ImplDX9_RenderDrawData(ImGui::GetDrawData());
}

void ImGui_Init() {
    WndProcFunc = new StdcallFunctionHook<LRESULT, HWND, UINT, WPARAM, LPARAM>((uint32_t)GetWindowLongW(MainWindowHandle, GWL_WNDPROC));
    WndProcFunc->Hook(WndProcHook);

    BeginScene.Hook(BeginSceneHook);
    FuncBeforeEndScene.Hook(BeforeEndSceneHook);

    // Setup Dear ImGui context
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO(); (void)io;
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;     // Enable Keyboard Controls

    // Setup Dear ImGui style
    ImGui::StyleColorsDark();
    ImGui_ImplWin32_EnableDpiAwareness();

    float main_scale = ImGui_ImplWin32_GetDpiScaleForMonitor(::MonitorFromPoint(POINT{ 0, 0 }, MONITOR_DEFAULTTOPRIMARY));
    
    // m_renderDevice->m_initInfo.BackBufferWidth/Height
	DataPointer(void*, dword_1A557C0, 0x1A557C0);
    io.DisplaySize = { (float)*(int*)((int)dword_1A557C0 + 0x1C), (float)*(int*)((int)dword_1A557C0 + 0x1C + 4) };
    io.DisplayFramebufferScale = {1, 1};

    // Setup scaling
    ImGuiStyle& style = ImGui::GetStyle();
    style.ScaleAllSizes(main_scale);        // Bake a fixed style scale. (until we have a solution for dynamic style scaling, changing this requires resetting Style + calling this again
    style.FontScaleDpi = main_scale;        // Set initial font scale. (in docking branch: using io.ConfigDpiScaleFonts=true automatically overrides this for every window depending on the current monitor)

	ImGui_ImplWin32_Init(MainWindowHandle);
	ImGui_ImplDX9_Init(cwe_device);

}