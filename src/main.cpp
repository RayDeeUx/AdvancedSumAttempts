#include <Geode/modify/LevelBrowserLayer.hpp>
#include <Geode/modify/LevelListLayer.hpp>
#include <Geode/modify/GauntletLayer.hpp>

using namespace geode::prelude;

namespace cue {
	class ListCell final : public CCNode {
		// dummy declaration because dankmeme wants to use his own UI library
	};
	class ListBorder final : public CCNode {
		// dummy declaration because dankmeme wants to use his own UI library
		// and apparently never left a node ID for it??? despicable behavior.
		// ok i wanna make it very clear that i meant that comment as a joke.
	};
}

enum class ArrayType {
	LevelBrowser,
	LevelList,
	Gauntlet,
	Globed,
	GlobedThree
};

void findSumAndDisplay(CCArray* array, const ArrayType type, GJSearchObject* gjso, const bool calculateCompletedOnly = false) {
	if (!Mod::get()->getSettingValue<bool>("enabled")) return log::info("mod softtogle is off");
	if (!array || (type == ArrayType::LevelBrowser && !gjso)) return log::info("no array or search object");
	if (CCScene::get() && CCScene::get()->getChildByID("ungeil.higher_or_lower/HLLayer")) {
		// prevent cheating, i guess
		FLAlertLayer* aler = FLAlertLayer::create("SIKE!", "You're not getting any hints from here, bucko.", "I Understand");
		aler->m_noElasticity = true;
		aler->setTag(20260301);
		aler->setUserObject("advanced-sum-popup"_spr, CCBool::create(true));
		aler->show();
		return;
	}

	CCObject* firstObject = array->objectAtIndex(0);
	if ((type == ArrayType::LevelList || type == ArrayType::Globed) && !typeinfo_cast<LevelCell*>(firstObject)) return log::info("first object of provided array was not a valid list cell");
	if ((type == ArrayType::LevelBrowser || type == ArrayType::Gauntlet) && !typeinfo_cast<GJGameLevel*>(firstObject)) return log::info("first object of provided array was not a valid gjgamelevel");
	if (type == ArrayType::GlobedThree && !typeinfo_cast<cue::ListCell*>(firstObject)) return log::info("first object of provided array was not a valid level cell");

	int attempts = 0, jumps = 0, objects = 0, clicks = 0, stars = 0, moons = 0, orbs = 0, awardedStars = 0, awardedMoons = 0, minTimestamps = 0, timestamps = 0, maxTimestamps = 0, completed = 0, levels = 0;
	bool foundXL = false;
	GameLevelManager* glm = GameLevelManager::get();
	for (CCObject* obj : CCArrayExt<CCObject*>(array)) {
		if (!obj) continue;

		GJGameLevel* theLevel = nullptr;
		int rating = 0;
		if ((type == ArrayType::Globed || type == ArrayType::LevelList) && static_cast<LevelCell*>(obj)->m_level) {
			if (!static_cast<LevelCell*>(obj)->m_level) continue;
			theLevel = glm->getSavedLevel(static_cast<LevelCell*>(obj)->m_level->m_levelID.value());
			rating = static_cast<LevelCell*>(obj)->m_level->m_stars.value();
		} else if (type == ArrayType::LevelBrowser) {
			const bool isType98 = static_cast<int>(gjso->m_searchType) == 98;
			if (isType98) theLevel = static_cast<GJGameLevel*>(obj);
			else theLevel = glm->getSavedLevel(static_cast<GJGameLevel*>(obj)->m_levelID.value());
			if (!theLevel && !isType98) continue;
			if (theLevel && !isType98 && static_cast<std::string>(theLevel->m_levelString).empty()) continue;
			if (!isType98) rating = static_cast<GJGameLevel*>(obj)->m_stars.value();
			else rating = 0;
		} else if (type == ArrayType::Gauntlet) {
			theLevel = glm->getSavedGauntletLevel(static_cast<GJGameLevel*>(obj)->m_levelID.value());
			rating = static_cast<GJGameLevel*>(obj)->m_stars.value();
		} else if (type == ArrayType::GlobedThree) {
			CCNode* levelCell = static_cast<cue::ListCell*>(obj)->getChildByID("LevelCell");
			if (!levelCell || !static_cast<LevelCell*>(levelCell)->m_level) continue;
			theLevel = glm->getSavedLevel(static_cast<LevelCell*>(levelCell)->m_level->m_levelID.value());
			rating = static_cast<LevelCell*>(levelCell)->m_level->m_stars.value();
		}

		if (!theLevel || static_cast<std::string>(theLevel->m_levelString).empty()) continue;
		if (calculateCompletedOnly && theLevel->m_normalPercent.value() < 100) continue;

		attempts += theLevel->m_attempts.value();
		jumps += theLevel->m_jumps.value();
		objects += theLevel->m_objectCount.value();
		clicks += theLevel->m_clicks.value();

		const bool isPlatformer = theLevel->isPlatformer();
		if (isPlatformer) moons += rating;
		else stars += rating;

		if (theLevel->m_normalPercent.value() > 99) {
			completed += 1;
			if (isPlatformer) awardedMoons += rating;
			else awardedStars += rating;
		}

		timestamps += theLevel->m_timestamp;
		if (theLevel->m_timestamp > 0) {
			minTimestamps += theLevel->m_timestamp;
			maxTimestamps += theLevel->m_timestamp;
		} else if (theLevel->m_levelLength > -1 && theLevel->m_levelLength < 5) {
			if (theLevel->m_levelLength == 0) {
				maxTimestamps += (8 * 240);
			} else if (theLevel->m_levelLength == 1) {
				minTimestamps += ( 9 * 240);
				maxTimestamps += (29 * 240);
			} else if (theLevel->m_levelLength == 2) {
				minTimestamps += (30 * 240);
				maxTimestamps += (59 * 240);
			} else if (theLevel->m_levelLength == 3) {
				minTimestamps += ( 60 * 240);
				maxTimestamps += (119 * 240);
			} else {
				minTimestamps += (120 * 240);
				if (!foundXL) foundXL = true;
			}
		}

		// auto levels don't count, silly!
		if (rating > 1 && rating < 11) {
			// it's entirely possible these numbers are wrong, fandom wikis can sometimes be the worst
			if (rating == 2) orbs += 50;
			else if (rating == 3) orbs += 75;
			else if (rating == 4) orbs += 125;
			else if (rating == 5) orbs += 175;
			else if (rating == 6) orbs += 225;
			else if (rating == 7) orbs += 275;
			else if (rating == 8) orbs += 350;
			else if (rating == 9) orbs += 425;
			else orbs += 500;
		}

		levels += 1;
	}

	if (levels == 0) {
		FLAlertLayer* nothing = FLAlertLayer::create("AdvancedSumAttempts", fmt::format("<cy>No info available!</c>\n\n<co>Try downloading {} more level{}, then check back again!</c>", array->count(), array->count() != 1 ? "s" : ""), "OK");
		nothing->m_noElasticity = true;
		nothing->setTag(20260301);
		nothing->setUserObject("advanced-sum-popup"_spr, CCBool::create(true));
		nothing->show();
		return;
	}

	if (gjso && static_cast<int>(gjso->m_searchType) == 98) {
		FLAlertLayer* alertEditor = FLAlertLayer::create(
			nullptr,
			"AdvancedSumAttempts",
			fmt::format(
				"You have <co>{} attempt{}</c>, <cc>{} jump{}</c>, and <cd>{} click{}</c> across <cb>{} level{}</c>.\n\n"
				"Together, these levels use at least <ca>{} object{}</c>.{}",
				attempts, attempts != 1 ? "s" : "", jumps, jumps != 1 ? "s" : "", clicks, clicks != 1 ? "s" : "",
				levels, levels != 1 ? "s" : "", objects, objects != 1 ? "s" : "",
				calculateCompletedOnly ? fmt::format("\n\n<co>This information is only based on {} verified level{}.</c>", levels, levels == 1 ? "" : "s") : ""
			),
			"Close", nullptr, 420.f,
			false, 320.f, 1.f);
		alertEditor->m_noElasticity = true;
		alertEditor->setTag(20260301);
		alertEditor->setUserObject("advanced-sum-popup"_spr, CCBool::create(true));
		alertEditor->show();
		return;
	}

	// these things can happen, apparently. why? i'll never know
	int tempTimestamp = 0;
	if (maxTimestamps < minTimestamps) {
		tempTimestamp = minTimestamps;
		minTimestamps = maxTimestamps;
		maxTimestamps = tempTimestamp;
	}

	const std::string& warning = levels != array->count() ? calculateCompletedOnly ? "\n\n<co>This information is only based on levels you've completed. To view this information for all available levels, press and release the button instead of pressing and holding.</c>" : fmt::format("\n\n<co>This information is incomplete. Try downloading {} more level{}, then check back later!</c>", (array->count() - levels), (array->count() - levels > 1) ? "s" : "") : "";
	const std::string& timestampsString = (timestamps == minTimestamps && timestamps == maxTimestamps && minTimestamps == maxTimestamps) ? fmt::format("It will take at least <cy>{} second{}</c> to beat the <cb>{} level{}</c> available.", timestamps / 240, timestamps / 240 != 1 ? "s" : "", levels, levels != 1 ? "s" : "") : fmt::format("It will take somewhere between <cg>{} second{}</c> and <cr>{} second{}</c>{} (calculated <cy>{} second{}</c>) to beat the <cb>{} level{}</c> available.{}{}", minTimestamps / 240, minTimestamps / 240 != 1 ? "s" : "", maxTimestamps / 240, maxTimestamps / 240 != 1 ? "s" : "", foundXL ? "<c_>*</c>" : "", timestamps / 240, timestamps / 240 != 1 ? "s" : "", levels, levels != 1 ? "s" : "", foundXL ? " <c_>(Perhaps even longer, with XL levels.)</c>" : "", timestamps < 1 && levels == array->count() ? "\n\n(This estimate is <c_>VERY</c> rough, as none of these levels have a known level duration. Try viewing the levels individually using the BetterInfo mod, if you have it.)" : "");

	FLAlertLayer* alert = FLAlertLayer::create(
		nullptr,
		"AdvancedSumAttempts",
		fmt::format(
			"You have <co>{} attempt{}</c>, <cc>{} jump{}</c>, "
			"<cd>{} click{}</c>, <cs>{} collected star{}</c>, "
			"and <cj>{} collected moon{}</c> across <cb>{} available{} level{}</c>,\n"
			"of which <cg>{} are completed</c> and <cf>{} total on screen</c>.\n\n"
			"Together, these <cb>*available* levels</c> use at least <ca>{} object{}</c> "
			"and can give you <cs>{} star{}</c> and <cj>{} moon{}</c> (<cl>{} orb{}</c>).\n\n"
			"{}{}",
			attempts, attempts != 1 ? "s" : "", jumps, jumps != 1 ? "s" : "",
			clicks, clicks != 1 ? "s" : "", awardedStars, awardedStars != 1 ? "s" : "", awardedMoons, awardedMoons != 1 ? "s" : "",
			levels, calculateCompletedOnly ? " AND completed" : "", levels != 1 ? "s" : "", completed, array->count(),
			objects, objects != 1 ? "s" : "",
			stars, stars != 1 ? "s" : "", moons, moons != 1 ? "s" : "", orbs, orbs != 1 ? "s" : "",
			timestampsString, warning
		),
		"Close", nullptr, 420.f,
		false, 300.f, (67.f / 100.f));
	alert->m_noElasticity = true;
	alert->setTag(20260301);
	alert->setUserObject("advanced-sum-popup"_spr, CCBool::create(true));
	alert->show();
}

