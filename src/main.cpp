#include <Geode/Geode.hpp>
#include <Geode/modify/LevelInfoLayer.hpp>
#include <Geode/ui/Popup.hpp>
#include <string>

using namespace geode::prelude;

// Load original Geometry Dash sprites.
static CCSprite* getGameSprite(const char* name) {
    auto cache = CCSpriteFrameCache::sharedSpriteFrameCache();

    if (!cache->spriteFrameByName(name)) {
        cache->addSpriteFramesWithFile(
            "GJ_GameSheet03.plist"
        );
    }

    auto frame = cache->spriteFrameByName(name);

    if (!frame)
        return nullptr;

    return CCSprite::createWithSpriteFrame(frame);
}

// Local moderator rating popup.
class VisualRatePopup : public geode::Popup {
protected:
    CCMenu* m_starsMenu = nullptr;
    CCMenuItemSpriteExtra* m_submit = nullptr;
    CCSprite* m_face = nullptr;
    CCLabelBMFont* m_difficultyLabel = nullptr;

    int m_selectedStars = 0;

    bool init() {
        if (!Popup::init(380.f, 180.f, "GJ_square01.png"))
            return false;

        this->setTitle(
            "Mod: Suggest Stars",
            "bigFont.fnt",
            0.9f
        );

        m_starsMenu = CCMenu::create();
        m_starsMenu->setPosition(CCPoint(0.f, 0.f));
        m_mainLayer->addChild(m_starsMenu, 2);

        // Create buttons from 1 to 10.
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

            button->setPosition(CCPoint(
                48.f + ((i - 1) % 5) * 53.f,
                116.f - ((i - 1) / 5) * 46.f
            ));

            m_starsMenu->addChild(button);
        }

        // Default difficulty face.
        m_face = getGameSprite(
            "difficulty_00_btn_001.png"
        );

        if (m_face) {
            m_face->setPosition(CCPoint(333.f, 100.f));
            m_face->setScale(0.85f);
            m_mainLayer->addChild(m_face, 3);
        }

        // Difficulty name.
        m_difficultyLabel = CCLabelBMFont::create(
            "NA",
            "bigFont.fnt"
        );

        m_difficultyLabel->setScale(0.45f);
        m_difficultyLabel->setPosition(
            CCPoint(333.f, 65.f)
        );

        m_mainLayer->addChild(m_difficultyLabel, 3);

        // Cancel button.
        auto cancelSprite = ButtonSprite::create("Cancel");
        cancelSprite->setScale(0.85f);

        auto cancel = CCMenuItemSpriteExtra::create(
            cancelSprite,
            this,
            menu_selector(VisualRatePopup::onCancel)
        );

        cancel->setPosition(CCPoint(130.f, 26.f));
        m_starsMenu->addChild(cancel);

        // Submit button.
        auto submitSprite = ButtonSprite::create("Submit");
        submitSprite->setScale(0.85f);

        m_submit = CCMenuItemSpriteExtra::create(
            submitSprite,
            this,
            menu_selector(VisualRatePopup::onSubmitLocal)
        );

        m_submit->setPosition(CCPoint(250.f, 26.f));
        m_submit->setEnabled(false);
        submitSprite->setColor(ccc3(120, 120, 120));

        m_starsMenu->addChild(m_submit);

        // Hide the default close button.
        if (m_closeBtn) {
            m_closeBtn->setVisible(false);
            m_closeBtn->setEnabled(false);
        }

