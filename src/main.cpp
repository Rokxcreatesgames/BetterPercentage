#include <Geode/Geode.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/PauseLayer.hpp>
#include <Geode/ui/GeodeUI.hpp>
#include <Geode/ui/BasedButtonSprite.hpp>

#include <algorithm>

using namespace geode::prelude;

static ccColor3B interpolateColor(ccColor3B a, ccColor3B b, float t) {
    return {
        static_cast<GLubyte>(a.r + (b.r - a.r) * t),
        static_cast<GLubyte>(a.g + (b.g - a.g) * t),
        static_cast<GLubyte>(a.b + (b.b - a.b) * t)
    };
}

class $modify(BetterPercentagePlayLayer, PlayLayer) {
    void updateProgressbar() {
        PlayLayer::updateProgressbar();

        if (!m_percentageLabel) return;

        auto mod = Mod::get();

        int decimals = std::clamp(
            static_cast<int>(mod->getSettingValue<int64_t>("decimal-places")),
            3, 20
        );

        float percentage = std::clamp(getCurrentPercent(), 0.0f, 100.0f);

        int opacity = std::clamp(
            static_cast<int>(mod->getSettingValue<int64_t>("opacity")),
            0, 255
        );

        auto formatted = fmt::format("{:.{}f}%", percentage, decimals);

        m_percentageLabel->setString(formatted.c_str());
        m_percentageLabel->setOpacity(static_cast<GLubyte>(opacity));

        if (!mod->getSettingValue<bool>("gradient-enabled")) {
            m_percentageLabel->setCascadeColorEnabled(true);
            m_percentageLabel->setColor(
                mod->getSettingValue<ccColor3B>("text-color")
            );
            return;
        }

        auto startColor = mod->getSettingValue<ccColor3B>("gradient-start");
        auto endColor = mod->getSettingValue<ccColor3B>("gradient-end");

        m_percentageLabel->setCascadeColorEnabled(false);

        auto children = m_percentageLabel->getChildren();
        if (!children) return;

        unsigned int count = children->count();

        for (unsigned int i = 0; i < count; i++) {
            auto glyph = typeinfo_cast<CCSprite*>(children->objectAtIndex(i));
            if (!glyph) continue;

            float t = count <= 1
                ? 0.0f
                : static_cast<float>(i) / static_cast<float>(count - 1);

            glyph->setColor(interpolateColor(startColor, endColor, t));
            glyph->setOpacity(static_cast<GLubyte>(opacity));
        }
    }
};

class $modify(BetterPercentagePauseLayer, PauseLayer) {
    void customSetup() {
        PauseLayer::customSetup();

        auto label = CCLabelBMFont::create("BP", "bigFont.fnt");
        auto sprite = CircleButtonSprite::create(
            label,
            CircleBaseColor::Pink,
            CircleBaseSize::Small
        );

        if (!sprite) {
            log::warn("Better Percentage: Failed to create button sprite");
            return;
        }

        auto button = CCMenuItemSpriteExtra::create(
            sprite,
            this,
            menu_selector(BetterPercentagePauseLayer::onBetterPercentage)
        );

        if (!button) {
            log::warn("Better Percentage: Failed to create pause button");
            return;
        }

        button->setID("rokx-betterpercentage-button");

        if (auto menu = this->getChildByID("right-button-menu")) {
            menu->addChild(button);
            menu->updateLayout();
            log::info("Better Percentage: Added button to right-button-menu");
        } else {
            auto fallbackMenu = CCMenu::create();
            fallbackMenu->setID("rokx-betterpercentage-menu");
            fallbackMenu->addChild(button);

            auto winSize = CCDirector::sharedDirector()->getWinSize();
            fallbackMenu->setPosition({
                winSize.width - 35.0f,
                winSize.height / 2.0f - 90.0f
            });

            this->addChild(fallbackMenu, 100);
            log::info("Better Percentage: Added fallback pause button");
        }
    }

    void onBetterPercentage(CCObject*) {
        openSettingsPopup(Mod::get());
    }
};

$on_mod(Loaded) {
    log::info("Better Percentage loaded!");
}