class $modify(MyLevelBrowserLayer, LevelBrowserLayer) {
	struct Fields {
		CCMenuItemSpriteExtra* m_btn = nullptr;
		float m_time = 0.f;
	};

	bool init(GJSearchObject* obj) {
		if (!LevelBrowserLayer::init(obj)) return false;
		if (!Mod::get()->getSettingValue<bool>("enabled")) return true;
		if (static_cast<int>(obj->m_searchType) == 9 || static_cast<int>(obj->m_searchType) == 14 || static_cast<int>(obj->m_searchType) == 20 || static_cast<int>(obj->m_searchType) == 25 || static_cast<int>(obj->m_searchType) > 100) return true;
		if (m_levels && !typeinfo_cast<GJGameLevel*>(m_levels->objectAtIndex(0))) return true;

		CCNode* topBorder = this->querySelector("GJListLayer > top-border");
		if (!topBorder) return true;

		CCMenu* newMenu = CCMenu::create();
		newMenu->ignoreAnchorPointForPosition(false);
		newMenu->setPosition({(CCScene::get()->getContentWidth() / 2.f) - (topBorder->getContentWidth() / 2.f) + 16.f, CCScene::get()->getContentHeight() - 38.f});
		newMenu->setContentSize({0.f, 0.f});
		this->addChild(newMenu);
		newMenu->setID("attempts-sum-menu"_spr);

		CCSprite* infoBtn = CCSprite::createWithSpriteFrameName("GJ_infoBtn_001.png");
		infoBtn->setScale(.5f);
		CCMenuItemSpriteExtra* btn = CCMenuItemSpriteExtra::create(infoBtn, this, menu_selector(MyLevelBrowserLayer::onAttemptSum));
		newMenu->addChild(btn);
		btn->setPosition({0.f, 0.f});
		btn->setID("attempts-sum-button"_spr);

		m_fields->m_btn = btn;

		this->schedule(schedule_selector(MyLevelBrowserLayer::attemptSumScheduler), .1f);

		return true;
	}
	void setupLevelBrowser(cocos2d::CCArray* items) {
		LevelBrowserLayer::setupLevelBrowser(items);
		if (!Mod::get()->getSettingValue<bool>("enabled")) return;

		CCNode* fooBar = this->getChildByID("attempts-sum-menu"_spr);
		if (!fooBar) return;
		if (!typeinfo_cast<GJGameLevel*>(m_levels->objectAtIndex(0))) fooBar->setVisible(false);
		else if (!m_list || !m_list->m_listView || !m_list->m_listView->m_tableView || !m_list->m_listView->m_tableView->m_cellArray) fooBar->setVisible(false);
		else if (m_list->m_listView->m_tableView->m_cellArray->count() < 1) fooBar->setVisible(false);
		else fooBar->setVisible(true);

		auto fooBarButton = fooBar->getChildByType<CCMenuItemSpriteExtra>(0);
		if (fooBarButton) {
			fooBarButton->setVisible(fooBar->isVisible());
			fooBarButton->setEnabled(fooBar->isVisible());
		}

		m_fields->m_time = 0.f;

		fooBar->setZOrder(fooBar->getZOrder() + 1);
		fooBar->setZOrder(fooBar->getZOrder() - 1);
	}
	void onAttemptSum(CCObject* sender) {
		if (CCScene::get() && CCScene::get()->getChildByTag(20260301) && CCScene::get()->getChildByTag(20260301)->getUserObject("advanced-sum-popup"_spr)) { m_fields->m_time = 0.f; return; }
		if (m_levels) findSumAndDisplay(m_levels, ArrayType::LevelBrowser, m_searchObject);
	}
	void attemptSumScheduler(float dt) {
		if (!m_fields->m_btn || !m_fields->m_btn->isEnabled() || !m_fields->m_btn->isSelected()) { m_fields->m_time = 0.f; return; }
		m_fields->m_time += dt;
		if (m_fields->m_time < 1.f) return;
		if (CCScene::get() && CCScene::get()->getChildByTag(20260301) && CCScene::get()->getChildByTag(20260301)->getUserObject("advanced-sum-popup"_spr)) { m_fields->m_time = 0.f; return; }
		if (!m_levels) { m_fields->m_time = 0.f; return; }
		findSumAndDisplay(m_levels, ArrayType::LevelBrowser, m_searchObject, true);
		m_fields->m_time = 0.f;
		m_fields->m_btn->unselected();
	}
};

