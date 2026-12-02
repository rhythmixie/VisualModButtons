#include <Geode/Geode.hpp>
#include <Geode/modify/LevelInfoLayer.hpp>
#include <Geode/ui/Popup.hpp>
#include <string>

using namespace geode::prelude;

// Load verified game sprites without creating missing textures.
static CCSprite* getGameSprite(const char* name) {
    auto cache = CCSpriteFrameCache::sharedSpriteFrameCache();

    if (!cache->spriteFrameByName(name)) {
        cache->addSpriteFramesWithFile("GJ_GameSheet03.plist");
    }

    auto frame = cache->spriteFrameByName(name);

    if (!frame)
        return nullptr;

    return CCSprite::createWithSpriteFrame(frame);
}

// Local simulation of the moderator rating window.
class VisualRatePopup : public geode::Popup<> {
protected:
    CCMenu* m_starsMenu = nullptr;
    CCMenuItemSpriteExtra* m_submit = nullptr;
    CCSprite* m_face = nullptr;
    int m_selectedStars = 0;

    bool setup() override {
        this->setTitle("Mod: Suggest Stars");

        m_starsMenu = CCMenu::create();
        m_starsMenu->setPosition({0.f, 0.f});
        m_mainLayer->addChild(m_starsMenu, 2);

        // Create the ten star selection buttons.
        for (int i = 1; i <= 10; i++) {
            auto number = std::to_string(i);

            auto sprite = ButtonSprite::create(
                number.c_str(),
                32,
                0,
                0.8f,
                true,
                "bigFont.fnt",
                "GJ_button_04.png",
                30.f
            );

            auto button = CCMenuItemSpriteExtra::create(
                sprite,
                this,
                menu_selector(VisualRatePopup::onSelect)
            );

            button->setTag(i);

            button->setPosition({
                48.f + ((i - 1) % 5) * 53.f,
                119.f - ((i - 1) / 5) * 46.f
            });

            m_starsMenu->addChild(button);
        }

        // Original difficulty sprite.
        m_face = getGameSprite(
            "difficulty_00_btn_001.png"
        );

        if (m_face) {
            m_face->setPosition({333.f, 95.f});
            m_face->setScale(0.85f);
            m_mainLayer->addChild(m_face, 3);
        }

        // Cancel button.
        auto cancelSprite = ButtonSprite::create("Cancel");
        cancelSprite->setScale(0.85f);

        auto cancel = CCMenuItemSpriteExtra::create(
            cancelSprite,
            this,
            menu_selector(VisualRatePopup::onCancel)
        );

        cancel->setPosition({130.f, 28.f});
        m_starsMenu->addChild(cancel);

        // Submit button: local only.
        auto submitSprite = ButtonSprite::create("Submit");
        submitSprite->setScale(0.85f);

        m_submit = CCMenuItemSpriteExtra::create(
            submitSprite,
            this,
            menu_selector(VisualRatePopup::onSubmitLocal)
        );

        m_submit->setPosition({250.f, 28.f});
        m_submit->setEnabled(false);
        submitSprite->setColor(ccc3(120, 120, 120));

        m_starsMenu->addChild(m_submit);

        // Hide the default popup close button.
        if (m_closeBtn) {
            m_closeBtn->setVisible(false);
            m_closeBtn->setEnabled(false);
        }

        return true;
    }

