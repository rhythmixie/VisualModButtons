#include <Geode/Geode.hpp>
#include <Geode/modify/LevelInfoLayer.hpp>
#include <Geode/ui/Popup.hpp>
#include <string>

using namespace geode::prelude;

// ==========================================
// ORIGINAL GEOMETRY DASH TEXTURES
// ==========================================

static CCSprite* getGameSprite(const char* name) {
    auto cache =
        CCSpriteFrameCache::sharedSpriteFrameCache();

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

// ==========================================
// LOCAL RATING LOADING POPUP
// ==========================================

class LocalRatingLoadingPopup : public geode::Popup {
protected:
    CCNode* m_spinner = nullptr;
    CCLabelTTF* m_status = nullptr;

    bool init() {
        if (!Popup::init(
            205.f,
            105.f,
            "GJ_square02.png"
        )) {
            return false;
        }

        // Loading circle.
        auto spinner = CCSprite::create(
            "loadingCircle.png"
        );

        if (spinner) {
            spinner->setScale(0.65f);
            spinner->setOpacity(150);
            m_spinner = spinner;
        } else {
            auto fallback = CCLabelBMFont::create(
                "C",
                "bigFont.fnt"
            );

            fallback->setScale(1.2f);
            m_spinner = fallback;
        }

        m_spinner->setPosition(
            CCPoint(102.5f, 65.f)
        );

        m_mainLayer->addChild(m_spinner, 3);

        m_spinner->runAction(
            CCRepeatForever::create(
                CCRotateBy::create(0.8f, 360.f)
            )
        );

        // Loading message.
        m_status = CCLabelTTF::create(
            "Sending rating...",
            "Arial",
            12.f
        );

        m_status->setPosition(
            CCPoint(102.5f, 23.f)
        );

        m_mainLayer->addChild(m_status, 3);

        // Small local simulation indicator.
        auto localLabel = CCLabelTTF::create(
            "Local preview",
            "Arial",
            6.f
        );

        localLabel->setOpacity(150);

        localLabel->setPosition(
            CCPoint(102.5f, 9.f)
        );

        m_mainLayer->addChild(localLabel, 3);

        // Simulated loading duration.
        this->runAction(
            CCSequence::create(
                CCDelayTime::create(1.5f),
                CCCallFunc::create(
                    this,
                    callfunc_selector(
                        LocalRatingLoadingPopup::finishLoading
                    )
                ),
                nullptr
            )
        );

        return true;
    }

    void finishLoading() {
        if (m_spinner) {
            m_spinner->stopAllActions();
            m_spinner->removeFromParentAndCleanup(true);
            m_spinner = nullptr;
        }

        auto check = getGameSprite(
            "GJ_completesIcon_001.png"
        );

        if (!check) {
            check = getGameSprite(
                "GJ_checkOn_001.png"
            );
        }

        if (check) {
            check->setPosition(
                CCPoint(102.5f, 65.f)
            );

            check->setScale(1.1f);

            m_mainLayer->addChild(check, 4);
        } else {
            auto fallback = CCLabelBMFont::create(
                "OK",
                "bigFont.fnt"
            );

            fallback->setColor(
                ccc3(100, 255, 50)
            );

            fallback->setPosition(
                CCPoint(102.5f, 65.f)
            );

            m_mainLayer->addChild(fallback, 4);
        }

        if (m_status) {
            m_status->setString(
                "Rating submitted!"
            );
        }

        // No network requests.
        // No real rating is submitted.
    }

public:
    static LocalRatingLoadingPopup* create() {
        auto ret = new LocalRatingLoadingPopup();

        if (ret->init()) {
            ret->autorelease();
            return ret;
        }

        delete ret;
        return nullptr;
    }
};

// ==========================================
// MODERATOR RATING INTERFACE
// ==========================================

class VisualRatePopup : public geode::Popup {
protected:
    CCMenu* m_starsMenu = nullptr;
    CCMenuItemSpriteExtra* m_submit = nullptr;
    CCSprite* m_face = nullptr;

    int m_selectedStars = 0;

    bool init() {
        if (!Popup::init(
            380.f,
            180.f,
            "GJ_square01.png"
        )) {
            return false;
        }

        // Original moderator popup title.
        this->setTitle(
            "Mod: Suggest Stars",
            "bigFont.fnt",
            0.95f
        );

        m_starsMenu = CCMenu::create();

        m_starsMenu->setPosition(
            CCPoint(0.f, 0.f)
        );

        m_mainLayer->addChild(m_starsMenu, 2);

        // ==================================
        // STAR BUTTONS
        // ==================================

        for (int i = 1; i <= 10; i++) {
            auto number = std::to_string(i);

            auto sprite = ButtonSprite::create(
                number.c_str(),
                25,
                0,
                0.55f,
                true,
                "bigFont.fnt",
                "GJ_button_04.png",
                30.f
            );

            if (!sprite)
                continue;

            auto size = sprite->getContentSize();

            if (size.width > 0.f) {
                sprite->setScaleX(
                    35.f / size.width
                );
            }

            if (size.height > 0.f) {
                sprite->setScaleY(
                    29.f / size.height
                );
            }

            auto button = CCMenuItemSpriteExtra::create(
                sprite,
                this,
                menu_selector(
                    VisualRatePopup::onSelect
                )
            );

            button->setTag(i);

            button->setPosition(CCPoint(
                51.f + ((i - 1) % 5) * 54.f,
                116.f - ((i - 1) / 5) * 46.f
            ));

            m_starsMenu->addChild(button);
        }

        // ==================================
        // DEFAULT DIFFICULTY FACE
        // ==================================

        m_face = getGameSprite(
            "difficulty_00_btn_001.png"
        );

        if (m_face) {
            m_face->setPosition(
                CCPoint(333.f, 92.f)
            );

            m_face->setScale(1.25f);

            m_mainLayer->addChild(m_face, 3);
        }

        // The difficulty texture already includes
        // its name, so no extra label is created.

        // ==================================
        // CANCEL BUTTON
        // ==================================

        auto cancelSprite =
            ButtonSprite::create("Cancel");

        cancelSprite->setScale(0.95f);

        auto cancel =
            CCMenuItemSpriteExtra::create(
                cancelSprite,
                this,
                menu_selector(
                    VisualRatePopup::onCancel
                )
            );

        cancel->setPosition(
            CCPoint(130.f, 25.f)
        );

        m_starsMenu->addChild(cancel);

        // ==================================
        // SUBMIT BUTTON
        // ==================================

        auto submitSprite =
            ButtonSprite::create("Submit");

        submitSprite->setScale(0.95f);

        m_submit =
            CCMenuItemSpriteExtra::create(
                submitSprite,
                this,
                menu_selector(
                    VisualRatePopup::onSubmitLocal
                )
            );

        m_submit->setPosition(
            CCPoint(250.f, 25.f)
        );

        m_submit->setEnabled(false);

        submitSprite->setColor(
            ccc3(120, 120, 120)
        );

        m_starsMenu->addChild(m_submit);

        // Hide default close button.
        if (m_closeBtn) {
            m_closeBtn->setVisible(false);
            m_closeBtn->setEnabled(false);
        }

        return true;
    }

    // ======================================
    // SELECT STARS
    // ======================================

    void onSelect(CCObject* sender) {
        auto selected =
            static_cast<CCMenuItemSpriteExtra*>(
                sender
            );

        m_selectedStars = selected->getTag();

        if (
            m_selectedStars < 1 ||
            m_selectedStars > 10
        ) {
            return;
        }

        // Update selected button color.
        for (
            auto object :
            m_starsMenu->getChildrenExt()
        ) {
            auto button =
                static_cast<CCMenuItemSpriteExtra*>(
                    object
                );

            int tag = button->getTag();

            if (tag < 1 || tag > 10)
                continue;

            auto sprite =
                static_cast<ButtonSprite*>(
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

        switch (m_selectedStars) {
            case 1:
                faceName =
                    "difficulty_auto_btn_001.png";
                break;

            case 2:
                faceName =
                    "difficulty_01_btn_001.png";
                break;

            case 3:
                faceName =
                    "difficulty_02_btn_001.png";
                break;

            case 4:
            case 5:
                faceName =
                    "difficulty_03_btn_001.png";
                break;

            case 6:
            case 7:
                faceName =
                    "difficulty_04_btn_001.png";
                break;

            case 8:
            case 9:
                faceName =
                    "difficulty_05_btn_001.png";
                break;

            case 10:
                faceName =
                    "difficulty_06_btn_001.png";
                break;
        }

        // Replace difficulty face.
        auto newFace = getGameSprite(faceName);

        if (newFace) {
            if (m_face) {
                m_face->removeFromParentAndCleanup(
                    true
                );
            }

            m_face = newFace;

            m_face->setPosition(
                CCPoint(333.f, 92.f)
            );

            m_face->setScale(1.25f);

            m_mainLayer->addChild(m_face, 3);
        }

        // Enable Submit.
        if (m_submit) {
            m_submit->setEnabled(true);

            auto sprite =
                static_cast<ButtonSprite*>(
                    m_submit->getNormalImage()
                );

            if (sprite) {
                sprite->setColor(
                    ccc3(255, 255, 255)
                );
            }
        }
    }

    // ======================================
    // CANCEL
    // ======================================

    void onCancel(CCObject* sender) {
        this->onClose(sender);
    }

    // ======================================
    // LOCAL SUBMIT
    // ======================================

    void onSubmitLocal(CCObject*) {
        if (m_selectedStars == 0)
            return;

        // Keep the rating interface visible
        // behind the simulated loading popup.

        auto popup =
            LocalRatingLoadingPopup::create();

        if (popup) {
            popup->show();
        }

        // No network requests.
        // No moderator permissions.
        // No actual server-side rating.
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

// ==========================================
// MODERATOR STAR BUTTON
// ==========================================

class $modify(VisualRateLayer, LevelInfoLayer) {
    bool init(GJGameLevel* level, bool challenge) {
        if (!LevelInfoLayer::init(level, challenge))
            return false;

        auto sprite = getGameSprite(
            "GJ_starBtnMod_001.png"
        );

        if (!sprite) {
            log::warn(
                "Moderator star sprite not found"
            );

            return true;
        }

        auto button =
            CCMenuItemSpriteExtra::create(
                sprite,
                this,
                menu_selector(
                    VisualRateLayer::onVisualRate
                )
            );

        button->setID("visual-rate-button");

        auto menu = CCMenu::create();

        menu->setID("visual-moderator-menu");

        menu->setPosition(
            CCPoint(0.f, 0.f)
        );

        auto win =
            CCDirector::sharedDirector()
                ->getWinSize();

        CCPoint position(
            25.f,
            win.height / 2.f + 50.f
        );

        auto copyButton =
            this->getChildByIDRecursive(
                "copy-button"
            );

        if (
            copyButton &&
            copyButton->getParent()
        ) {
            auto worldPosition =
                copyButton->getParent()
                    ->convertToWorldSpace(
                        copyButton->getPosition()
                    );

            auto localPosition =
                this->convertToNodeSpace(
                    worldPosition
                );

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
