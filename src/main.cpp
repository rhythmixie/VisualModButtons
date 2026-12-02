#include <Geode/Geode.hpp>
#include <Geode/modify/LevelInfoLayer.hpp>
#include <Geode/ui/Popup.hpp>

#include <string>
#include <array>
#include <algorithm>
#include <functional>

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
// FIXED SIZE HELPERS
// ==========================================

static void fitNode(
    CCNode* node,
    float width,
    float height
) {
    if (!node)
        return;

    auto size = node->getContentSize();

    if (size.width <= 0.f ||
        size.height <= 0.f)
        return;

    node->setScaleX(width / size.width);
    node->setScaleY(height / size.height);
}

static void fitNodeUniform(
    CCNode* node,
    float width,
    float height
) {
    if (!node)
        return;

    auto size = node->getContentSize();

    if (size.width <= 0.f ||
        size.height <= 0.f)
        return;

    float scale = std::min(
        width / size.width,
        height / size.height
    );

    node->setScale(scale);
}

// ==========================================
// FIXED BUTTON CONTAINER
// ==========================================

static CCNode* createFixedContainer(
    float width,
    float height
) {
    auto container = CCNode::create();

    container->setContentSize(
        CCSize(width, height)
    );

    container->setAnchorPoint(
        CCPoint(0.5f, 0.5f)
    );

    return container;
}

// ==========================================
// FIXED ACTION BUTTON
// ==========================================

static CCMenuItemSpriteExtra* createActionButton(
    const char* text,
    CCObject* target,
    SEL_MenuHandler selector,
    float width = 100.f,
    float height = 28.f
) {
    auto sprite = ButtonSprite::create(text);

    if (!sprite)
        return nullptr;

    auto container = createFixedContainer(
        width,
        height
    );

    fitNode(sprite, width, height);

    sprite->setAnchorPoint(
        CCPoint(0.5f, 0.5f)
    );

    sprite->setPosition(
        CCPoint(width / 2.f, height / 2.f)
    );

    sprite->setTag(1001);

    container->addChild(sprite);

    auto button = CCMenuItemSpriteExtra::create(
        container,
        target,
        selector
    );

    if (!button)
        return nullptr;

    button->setAnchorPoint(
        CCPoint(0.5f, 0.5f)
    );

    return button;
}

// ==========================================
// ENABLE / DISABLE ACTION BUTTON
// ==========================================

static void setActionEnabled(
    CCMenuItemSpriteExtra* button,
    bool enabled
) {
    if (!button)
        return;

    button->setEnabled(enabled);

    auto container = button->getNormalImage();

    if (!container)
        return;

    auto sprite = static_cast<ButtonSprite*>(
        container->getChildByTag(1001)
    );

    if (sprite) {
        sprite->setColor(
            enabled
                ? ccc3(255, 255, 255)
                : ccc3(120, 120, 120)
        );
    }
}

// ==========================================
// LOCAL RATING LOADING POPUP
// ==========================================

class LocalRatingLoadingPopup : public geode::Popup {
protected:
    CCNode* m_spinner = nullptr;
    CCLabelTTF* m_status = nullptr;

    bool m_finished = false;
    bool m_closing = false;

    std::function<void()> m_closeCallback;

    bool init(std::function<void()> callback) {
        if (!Popup::init(
            205.f,
            105.f,
            "GJ_square02.png"
        )) {
            return false;
        }

        m_closeCallback = callback;

        // ==================================
        // LOADING SPINNER
        // ==================================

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

            if (fallback) {
                fallback->setScale(1.2f);
                m_spinner = fallback;
            }
        }

        if (m_spinner) {
            m_spinner->setPosition(
                CCPoint(102.5f, 65.f)
            );

            m_mainLayer->addChild(
                m_spinner,
                3
            );

            m_spinner->runAction(
                CCRepeatForever::create(
                    CCRotateBy::create(
                        0.8f,
                        360.f
                    )
                )
            );
        }

        // ==================================
        // LOADING STATUS
        // ==================================

        m_status = CCLabelTTF::create(
            "Sending rating...",
            "Arial",
            12.f
        );

        if (m_status) {
            m_status->setPosition(
                CCPoint(102.5f, 25.f)
            );

            m_mainLayer->addChild(
                m_status,
                3
            );
        }

