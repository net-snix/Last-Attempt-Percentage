#include <Geode/Geode.hpp>
#include <Geode/modify/PlayLayer.hpp>

using namespace geode::prelude;

namespace {

std::string formatPercentage(float percent) {
    if (Mod::get()->getSettingValue<bool>("show-decimals")) {
        return fmt::format("Last: {:.2f}%", percent);
    }
    return fmt::format("Last: {:.0f}%", percent);
}

CCPoint getPositionForLabel(std::string const& position, CCSize const& winSize) {
    float padding = 10.0f;

    if (position == "Top Right") {
        return ccp(winSize.width - 10.0f, winSize.height - 0.0f);
    } else if (position == "Top Middle") {
        // Below progress bar
        return ccp(winSize.width / 2, winSize.height - 20.0f);
    } else if (position == "Middle Left") {
        return ccp(10.0f, winSize.height / 2);
    } else if (position == "Middle Right") {
        return ccp(winSize.width - 10.0f, winSize.height / 2);
    } else if (position == "Bottom Left") {
        return ccp(10.0f, padding);
    } else if (position == "Bottom Middle") {
        return ccp(winSize.width / 2, padding);
    } else if (position == "Bottom Right") {
        return ccp(winSize.width - 10.0f, padding);
    }

    // Default to top right if unknown
    return ccp(winSize.width - 10.0f, winSize.height - 0.0f);
}

CCPoint getAnchorForPosition(std::string const& position) {
    float anchorY = position.find("Bottom") != std::string::npos ? 0.0f :
                    position.find("Top") != std::string::npos    ? 1.0f : 0.5f;

    if (position.find("Right") != std::string::npos) {
        return ccp(1.0f, anchorY);
    } else if (position.find("Left") != std::string::npos) {
        return ccp(0.0f, anchorY);
    }
    return ccp(0.5f, anchorY);
}

} // namespace

class $modify(LastAttemptPlayLayer, PlayLayer) {
    struct Fields {
        CCLabelBMFont* lastPercentLabel = nullptr;
        float lastAttemptPercent = 0.0f;
        bool hasDied = false;
    };

    bool init(GJGameLevel* level, bool useReplay, bool dontCreateObjects) {
        if (!PlayLayer::init(level, useReplay, dontCreateObjects)) {
            return false;
        }

        auto label = CCLabelBMFont::create(
            formatPercentage(m_fields->lastAttemptPercent).c_str(), "bigFont.fnt");
        if (label) {
            auto winSize = CCDirector::sharedDirector()->getWinSize();
            auto position = Mod::get()->getSettingValue<std::string>("label-position");

            label->setPosition(getPositionForLabel(position, winSize));
            label->setAnchorPoint(getAnchorForPosition(position));
            label->setScale(0.5f);
            label->setOpacity(180);
            label->setID("last-attempt-label"_spr);

            // High z-order to ensure it's on top
            this->addChild(label, 1000);
            m_fields->lastPercentLabel = label;
        }

        return true;
    }

    void destroyPlayer(PlayerObject* player, GameObject* object) {
        PlayLayer::destroyPlayer(player, object);
        m_fields->hasDied = true;
    }

    void resetLevel() {
        // Only record the percentage if the player actually died in the previous attempt
        if (m_fields->hasDied) {
            float currentPercent = this->getCurrentPercent();

            // Only store the percentage if there was actual progress
            if (currentPercent > 0.05f) {
                m_fields->lastAttemptPercent = currentPercent;
            }

            if (m_fields->lastPercentLabel) {
                m_fields->lastPercentLabel->setString(
                    formatPercentage(m_fields->lastAttemptPercent).c_str());
            }
        }

        PlayLayer::resetLevel();
        m_fields->hasDied = false;
    }
};
