
#include <Geode/Geode.hpp>
#include <Geode/modify/LevelInfoLayer.hpp>
#include <Geode/ui/Popup.hpp>

#include <string>
#include <array>
#include <algorithm>
#include <functional>
#include <cmath>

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
    CCMenu* m_menu = nullptr;

    CCMenuItemSpriteExtra* m_submit = nullptr;
    CCMenuItemSpriteExtra* m_preview = nullptr;

    CCNode* m_previewContent = nullptr;
    CCNode* m_ring = nullptr;

    int m_stars = 0;

    bool m_featured = false;

    std::array<CCNode*, 10> m_gray{};
    std::array<CCNode*, 10> m_green{};

    // ======================================
    // INITIALIZE STARS POPUP
    // ======================================

    bool init() {
        if (!Popup::init(
            380.f,
            180.f,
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
            CCPoint(0, 0)
        );

        m_mainLayer->addChild(m_menu, 2);

        // ==================================
        // CREATE STAR BUTTONS
        // ==================================

        for (int i = 0; i < 10; ++i) {
            auto box = createFixedContainer(
                35,
                29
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

            // Both backgrounds share identical
            // dimensions and positions.

            for (auto bg : {gray, green}) {
                fitNode(bg, 35, 29);

                bg->setPosition(
                    CCPoint(17.5f, 14.5f)
                );

                box->addChild(bg);
            }

            green->setVisible(false);

            m_gray[i] = gray;
            m_green[i] = green;

            // The number is independent from
            // the background to prevent stretching.

            auto label = CCLabelBMFont::create(
                std::to_string(i + 1).c_str(),
                "bigFont.fnt"
            );

            label->setScale(0.40f);

            label->setPosition(
                CCPoint(17.5f, 14.5f)
            );

            box->addChild(label, 2);

            auto button =
                CCMenuItemSpriteExtra::create(
                    box,
                    this,
                    menu_selector(
                        VisualRatePopup::onSelect
                    )
                );

            button->setTag(i + 1);

            button->setPosition(
                CCPoint(
                    48.f + (i % 5) * 53.f,
                    116.f - (i / 5) * 46.f
                )
            );

            m_menu->addChild(button);
        }

        // ==================================
        // CLICKABLE DIFFICULTY PREVIEW
        // ==================================

        m_previewContent =
            createFixedContainer(64, 68);

        m_preview =
            CCMenuItemSpriteExtra::create(
                m_previewContent,
                this,
                menu_selector(
                    VisualRatePopup::onFeatured
                )
            );

        m_preview->setPosition(
            CCPoint(332, 93)
        );

        m_menu->addChild(m_preview);

        updatePreview();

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

        // ==================================
        // SUBMIT BUTTON
        // ==================================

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
            CCPoint(130, 25)
        );

        m_submit->setPosition(
            CCPoint(250, 25)
        );

        m_menu->addChild(cancel);
        m_menu->addChild(m_submit);

        setActionEnabled(
            m_submit,
            false
        );

        hideOriginalCloseButton();

        return true;
    }

    // ======================================
    // UPDATE DIFFICULTY PREVIEW
    // ======================================

    void updatePreview() {
        m_previewContent
            ->removeAllChildrenWithCleanup(true);

        const char* faces[] = {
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

        const char* names[] = {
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

        // ==================================
        // FEATURED RING
        // ==================================

        auto ring = CCDrawNode::create();

        std::array<CCPoint, 64> vertices{};

        for (int i = 0; i < 64; ++i) {
            float angle =
                6.2831853f * i / 64.f;

            vertices[i] = CCPoint(
                21.f * std::cos(angle),
                21.f * std::sin(angle)
            );
        }

        ring->drawPolygon(
            vertices.data(),
            64,
            ccc4f(0, 0, 0, 0),
            1.5f,
            ccc4f(1, 0.85f, 0, 1)
        );

        ring->setPosition(
            CCPoint(32, 43)
        );

        ring->setVisible(
            m_featured && m_stars > 0
        );

        m_previewContent->addChild(ring);

        m_ring = ring;

        // ==================================
        // DIFFICULTY FACE
        // ==================================

        if (auto face = getGameSprite(
            faces[m_stars]
        )) {
            auto size = face->getContentSize();

            if (size.height > 0) {
                face->setScale(
                    40.f / size.height
                );
            }

            face->setPosition(
                CCPoint(32, 43)
            );

            m_previewContent->addChild(
                face,
                1
            );
        }

        // ==================================
        // DIFFICULTY NAME
        // ==================================

        auto label = CCLabelBMFont::create(
            names[m_stars],
            "bigFont.fnt"
        );

        label->setScale(0.42f);

        label->setPosition(
            CCPoint(32, 12)
        );

        m_previewContent->addChild(
            label,
            2
        );
    }

    // ======================================
    // SELECT STAR RATING
    // ======================================

    void onSelect(CCObject* sender) {
        if (m_submitting)
            return;

        m_stars =
            static_cast<CCMenuItemSpriteExtra*>(
                sender
            )->getTag();

        for (int i = 0; i < 10; ++i) {
            m_gray[i]->setVisible(
                i + 1 != m_stars
            );

            m_green[i]->setVisible(
                i + 1 == m_stars
            );
        }

        updatePreview();

        setActionEnabled(
            m_submit,
            true
        );
    }

    // ======================================
    // TOGGLE FEATURED RING
    // ======================================

    void onFeatured(CCObject*) {
        if (m_submitting || !m_stars)
            return;

        m_featured = !m_featured;

        if (m_ring) {
            m_ring->setVisible(m_featured);
        }
    }

    // ======================================
    // CANCEL / SUBMIT
    // ======================================

    void onCancel(CCObject* sender) {
        onClose(sender);
    }

    void onSubmit(CCObject*) {
        if (m_stars) {
            submitRating();
        }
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
    CCMenuItemSpriteExtra* m_submit = nullptr;

    int m_selected = 0;

    struct State {
        CCSprite* face = nullptr;
        CCLabelBMFont* label = nullptr;
    };

    std::array<State, 5> m_states{};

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

        setTitle(
            "Mod: Rate Demon",
            "bigFont.fnt",
            0.85f
        );

        auto menu = CCMenu::create();

        menu->setPosition(
            CCPoint(0, 0)
        );

        m_mainLayer->addChild(menu, 2);

        // ==================================
        // DEMON TEXTURES WITHOUT TEXT
        // ==================================

        const char* faces[] = {
            "diffIcon_07_btn_001.png",
            "diffIcon_08_btn_001.png",
            "diffIcon_06_btn_001.png",
            "diffIcon_09_btn_001.png",
            "diffIcon_10_btn_001.png"
        };

        const char* names[] = {
            "Easy\nDemon",
            "Medium\nDemon",
            "Hard\nDemon",
            "Insane\nDemon",
            "Extreme\nDemon"
        };

        // ==================================
        // CREATE DEMON BUTTONS
        // ==================================

        for (int i = 0; i < 5; ++i) {
            auto box = createFixedContainer(
                62,
                70
            );

            auto face = getGameSprite(
                faces[i]
            );

            if (!face)
                return false;

            fitNodeUniform(
                face,
                44,
                40
            );

            face->setPosition(
                CCPoint(31, 48)
            );

            box->addChild(face);

            // Only one difficulty label.
            // No duplicate Demon text.

            auto label = CCLabelBMFont::create(
                names[i],
                "bigFont.fnt"
            );

            label->setScale(0.40f);

            label->setPosition(
                CCPoint(31, 15)
            );

            box->addChild(label);

            m_states[i] = {
                face,
                label
            };

            auto button =
                CCMenuItemSpriteExtra::create(
                    box,
                    this,
                    menu_selector(
                        VisualDemonPopup::onSelect
                    )
                );

            button->setTag(i + 1);

            button->setPosition(
                CCPoint(
                    54.f + i * 68.f,
                    96
                )
            );

            menu->addChild(button);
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

        if (!cancel || !m_submit)
            return false;

        cancel->setPosition(
            CCPoint(130, 25)
        );

        m_submit->setPosition(
            CCPoint(250, 25)
        );

        menu->addChild(cancel);
        menu->addChild(m_submit);

        // All demons start dimmed.

        refresh();

        hideOriginalCloseButton();

        return true;
    }

    // ======================================
    // UPDATE DEMON SELECTION
    // ======================================

    void refresh() {
        for (int i = 0; i < 5; ++i) {
            auto color =
                i + 1 == m_selected
                    ? ccc3(255, 255, 255)
                    : ccc3(145, 145, 145);

            m_states[i].face->setColor(color);
            m_states[i].label->setColor(color);
        }

        setActionEnabled(
            m_submit,
            m_selected > 0
        );
    }

    // ======================================
    // SELECT DEMON DIFFICULTY
    // ======================================

    void onSelect(CCObject* sender) {
        if (m_submitting)
            return;

        m_selected =
            static_cast<CCMenuItemSpriteExtra*>(
                sender
            )->getTag();

        refresh();
    }

    // ======================================
    // CANCEL / SUBMIT
    // ======================================

    void onCancel(CCObject* sender) {
        onClose(sender);
    }

    void onSubmit(CCObject*) {
        if (m_selected) {
            submitRating();
        }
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

        // Find the original demon rating button
        // and preserve its exact position.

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
        // USE ORIGINAL PARENT MENU
        // ==================================

        auto originalMenu =
            typeinfo_cast<CCMenu*>(parent);

        if (originalMenu) {
            originalMenu->addChild(
                demonButton,
                original->getZOrder() + 1
            );

            original->setVisible(false);

            auto oldButton =
                typeinfo_cast<CCMenuItem*>(
                    original
                );

            if (oldButton) {
                oldButton->setEnabled(false);
            }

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

            original->setVisible(false);

            auto oldButton =
                typeinfo_cast<CCMenuItem*>(
                    original
                );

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