        // ==================================
        // LOCAL SIMULATION DELAY
        // ==================================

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

    // ======================================
    // FINISH LOADING
    // ======================================

    void finishLoading() {
        if (m_finished || m_closing)
            return;

        m_finished = true;

        if (m_spinner) {
            m_spinner->stopAllActions();

            m_spinner->removeFromParentAndCleanup(
                true
            );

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

            check->setScale(1.5f);

            m_mainLayer->addChild(
                check,
                4
            );
        } else {
            auto fallback = CCLabelBMFont::create(
                "OK",
                "bigFont.fnt"
            );

            if (fallback) {
                fallback->setColor(
                    ccc3(100, 255, 50)
                );

                fallback->setPosition(
                    CCPoint(102.5f, 65.f)
                );

                m_mainLayer->addChild(
                    fallback,
                    4
                );
            }
        }

        if (m_status) {
            m_status->setString(
                "Rating submitted!"
            );
        }

        // Local visual simulation only.
        // No network requests.
    }

    // ======================================
    // CLOSE BOTH POPUPS
    // ======================================

    void onClose(CCObject* sender) override {
        if (m_closing)
            return;

        m_closing = true;

        this->stopAllActions();

        if (m_spinner) {
            m_spinner->stopAllActions();
        }

        auto callback = m_closeCallback;

        m_closeCallback = nullptr;

        // Keep this popup alive until the
        // close operation has finished.

        this->retain();

        Popup::onClose(sender);

        if (callback) {
            callback();
        }

        this->release();
    }

public:
    static LocalRatingLoadingPopup* create(
        std::function<void()> callback
    ) {
        auto ret = new LocalRatingLoadingPopup();

        if (ret->init(callback)) {
            ret->autorelease();
            return ret;
        }

        delete ret;

        return nullptr;
    }
};

// ==========================================
// SHARED RATING POPUP
// ==========================================

class BaseVisualRatingPopup : public geode::Popup {
protected:
    bool m_submitting = false;
    bool m_ratingClosing = false;

    void hideOriginalCloseButton() {
        if (m_closeBtn) {
            m_closeBtn->setVisible(false);
            m_closeBtn->setEnabled(false);
        }
    }

    // ======================================
    // OPEN LOCAL CONFIRMATION
    // ======================================

    void submitRating() {
        if (m_submitting || m_ratingClosing)
            return;

        m_submitting = true;

        // Keep the rating popup alive while
        // the confirmation popup is open.

        Ref<BaseVisualRatingPopup> owner = this;

        auto popup =
            LocalRatingLoadingPopup::create(
                [owner]() {
                    owner->closeAfterSubmission();
                }
            );

        if (!popup) {
            m_submitting = false;
            return;
        }

        popup->show();
    }

    // ======================================
    // CLOSE RATING MENU AFTER CONFIRMATION
    // ======================================

    void closeAfterSubmission() {
        m_submitting = false;

        if (m_ratingClosing)
            return;

        if (!this->getParent())
            return;

        this->onClose(nullptr);
    }

    void onClose(CCObject* sender) override {
        if (m_ratingClosing || m_submitting)
            return;

        m_ratingClosing = true;

        this->stopAllActions();

        Popup::onClose(sender);
    }
};

// ==========================================
// MOD: SUGGEST STARS
// ==========================================

class VisualRatePopup : public BaseVisualRatingPopup {
protected:
    CCMenu* m_starsMenu = nullptr;

    CCMenuItemSpriteExtra* m_submit = nullptr;

    CCSprite* m_face = nullptr;

    int m_selectedStars = 0;

    // Each star button has two preloaded
    // backgrounds. No sprite replacement.

    struct StarButtonState {
        CCMenuItemSpriteExtra* button = nullptr;
        ButtonSprite* normal = nullptr;
        ButtonSprite* selected = nullptr;
    };

    std::array<StarButtonState, 10> m_starButtons{};

    // ======================================
    // CREATE FIXED STAR BUTTON
    // ======================================

