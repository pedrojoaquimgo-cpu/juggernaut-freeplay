// Copyright 2025 GDSRWave
#include <Geode/cocos/support/zip_support/ZipUtils.h>
#include <fmt/core.h>
#include <cmath>
#include <random>
#include <string>
#include <Geode/Geode.hpp>
#include <Geode/ui/BasedButtonSprite.hpp>
#include <Geode/binding/LocalLevelManager.hpp>
#include <Geode/ui/GeodeUI.hpp>
#include <Geode/utils/base64.hpp>
#include <Geode/utils/cocos.hpp>
#include <Geode/utils/file.hpp>
#include "../utils/shared.hpp"
#include "../utils/StringGen.hpp"
#include "../ui/JFPMenuLayer.hpp"

using namespace geode::prelude;

// Turns a freshly generated level string (the body of a .gmd file) into an
// editable local level. Returns nullptr if the string can't be parsed.
static GJGameLevel* createLocalLevel(std::string const& levelString) {
    std::string plist = "<?xml version=\"1.0\"?>"
        "<plist version=\"1.0\" gjver=\"2.0\"><dict><k>root</k>"
        + levelString + "</dict></plist>";

    auto dict = std::make_unique<DS_Dictionary>();
    if (!dict->loadRootSubDictFromString(plist)) return nullptr;
    dict->stepIntoSubDictWithKey("root");

    auto level = GJGameLevel::create();
    level->dataLoaded(dict.get());
    level->m_isEditable = true;
    level->m_levelType = GJLevelType::Editor;

    // jfpPackString encodes the description twice, so undo one layer
    if (auto desc = base64::decodeString(level->m_levelDesc)) {
        level->m_levelDesc = desc.unwrap();
    }
    return level;
}

#include <Geode/modify/LevelBrowserLayer.hpp>
class $modify(LBGenerateLevelLayer, LevelBrowserLayer) {
    bool init(GJSearchObject* s) {
        if (!LevelBrowserLayer::init(s)) {
            return false;
        }

        if (Mod::get()->getSavedValue<bool>("opt-u-waveman-button-shown")) {
            if (s->m_searchType != SearchType::MyLevels) return true;
            auto genButton = CCMenuItemSpriteExtra::create(
                CircleButtonSprite::createWithSpriteFrameName(
                    "waveman_s.png"_spr, .90f,
                    CircleBaseColor::Cyan,
                    CircleBaseSize::Medium),
                this,
                menu_selector(LBGenerateLevelLayer::onGenButton));

            auto menu = this->getChildByID("my-levels-menu");
            menu->addChild(genButton);
            genButton->setID("generate-level-button"_spr);
            menu->updateLayout();
        }

        return true;
    }

    // waveman button callback -- return type here must be void and parameter
    // must be CCObject*
    void onGenButton(CCObject*) {
        // Special thanks to HJFod for their work on GDShare and GMD-API,
        // which was used as reference here - https://github.com/HJfod
        std::srand(std::time(0));
        asp::fs::Path waveman = Mod::get()->getSaveDir() / "waveman.gmd";
        std::string levelString = JFPGen::jfpStringGen(true);
        if (levelString.empty()) return;
        JFPGen::exportLvlStringGMD(waveman, levelString);

        // convert to GJGameLevel
        auto level = createLocalLevel(levelString);
        if (!level) return FLAlertLayer::create(
            "Import Error", "Unable to parse level data", "Sure thing...")->show();

        // Insert level object into local list
        LocalLevelManager::get()->m_localLevels->insertObject(level, 0);

        // create new scene
        auto newScene = CCScene::create();
        auto newLayer = LevelBrowserLayer::create(
            GJSearchObject::create(SearchType::MyLevels));
        newScene->addChild(newLayer);
        CCDirector::sharedDirector()->replaceScene(newScene);
    }
};
