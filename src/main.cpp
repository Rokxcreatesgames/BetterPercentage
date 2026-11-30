#include <Geode/Geode.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/ui/GeodeUI.hpp>
#include <Geode/loader/SettingV3.hpp>
#include <algorithm>
#include <cmath>
#include <vector>
#include <string>

using namespace geode::prelude;

static ccColor3B interpolateColor(ccColor3B a, ccColor3B b, float t) {
    t = std::clamp(t, 0.0f, 1.0f);

    return {
        static_cast<GLubyte>(a.r + (static_cast<float>(b.r) - a.r) * t),
        static_cast<GLubyte>(a.g + (static_cast<float>(b.g) - a.g) * t),
        static_cast<GLubyte>(a.b + (static_cast<float>(b.b) - a.b) * t)
    };
}

static ccColor3B sampleGradient(
    std::vector<ccColor3B> const& colors,
    float position
) {
    if (colors.empty()) return {255, 255, 255};
    if (colors.size() == 1) return colors.front();

    position = std::clamp(position, 0.0f, 1.0f);

    float scaled = position * static_cast<float>(colors.size() - 1);
    size_t index = static_cast<size_t>(scaled);

    if (index >= colors.size() - 1) return colors.back();

    float local = scaled - static_cast<float>(index);
    return interpolateColor(colors[index], colors[index + 1], local);
}

static std::vector<ccColor3B> getNormalGradient(Mod* mod) {
    return {
        mod->getSettingValue<ccColor3B>("gradient-start"),
        mod->getSettingValue<ccColor3B>("gradient-middle-1"),
        mod->getSettingValue<ccColor3B>("gradient-middle-2"),
        mod->getSettingValue<ccColor3B>("gradient-middle-3"),
        mod->getSettingValue<ccColor3B>("gradient-end")
    };
}

static std::vector<ccColor3B> getBestGradient(Mod* mod) {
    return {
        mod->getSettingValue<ccColor3B>("best-gradient-color-1"),
        mod->getSettingValue<ccColor3B>("best-gradient-color-2"),
        mod->getSettingValue<ccColor3B>("best-gradient-color-3"),
        mod->getSettingValue<ccColor3B>("best-gradient-color-4"),
        mod->getSettingValue<ccColor3B>("best-gradient-color-5")
    };
}

class $modify(BetterPercentagePlayLayer, PlayLayer) {
    void updateProgressbar() {
        PlayLayer::updateProgressbar();

        if (!m_percentageLabel) return;

        auto mod = Mod::get();

        int decimals = std::clamp(
            static_cast<int>(mod->getSettingValue<int64_t>("decimal-places")),
            0, 20
        );

        float percentage = std::clamp(getCurrentPercent(), 0.0f, 100.0f);

        int opacity = std::clamp(
            static_cast<int>(mod->getSettingValue<int64_t>("opacity")),
            0, 255
        );

        auto formatted = fmt::format("{:.{}f}%", percentage, decimals);
        m_percentageLabel->setString(formatted.c_str());
        m_percentageLabel->setOpacity(static_cast<GLubyte>(opacity));

        static int trackedLevelID = -1;
        static float previousBest = 0.0f;
        static float sessionBest = 0.0f;
        static float lastPercentage = 0.0f;

        int levelID = m_level ? m_level->m_levelID : 0;

        if (levelID != trackedLevelID) {
            trackedLevelID = levelID;
            previousBest = mod->getSavedValue<float>(
                fmt::format("best-percentage-{}", levelID),
                0.0f
            );
            sessionBest = 0.0f;
            lastPercentage = 0.0f;
        }

        if (percentage < 1.0f && lastPercentage > 1.0f) {
            sessionBest = 0.0f;
        }

        lastPercentage = percentage;
        sessionBest = std::max(sessionBest, percentage);

        if (sessionBest > previousBest) {
            mod->setSavedValue<float>(
                fmt::format("best-percentage-{}", levelID),
                sessionBest
            );
        }

        bool isNewBest = sessionBest > previousBest + 0.0001f;
        bool bestColorEnabled =
            mod->getSettingValue<bool>("best-percentage-enabled");

        m_percentageLabel->setCascadeColorEnabled(false);

        auto children = m_percentageLabel->getChildren();
        if (!children) return;

        unsigned int count = children->count();

        // NEW BEST: use its own five-color gradient.
        if (bestColorEnabled && isNewBest) {
            auto colors = getBestGradient(mod);

            for (unsigned int i = 0; i < count; i++) {
                auto glyph = typeinfo_cast<CCSprite*>(
                    children->objectAtIndex(i)
                );
                if (!glyph) continue;

                float position = count <= 1
                    ? 0.0f
                    : static_cast<float>(i) /
                      static_cast<float>(count - 1);

                glyph->setColor(sampleGradient(colors, position));
                glyph->setOpacity(static_cast<GLubyte>(opacity));
            }
            return;
        }

        // NORMAL SOLID COLOR.
        if (!mod->getSettingValue<bool>("gradient-enabled")) {
            m_percentageLabel->setCascadeColorEnabled(true);
            m_percentageLabel->setColor(
                mod->getSettingValue<ccColor3B>("text-color")
            );
            return;
        }

        // NORMAL GRADIENT: separate colors and separate spot selector.
        auto colors = getNormalGradient(mod);

        int spots = std::clamp(
            static_cast<int>(
                mod->getSettingValue<int64_t>("gradient-spots")
            ),
            2, 5
        );

        colors.resize(static_cast<size_t>(spots));

        for (unsigned int i = 0; i < count; i++) {
            auto glyph = typeinfo_cast<CCSprite*>(
                children->objectAtIndex(i)
            );
            if (!glyph) continue;

            float position = count <= 1
                ? 0.0f
                : static_cast<float>(i) /
                  static_cast<float>(count - 1);

            glyph->setColor(sampleGradient(colors, position));
            glyph->setOpacity(static_cast<GLubyte>(opacity));
        }
    }
};

$on_game(Loaded) {
    listenForKeybindSettingPresses(
        "open-settings",
        [](Keybind const&, bool down, bool repeat, double) {
            if (down && !repeat) {
                openSettingsPopup(Mod::get());
            }
        }
    );

    log::info("Better Percentage loaded. Press F9 to open settings.");
}