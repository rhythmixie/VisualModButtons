#include <Geode/Geode.hpp>
#include <Geode/modify/LevelInfoLayer.hpp>
#include <Geode/ui/Popup.hpp>

#include <string>
#include <array>
#include <algorithm>
#include <functional>
#include <utility>

using namespace geode::prelude;

// ==========================================
// ORIGINAL GEOMETRY DASH SPRITES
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
// SIZE HELPERS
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
// FIXED CONTAINER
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
// CENTERED TEXT
// ==========================================

static CCLabelBMFont* createCenteredLabel(
    const char* text,
    float scale,
    float x,
    float y
) {
    auto label = CCLabelBMFont::create(
        text,
        "bigFont.fnt"
    );

    if (!label)
        return nullptr;

    label->setAnchorPoint(
        CCPoint(0.5f, 0.5f)
    );

    label->setScale(scale);

    label->setPosition(
        CCPoint(x, y)
    );

    return label;
}

// ==========================================
// ACTION BUTTONS
// ==========================================

static CCMenuItemSpriteExtra* createActionButton(
    const char* text,
    CCObject* target,
    SEL_MenuHandler selector,
    float width = 105.f,
    float height = 30.f
) {
    auto sprite = ButtonSprite::create(text);

    if (!sprite)
        return nullptr;

    auto container = createFixedContainer(
        width,
        height
    );

    fitNodeUniform(
        sprite,
        width,
        height
    );

    sprite->setAnchorPoint(
        CCPoint(0.5f, 0.5f)
    );

    sprite->setPosition(
        CCPoint(
            width / 2.f,
            height / 2.f
        )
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
// ACTION BUTTON STATE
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
// DIFFICULTY SPRITES
// ==========================================

static const std::array<const char*, 11>
    STAR_FACES = {

        "diffIcon_00_btn_001.png",
        "diffIcon_auto_btn_001.png",
        "diffIcon_01_btn_001.png",
        "diffIcon_02_btn_001.png",
        "diffIcon_03_btn_001.png",
        "diffIcon_03_btn_001.png",
        "diffIcon_04_btn_001.png",
        "diffIcon_04_btn_001.png",
        "diffIcon_05_btn_001.png",
        "diffIcon_05_btn_001.png",
        "diffIcon_06_btn_001.png"
    };

static const std::array<const char*, 11>
    STAR_NAMES = {

        "NA",
        "Auto",
        "Easy",
        "Normal",
        "Hard",
        "Hard",
        "Harder",
        "Harder",
        "Insane",
        "Insane",
        "Demon"
    };

static const std::array<const char*, 5>
    DEMON_FACES = {

        "diffIcon_07_btn_001.png",
        "diffIcon_08_btn_001.png",
        "diffIcon_06_btn_001.png",
        "diffIcon_09_btn_001.png",
        "diffIcon_10_btn_001.png"
    };

static const std::array<const char*, 5>
    DEMON_NAMES = {

        "Easy",
        "Medium",
        "Hard",
        "Insane",
        "Extreme"
    };

// ==========================================
// NATIVE DIFFICULTY SCALE
// ==========================================

static void scaleDifficultyFace(
    CCSprite* face,
    float targetBodySize
) {
    if (!face)
        return;

    auto reference = getGameSprite(
        "diffIcon_00_btn_001.png"
    );

    if (!reference) {
        fitNodeUniform(
            face,
            targetBodySize,
            targetBodySize
        );

        return;
    }

    float referenceHeight =
        reference->getContentSize().height;

    if (referenceHeight <= 0.f)
        return;

    // Use a common scale for every difficulty.
    // Do not stretch horns or facial features.

    face->setScale(
        targetBodySize / referenceHeight
    );
}

// ==========================================
// LOCAL RATING CONFIRMATION
// ==========================================

class LocalRatingLoadingPopup
    : public geode::Popup {

protected:

    CCNode* m_spinner = nullptr;
    CCLabelTTF* m_status = nullptr;

    bool m_finished = false;
    bool m_closing = false;

    std::function<void()> m_closeCallback;

    bool init(
        std::function<void()> callback
    ) {
        if (!Popup::init(
            205.f,
            105.f,
            "GJ_square02.png"
        )) {
            return false;
        }

        m_closeCallback = std::move(callback);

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
        // STATUS TEXT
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
        // LOCAL DELAY
        // ==================================

        this->runAction(
            CCSequence::create(

                CCDelayTime::create(1.5f),

                CCCallFunc::create(
                    this,
                    callfunc_selector(
                        LocalRatingLoadingPopup
                            ::finishLoading
                    )
                ),

                nullptr
            )
        );

        return true;
    }

    // ======================================
    // FINISH LOCAL SIMULATION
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

            fitNodeUniform(
                check,
                38.f,
                38.f
            );

            m_mainLayer->addChild(
                check,
                4
            );
        }

        if (m_status) {
            m_status->setString(
                "Rating submitted!"
            );
        }

        // No server requests.
        // No moderator privileges.
        // Local simulation only.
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

        auto callback = std::move(
            m_closeCallback
        );

        m_closeCallback = nullptr;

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
        auto ret =
            new LocalRatingLoadingPopup();

        if (ret->init(std::move(callback))) {
            ret->autorelease();

            return ret;
        }

        delete ret;

        return nullptr;
    }
};

