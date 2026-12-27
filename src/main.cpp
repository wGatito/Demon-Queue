#include <Geode/Geode.hpp>
#include <Geode/modify/LevelSearchLayer.hpp>
#include <Geode/ui/Popup.hpp>
#include <Geode/ui/ScrollLayer.hpp>
#include <Geode/ui/GeodeUI.hpp>
#include <cstdint>
#include "DemonQueue.hpp"
#include "QueueButton.hpp"

using namespace geode::prelude;

class DemonQueuePopup : public geode::Popup {
protected:
    static constexpr float LIST_WIDTH = 336.f;
    static constexpr float LIST_HEIGHT = 188.f;
    static constexpr float ROW_HEIGHT = 62.f;

    void addLabel(
        CCNode* parent,
        std::string const& text,
        const char* font,
        float x,
        float y,
        float scale,
        float maxWidth,
        bool centered = false
    ) {
        auto label = CCLabelBMFont::create(
            text.c_str(), font
        );

        label->setScale(scale);

        if (label->getContentSize().width * scale > maxWidth) {
            label->setScale(
                maxWidth / label->getContentSize().width
            );
        }

        label->setAnchorPoint({
            centered ? .5f : 0.f, .5f
        });

        label->setPosition({x, y});
        parent->addChild(label);
    }

    void addProgress(
        CCNode* parent,
        float x,
        float y,
        int progress
    ) {
        progress = std::clamp(progress, 0, 100);

        y += 3.f;

        constexpr float width = 220.f;
        constexpr float height = 13.f;

        auto bar = GameToolbox::createProgressBar(
            width,
            progress,
            {0, 255, 0}
        );

        if (!bar)
            return;

        auto size = bar->getContentSize();

        bar->setAnchorPoint({0.f, .5f});
        bar->setPosition({x, y});

        if (size.width > 0 && size.height > 0) {
            bar->setScaleX(width / size.width);
            bar->setScaleY(height / size.height);
        }

        parent->addChild(bar);

        addLabel(
            parent,
            fmt::format("{}%", progress),
            "bigFont.fnt",
            x + width / 2.f,
            y,
            .34f,
            80.f,
            true
        );
    }

    const char* getDifficultySprite(int difficulty) {
        switch (difficulty) {
            case 3: return "diffIcon_07_btn_001.png";
            case 4: return "diffIcon_08_btn_001.png";
            case 5: return "diffIcon_09_btn_001.png";
            case 6: return "diffIcon_10_btn_001.png";
            default: return "diffIcon_06_btn_001.png";
        }
    }

    void onOpenLevel(CCObject* sender) {
        auto node = static_cast<CCNode*>(sender);
        int id = node->getTag();

        auto level = GameLevelManager::sharedState()
            ->getSavedLevel(id);

        if (!level) {
            FLAlertLayer::create(
                "Demon Queue",
                "Level unavailable locally. Search for its ID first.",
                "OK"
            )->show();

            return;
        }

        auto scene = LevelInfoLayer::scene(level, false);

        if (scene) {
            CCDirector::sharedDirector()->pushScene(scene);
        }
    }