class $modify(MyLevelListLayer, LevelListLayer) {
	struct Fields {
		CCMenuItemSpriteExtra* m_btn = nullptr;
		float m_time = 0.f;
	};

	bool init(GJLevelList* p0) {
		if (!LevelListLayer::init(p0)) return false;
		if (!Mod::get()->getSettingValue<bool>("enabled")) return true;

		CCNode* leftSideMenu = this->getChildByID("left-side-menu");
		if (!leftSideMenu) return true;

		CCSprite* infoBtn = CCSprite::createWithSpriteFrameName("GJ_infoBtn_001.png");
		CCMenuItemSpriteExtra* btn = CCMenuItemSpriteExtra::create(infoBtn, this, menu_selector(MyLevelListLayer::onAttemptSum));
		leftSideMenu->addChild(btn);
		if (leftSideMenu->getLayout()) leftSideMenu->updateLayout();
		btn->setID("attempts-sum-button"_spr);

		m_fields->m_btn = btn;

		this->schedule(schedule_selector(MyLevelListLayer::attemptSumScheduler), .1f);

		return true;
	}
	void onAttemptSum(CCObject* sender) {
		if (CCScene::get() && CCScene::get()->getChildByTag(20260301) && CCScene::get()->getChildByTag(20260301)->getUserObject("advanced-sum-popup"_spr)) { m_fields->m_time = 0.f; return; }
		if (!m_list || !m_list->m_listView || !m_list->m_listView->m_tableView || !m_list->m_listView->m_tableView->m_cellArray) return;
		findSumAndDisplay(m_list->m_listView->m_tableView->m_cellArray, ArrayType::LevelList, nullptr);
	}
	void attemptSumScheduler(float dt) {
		if (!m_fields->m_btn || !m_fields->m_btn->isSelected()) { m_fields->m_time = 0.f; return; }
		m_fields->m_time += dt;
		if (m_fields->m_time < 1.f) return;
		if (CCScene::get() && CCScene::get()->getChildByTag(20260301) && CCScene::get()->getChildByTag(20260301)->getUserObject("advanced-sum-popup"_spr)) { m_fields->m_time = 0.f; return; }
		if (!m_list || !m_list->m_listView || !m_list->m_listView->m_tableView || !m_list->m_listView->m_tableView->m_cellArray) { m_fields->m_time = 0.f; return; }
		m_fields->m_time = 0.f;
		findSumAndDisplay(m_list->m_listView->m_tableView->m_cellArray, ArrayType::LevelList, nullptr, true);
		m_fields->m_btn->unselected();
	}
};

