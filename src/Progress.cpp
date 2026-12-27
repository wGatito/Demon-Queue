#include <Geode/Geode.hpp>
#include <Geode/modify/GJGameLevel.hpp>
#include "DemonQueue.hpp"

using namespace geode::prelude;

class $modify(DemonQueueProgress, GJGameLevel) {
    void savePercentage(int percent, bool isPracticeMode, int clicks,
                        int attempts, bool isChkValid) {
        int before = m_normalPercent.value();

        GJGameLevel::savePercentage(
            percent, isPracticeMode, clicks, attempts, isChkValid
        );

        // Store only the actual normal-mode record accepted by GD.
        if (!isPracticeMode && m_normalPercent.value() > before) {
            demonqueue::recordProgress(this);
        }
    }
};