    CCNode* createRow(
        demonqueue::Demon const& demon,
        int index
    ) {
        auto row = CCNode::create();
        row->setContentSize({
            LIST_WIDTH, ROW_HEIGHT
        });

        auto background =
            cocos2d::extension::CCScale9Sprite::create(
                "GJ_square01.png"
            );

        background->setContentSize({
            LIST_WIDTH - 4.f,
            ROW_HEIGHT - 4.f
        });

        background->setPosition({
            LIST_WIDTH / 2.f,
            ROW_HEIGHT / 2.f
        });

        bool selected = demon.id == m_selectedId;
        background->setColor(selected
            ? ccColor3B{170, 230, 155}
            : ccColor3B{200, 185, 170});
        row->addChild(background);

        auto rank = CCLabelBMFont::create(
            fmt::format("#{}", index + 1).c_str(), "goldFont.fnt"
        );
        float rankWidth = rank->getContentSize().width;
        rank->setScale(rankWidth > 0.f ? std::min(.64f, 28.f / rankWidth) : .64f);
        if (selected) rank->setColor({155, 255, 75});

        auto rankButton = CCMenuItemSpriteExtra::create(
            rank, this, menu_selector(DemonQueuePopup::onSelectDemon)
        );
        rankButton->setTag(demon.id);
        auto rankMenu = CCMenu::create();
        rankMenu->setPosition({
            10.f + rankWidth * rank->getScale() / 2.f, 31.f
        });
        rankButton->setPosition({0.f, 0.f});
        rankMenu->addChild(rankButton);
        row->addChild(rankMenu, 2);

        auto icon = CCSprite::createWithSpriteFrameName(
            getDifficultySprite(demon.difficulty)
        );

        if (icon) {
            auto iconSize = icon->getContentSize();
            float targetSize = 32.f;

            switch (demon.difficulty) {
                case 3: targetSize = 32.f; break;
                case 4: targetSize = 32.f; break;
                case 5: targetSize = 33.f; break;
                case 6: targetSize = 34.f; break;
                default: targetSize = 30.f; break;
            }

            icon->setScale(
                targetSize / std::max(
                    iconSize.width,
                    iconSize.height
                )
            );
            icon->setPosition({57.f, 31.f});
            row->addChild(icon);
        }

        auto name = CCLabelBMFont::create(
            demon.name.c_str(),
            "bigFont.fnt"
        );

        name->setScale(.48f);

        if (name->getContentSize().width * .48f > 230.f) {
            name->setScale(
                230.f / name->getContentSize().width
            );
        }

        auto nameButton = CCMenuItemSpriteExtra::create(
            name,
            this,
            menu_selector(DemonQueuePopup::onOpenLevel)
        );

        nameButton->setTag(demon.id);

        auto nameMenu = CCMenu::create();
        nameMenu->setContentSize({230.f, 20.f});
        nameMenu->setPosition({85.f, 46.f});

        nameButton->setPosition({
            name->getContentSize().width *
                name->getScale() / 2.f,
            0.f
        });

        nameMenu->addChild(nameButton);
        row->addChild(nameMenu, 2);

        addLabel(
            row, demon.creator,
            "goldFont.fnt",
            85.f, 32.f, .42f, 230.f
        );

        addProgress(
            row, 85.f, 14.f, demon.progress
        );

        return row;
    }

    int m_filter = -1;
    CCNode* m_listContent = nullptr;
    CCMenu* m_filterMenu = nullptr;
    ScrollLayer* m_scroll = nullptr;
    int m_sort = 0; // 0 manual, 1 descending, 2 ascending
    int m_selectedId = 0;
    bool m_entered = false;
    CCMenu* m_controlMenu = nullptr;

    bool matchesFilter(demonqueue::Demon const& demon) {
        if (m_filter == -2) return demon.progress >= 100;
        if (Mod::get()->getSettingValue<bool>("hide-completed") &&
            demon.progress >= 100) return false;
        return m_filter == -1 || demon.difficulty == m_filter;
    }

    void saveView() {
        if (!Mod::get()->getSettingValue<bool>("remember-view")) return;
        Mod::get()->setSavedValue("queue-filter", static_cast<int64_t>(m_filter));
        Mod::get()->setSavedValue("queue-sort", static_cast<int64_t>(m_sort));
    }

    void onSelectDemon(CCObject* sender) {
        int id = static_cast<CCNode*>(sender)->getTag();
        m_selectedId = (m_selectedId == id) ? 0 : id;
        refreshList(true);
    }

    void moveSelected(int direction) {
        if (m_sort != 0) {
            FLAlertLayer::create("Demon Queue",
                "Switch to Manual sorting before moving demons.", "OK")->show();
            return;
        }

        if (m_selectedId == 0) {
            FLAlertLayer::create("Demon Queue",
                "Click a demon's position number to select it first.", "OK")->show();
            return;
        }

        auto demons = demonqueue::load();
        std::vector<size_t> visible;

        for (size_t i = 0; i < demons.size(); ++i) {
            if (matchesFilter(demons[i])) visible.push_back(i);
        }

        for (size_t i = 0; i < visible.size(); ++i) {
            if (demons[visible[i]].id != m_selectedId) continue;
            if (direction < 0 && i == 0) return;
            if (direction > 0 && i + 1 == visible.size()) return;
            size_t next = direction < 0 ? i - 1 : i + 1;
            std::swap(demons[visible[i]], demons[visible[next]]);
            demonqueue::save(demons);
            refreshList(true);
            return;
        }
        m_selectedId = 0;
        refreshList(true);
    }

