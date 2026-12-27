#pragma once

#include <Geode/Geode.hpp>
#include <algorithm>
#include <vector>

namespace demonqueue {

using namespace geode::prelude;

struct Demon {
    int id;
    std::string name;
    std::string creator;
    int difficulty;
    int progress;
};

inline std::vector<Demon> load() {
    std::vector<Demon> demons;

    auto saved = Mod::get()->getSavedValue<matjson::Value>(
        "demon-queue",
        matjson::Value::array()
    );

    auto array = saved.asArray();

    if (array.isErr())
        return demons;

    for (auto const& item : array.unwrap()) {
        demons.push_back({
            static_cast<int>(item["id"].asInt().unwrapOrDefault()),
            item["name"].asString().unwrapOrDefault(),
            item["creator"].asString().unwrapOrDefault(),
            static_cast<int>(item["difficulty"].asInt().unwrapOrDefault()),
            static_cast<int>(item["progress"].asInt().unwrapOrDefault())
        });
    }

    return demons;
}

inline void save(std::vector<Demon> const& demons) {
    auto saved = matjson::Value::array();

    for (auto const& demon : demons) {
        saved.push(matjson::makeObject({
            {"id", demon.id},
            {"name", demon.name},
            {"creator", demon.creator},
            {"difficulty", demon.difficulty},
            {"progress", demon.progress}
        }));
    }

    Mod::get()->setSavedValue("demon-queue", saved);
}

inline bool autoProgress() {
    return Mod::get()->getSettingValue<bool>("auto-progress");
}

inline void recordProgress(GJGameLevel* level) {
    if (!level || !autoProgress()) return;

    int id = level->m_levelID.value();
    if (id <= 0) return;
    int progress = std::clamp(
        static_cast<int>(level->m_normalPercent.value()), 0, 100
    );

    auto demons = load();
    for (auto& demon : demons) {
        if (demon.id == id && progress > demon.progress) {
            demon.progress = progress;
            save(demons);
            break;
        }
    }
}

inline void syncProgress() {
    if (!autoProgress()) return;
    auto demons = load();
    auto manager = GameLevelManager::sharedState();

    if (!manager)
        return;

    bool changed = false;

    for (auto& demon : demons) {
        auto level = manager->getSavedLevel(demon.id);

        if (!level)
            continue;

        int progress = std::clamp(
            static_cast<int>(level->m_normalPercent.value()),
            0, 100
        );

        if (progress > demon.progress) {
            demon.progress = progress;
            changed = true;
        }
    }

    if (changed)
        save(demons);
}

inline bool contains(int id) {
    auto demons = load();

    return std::any_of(
        demons.begin(), demons.end(),
        [id](auto const& demon) {
            return demon.id == id;
        }
    );
}

inline bool add(GJGameLevel* level) {
    int id = level->m_levelID.value();

    if (id <= 0 || contains(id))
        return false;

    auto demons = load();

    demons.push_back({
        id,
        level->m_levelName,
        level->m_creatorName,
        level->m_demonDifficulty,
        level->m_normalPercent.value()
    });

    save(demons);
    return true;
}

inline void remove(int id) {
    auto demons = load();

    std::erase_if(demons, [id](auto const& demon) {
        return demon.id == id;
    });

    save(demons);
}

}
