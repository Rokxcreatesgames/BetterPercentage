
#include <Geode/Geode.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/PauseLayer.hpp>
#include <Geode/ui/GeodeUI.hpp>

#include <algorithm>

using namespace geode::prelude;

static ccColor3B interpolateColor(
    ccColor3B a,
    ccColor3B b,
    float t
) {
    return {
        static_cast<GLubyte>(a.r + (b.r - a.r) * t),
        static_cast<GLubyte>(a.g + (b.g - a.g) * t),
        static_cast<GLubyte>(a.b + (b.b - a.b) * t)
    };
}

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
        m_percentageLabel->setOpacity(
            static_cast<GLubyte>(opacity)
        );

        bool gradient = mod->getSettingValue<bool>(
            "gradient-enabled"
        );

        if (!gradient) {
            m_percentageLabel->setCascadeColorEnabled(true);

            m_percentageLabel->setColor(
                mod->getSettingValue<ccColor3B>("text-color")
            );

            return;
        }

        auto startColor = mod->getSettingValue<ccColor3B>(
            "gradient-start"
        );

        auto endColor = mod->getSettingValue<ccColor3B>(
            "gradient-end"
        );

        m_percentageLabel->setCascadeColorEnabled(false);

        auto children = m_percentageLabel->getChildren();

        if (!children) {
            return;
        }

        unsigned int count = children->count();

        for (unsigned int i = 0; i < count; i++) {
            auto glyph = typeinfo_cast<CCSprite*>(
                children->objectAtIndex(i)
            );

            if (!glyph) {
                continue;
            }

            float t = count <= 1
                ? 0.0f
                : static_cast<float>(i) /
                  static_cast<float>(count - 1);

            glyph->setColor(
                interpolateColor(startColor, endColor, t)
            );
        }
    }
};

class $modify(BetterPercentagePauseLayer, PauseLayer) {
    void customSetup() {
        PauseLayer::customSetup();

        auto menu = this->getChildByID("right-button-menu");

        if (!menu) {
            log::warn(
                "Better Percentage: Could not find right-button-menu"
            );
            return;
        }

        auto sprite = ButtonSprite::create(
            "BETTER %",
            40,
            true,
            "goldFont.fnt",
            "GJ_button_01.png",
            30.0f,
            0.7f
        );

        if (!sprite) {
            log::warn(
                "Better Percentage: Could not create pause button"
            );
            return;
        }

        auto button = CCMenuItemSpriteExtra::create(
            sprite,
            this,
            menu_selector(
                BetterPercentagePauseLayer::onBetterPercentage
            )
        );

        button->setID("rokx-betterpercentage-button");

        menu->addChild(button);
        menu->updateLayout();
    }

    void onBetterPercentage(CCObject*) {
        openSettingsPopup(Mod::get());
    }
};

$on_mod(Loaded) {
    log::info("Better Percentage loaded!");
}