    void onMoveUp(CCObject*) { moveSelected(-1); }
    void onMoveDown(CCObject*) { moveSelected(1); }

    void onSort(CCObject*) {
        m_sort = (m_sort + 1) % 3;
        m_selectedId = 0;
        saveView();
        refreshList();
    }

    void onSettings(CCObject*) {
        // Use the GD theme for the native Geode settings dialog.
        geode::openSettingsPopup(Mod::get(), true);
    }

    void addControl(const char* frame, float y, SEL_MenuHandler callback) {
        auto bg = CCSprite::create("GJ_button_04.png");
        auto icon = CCSprite::createWithSpriteFrameName(frame);
        if (!bg || !icon) {
            log::warn("Demon Queue: missing control sprite {}", frame);
            return;
        }
        auto size = bg->getContentSize();
        auto is = icon->getContentSize();
        if (size.width <= 0 || size.height <= 0 ||
            is.width <= 0 || is.height <= 0) return;

        // Scale the original icon to fit within the original button texture.
        auto target = std::min(size.width, size.height) * .74f;
        icon->setScale(target / std::max(is.width, is.height));
        icon->setPosition({size.width / 2.f, size.height / 2.f});
        bg->addChild(icon);
        bg->setScale(26.f / size.width);

        auto item = CCMenuItemSpriteExtra::create(bg, this, callback);
        item->setPosition({0.f, y});
        m_controlMenu->addChild(item);
    }

    void createControls() {
        m_controlMenu = CCMenu::create();
        m_controlMenu->setPosition({-22.f, 140.f});
        m_controlMenu->setID("management-menu"_spr);
        m_mainLayer->addChild(m_controlMenu, 5);

        addControl("edit_upBtn_001.png", 51.f,
            menu_selector(DemonQueuePopup::onMoveUp));
        addControl("edit_downBtn_001.png", 17.f,
            menu_selector(DemonQueuePopup::onMoveDown));
        addControl("GJ_sortIcon_001.png", -17.f,
            menu_selector(DemonQueuePopup::onSort));
        addControl("GJ_optionsBtn_001.png", -51.f,
            menu_selector(DemonQueuePopup::onSettings));
    }

    void onEnter() override {
        Popup::onEnter();
        if (m_entered) refreshList(true);
        m_entered = true;
    }

    void onFilter(CCObject* sender) {
        auto button = static_cast<CCNode*>(sender);
        m_filter = button->getTag();
        m_selectedId = 0;
        saveView();

        refreshList();
        refreshFilters();
    }

    void refreshFilters() {
        if (m_filterMenu) {
            m_filterMenu->retain();
            m_filterMenu->removeFromParent();
            m_filterMenu->autorelease();
        }

        m_filterMenu = CCMenu::create();
        m_filterMenu->setPosition({402.f, 140.f});
        m_mainLayer->addChild(m_filterMenu, 5);

        const int filters[] = {-1, 3, 4, 0, 5, 6, -2};

        for (int i = 0; i < 7; i++) {
            int difficulty = filters[i];

            auto bg = CCSprite::create(
                difficulty == m_filter
                    ? "GJ_button_03.png"
                    : "GJ_button_04.png"
            );

            if (!bg) continue;

            auto size = bg->getContentSize();

            if (difficulty == -1) {
                addLabel(
                    bg, "ALL", "bigFont.fnt",
                    size.width / 2.f,
                    size.height / 2.f,
                    .55f, size.width - 8.f, true
                );
            } else {
                auto icon = CCSprite::createWithSpriteFrameName(
                    difficulty == -2
                        ? "GJ_completesIcon_001.png"
                        : getDifficultySprite(difficulty)
                );

                if (icon) {
                    auto is = icon->getContentSize();

                    icon->setScale(
                        28.f / std::max(is.width, is.height)
                    );

                    icon->setPosition({
                        size.width / 2.f,
                        size.height / 2.f
                    });

                    bg->addChild(icon);
                }
            }

            bg->setScale(26.f / size.width);

            auto button = CCMenuItemSpriteExtra::create(
                bg, this,
                menu_selector(DemonQueuePopup::onFilter)
            );

            button->setTag(difficulty);
            button->setPosition({
                0.f, (3.f - i) * 34.f
            });

            m_filterMenu->addChild(button);
        }
    }