// ==========================================
// BASE RATING POPUP
// ==========================================

class BaseVisualRatingPopup
    : public geode::Popup {

protected:

    bool m_submitting = false;
    bool m_ratingClosing = false;

    // ======================================
    // HIDE DEFAULT CLOSE BUTTON
    // ======================================

    void hideOriginalCloseButton() {
        if (m_closeBtn) {
            m_closeBtn->setVisible(false);
            m_closeBtn->setEnabled(false);
        }
    }

    // ======================================
    // SUBMIT LOCAL RATING
    // ======================================

    void submitRating() {
        if (m_submitting || m_ratingClosing)
            return;

        m_submitting = true;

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
    // CLOSE AFTER CONFIRMATION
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

class VisualRatePopup
    : public BaseVisualRatingPopup {

private:

    CCMenu* m_menu = nullptr;

    CCMenuItemSpriteExtra* m_submit = nullptr;
    CCMenuItemSpriteExtra* m_preview = nullptr;

    CCNode* m_previewContent = nullptr;

    CCSprite* m_featuredSprite = nullptr;
    CCSprite* m_difficultyFace = nullptr;

    CCLabelBMFont* m_difficultyLabel = nullptr;

    int m_stars = 0;

    // ======================================
    // NORMAL / FEATURED / EPIC
    // ======================================

    enum class RatingState {
        Normal,
        Featured,
        Epic
    };

    RatingState m_ratingState =
        RatingState::Normal;

    std::array<CCNode*, 10> m_gray{};
    std::array<CCNode*, 10> m_green{};

    static constexpr float POPUP_WIDTH = 380.f;
    static constexpr float POPUP_HEIGHT = 180.f;

    static constexpr float STAR_WIDTH = 36.f;
    static constexpr float STAR_HEIGHT = 30.f;

    static constexpr float STAR_TEXT_SCALE = 0.50f;

    static constexpr float FACE_SIZE = 36.f;

    // ======================================
    // INITIALIZE POPUP
    // ======================================

    bool init() {
        if (!Popup::init(
            POPUP_WIDTH,
            POPUP_HEIGHT,
            "GJ_square01.png"
        )) {
            return false;
        }

        setTitle(
            "Mod: Suggest Stars",
            "bigFont.fnt",
            0.85f
        );

        m_menu = CCMenu::create();

        m_menu->setPosition(
            CCPoint(0.f, 0.f)
        );

        m_mainLayer->addChild(
            m_menu,
            2
        );

        if (!createStarButtons())
            return false;

        if (!createDifficultyPreview())
            return false;

        if (!createBottomButtons())
            return false;

        updatePreview();

        hideOriginalCloseButton();

        return true;
    }

    // ======================================
    // STAR BUTTONS
    // ======================================

    bool createStarButtons() {
        for (int i = 0; i < 10; ++i) {

            auto box = createFixedContainer(
                STAR_WIDTH,
                STAR_HEIGHT
            );

            auto gray = ButtonSprite::create(
                " ",
                25,
                0,
                0.4f,
                true,
                "bigFont.fnt",
                "GJ_button_04.png",
                30.f
            );

            auto green = ButtonSprite::create(
                " ",
                25,
                0,
                0.4f,
                true,
                "bigFont.fnt",
                "GJ_button_01.png",
                30.f
            );

            if (!gray || !green)
                return false;

            // Both backgrounds use the same
            // fixed dimensions and position.

            for (auto background : {gray, green}) {

                fitNode(
                    background,
                    STAR_WIDTH,
                    STAR_HEIGHT
                );

                background->setAnchorPoint(
                    CCPoint(0.5f, 0.5f)
                );

                background->setPosition(
                    CCPoint(
                        STAR_WIDTH / 2.f,
                        STAR_HEIGHT / 2.f
                    )
                );

                box->addChild(background);
            }

            gray->setVisible(true);
            green->setVisible(false);

            m_gray[i] = gray;
            m_green[i] = green;

            // Independent number label.
            // Its color and scale never change.

            auto number = createCenteredLabel(
                std::to_string(i + 1).c_str(),
                STAR_TEXT_SCALE,
                STAR_WIDTH / 2.f,
                STAR_HEIGHT / 2.f
            );

            if (!number)
                return false;

            number->setColor(
                ccc3(255, 255, 255)
            );

            box->addChild(number, 2);

            auto button =
                CCMenuItemSpriteExtra::create(
                    box,
                    this,
                    menu_selector(
                        VisualRatePopup::onSelect
                    )
                );

            if (!button)
                return false;

            button->setTag(i + 1);

            button->setAnchorPoint(
                CCPoint(0.5f, 0.5f)
            );

            float x =
                52.f + (i % 5) * 54.f;

            float y =
                116.f - (i / 5) * 46.f;

            button->setPosition(
                CCPoint(x, y)
            );

            m_menu->addChild(button);
        }

        return true;
    }

    // ======================================
    // DIFFICULTY PREVIEW
    // ======================================

    bool createDifficultyPreview() {
        m_previewContent =
            createFixedContainer(
                66.f,
                68.f
            );

        m_preview =
            CCMenuItemSpriteExtra::create(
                m_previewContent,
                this,
                menu_selector(
                    VisualRatePopup::onFeatured
                )
            );

        if (!m_preview)
            return false;

        m_preview->setPosition(
            CCPoint(332.f, 93.f)
        );

        m_menu->addChild(m_preview);

        return true;
    }

    // ======================================
    // BOTTOM BUTTONS
    // ======================================

    bool createBottomButtons() {
        auto cancel = createActionButton(
            "Cancel",
            this,
            menu_selector(
                VisualRatePopup::onCancel
            )
        );

        m_submit = createActionButton(
            "Submit",
            this,
            menu_selector(
                VisualRatePopup::onSubmit
            )
        );

        if (!cancel || !m_submit)
            return false;

        cancel->setPosition(
            CCPoint(130.f, 25.f)
        );

        m_submit->setPosition(
            CCPoint(250.f, 25.f)
        );

        m_menu->addChild(cancel);
        m_menu->addChild(m_submit);

        setActionEnabled(
            m_submit,
            false
        );

        return true;
    }

    // ======================================
    // ORIGINAL FEATURED / EPIC SPRITES
    // ======================================

    void createFeaturedSprite() {
        m_featuredSprite = getGameSprite(
            m_ratingState == RatingState::Epic
                ? "GJ_epicCoin_001.png"
                : "GJ_featuredCoin_001.png"
        );

        if (!m_featuredSprite)
            return;

        auto size =
            m_featuredSprite->getContentSize();

        if (size.width > 0.f) {
            m_featuredSprite->setScale(
                (
                    m_ratingState == RatingState::Epic
                        ? 55.f
                        : 48.f
                ) / size.width
            );
        }

        // Original textures have different
        // vertical offsets in their rectangles.

        m_featuredSprite->setAnchorPoint(
            CCPoint(
                0.5f,
                m_ratingState == RatingState::Epic
                    ? 0.628f
                    : 0.607f
            )
        );

        m_featuredSprite->setPosition(
            CCPoint(33.f, 43.f)
        );

        m_featuredSprite->setVisible(
            m_ratingState != RatingState::Normal
            && m_stars > 0
        );

        m_previewContent->addChild(
            m_featuredSprite,
            0
        );
    }

    // ======================================
    // UPDATE DIFFICULTY
    // ======================================

    void updatePreview() {
        if (!m_previewContent)
            return;

        m_featuredSprite = nullptr;
        m_difficultyFace = nullptr;
        m_difficultyLabel = nullptr;

        m_previewContent
            ->removeAllChildrenWithCleanup(true);

        // Use original Featured and Epic
        // textures from GJ_GameSheet03.

        createFeaturedSprite();

        // ==================================
        // DIFFICULTY FACE
        // ==================================

        m_difficultyFace = getGameSprite(
            STAR_FACES[m_stars]
        );

        if (m_difficultyFace) {

            // Keep Demon at its original size.
            // Reduce regular difficulties so
            // the Featured border is visible.

            scaleDifficultyFace(
                m_difficultyFace,
                m_stars == 10
                    ? FACE_SIZE
                    : 32.f
            );

            m_difficultyFace->setAnchorPoint(
                CCPoint(0.5f, 0.5f)
            );

            m_difficultyFace->setPosition(
                CCPoint(33.f, 43.f)
            );

            m_previewContent->addChild(
                m_difficultyFace,
                1
            );
        }

        // ==================================
        // DIFFICULTY TEXT
        // ==================================

        m_difficultyLabel =
            createCenteredLabel(
                STAR_NAMES[m_stars],
                0.43f,
                33.f,
                13.f
            );

        if (m_difficultyLabel) {
            m_previewContent->addChild(
                m_difficultyLabel,
                2
            );
        }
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

        int stars = button->getTag();

        if (stars < 1 || stars > 10)
            return;

        m_stars = stars;

        // Epic is only available for Demon.
        // Switching to another difficulty
        // converts Epic back to Featured.

        if (
            m_stars != 10 &&
            m_ratingState == RatingState::Epic
        ) {
            m_ratingState =
                RatingState::Featured;
        }

        for (int i = 0; i < 10; ++i) {

            bool selected =
                i + 1 == m_stars;

            m_gray[i]->setVisible(
                !selected
            );

            m_green[i]->setVisible(
                selected
            );
        }

        updatePreview();

        setActionEnabled(
            m_submit,
            true
        );
    }

    // ======================================
    // FEATURED / EPIC CYCLE
    // ======================================

    void onFeatured(CCObject*) {
        if (m_submitting || m_stars == 0)
            return;

        switch (m_ratingState) {

            case RatingState::Normal:

                m_ratingState =
                    RatingState::Featured;

                break;

            case RatingState::Featured:

                m_ratingState =
                    m_stars == 10
                        ? RatingState::Epic
                        : RatingState::Normal;

                break;

            case RatingState::Epic:

                m_ratingState =
                    RatingState::Normal;

                break;
        }

        updatePreview();
    }

    // ======================================
    // CANCEL / SUBMIT
    // ======================================

    void onCancel(CCObject* sender) {
        onClose(sender);
    }

    void onSubmit(CCObject*) {
        if (m_stars <= 0)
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

class VisualDemonPopup
    : public BaseVisualRatingPopup {

private:

    CCMenu* m_menu = nullptr;

    CCMenuItemSpriteExtra* m_submit = nullptr;

    int m_selected = 0;

    struct DemonState {
        CCSprite* face = nullptr;

        CCLabelBMFont* firstLine = nullptr;
        CCLabelBMFont* secondLine = nullptr;
    };

    std::array<DemonState, 5> m_states{};

    static constexpr float POPUP_WIDTH = 380.f;
    static constexpr float POPUP_HEIGHT = 180.f;

    static constexpr float DEMON_FACE_SIZE = 31.f;

    static constexpr float DEMON_TEXT_SCALE = 0.36f;

    // ======================================
    // INITIALIZE POPUP
    // ======================================

    bool init() {
        if (!Popup::init(
            POPUP_WIDTH,
            POPUP_HEIGHT,
            "GJ_square01.png"
        )) {
            return false;
        }

        setTitle(
            "Mod: Rate Demon",
            "bigFont.fnt",
            0.85f
        );

        m_menu = CCMenu::create();

        m_menu->setPosition(
            CCPoint(0.f, 0.f)
        );

        m_mainLayer->addChild(
            m_menu,
            2
        );

        if (!createDemonButtons())
            return false;

        if (!createBottomButtons())
            return false;

        refresh();

        hideOriginalCloseButton();

        return true;
    }

    // ======================================
    // DEMON DIFFICULTIES
    // ======================================

    bool createDemonButtons() {
        for (int i = 0; i < 5; ++i) {

            auto box = createFixedContainer(
                60.f,
                65.f
            );

            // ==============================
            // ORIGINAL DEMON FACE
            // ==============================

            auto face = getGameSprite(
                DEMON_FACES[i]
            );

            if (!face)
                return false;

            scaleDifficultyFace(
                face,
                DEMON_FACE_SIZE
            );

            face->setAnchorPoint(
                CCPoint(0.5f, 0.5f)
            );

            face->setPosition(
                CCPoint(30.f, 46.f)
            );

            box->addChild(face, 1);

            // ==============================
            // FIRST CENTERED TEXT LINE
            // ==============================

            auto firstLine =
                createCenteredLabel(
                    DEMON_NAMES[i],
                    DEMON_TEXT_SCALE,
                    30.f,
                    21.f
                );

            // ==============================
            // SECOND CENTERED TEXT LINE
            // ==============================

            auto secondLine =
                createCenteredLabel(
                    "Demon",
                    DEMON_TEXT_SCALE,
                    30.f,
                    10.f
                );

            if (!firstLine || !secondLine)
                return false;

            box->addChild(firstLine, 2);
            box->addChild(secondLine, 2);

            m_states[i] = {
                face,
                firstLine,
                secondLine
            };

            // ==============================
            // CLICKABLE DEMON BUTTON
            // ==============================

            auto button =
                CCMenuItemSpriteExtra::create(
                    box,
                    this,
                    menu_selector(
                        VisualDemonPopup::onSelect
                    )
                );

            if (!button)
                return false;

            button->setTag(i + 1);

            button->setAnchorPoint(
                CCPoint(0.5f, 0.5f)
            );

            button->setPosition(
                CCPoint(
                    70.f + i * 60.f,
                    91.f
                )
            );

            m_menu->addChild(button);
        }

        return true;
    }

    // ======================================
    // BOTTOM BUTTONS
    // ======================================

    bool createBottomButtons() {
        auto cancel = createActionButton(
            "Cancel",
            this,
            menu_selector(
                VisualDemonPopup::onCancel
            )
        );

        m_submit = createActionButton(
            "Submit",
            this,
            menu_selector(
                VisualDemonPopup::onSubmit
            )
        );

        if (!cancel || !m_submit)
            return false;

        cancel->setPosition(
            CCPoint(130.f, 25.f)
        );

        m_submit->setPosition(
            CCPoint(250.f, 25.f)
        );

        m_menu->addChild(cancel);
        m_menu->addChild(m_submit);

        return true;
    }

    // ======================================
    // UPDATE SELECTED DEMON
    // ======================================

    void refresh() {
        for (int i = 0; i < 5; ++i) {

            bool selected =
                i + 1 == m_selected;

            ccColor3B color =
                selected
                    ? ccc3(255, 255, 255)
                    : ccc3(165, 165, 165);

            if (m_states[i].face) {
                m_states[i].face->setColor(
                    color
                );
            }

            if (m_states[i].firstLine) {
                m_states[i].firstLine->setColor(
                    color
                );
            }

            if (m_states[i].secondLine) {
                m_states[i].secondLine->setColor(
                    color
                );
            }
        }

        setActionEnabled(
            m_submit,
            m_selected > 0
        );
    }

    // ======================================
    // SELECT DEMON
    // ======================================

    void onSelect(CCObject* sender) {
        if (m_submitting)
            return;

        auto button =
            static_cast<CCMenuItemSpriteExtra*>(
                sender
            );

        int selected = button->getTag();

        if (selected < 1 || selected > 5)
            return;

        m_selected = selected;

        refresh();
    }

    // ======================================
    // CANCEL / SUBMIT
    // ======================================

    void onCancel(CCObject* sender) {
        onClose(sender);
    }

    void onSubmit(CCObject*) {
        if (m_selected <= 0)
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
// LEVEL INFO LAYER
// ==========================================

class $modify(
    VisualRateLayer,
    LevelInfoLayer
) {

    bool init(
        GJGameLevel* level,
        bool challenge
    ) {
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
    // MODERATOR STAR BUTTON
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
    // MODERATOR DEMON BUTTON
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

        // Find the original button and reuse
        // its exact position and dimensions.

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

            return;
        }

        auto parent = original->getParent();

        auto originalPosition =
            original->getPosition();

        auto originalSize =
            original->getContentSize();

        float originalScaleX =
            original->getScaleX();

        float originalScaleY =
            original->getScaleY();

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
        // ORIGINAL PARENT MENU
        // ==================================

        auto originalMenu =
            typeinfo_cast<CCMenu*>(parent);

        if (originalMenu) {

            originalMenu->addChild(
                demonButton,
                original->getZOrder() + 1
            );

        } else {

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
        }

        original->setVisible(false);

        auto oldButton =
            typeinfo_cast<CCMenuItem*>(original);

        if (oldButton) {
            oldButton->setEnabled(false);
        }
    }

    // ======================================
    // OPEN SUGGEST STARS
    // ======================================

    void onVisualRate(CCObject*) {
        auto popup = VisualRatePopup::create();

        if (popup) {
            popup->show();
        }
    }

    // ======================================
    // OPEN RATE DEMON
    // ======================================

    void onVisualDemon(CCObject*) {
        auto popup = VisualDemonPopup::create();

        if (popup) {
            popup->show();
        }
    }
};