        return true;
    }

    void onSelect(CCObject* sender) {
        auto selected =
            static_cast<CCMenuItemSpriteExtra*>(sender);

        m_selectedStars = selected->getTag();

        if (m_selectedStars < 1 || m_selectedStars > 10)
            return;

        // Modern Geode iteration API.
        // CCARRAY_FOREACH was removed in Geode v5.
        for (auto object : m_starsMenu->getChildrenExt()) {
            auto button =
                static_cast<CCMenuItemSpriteExtra*>(object);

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

        const char* faceName =
            "difficulty_00_btn_001.png";

        const char* difficulty = "NA";

        switch (m_selectedStars) {
            case 1:
                faceName = "difficulty_auto_btn_001.png";
                difficulty = "AUTO";
                break;

            case 2:
                faceName = "difficulty_01_btn_001.png";
                difficulty = "EASY";
                break;

            case 3:
                faceName = "difficulty_02_btn_001.png";
                difficulty = "NORMAL";
                break;

            case 4:
            case 5:
                faceName = "difficulty_03_btn_001.png";
                difficulty = "HARD";
                break;

            case 6:
            case 7:
                faceName = "difficulty_04_btn_001.png";
                difficulty = "HARDER";
                break;

            case 8:
            case 9:
                faceName = "difficulty_05_btn_001.png";
                difficulty = "INSANE";
                break;

            case 10:
                faceName = "difficulty_06_btn_001.png";
                difficulty = "DEMON";
                break;
        }

        // Update difficulty sprite.
        auto newFace = getGameSprite(faceName);

        if (newFace) {
            if (m_face) {
                m_face->removeFromParentAndCleanup(true);
            }

            m_face = newFace;
            m_face->setPosition(CCPoint(333.f, 100.f));
            m_face->setScale(0.85f);

            m_mainLayer->addChild(m_face, 3);
        }

        // Update difficulty text.
        if (m_difficultyLabel) {
            m_difficultyLabel->setString(difficulty);
        }

        // Enable Submit after selecting stars.
        if (m_submit) {
            m_submit->setEnabled(true);

            auto sprite = static_cast<ButtonSprite*>(
                m_submit->getNormalImage()
            );

            if (sprite) {
                sprite->setColor(ccc3(255, 255, 255));
            }
        }
    }

    void onCancel(CCObject* sender) {
        this->onClose(sender);
    }

    void onSubmitLocal(CCObject* sender) {
        if (m_selectedStars == 0)
            return;

        // Visual simulation only.
        // No server requests.
        // No account permission changes.
        // No actual rating is submitted.

        this->onClose(sender);
    }

public:
    static VisualRatePopup* create() {
        auto ret = new VisualRatePopup();

        if (ret->init()) {
            ret->autorelease();
            return ret;
        }

        delete ret;
        return nullptr;
    }
};

// Add moderator star button to LevelInfoLayer.
class $modify(VisualRateLayer, LevelInfoLayer) {
    bool init(GJGameLevel* level, bool challenge) {
        if (!LevelInfoLayer::init(level, challenge))
            return false;

        // Original blue moderator star button.
        auto sprite = getGameSprite(
            "GJ_starBtnMod_001.png"
        );

        if (!sprite) {
            log::warn("Moderator star sprite not found");
            return true;
        }

        auto button = CCMenuItemSpriteExtra::create(
            sprite,
            this,
            menu_selector(VisualRateLayer::onVisualRate)
        );

        button->setID("visual-rate-button");

        auto menu = CCMenu::create();
        menu->setID("visual-moderator-menu");
        menu->setPosition(CCPoint(0.f, 0.f));

        auto win =
            CCDirector::sharedDirector()->getWinSize();

        // Default button position.
        CCPoint position(
            25.f,
            win.height / 2.f + 50.f
        );

        // Position above the original copy button.
        auto copyButton =
            this->getChildByIDRecursive("copy-button");

        if (copyButton && copyButton->getParent()) {
            auto worldPosition =
                copyButton->getParent()->convertToWorldSpace(
                    copyButton->getPosition()
                );

            auto localPosition =
                this->convertToNodeSpace(worldPosition);

            // Explicit CCPoint constructor.
            position = CCPoint(
                localPosition.x,
                localPosition.y + 50.f
            );
        }

        button->setPosition(position);
        menu->addChild(button);

        this->addChild(menu, 20);

        return true;
    }

    void onVisualRate(CCObject*) {
        auto popup = VisualRatePopup::create();

        if (popup) {
            popup->show();
        }
    }
};
