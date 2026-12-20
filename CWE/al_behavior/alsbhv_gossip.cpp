#include "Chao.h"
#include "SA2Structs.h"
#include "al_chao_info.h"
#include "al_emotion.h"
#include "al_motion.h"
#include "al_social.h"
#include "al_world.h"
#include "alsbhv_common.h"
#include <al_speechbubble.h>
#include <al_behavior/al_knowledge.h>
#include "al_behavior/al_social_intention.h"
#include "chaoenum.h"
#include "ninja.h"

#include <algorithm>
#include <numeric>
#include <unordered_map>
#include <vector>
#include <set>

static constexpr size_t GossipMinTopics = 3;
static constexpr size_t GossipMaxTopics = 8;
static constexpr int GossipSpeechSpawnTimer = 45;
static constexpr int GossipSpeechStayTimer = 90;
static constexpr int GossipTotalTimer = GossipSpeechSpawnTimer * 2 + GossipSpeechStayTimer;

struct GossipTopicItem {
	Uint32 Type;
	Uint32 Kind;
	void* pSaveInfo;
	Uint32 Flags;

	bool operator==(const GossipTopicItem& other) const {
		return Type == other.Type &&
			Kind == other.Kind &&
			pSaveInfo == other.pSaveInfo &&
			Flags == other.Flags;
	}

	bool operator<(const GossipTopicItem& other) const {
		return Type < other.Type &&
			Kind < other.Kind &&
			pSaveInfo < other.pSaveInfo &&
			Flags < other.Flags;
	}
};

struct GossipTopic {
	CHAO_PARAM_GC* pSubject;
	GossipTopicItem Item;
};

class GossipTopicGenerator final {
private:
	std::unordered_map<CHAO_PARAM_GC*, std::vector<GossipTopicItem>> m_topicMap;
	std::vector<CHAO_PARAM_GC*> m_subjects[2];
	std::set<CHAO_PARAM_GC*> m_hasNoTopicItems;
	size_t m_totalTopic[2];
	std::unordered_map<CHAO_PARAM_GC*, std::vector<CHAO_PARAM_GC*>> m_parentMap;

	void CreateParentMap() {
		const auto add = [&](CHAO_PARAM_GC* pParent, CHAO_PARAM_GC* pChild) {
			if (!m_parentMap.contains(pParent)) {
				m_parentMap.insert({pParent, {pChild}});
				return;
			}

			m_parentMap[pParent].push_back(pChild);
		};

		for(const auto& param : ChaoInfo::Instance()) {
			const auto pFather = AL_KW_FindChaoBasedOnId(param->gene.FatherID);
			if(pFather) {
				add(pFather, param);
			}

			const auto pMother = AL_KW_FindChaoBasedOnId(param->gene.MotherID);
			if (pMother) {
				add(pMother, param);
			}
		}
	}