    void refreshList(bool preserveScroll = false) {
        float offset = preserveScroll && m_scroll
            ? m_scroll->getScrollFromTop() : 0.f;
        m_scroll = nullptr;
        if (m_listContent) {
            m_listContent->retain();
            m_listContent->removeFromParent();
            m_listContent->autorelease();
        }

        m_listContent = CCNode::create();
        m_mainLayer->addChild(m_listContent, 2);

        demonqueue::syncProgress();
        auto allDemons = demonqueue::load();
        auto demons = allDemons;

        std::erase_if(demons, [this](auto const& demon) {
            return !matchesFilter(demon);
        });

        if (m_sort != 0) {
            std::stable_sort(demons.begin(), demons.end(),
                [this](auto const& a, auto const& b) {
                    return m_sort == 1
                        ? a.progress > b.progress
                        : a.progress < b.progress;
                });
        }

        auto selected = std::find_if(demons.begin(), demons.end(),
            [this](auto const& demon) { return demon.id == m_selectedId; });
        if (selected == demons.end()) m_selectedId = 0;

        static constexpr const char* sortNames[] = {
            "Manual", "Highest progress", "Lowest progress"
        };
        addLabel(
            m_listContent,
            m_selectedId != 0
                ? fmt::format("{} - {}", sortNames[m_sort], selected->name)
                : fmt::format("{} - Select a number", sortNames[m_sort]),
            "goldFont.fnt", 190.f, 15.f, .28f, 330.f, true
        );

        addLabel(
            m_listContent,
            m_filter == -2
                ? fmt::format("{} Demons completed", demons.size())
                : fmt::format("{} Demons in queue", demons.size()),
            "goldFont.fnt",
            190.f, 241.f, .45f, 320.f, true
        );

        auto panel =
            cocos2d::extension::CCScale9Sprite::create(
                "GJ_square01.png"
            );

        panel->setContentSize({350.f, 200.f});
        panel->setPosition({190.f, 129.f});
        panel->setColor({155, 145, 135});

        m_listContent->addChild(panel);

        if (demons.empty()) {
            addLabel(
                m_listContent,
                m_filter == -2 ? "No completed demons"
                    : m_filter == -1 ? "Your queue is empty"
                    : "No demons found",
                "bigFont.fnt",
                190.f, 140.f, .5f, 320.f, true
            );

            addLabel(
                m_listContent,
                m_filter == -2 ? "Complete a demon in your queue!"
                    : m_filter == -1 ? "Add demons to start your journey!"
                    : "Try another difficulty!",
                "goldFont.fnt",
                190.f, 120.f, .35f, 320.f, true
            );

            return;
        }

        auto scroll = ScrollLayer::create(
            CCSize{LIST_WIDTH, LIST_HEIGHT}
        );

        m_scroll = scroll;
        scroll->ignoreAnchorPointForPosition(false);
        scroll->setAnchorPoint({0.f, 0.f});
        scroll->setPosition({22.f, 35.f});
        m_listContent->addChild(scroll, 2);

        float contentHeight = std::max(
            LIST_HEIGHT,
            ROW_HEIGHT * static_cast<float>(demons.size())
        );

        scroll->m_contentLayer->setContentSize({
            LIST_WIDTH, contentHeight
        });

        for (int i = 0; i < demons.size(); i++) {
            auto row = createRow(demons[i], i);

            row->setPosition({
                0.f,
                contentHeight - (i + 1) * ROW_HEIGHT
            });

            scroll->m_contentLayer->addChild(row);
        }

        scroll->scrollToFromTop(std::clamp(offset, 0.f, contentHeight - LIST_HEIGHT));

        return;
    }


