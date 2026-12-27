#include <Geode/Geode.hpp>
#include <Geode/modify/LevelInfoLayer.hpp>
#include "DemonQueue.hpp"
#include "QueueButton.hpp"

using namespace geode::prelude;

class $modify(DemonQueueLevelInfo, LevelInfoLayer) {
    bool init(GJGameLevel* level, bool challenge) {
        if (!LevelInfoLayer::init(level, challenge))
            return false;

        if (!level || level->m_demon.value() == 0)
            return true;

        auto sprite = demonqueue::createQueueButtonSprite();

        auto button = CCMenuItemSpriteExtra::create(
            sprite,
            this,
            menu_selector(DemonQueueLevelInfo::onQueue)
        );

        button->setID("add-demon-button"_spr);
        auto size = sprite->getContentSize();
        button->setScale(44.f / std::max(size.width, size.height));

        auto menu = CCMenu::create();
        menu->setID("add-demon-menu"_spr);
        menu->setPosition({30.f, 110.f});
        menu->addChild(button);

        this->addChild(menu, 10);

        return true;
    }

    void onQueue(CCObject*) {
        if (!m_level)
            return;

        int id = m_level->m_levelID.value();

        if (demonqueue::contains(id)) {
            demonqueue::remove(id);

            FLAlertLayer::create(
                "Demon Queue",
                "Demon removed from your queue.",
                "OK"
            )->show();
        }
        else if (demonqueue::add(m_level)) {
            FLAlertLayer::create(
                "Demon Queue",
                "Demon added to your queue!",
                "OK"
            )->show();
        }
    }
};