class $modify(MyGauntletLayer, GauntletLayer) {
	struct Fields {
		CCMenuItemSpriteExtra* m_btn = nullptr;
		float m_time = 0.f;
	};

	bool init(GauntletType p0) {
		if (!GauntletLayer::init(p0)) return false;
		if (!Mod::get()->getSettingValue<bool>("enabled")) return true;

		CCNode* exitMenu = this->getChildByID("exit-menu");
		if (!exitMenu) return true;

		CCSprite* infoBtn = CCSprite::createWithSpriteFrameName("GJ_infoBtn_001.png");
		infoBtn->setScale(.6f);
		CCMenuItemSpriteExtra* btn = CCMenuItemSpriteExtra::create(infoBtn, this, menu_selector(MyGauntletLayer::onAttemptSum));
		exitMenu->addChild(btn);
		btn->setZOrder(-1); // just below jacob's gauntlet integration button, but well above exit button itself
		if (CCNode* fooBar = exitMenu->getChildByID("jacob375.gauntletlevelvault/gauntlet-levels")) fooBar->setZOrder(-1);
		if (exitMenu->getLayout()) exitMenu->updateLayout();
		btn->setID("attempts-sum-button"_spr);

		m_fields->m_btn = btn;

		this->schedule(schedule_selector(MyGauntletLayer::attemptSumScheduler), .1f);

		return true;
	}
	void onAttemptSum(CCObject* sender) {
		if (CCScene::get() && CCScene::get()->getChildByTag(20260301) && CCScene::get()->getChildByTag(20260301)->getUserObject("advanced-sum-popup"_spr)) { m_fields->m_time = 0.f; return; }
		if (m_levels) findSumAndDisplay(m_levels, ArrayType::Gauntlet, nullptr);
	}
	void attemptSumScheduler(float dt) {
		if (!m_fields->m_btn || !m_fields->m_btn->isSelected()) { m_fields->m_time = 0.f; return; }
		m_fields->m_time += dt;
		if (m_fields->m_time < 1.f) return;
		if (!m_levels) { m_fields->m_time = 0.f; return; }
		if (CCScene::get() && CCScene::get()->getChildByTag(20260301) && CCScene::get()->getChildByTag(20260301)->getUserObject("advanced-sum-popup"_spr)) { m_fields->m_time = 0.f; return; }
		m_fields->m_time = 0.f;
		findSumAndDisplay(m_levels, ArrayType::Gauntlet, nullptr, true);
		m_fields->m_btn->unselected();
	}
};

