#include <Geode/Geode.hpp>
#include <Geode/modify/LevelInfoLayer.hpp>
using namespace geode::prelude;
class $modify(VisualRateLayer, LevelInfoLayer) {
    bool init(GJGameLevel* level, bool challenge) {
        if (!LevelInfoLayer::init(level, challenge)) return false;
        auto menu = CCMenu::create();
        auto sprite = CCSprite::createWithSpriteFrameName("GJ_rateBtn_001.png");
        if (!sprite) sprite = ButtonSprite::create("Rate");
        auto button = CCMenuItemSpriteExtra::create(sprite, this, menu_selector(VisualRateLayer::onVisualRate));
        menu->addChild(button);
        auto size = CCDirector::sharedDirector()->getWinSize();
        menu->setPosition({size.width - 28.f, size.height * 0.5f + 55.f});
        menu->setID("local.visualmodbuttons/rate-menu");
        this->addChild(menu, 20);
        return true;
    }
    void onVisualRate(CCObject*) {
        FLAlertLayer::create("Rate (local)", "Visual preview only. No rating is sent.", "OK")->show();
    }
};