	std::vector<GossipTopicItem> CreateTopics(CHAO_PARAM_GC* pParam) {
		std::vector<GossipTopicItem> items;

		const auto addEntry = [&](Uint32 type, Uint32 kind, Uint32 flags = 0) {
			GossipTopicItem topic = {
				type,
				kind,
				NULL,
				flags
			};

			items.push_back(topic);
		};

		if (m_parentMap.contains(pParam)) {
			const auto& childList = m_parentMap[pParam];
			const size_t index = size_t(njRandom() * (float(childList.size()) - 0.0001f));
			
			GossipTopicItem topic = {
				SPEECH_BUBBLE_CHAO,
				0,
				childList[index],
				0
			};

			items.push_back(topic);
		}

		#if 0
		for (size_t i = 0; i < _countof(param.Accessories); i++) {
			if (!param.Accessories[i].ID[0]) continue;

			addEntry(SPEECH_BUBBLE_ACCESSORY, param.Accessories[i] - 1);
		}
		#endif

		if (pParam->body.ObakeHead) {
			addEntry(SPEECH_BUBBLE_MASK, pParam->body.ObakeHead);
		}

		if (pParam->body.MedalNum) {
			addEntry(SPEECH_BUBBLE_MEDAL, pParam->body.MedalNum - 1);
		}

		for (size_t i = 0; i < NB_AL_STOY; i++) {
			if (pParam->knowledge.SToyFlag & (1 << i)) {
				addEntry(SPEECH_BUBBLE_STOY, i);
			}
		}

		for (size_t i = 0; i < NB_AL_MUSIC; i++) {
			if (pParam->knowledge.MusicFlag & (1 << i)) {
				addEntry(SPEECH_BUBBLE_MUSIC, i);
			}
		}

		const float favoriteFruitTopicChance = 0.4f;

		// this one is random so that chao that don't have too many topics don't always show this
		if (njRandom() < favoriteFruitTopicChance) {
			switch (pParam->emotion.Taste) {
				case TASTE_LS_DT:
				case TASTE_LS_DC:
					addEntry(SPEECH_BUBBLE_FRUIT, ChaoFruit_SquareFruit);
					break;
				case TASTE_LC_DT:
				case TASTE_LC_DS:
					addEntry(SPEECH_BUBBLE_FRUIT, ChaoFruit_RoundFruit);
					break;
				case TASTE_LT_DS:
				case TASTE_LT_DC:
					addEntry(SPEECH_BUBBLE_FRUIT, ChaoFruit_TriangleFruit);
					break;
			}
		}

		if (njRandom() < favoriteFruitTopicChance) {
			switch (pParam->emotion.Taste) {
				case TASTE_LS_DT:
				case TASTE_LC_DT:
					addEntry(SPEECH_BUBBLE_FRUIT, ChaoFruit_TriangleFruit, SPEECH_BUBBLE_FLAG_DISLIKE);
					break;
				case TASTE_LT_DS:
				case TASTE_LC_DS:
					addEntry(SPEECH_BUBBLE_FRUIT, ChaoFruit_SquareFruit, SPEECH_BUBBLE_FLAG_DISLIKE);
					break;
				case TASTE_LS_DC:
				case TASTE_LT_DC:
					addEntry(SPEECH_BUBBLE_FRUIT, ChaoFruit_RoundFruit, SPEECH_BUBBLE_FLAG_DISLIKE);
					break;
			}
		}

		if (pParam->emotion.State[EM_ST_BREED - EM_ST_SLEEPY] == GET_GLOBAL()->EmotionStateLimit) {
			addEntry(SPEECH_BUBBLE_FRUIT, ChaoFruit_HeartFruit);
		}

		if (pParam->type == TYPE_CHILD) {
			if (pParam->body.growth >= 0.9) {
				addEntry(SPEECH_BUBBLE_COCOON, 0);
			}
		}
		else if (pParam->life < 200) {
			if (pParam->like < GET_GLOBAL()->SucceedBoundaryUserLike) {
				addEntry(SPEECH_BUBBLE_COCOON, 2);
			}
			else {
				addEntry(SPEECH_BUBBLE_COCOON, 1);
			}
		}

		return items;
	}

	void AddSubject(size_t actorIndex, CHAO_PARAM_GC* pParam) {
		if(m_hasNoTopicItems.contains(pParam)) {
			return;
		}

		if(!m_topicMap.contains(pParam)) {
			auto vec = CreateTopics(pParam);

			if (vec.empty()) {
				m_hasNoTopicItems.insert(pParam);
				return;
			}

			m_topicMap.insert({pParam, std::move(vec)});
		}

		m_subjects[actorIndex].push_back(pParam);
	}

	void FindKnownSubjects(task* pChao, task* pOtherChao, size_t actorIndex) {
		const size_t nbFriends = AL_KW_GetFriendCount(pChao);
		
		for (size_t i = 0; i < nbFriends; ++i) {
			const auto& entry = GET_CHAOPARAM(pChao)->knowledge.chao[i];
			if (entry.meet <= 0) {
				continue;
			}

			CHAO_PARAM_GC* pParam = AL_KW_FindChaoBasedOnId(entry.id);
			if (!pParam || pParam == GET_CHAOPARAM(pChao) || pParam == GET_CHAOPARAM(pOtherChao)) {
				continue;
			}

			AddSubject(actorIndex, pParam);
		}
	}