#include <alphalaneous.alphas_geode_utils/include/ObjectModify.hpp>

#define MODIFY_GLOBED_THREE_LIST_LAYER(ClassName, yPosOffset)\
	struct Fields {\
		CCMenuItemSpriteExtra* m_btn = nullptr;\
		CCNode* m_danksGJListLayerLevls {};\
		float m_time = 0.f;\
	};\
	void onAttemptSum(CCObject* sender) {\
		if (CCScene::get() && CCScene::get()->getChildByTag(20260301) && CCScene::get()->getChildByTag(20260301)->getUserObject("advanced-sum-popup"_spr)) { m_fields->m_time = 0.f; return; }\
		auto fields = m_fields.self();\
		if (!fields || !fields->m_danksGJListLayerLevls || !fields->m_danksGJListLayerLevls->getChildren()) return;\
		findSumAndDisplay(fields->m_danksGJListLayerLevls->getChildren(), ArrayType::GlobedThree, nullptr);\
	}\
	void attemptSumScheduler(float dt) {\
		if (!m_fields->m_btn || !m_fields->m_btn->isSelected()) { m_fields->m_time = 0.f; return; }\
		m_fields->m_time += dt;\
		if (m_fields->m_time < 1.f) return;\
		if (!m_fields->m_danksGJListLayerLevls || !m_fields->m_danksGJListLayerLevls->getChildren()) { m_fields->m_time = 0.f; return; }\
		findSumAndDisplay(m_fields->m_danksGJListLayerLevls->getChildren(), ArrayType::GlobedThree, nullptr, true);\
		m_fields->m_time = 0.f;\
		m_fields->m_btn->unselected();\
	}\
	void modify() {\
		if (!Mod::get()->getSettingValue<bool>("enabled") || !Mod::get()->getSettingValue<bool>("globed")) return;\
		CCMenu* globedPageMenu = this->getChildByType<CCMenu>(-1);\
		if (!globedPageMenu) return;\
		auto fields = m_fields.self();\
		if (!fields) return;\
		CCNode* danksGJListLayerLevls = this->querySelector("dankmeme.globed2/level-list > ScrollLayer > content-layer");\
		if (!danksGJListLayerLevls) return;\
		fields->m_danksGJListLayerLevls = danksGJListLayerLevls;\
		CCNode* topBorder = this->querySelector("dankmeme.globed2/level-list > top-border");\
		if (!topBorder && this->getChildByID("dankmeme.globed2/level-list") && this->getChildByID("dankmeme.globed2/level-list")->getChildByType<cue::ListBorder>(0)) topBorder = this->getChildByID("dankmeme.globed2/level-list")->getChildByType<cue::ListBorder>(0)->getChildByType<CCSprite>(0);\
		if (!topBorder) return;\
		CCSprite* infoBtn = CCSprite::createWithSpriteFrameName("GJ_infoBtn_001.png");\
		if (!infoBtn) return;\
		infoBtn->setScale(.5f);\
		CCMenuItemSpriteExtra* btn = CCMenuItemSpriteExtra::create(infoBtn, this, menu_selector(ClassName::onAttemptSum));\
		if (!btn) return;\
		CCMenu* newMenu = CCMenu::create();\
		newMenu->setContentSize({0.f, 0.f});\
		newMenu->ignoreAnchorPointForPosition(true);\
		newMenu->setZOrder(globedPageMenu->getZOrder() + 2);\
		newMenu->setPosition({(CCScene::get()->getContentWidth() / 2.f) - (topBorder->getContentWidth() / 2.f) + 16.f, CCScene::get()->getContentHeight() - 38.f + 5.f + yPosOffset});\
		newMenu->addChild(btn);\
		this->addChild(newMenu);\
		btn->setPosition({0.f, 0.f});\
		fields->m_btn = btn;\
		btn->setID("attempts-sum-button"_spr);\
		newMenu->setID("attempts-sum-menu"_spr);\
		this->schedule(schedule_selector(ClassName::attemptSumScheduler), .1f);\
	}

