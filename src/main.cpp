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

        auto sprite = CCSprite::create("logo.png"_spr);

        if (!sprite) {
            log::error("Better Percentage: Failed to load logo.png");
            return;
        }

        auto winSize = CCDirector::sharedDirector()->getWinSize();

        // Scale the logo relative to the screen height.
        float targetHeight = winSize.height * 0.045f;
        float imageHeight = sprite->getContentSize().height;

        if (imageHeight > 0.f) {
            sprite->setScale(targetHeight / imageHeight);
        }

        auto button = CCMenuItemSpriteExtra::create(
            sprite,
            this,
            menu_selector(BetterPercentagePauseLayer::onBetterPercentage)
        );

        if (!button) {
            log::error("Better Percentage: Failed to create button");
            return;
        }

        button->setID("rokx-betterpercentage-button");

        auto menu = this->getChildByID("right-button-menu");

        if (menu) {
            menu->addChild(button);
            menu->updateLayout();
            log::info("Better Percentage: Added logo to right-button-menu");
        } else {
            // Responsive fallback when the expected menu ID is absent.
            auto fallback = CCMenu::create();
            fallback->setID("rokx-betterpercentage-menu");
            fallback->addChild(button);

            fallback->setPosition({
                winSize.width * 0.95f,
                winSize.height * 0.375f
            });

            this->addChild(fallback, 100);

            log::info("Better Percentage: Added responsive logo button");
        }
    }

    void onBetterPercentage(CCObject*) {
        openSettingsPopup(Mod::get());
    }
};

$on_mod(Loaded) {
    log::info("Better Percentage loaded!");
}