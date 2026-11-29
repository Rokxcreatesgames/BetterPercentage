#include <Geode/Geode.hpp>
#include <Geode/modify/PlayLayer.hpp>

#include <algorithm>

using namespace geode::prelude;

class $modify(BetterPercentagePlayLayer, PlayLayer) {
    void updateProgressbar() {
        PlayLayer::updateProgressbar();

        if (!m_percentageLabel) {
            return;
        }

        auto mod = Mod::get();

        int decimals = static_cast<int>(
            mod->getSettingValue<int64_t>("decimal-places")
        );

        decimals = std::clamp(decimals, 3, 20);

        float percentage = std::clamp(
            this->getCurrentPercent(),
            0.0f,
            100.0f
        );

        auto color = mod->getSettingValue<ccColor3B>("text-color");

        int opacity = static_cast<int>(
            mod->getSettingValue<int64_t>("opacity")
        );

        opacity = std::clamp(opacity, 0, 255);

        auto formatted = fmt::format(
            "{:.{}f}%",
            percentage,
            decimals
        );

        m_percentageLabel->setString(formatted.c_str());
        m_percentageLabel->setColor(color);
        m_percentageLabel->setOpacity(
            static_cast<GLubyte>(opacity)
        );
    }
};

$on_mod(Loaded) {
    log::info("Better Percentage loaded!");
}