class $nodeModify(MyGlobedThreeLevelListLayer, globed::LevelListLayer) {
	MODIFY_GLOBED_THREE_LIST_LAYER(MyGlobedThreeLevelListLayer, 1.f)
};

class $nodeModify(MyGlobedThreeFeaturedListLayer, globed::FeaturedListLayer) {
	MODIFY_GLOBED_THREE_LIST_LAYER(MyGlobedThreeFeaturedListLayer, -11.f)
};

#define MODIFY_GLOBED_LIST_LAYER(ClassName)\
	struct Fields {\
		CCMenuItemSpriteExtra* m_btn = nullptr;\
		GJListLayer* m_danksGJListLayerLevls {};\
		float m_time = 0.f;\
	};\
	void onAttemptSum(CCObject* sender) {\
		if (CCScene::get() && CCScene::get()->getChildByTag(20260301) && CCScene::get()->getChildByTag(20260301)->getUserObject("advanced-sum-popup"_spr)) { m_fields->m_time = 0.f; return; }\
		auto fields = m_fields.self();\
		if (!fields || !fields->m_danksGJListLayerLevls) return;\
		if (!fields->m_danksGJListLayerLevls->m_listView || !fields->m_danksGJListLayerLevls->m_listView->m_tableView || !fields->m_danksGJListLayerLevls->m_listView->m_tableView->m_cellArray) return;\
		findSumAndDisplay(fields->m_danksGJListLayerLevls->m_listView->m_tableView->m_cellArray, ArrayType::Globed, nullptr);\
	}\
	void attemptSumScheduler(float dt) {\
		if (!m_fields->m_btn || !m_fields->m_btn->isSelected()) { m_fields->m_time = 0.f; return; }\
		m_fields->m_time += dt;\
		if (m_fields->m_time < 1.f) return;\
		if (!m_fields->m_danksGJListLayerLevls) { m_fields->m_time = 0.f; return; }\
		if (!m_fields->m_danksGJListLayerLevls->m_listView || !m_fields->m_danksGJListLayerLevls->m_listView->m_tableView || !m_fields->m_danksGJListLayerLevls->m_listView->m_tableView->m_cellArray) { m_fields->m_time = 0.f; return; }\
		findSumAndDisplay(m_fields->m_danksGJListLayerLevls->m_listView->m_tableView->m_cellArray, ArrayType::Globed, nullptr, true);\
		m_fields->m_time = 0.f;\
		m_fields->m_btn->unselected();\
	}\
	void modify() {\
		if (!Mod::get()->getSettingValue<bool>("enabled")) return;\
		CCMenu* globedPageMenu = this->getChildByType<CCMenu>(-1);\
		if (!globedPageMenu) return;\
		auto fields = m_fields.self();\
		if (!fields) return;\
		CCNode* danksGJListLayerLevls = this->getChildByID("dankmeme.globed2/level-list");\
		if (!danksGJListLayerLevls) return;\
		fields->m_danksGJListLayerLevls = static_cast<GJListLayer*>(danksGJListLayerLevls);\
		CCNode* topBorder = this->querySelector("dankmeme.globed2/level-list > top-border");\
		if (!topBorder) return;\
		CCSprite* infoBtn = CCSprite::createWithSpriteFrameName("GJ_infoBtn_001.png");\
		if (!infoBtn) return;\
		infoBtn->setScale(.5f);\
		CCMenuItemSpriteExtra* btn = CCMenuItemSpriteExtra::create(infoBtn, this, menu_selector(ClassName::onAttemptSum));\
		if (!btn) return;\
		CCMenu* newMenu = CCMenu::create();\
		newMenu->setID("attempts-sum-menu"_spr);\
		newMenu->setContentSize({0.f, 0.f});\
		newMenu->ignoreAnchorPointForPosition(true);\
		this->addChild(newMenu);\
		newMenu->setPosition({(CCScene::get()->getContentWidth() / 2.f) - (topBorder->getContentWidth() / 2.f) + 16.f, CCScene::get()->getContentHeight() - 38.f + 5.f});\
		newMenu->setZOrder(globedPageMenu->getZOrder() + 2);\
		newMenu->addChild(btn);\
		fields->m_btn = btn;\
		btn->setPosition({0.f, 0.f});\
		btn->setID("attempts-sum-button"_spr);\
		this->schedule(schedule_selector(ClassName::attemptSumScheduler), .1f);\
	}

class $nodeModify(MyGlobedLevelListLayer, GlobedLevelListLayer) {
	MODIFY_GLOBED_LIST_LAYER(MyGlobedLevelListLayer)
};

class $nodeModify(MyGlobedFeaturedListLayer, GlobedFeaturedListLayer) {
	MODIFY_GLOBED_LIST_LAYER(MyGlobedFeaturedListLayer)
};