	void FindLocalSubjects(task* pChao, task* pOtherChao) {
		const size_t chaoCount = ALW_CountEntry(ALW_CATEGORY_CHAO);
		for (size_t i = 0; i < chaoCount; ++i) {
			task* tp = ALW_GetTaskCount(ALW_CATEGORY_CHAO, i);
			if (!tp || tp == pChao || tp == pOtherChao) {
				continue;
			}

			CHAO_PARAM_GC* pParam = GET_CHAOPARAM(tp);
			for(size_t a = 0; a < 2; ++a) {
				auto& v = m_subjects[a];

				if(std::find(v.begin(), v.end(), pParam) == v.end()) {
					AddSubject(a, pParam);
				}
			}
		}
	}

public:
	GossipTopic PickRandomTopic(size_t actorIndex) {
		auto& subjectsList = m_subjects[actorIndex];
		const size_t subjectIndex = size_t(njRandom() * (float(subjectsList.size()) - 0.001f));
		CHAO_PARAM_GC* pParam = subjectsList[subjectIndex];

		auto& itemsList = m_topicMap[pParam];
		const size_t index = size_t(njRandom() * (float(itemsList.size()) - 0.001f));

		const GossipTopic topic = {
			.pSubject = pParam,
			.Item = itemsList[index]
		};

		itemsList.erase(itemsList.begin() + index);

		if (itemsList.empty()) {
			subjectsList.erase(subjectsList.begin() + subjectIndex);

			const size_t otherActor = (actorIndex == ACTOR1) ? ACTOR2 : ACTOR1;
			auto& otherSubjectsList = m_subjects[otherActor];
			const auto result = std::find(otherSubjectsList.begin(), otherSubjectsList.end(), pParam);
			if (result != otherSubjectsList.end()) {
				otherSubjectsList.erase(result);
			}
		}

		return topic;
	}

	const bool HasTopicsLeft(size_t actorIndex) const {
		return !m_subjects[actorIndex].empty();
	}

	const size_t GetTotalTopics() const {
		size_t c = 0;

		for(const auto& pair : m_topicMap) {
			c += pair.second.size();	
		}

		return c;
	}

	GossipTopicGenerator(task* pChao1, task* pChao2) {
		CreateParentMap();

		FindKnownSubjects(pChao1, pChao2, ACTOR1);
		FindKnownSubjects(pChao2, pChao1, ACTOR2);
		FindLocalSubjects(pChao1, pChao2);
	}
};

struct GossipUserData {
	GossipTopic Topics[GossipMaxTopics];
	size_t TopicActor[GossipMaxTopics];
	size_t CurrTopicIndex;
	size_t TopicCount;
};

static void ALS_GossipFace(task* tp) {
	AL_BEHAVIOR* bhv = &GET_CHAOWK(tp)->Behavior;

	bhv->SubTimer++;

	if (!(bhv->SubTimer % 100)) {
		float randval = njRandom();
		if (randval < 0.33f) {
			AL_FaceChangeEye(tp, ChaoEyes_Normal);
		}
		else if (randval < 0.66f) {
			AL_FaceChangeEye(tp, ChaoEyes_Mean);
		}
		else {
			AL_FaceChangeEye(tp, ChaoEyes_Tiny);
		}
	}

	if (bhv->SubTimer % 120 == 0) {
		// random gossip sound in range of all gossip sounds
		SE_CallV2(0x604B + njRandom() * (1 + 0x4F - 0x4B - 0.001f), 0, 0, 110, &tp->twp->pos);
	}

	if (bhv->SubTimer % 30 == 0) {
		AL_FaceSetMouth(tp, ChaoMouth_Open, 15);
	}
}