    bool init() {
        if (!Popup::init(
            380.f, 280.f, "GJ_square01.png"
        )) return false;

        setTitle(
            "Demon Queue", "bigFont.fnt", .7f
        );

        if (Mod::get()->getSettingValue<bool>("remember-view")) {
            m_sort = std::clamp(static_cast<int>(
                Mod::get()->getSavedValue<int64_t>("queue-sort", 0)), 0, 2);
            int filter = static_cast<int>(
                Mod::get()->getSavedValue<int64_t>("queue-filter", -1));
            if (filter == -2 || filter == -1 || filter == 0 ||
                filter == 3 || filter == 4 || filter == 5 || filter == 6) {
                m_filter = filter;
            }
        }

        refreshList();
        refreshFilters();
        createControls();

        return true;
    }

public:
    static DemonQueuePopup* create() {
        auto ret = new DemonQueuePopup();

        if (ret->init()) {
            ret->autorelease();
            return ret;
        }

        delete ret;
        return nullptr;
    }
};

class $modify(DemonQueueSearchLayer, LevelSearchLayer) {
    bool init(int type) {
        if (!LevelSearchLayer::init(type))
            return false;

        auto sprite = demonqueue::createQueueButtonSprite();

        auto button = CCMenuItemSpriteExtra::create(
            sprite,
            this,
            menu_selector(DemonQueueSearchLayer::onQueue)
        );

        button->setID("demon-queue-button"_spr);

        
        auto win = CCDirector::sharedDirector()->getWinSize();

        CCMenu* rightMenu = nullptr;
        int bestCount = 1;
        float referenceWidth = 0.f;

        for (auto* node : CCArrayExt<CCNode*>(this->getChildren())) {
            auto candidate = typeinfo_cast<CCMenu*>(node);

            if (!candidate || !candidate->getLayout())
                continue;

            if (!candidate->isVisible() || !candidate->getChildren())
                continue;

            int count = 0;
            float itemWidth = 0.f;

            for (auto* item : CCArrayExt<CCNode*>(candidate->getChildren())) {
                if (!item->isVisible())
                    continue;

                auto world = candidate->convertToWorldSpace(
                    item->getPosition()
                );

                if (world.x >= win.width - 55.f &&
                    world.x <= win.width) {
                    count++;

                    if (auto native = typeinfo_cast<CCMenuItemSpriteExtra*>(item)) {
                        if (auto image = native->getNormalImage()) {
                            itemWidth = std::max(
                                itemWidth,
                                image->getContentSize().width *
                                image->getScaleX() *
                                native->getScaleX()
                            );
                        }
                    }
                }
            }

            if (count > bestCount) {
                rightMenu = candidate;
                bestCount = count;
                referenceWidth = itemWidth;
            }
        }

        if (rightMenu) {
            auto image = button->getNormalImage();

            float width = image
                ? image->getContentSize().width * image->getScaleX()
                : button->getContentSize().width;

            float scale = 1.f;

            if (width > 0.f && referenceWidth > 0.f)
                scale = referenceWidth / width;

            button->setScale(scale);
            button->m_baseScale = scale;

            button->setLayoutOptions(
                AxisLayoutOptions::create()
                    ->setScaleLimits(scale, scale)
            );

            rightMenu->addChild(button);
            rightMenu->updateLayout();

            button->setScale(scale);
            button->m_baseScale = scale;

            log::info(
                "[DQ Size] Native: {}, Original: {}, Scale: {}",
                referenceWidth, width, scale
            );

            return true;
        }

        auto menu = CCMenu::create();
        menu->setID("demon-queue-menu"_spr);
        menu->setPosition({30.f, 80.f});
        menu->addChild(button);

        this->addChild(menu, 10);

        return true;
    }

    void onQueue(CCObject*) {
        if (auto popup = DemonQueuePopup::create())
            popup->show();
    }
};
