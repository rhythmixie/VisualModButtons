#include <Geode/Geode.hpp>
#include <Geode/modify/LevelInfoLayer.hpp>

using namespace geode::prelude;

class $modify(VisualRateLayer, LevelInfoLayer) {
    bool init(GJGameLevel* level, bool challenge) {
        if (!LevelInfoLayer::init(level, challenge))
            return false;

        auto menu = CCMenu::create();

        auto sprite = ButtonSprite::create("Rate");
        sprite->setScale(0.8f);

        auto button = CCMenuItemSpriteExtra::create(
            sprite,
            this,
            menu_selector(VisualRateLayer::onVisualRate)
        );

        button->setID("visual-rate-button");
        menu->addChild(button);

        menu->setPosition({28.f, 115.f});
        menu->setID("local.visualmodbuttons/rate-menu");

        this->addChild(menu, 20);

        return true;
    }

    void onVisualRate(CCObject*) {
        FLAlertLayer::create(
            "Rate (local)",
            "Visual preview only. No rating is sent.",
            "OK"
        )->show();
    }
};