static void ALS_GossipIdleFace(task* tp) {
	AL_BEHAVIOR* bhv = &GET_CHAOWK(tp)->Behavior;

	if (!(++bhv->SubTimer % 90)) {
		float randval = njRandom();
		if (randval < 0.33f) {
			AL_FaceChangeEye(tp, ChaoEyes_Normal);
		}
		else if (randval < 0.66f) {
			AL_FaceChangeEye(tp, ChaoEyes_Mean);
		}
		else {
			AL_FaceChangeEye(tp, ChaoEyes_Tiny);
		}

		if (njRandom() < 0.5) {
			AL_FaceChangeMouth(tp, ChaoMouth_ClosedSmile);
		}
		else {
			AL_FaceChangeMouth(tp, ChaoMouth_Open);
		}
	}
}

static int ALS_Gossip(task* tp) {
	enum {
		MD_GOSSIP_INIT,
		MD_GOSSIP_SETUP,
		MD_GOSSIP_SPEECH,
		MD_GOSSIP_WAIT,
		MD_GOSSIP_IDLE_SETUP,
		MD_GOSSIP_IDLE_WAIT,
	};

	AL_BEHAVIOR* bhv = &GET_CHAOWK(tp)->Behavior;
	task* pSocialTask = GET_CHAOWK_CWE(tp)->pSocialTask;
	auto& userData = Social_GetCurrAction(pSocialTask).GetUserData<GossipUserData>();
	const size_t actorIndex = Social_ChaoGetActorIndex(tp);
	task* pOtherChao = Social_ChaoGetOther(tp, OTHER0);

	switch (bhv->Mode) {
		case MD_GOSSIP_INIT:
			if (userData.TopicActor[userData.CurrTopicIndex] == actorIndex) {
				bhv->Mode = MD_GOSSIP_SETUP;
			}
			else {
				bhv->Mode = MD_GOSSIP_IDLE_SETUP;
			}

			break;

		case MD_GOSSIP_SETUP:
			switch (actorIndex) {
				case ACTOR1:
					if (njRandom() < 0.5f) {
						AL_SetMotionLinkStep(tp, ALM_HISOHISO_L_LOOP, 0x30);
					}
					else {
						AL_SetMotionLinkStep(tp, ALM_MOGOMOGO_L_LOOP, 0x30);
					}
					break;

				case ACTOR2:
					if (njRandom() < 0.5f) {
						AL_SetMotionLinkStep(tp, ALM_HISOHISO_R_LOOP, 0x30);
					}
					else {
						AL_SetMotionLinkStep(tp, ALM_MOGOMOGO_R_LOOP, 0x30);
					}
					break;
			}

			bhv->Timer = int((1 + njRandom() * 2.5f) * 60.f);
			bhv->SubTimer = 0;

			bhv->Mode = MD_GOSSIP_SPEECH;
			bhv->SubMode = 0;
			[[fallthrough]];
		case MD_GOSSIP_SPEECH:
			if (!--bhv->Timer) {
				const auto& topic = userData.Topics[userData.CurrTopicIndex];

				// first talk about the subject in submode 0
				// then the item in submode 1
				switch (bhv->SubMode) {
					case 0:
						AL_SpeechBubbleCreate(tp, SPEECH_BUBBLE_CHAO, 0, topic.pSubject, SPEECH_POS_TOP, GossipSpeechSpawnTimer, GossipSpeechStayTimer);

						if (njRandom() < 0.25f) {
							AL_IconSet(pOtherChao, 3, GossipTotalTimer / 2);
						}

						bhv->SubMode++;
						bhv->Timer = GossipTotalTimer + int((1 + njRandom() * 2.5f) * 60.f);
						break;

					case 1:
						AL_SpeechBubbleCreate(tp, topic.Item.Type, topic.Item.Kind, topic.Item.pSaveInfo, SPEECH_POS_TOP, GossipSpeechSpawnTimer, GossipSpeechStayTimer);

						if (njRandom() < 0.25f) {
							AL_IconSet(pOtherChao, 1, GossipTotalTimer / 2);
						}

						bhv->Mode = MD_GOSSIP_WAIT;
						bhv->Timer = GossipTotalTimer + int((2 + njRandom() * 1.5f) * 60.f);
						break;
				}
			}
			break;

		case MD_GOSSIP_WAIT:
			if (!--bhv->Timer) {
				userData.CurrTopicIndex++;

				if (userData.CurrTopicIndex >= userData.TopicCount) {
					return BHV_RET_FINISH;
				}

				bhv->Mode = MD_GOSSIP_INIT;
			}
			break;

		case MD_GOSSIP_IDLE_SETUP:
			switch (actorIndex) {
				case ACTOR1:
					if (njRandom() < 0.5f) {
						AL_SetMotionLinkStep(tp, ALM_HISOHISO_L_CHIRA, 0x30);
					}
					else {
						AL_SetMotionLinkStep(tp, ALM_MOGOMOGO_L_CHIRA, 0x30);
					}
					break;

				case ACTOR2:
					if (njRandom() < 0.5f) {
						AL_SetMotionLinkStep(tp, ALM_HISOHISO_R_CHIRA, 0x30);
					}
					else {
						AL_SetMotionLinkStep(tp, ALM_MOGOMOGO_R_CHIRA, 0x30);
					}
					break;
			}

			AL_FaceChangeEye(tp, ChaoEyes_Normal);

			// AL_FaceReturnDefaultMouth
			AL_FaceChangeMouth(tp, GET_CHAOWK(tp)->Face.MouthDefaultNum);

			bhv->Mode = MD_GOSSIP_IDLE_WAIT;
			bhv->SubTimer = 0;
			[[fallthrough]];
		case MD_GOSSIP_IDLE_WAIT:
			if (userData.CurrTopicIndex >= userData.TopicCount) {
				return BHV_RET_FINISH;
			}

			if (userData.TopicActor[userData.CurrTopicIndex] == actorIndex) {
				bhv->Mode = MD_GOSSIP_SETUP;
			}
			break;
	}

	switch (bhv->Mode) {
		case MD_GOSSIP_SPEECH:
		case MD_GOSSIP_WAIT:
			ALS_GossipFace(tp);
			break;

		case MD_GOSSIP_IDLE_WAIT:
			ALS_GossipIdleFace(tp);
			break;
	}

	return BHV_RET_CONTINUE;
}