    void onSelect(CCObject* sender) {
        auto selected = static_cast<CCMenuItemSpriteExtra*>(
            sender
        );

        m_selectedStars = selected->getTag();

        if (m_selectedStars < 1 || m_selectedStars > 10)
            return;

        // Highlight the selected star button.
        CCObject* object;

        CCARRAY_FOREACH(m_starsMenu->getChildren(), object) {
            auto button = static_cast<CCMenuItemSpriteExtra*>(
                object
            );

            int tag = button->getTag();

            if (tag < 1 || tag > 10)
                continue;

            auto sprite = static_cast<ButtonSprite*>(
                button->getNormalImage()
            );

            if (sprite) {
                sprite->setColor(
                    tag == m_selectedStars
                        ? ccc3(120, 255, 120)
                        : ccc3(255, 255, 255)
                );
            }
        }

        // Match selected stars to the difficulty.
        const char* faceName = "difficulty_00_btn_001.png";

        switch (m_selectedStars) {
            case 1:
                faceName = "difficulty_auto_btn_001.png";
                break;

            case 2:
                faceName = "difficulty_01_btn_001.png";
                break;

            case 3:
                faceName = "difficulty_02_btn_001.png";
                break;

            case 4:
            case 5:
                faceName = "difficulty_03_btn_001.png";
                break;

            case 6:
            case 7:
                faceName = "difficulty_04_btn_001.png";
                break;

            case 8:
            case 9:
                faceName = "difficulty_05_btn_001.png";
                break;

            case 10:
                faceName = "difficulty_06_btn_001.png";
                break;
        }

        auto newFace = getGameSprite(faceName);

        if (newFace) {
            if (m_face)
                m_face->removeFromParentAndCleanup(true);

            m_face = newFace;
            m_face->setPosition({333.f, 95.f});
            m_face->setScale(0.85f);

            m_mainLayer->addChild(m_face, 3);
        }

        // Enable Submit after selecting a rating.
        if (m_submit) {
            m_submit->setEnabled(true);

            auto sprite = static_cast<ButtonSprite*>(
                m_submit->getNormalImage()
            );

            if (sprite)
                sprite->setColor(ccc3(255, 255, 255));
        }
    }

    void onCancel(CCObject* sender) {
        this->onClose(sender);
    }

    void onSubmitLocal(CCObject* sender) {
        if (m_selectedStars == 0)
            return;

        // No server requests.
        // No account permission changes.
        // No actual level rating.

        this->onClose(sender);
    }

public:
    static VisualRatePopup* create() {
        auto ret = new VisualRatePopup();

        if (ret->initAnchored(
            380.f,
            180.f,
            "GJ_square01.png"
        )) {
            ret->autorelease();
            return ret;
        }

        delete ret;
        return nullptr;
    }
};

// Add the original moderator button to online levels.
class $modify(VisualRateLayer, LevelInfoLayer) {
    bool init(GJGameLevel* level, bool challenge) {
        if (!LevelInfoLayer::init(level, challenge))
            return false;

        auto sprite = getGameSprite(
            "GJ_starBtnMod_001.png"
        );

        // Never display a missing-texture placeholder.
        if (!sprite) {
            log::warn("Moderator star sprite not found");
            return true;
        }

        sprite->setScale(1.f);

        auto button = CCMenuItemSpriteExtra::create(
            sprite,
            this,
            menu_selector(VisualRateLayer::onVisualRate)
        );

        button->setID("visual-rate-button");

        auto menu = CCMenu::create();
        menu->setID("visual-moderator-menu");
        menu->setPosition({0.f, 0.f});

        auto win = CCDirector::sharedDirector()->getWinSize();

        // Default position above the copy button.
        CCPoint position = {
            25.f,
            win.height / 2.f + 50.f
        };

        // Anchor to the existing copy button when available.
        auto copyButton = this->getChildByIDRecursive(
            "copy-button"
        );

        if (copyButton && copyButton->getParent()) {
            auto worldPosition =
                copyButton->getParent()->convertToWorldSpace(
                    copyButton->getPosition()
                );

            auto localPosition =
                this->convertToNodeSpace(worldPosition);

            position = {
                localPosition.x,
                localPosition.y + 50.f
            };
        }

        button->setPosition(position);
        menu->addChild(button);

        this->addChild(menu, 20);

        return true;
    }

    void onVisualRate(CCObject*) {
        auto popup = VisualRatePopup::create();

        if (popup)
            popup->show();
    }
};