    bool createStarButton(int number) {
        constexpr float width = 35.f;
        constexpr float height = 29.f;

        auto text = std::to_string(number);

        auto normal = ButtonSprite::create(
            text.c_str(),
            25,
            0,
            0.55f,
            true,
            "bigFont.fnt",
            "GJ_button_04.png",
            30.f
        );

        auto selected = ButtonSprite::create(
            text.c_str(),
            25,
            0,
            0.55f,
            true,
            "bigFont.fnt",
            "GJ_button_01.png",
            30.f
        );

        if (!normal || !selected)
            return false;

        auto container = createFixedContainer(
            width,
            height
        );

        // Both states have exactly the same
        // dimensions and center position.

        fitNode(normal, width, height);
        fitNode(selected, width, height);

        normal->setAnchorPoint(
            CCPoint(0.5f, 0.5f)
        );

        selected->setAnchorPoint(
            CCPoint(0.5f, 0.5f)
        );

        normal->setPosition(
            CCPoint(width / 2.f, height / 2.f)
        );

        selected->setPosition(
            CCPoint(width / 2.f, height / 2.f)
        );

        normal->setVisible(true);
        selected->setVisible(false);

        container->addChild(normal);
        container->addChild(selected);

        auto button =
            CCMenuItemSpriteExtra::create(
                container,
                this,
                menu_selector(
                    VisualRatePopup::onSelect
                )
            );

        if (!button)
            return false;

        button->setTag(number);

        button->setAnchorPoint(
            CCPoint(0.5f, 0.5f)
        );

        // Fixed positions for both rows.

        int column = (number - 1) % 5;
        int row = (number - 1) / 5;

        float x = 48.f + column * 53.f;
        float y = 116.f - row * 46.f;

        button->setPosition(
            CCPoint(x, y)
        );

        m_starsMenu->addChild(button);

        m_starButtons[number - 1].button = button;
        m_starButtons[number - 1].normal = normal;
        m_starButtons[number - 1].selected = selected;

        return true;
    }

    // ======================================
    // INITIALIZE POPUP
    // ======================================

    bool init() {
        if (!Popup::init(
            380.f,
            180.f,
            "GJ_square01.png"
        )) {
            return false;
        }

        this->setTitle(
            "Mod: Suggest Stars",
            "bigFont.fnt",
            0.85f
        );

        m_starsMenu = CCMenu::create();

        m_starsMenu->setPosition(
            CCPoint(0.f, 0.f)
        );

        m_mainLayer->addChild(
            m_starsMenu,
            2
        );

        // ==================================
        // STAR BUTTONS
        // ==================================

        for (int i = 1; i <= 10; ++i) {
            createStarButton(i);
        }

        // ==================================
        // DEFAULT DIFFICULTY
        // ==================================

        updateDifficultyFace();

        // ==================================
        // CANCEL BUTTON
        // ==================================

        auto cancel = createActionButton(
            "Cancel",
            this,
            menu_selector(
                VisualRatePopup::onCancel
            )
        );

        if (cancel) {
            cancel->setPosition(
                CCPoint(130.f, 25.f)
            );

            m_starsMenu->addChild(cancel);
        }

        // ==================================
        // SUBMIT BUTTON
        // ==================================

        m_submit = createActionButton(
            "Submit",
            this,
            menu_selector(
                VisualRatePopup::onSubmitLocal
            )
        );

        if (m_submit) {
            m_submit->setPosition(
                CCPoint(250.f, 25.f)
            );

            m_starsMenu->addChild(m_submit);

            setActionEnabled(
                m_submit,
                false
            );
        }

        hideOriginalCloseButton();

        return true;
    }

    // ======================================
    // SELECT STARS
    // ======================================

    void onSelect(CCObject* sender) {
        if (m_submitting)
            return;

        auto button =
            static_cast<CCMenuItemSpriteExtra*>(
                sender
            );

        if (!button)
            return;

        int number = button->getTag();

        if (number < 1 || number > 10)
            return;

        m_selectedStars = number;

        // Only visibility changes.
        // No movement, scaling or replacement.

        for (int i = 0; i < 10; ++i) {
            auto& state = m_starButtons[i];

            bool selected =
                (i + 1 == m_selectedStars);

            if (state.normal) {
                state.normal->setVisible(
                    !selected
                );
            }

            if (state.selected) {
                state.selected->setVisible(
                    selected
                );
            }
        }

        updateDifficultyFace();

        setActionEnabled(
            m_submit,
            true
        );
    }

    // ======================================
    // UPDATE DIFFICULTY PREVIEW
    // ======================================