bool ALS_GossipSetup(task* pSocialTask) {
	GossipTopicGenerator topicGenerator = {
		Social_GetActorTask(pSocialTask, ACTOR1),
		Social_GetActorTask(pSocialTask, ACTOR2)
	};

	if (topicGenerator.GetTotalTopics() < GossipMinTopics) {
		return false;
	}

	Action& action = Social_GetNewActionWithData<GossipUserData>(pSocialTask);
	auto& userData = action.GetUserData<GossipUserData>();

	const size_t targetTopicCount = GossipMinTopics + size_t(njRandom() * float(GossipMaxTopics - GossipMinTopics + 1));
	size_t t;

	for(t = 0; t < targetTopicCount; ++t) {
		const bool topicsLeft[] = {
			topicGenerator.HasTopicsLeft(ACTOR1),
			topicGenerator.HasTopicsLeft(ACTOR2)
		};
		
		if (!topicsLeft[ACTOR1] && !topicsLeft[ACTOR2]) {
			break;
		}
		
		size_t actorIndex;
		if (topicsLeft[ACTOR1] && topicsLeft[ACTOR2]) {
			actorIndex = (njRandom() < 0.5f) ? ACTOR1 : ACTOR2;
		}
		else if (topicsLeft[ACTOR1]) {
			actorIndex = ACTOR1;
		}
		else {
			actorIndex = ACTOR2;
		}

		userData.Topics[t] = topicGenerator.PickRandomTopic(actorIndex);
		userData.TopicActor[t] = actorIndex;
	}

	userData.TopicCount = t;

	action.AddWait(ACTOR2, ALBHV_GoNextToSocialRight, ALBHV_SocialIdle);

	action.Add(ACTOR1, ALS_Gossip);
	action.Add(ACTOR2, ALS_Gossip);
	
	return true;
}