    void updateDifficultyFace() {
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

            default:
                break;
        }

        auto newFace = getGameSprite(faceName);

        if (!newFace)
            return;

        if (m_face) {
            m_face->removeFromParentAndCleanup(
                true
            );

            m_face = nullptr;
        }

        m_face = newFace;

        m_face->setAnchorPoint(
            CCPoint(0.5f, 0.5f)
        );

        m_face->setPosition(
            CCPoint(332.f, 93.f)
        );

        fitNodeUniform(
            m_face,
            49.f,
            60.f
        );

        m_mainLayer->addChild(
            m_face,
            3
        );
    }

    // ======================================
    // CANCEL
    // ======================================

    void onCancel(CCObject* sender) {
        this->onClose(sender);
    }

    // ======================================
    // SUBMIT
    // ======================================

    void onSubmitLocal(CCObject*) {
        if (m_selectedStars < 1 ||
            m_selectedStars > 10)
            return;

        submitRating();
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
// MOD: RATE DEMON
// ==========================================

class VisualDemonPopup : public BaseVisualRatingPopup {
protected:
    CCMenu* m_demonMenu = nullptr;

    CCMenuItemSpriteExtra* m_submit = nullptr;

    int m_selected = 0;

    struct DemonButtonState {
        CCMenuItemSpriteExtra* button = nullptr;
        CCNode* marker = nullptr;
    };

    std::array<DemonButtonState, 5> m_demonButtons{};

    // ======================================
    // CREATE SELECTION RING
    // ======================================

    CCNode* createSelectionRing() {
        auto ring = CCDrawNode::create();

        if (!ring)
            return nullptr;

        constexpr int segments = 48;
        constexpr float radius = 21.f;
        constexpr float pi = 3.14159265358979323846f;

        std::array<CCPoint, segments> vertices{};

        for (int i = 0; i < segments; ++i) {
            float angle =
                2.f * pi * i / segments;

            vertices[i] = CCPoint(
                radius * std::cos(angle),
                radius * std::sin(angle)
            );
        }

        ring->drawPolygon(
            vertices.data(),
            segments,
            ccc4f(0.f, 0.f, 0.f, 0.f),
            1.5f,
            ccc4f(1.f, 1.f, 1.f, 1.f)
        );

        return ring;
    }

    // ======================================
    // CREATE DEMON DIFFICULTY BUTTON
    // ======================================

    bool createDemonButton(
        int index,
        const char* texture,
        const char* name
    ) {
        auto face = getGameSprite(texture);

        if (!face)
            return false;

        constexpr float width = 58.f;
        constexpr float height = 65.f;

        auto container = createFixedContainer(
            width,
            height
        );

        // The face and selection marker
        // share the same exact center.

        CCPoint facePosition(
            width / 2.f,
            42.f
        );

        fitNodeUniform(
            face,
            42.f,
            46.f
        );

        face->setPosition(facePosition);

        container->addChild(face, 2);

        // ==================================
        // SELECTION MARKER
        // ==================================

        auto marker = createSelectionRing();

        if (marker) {
            marker->setPosition(
                facePosition
            );

            marker->setVisible(false);

            container->addChild(
                marker,
                1
            );
        }

        // ==================================
        // DEMON DIFFICULTY NAME
        // ==================================

        auto label = CCLabelBMFont::create(
            name,
            "bigFont.fnt"
        );

        if (label) {
            fitNodeUniform(
                label,
                54.f,
                10.f
            );

            label->setPosition(
                CCPoint(width / 2.f, 14.f)
            );

            container->addChild(label, 3);
        }

        auto demonLabel = CCLabelBMFont::create(
            "Demon",
            "bigFont.fnt"
        );

        if (demonLabel) {
            fitNodeUniform(
                demonLabel,
                43.f,
                10.f
            );

            demonLabel->setPosition(
                CCPoint(width / 2.f, 3.f)
            );

            container->addChild(
                demonLabel,
                3
            );
        }

        // ==================================
        // CLICKABLE BUTTON
        // ==================================

        auto button =
            CCMenuItemSpriteExtra::create(
                container,
                this,
                menu_selector(
                    VisualDemonPopup::onSelect
                )
            );

        if (!button)
            return false;

        button->setTag(index + 1);

        button->setAnchorPoint(
            CCPoint(0.5f, 0.5f)
        );

        // Centered, equally spaced buttons.

        button->setPosition(
            CCPoint(
                54.f + index * 68.f,
                96.f
            )
        );

        m_demonMenu->addChild(button);

        m_demonButtons[index].button = button;
        m_demonButtons[index].marker = marker;

        return true;
    }

    // ======================================
    // INITIALIZE DEMON POPUP
    // ======================================

    bool init() {
        if (!Popup::init(
            380.f,
            180.f,
            "GJ_square01.png"
        )) {
            return false;
        }

        this->setTitle(
            "Mod: Rate Demon",
            "bigFont.fnt",
            0.85f
        );

        m_demonMenu = CCMenu::create();

        m_demonMenu->setPosition(
            CCPoint(0.f, 0.f)
        );

        m_mainLayer->addChild(
            m_demonMenu,
            2
        );

        // ==================================
        // DEMON TEXTURES
        // ==================================

        const char* faces[] = {
            "difficulty_07_btn_001.png",
            "difficulty_08_btn_001.png",
            "difficulty_06_btn_001.png",
            "difficulty_09_btn_001.png",
            "difficulty_10_btn_001.png"
        };

        const char* names[] = {
            "Easy",
            "Medium",
            "Hard",
            "Insane",
            "Extreme"
        };

        for (int i = 0; i < 5; ++i) {
            createDemonButton(
                i,
                faces[i],
                names[i]
            );
        }

        // ==================================
        // CANCEL BUTTON
        // ==================================

        auto cancel = createActionButton(
            "Cancel",
            this,
            menu_selector(
                VisualDemonPopup::onCancel
            )
        );

        if (cancel) {
            cancel->setPosition(
                CCPoint(130.f, 25.f)
            );

            m_demonMenu->addChild(cancel);
        }

        // ==================================
        // SUBMIT BUTTON
        // ==================================

        m_submit = createActionButton(
            "Submit",
            this,
            menu_selector(
                VisualDemonPopup::onSubmit
            )
        );

        if (m_submit) {
            m_submit->setPosition(
                CCPoint(250.f, 25.f)
            );

            m_demonMenu->addChild(m_submit);

            setActionEnabled(
                m_submit,
                false
            );
        }

        hideOriginalCloseButton();

        return true;
    }

    // ======================================
    // SELECT DEMON DIFFICULTY
    // ======================================

    void onSelect(CCObject* sender) {
        if (m_submitting)
            return;

        auto button =
            static_cast<CCMenuItemSpriteExtra*>(
                sender
            );

        if (!button)
            return;

        int difficulty = button->getTag();

        if (difficulty < 1 || difficulty > 5)
            return;

        m_selected = difficulty;

        // Selection rings remain permanently
        // attached to their own buttons.

        for (int i = 0; i < 5; ++i) {
            auto& state = m_demonButtons[i];

            if (state.marker) {
                state.marker->setVisible(
                    i + 1 == m_selected
                );
            }
        }

        setActionEnabled(
            m_submit,
            true
        );
    }

    // ======================================
    // CANCEL
    // ======================================

    void onCancel(CCObject* sender) {
        this->onClose(sender);
    }

    // ======================================
    // SUBMIT
    // ======================================

    void onSubmit(CCObject*) {
        if (m_selected < 1 ||
            m_selected > 5)
            return;

        submitRating();
    }

public:
    static VisualDemonPopup* create() {
        auto ret = new VisualDemonPopup();

        if (ret->init()) {
            ret->autorelease();
            return ret;
        }

        delete ret;

        return nullptr;
    }
};

// ==========================================
// MODERATOR BUTTONS ON LEVEL INFO LAYER
// ==========================================

class $modify(VisualRateLayer, LevelInfoLayer) {

    bool init(GJGameLevel* level, bool challenge) {
        if (!LevelInfoLayer::init(
            level,
            challenge
        )) {
            return false;
        }

        addVisualStarButton();

        if (level && level->m_demon > 0) {
            addVisualDemonButton();
        }

        return true;
    }

    // ======================================
    // ADD MODERATOR STAR BUTTON
    // ======================================

    void addVisualStarButton() {
        auto sprite = getGameSprite(
            "GJ_starBtnMod_001.png"
        );

        if (!sprite) {
            log::warn(
                "Moderator star sprite not found"
            );

            return;
        }

        auto button =
            CCMenuItemSpriteExtra::create(
                sprite,
                this,
                menu_selector(
                    VisualRateLayer::onVisualRate
                )
            );

        if (!button)
            return;

        button->setID(
            "visual-rate-button"
        );

        auto menu = CCMenu::create();

        menu->setID(
            "visual-moderator-menu"
        );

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

        if (copyButton &&
            copyButton->getParent()) {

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
    }

    // ======================================
    // ADD MODERATOR DEMON BUTTON
    // ======================================

    void addVisualDemonButton() {
        auto sprite = getGameSprite(
            "GJ_rateDiffBtnMod_001.png"
        );

        if (!sprite) {
            log::warn(
                "Moderator demon sprite not found"
            );

            return;
        }

        // Find the original demon rating
        // button instead of guessing its
        // position from the window size.

        CCNode* original =
            this->getChildByIDRecursive(
                "rate-demon-button"
            );

        if (!original) {
            original =
                this->getChildByIDRecursive(
                    "demon-rate-button"
                );
        }

        if (!original) {
            original =
                this->getChildByIDRecursive(
                    "rate-difficulty-button"
                );
        }

        if (!original) {
            original =
                this->getChildByIDRecursive(
                    "rate-button"
                );
        }

        if (!original ||
            !original->getParent()) {

            log::warn(
                "Original demon rating button not found"
            );

            // Avoid creating a misplaced
            // duplicate in the bottom corner.

            return;
        }

        auto parent = original->getParent();

        auto originalPosition =
            original->getPosition();

        auto originalSize =
            original->getContentSize();

        auto originalScaleX =
            original->getScaleX();

        auto originalScaleY =
            original->getScaleY();

        // ==================================
        // FIXED SIZE DEMON BUTTON
        // ==================================

        float width = originalSize.width;
        float height = originalSize.height;

        if (width <= 0.f)
            width = 40.f;

        if (height <= 0.f)
            height = 40.f;

        auto container = createFixedContainer(
            width,
            height
        );

        fitNodeUniform(
            sprite,
            width,
            height
        );

        sprite->setPosition(
            CCPoint(
                width / 2.f,
                height / 2.f
            )
        );

        container->addChild(sprite);

        auto demonButton =
            CCMenuItemSpriteExtra::create(
                container,
                this,
                menu_selector(
                    VisualRateLayer::onVisualDemon
                )
            );

        if (!demonButton)
            return;

        demonButton->setID(
            "visual-demon-rate-button"
        );

        demonButton->setAnchorPoint(
            original->getAnchorPoint()
        );

        demonButton->setPosition(
            originalPosition
        );

        demonButton->setScaleX(
            originalScaleX
        );

        demonButton->setScaleY(
            originalScaleY
        );

        // ==================================
        // USE THE ORIGINAL PARENT MENU
        // ==================================

        auto originalMenu =
            typeinfo_cast<CCMenu*>(parent);

        if (originalMenu) {
            // Add the new button directly
            // into the original menu.

            originalMenu->addChild(
                demonButton,
                original->getZOrder() + 1
            );

            original->setVisible(false);

            auto oldButton =
                typeinfo_cast<CCMenuItem*>(original);

            if (oldButton) {
                oldButton->setEnabled(false);
            }

        } else {
            // Safe fallback using the
            // original parent's coordinates.

            auto menu = CCMenu::create();

            menu->setID(
                "visual-demon-moderator-menu"
            );

            menu->setPosition(
                CCPoint(0.f, 0.f)
            );

            parent->addChild(
                menu,
                original->getZOrder() + 1
            );

            menu->addChild(demonButton);

            original->setVisible(false);

            auto oldButton =
                typeinfo_cast<CCMenuItem*>(original);

            if (oldButton) {
                oldButton->setEnabled(false);
            }
        }
    }

    // ======================================
    // OPEN MOD: SUGGEST STARS
    // ======================================

    void onVisualRate(CCObject*) {
        auto popup = VisualRatePopup::create();

        if (popup) {
            popup->show();
        }
    }

    // ======================================
    // OPEN MOD: RATE DEMON
    // ======================================

    void onVisualDemon(CCObject*) {
        auto popup = VisualDemonPopup::create();

        if (popup) {
            popup->show();
        }
    }
};
