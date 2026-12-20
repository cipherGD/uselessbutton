#include "Audio.hpp"
#include "Click.hpp"

#include <Geode/Geode.hpp>
#include <Geode/loader/Dirs.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/ui/NineSlice.hpp>
#include <Geode/ui/NodeEvent.hpp>
#include <Geode/utils/file.hpp>
#include <asp/fs/File.hpp>
#include <memory>
#include <type_traits>
#include <vector>

using namespace geode::prelude;
using asp::fs::Path;

namespace {
    std::vector<std::uint8_t> readAsset(Path const& path, size_t limit) {
        auto file = asp::fs::File::open(path).ok();
        if (!file) return {};
        auto size = file->size().unwrapOr(0);
        if (!size || size > limit) return {};
        std::vector<std::uint8_t> bytes(size);
        if (file->readExact(bytes).isErr()) return {};
        return bytes;
    }

    CCSprite* loadPng(Path const& path) {
        auto bytes = readAsset(path, 5 * 1024 * 1024);
        if (!click::fitsPng(bytes)) return nullptr;
        CCImage image;
        if (!image.initWithImageData(bytes.data(), static_cast<int>(bytes.size()), CCImage::kFmtPng))
            return nullptr;
        auto texture = new CCTexture2D();
        auto sprite = texture->initWithImage(&image) ? CCSprite::createWithTexture(texture) : nullptr;
        texture->release();
        return sprite;
    }

    CCSprite* makeIcon() {
        auto mod = Mod::get();
        auto custom = mod->getSettingValue<Path>("custom-image");
        CCSprite* face = nullptr;
        if (!custom.empty()) {
            face = loadPng(custom);
            if (!face) {
                Notification::create("Invalid PNG. Using preset.", NotificationIcon::Warning)->show();
            }
        }
        if (!face) {
            auto shape = click::shapeFile(mod->getSettingValue<std::string_view>("shape"));
            face = loadPng(mod->getResourcesDir() / shape);
            if (!face) return nullptr;
            face->setColor(mod->getSettingValue<ccColor3B>("color"));
            if (auto cursor = loadPng(mod->getResourcesDir() / "cursor.png")) {
                cursor->setPosition(face->getContentSize() / 2);
                face->addChild(cursor);
            }
        }

        // Preserve the image's aspect ratio and give thin PNGs a square hit area.
        float side = static_cast<float>(mod->getSettingValue<int>("size"));
        auto icon = CCSprite::create();
        icon->setContentSize({side, side});
        auto size = face->getContentSize();
        face->setScale(side / std::max(size.width, size.height));
        face->setPosition({side / 2, side / 2});
        icon->addChild(face);
        return icon;
    }

    void updateCount(CCLabelBMFont* label, std::uint64_t total, bool animate) {
        label->setString(click::formatCount(total).c_str());
        label->stopAllActions();
        auto scale = std::min(.53f, 40.f / std::max(label->getContentWidth(), 1.f));
        label->setScale(animate ? scale * 1.13f : scale);
        if (animate) label->runAction(CCScaleTo::create(.13f, scale));
    }

    // Keep the whole control inside its layout slot, including on the side rails.
    CCSprite* makeControl(CCSprite* icon, bool stacked) {
        auto side = icon->getContentWidth();
        auto control = CCSprite::create();
        float width = stacked ? 48.f : 50.f + side;
        float height = stacked ? side + 27.f : std::max(32.f, side);
        control->setContentSize({width, height});

        auto badge = CCNode::create();
        badge->setContentSize({48.f, 26.f});
        badge->setAnchorPoint({.5f, .5f});
        badge->setPosition(stacked ? CCPoint{24, 13} : CCPoint{24, height / 2});
        control->addChild(badge);
        for (bool inner : {false, true}) {
            auto panel = NineSlice::create("square02b_001.png");
            if (!panel) continue;
            panel->setScaleMultiplier(.22f);
            panel->setContentSize(inner ? CCSize{46, 24} : CCSize{48, 26});
            panel->setPosition({24, 13});
            panel->setColor(inner ? ccColor3B{15, 24, 48} : ccColor3B{95, 231, 222});
            badge->addChild(panel);
        }
        auto caption = CCLabelBMFont::create("CLICKS", "bigFont.fnt");
        caption->setPosition({24, 19.5f});
        caption->setColor({154, 251, 244});
        caption->setScale(.24f);
        badge->addChild(caption);

        auto number = CCLabelBMFont::create("0", "goldFont.fnt");
        number->setID("click-count"_spr);
        number->setPosition({24, 8.5f});
        badge->addChild(number);
        updateCount(number, Mod::get()->getSavedValue<std::uint64_t>(click::countKey), false);

        icon->setPosition(stacked ? CCPoint{24, height - side / 2} : CCPoint{width - side / 2, height / 2});
        control->addChild(icon);
        return control;
    }

    template <class T>
    void importSetting(matjson::Value const& old, std::string_view key, T const& oldDefault) {
        auto value = old[key].as<T>().ok();
        if (!value) return;
        if constexpr (std::is_same_v<T, std::string>) {
            *value = std::string(click::englishChoice(*value));
        }
        if (*value != oldDefault) Mod::get()->setSettingValue<T>(key, *value);
    }

    void importLegacyData() {
        auto mod = Mod::get();
        if (mod->getSaveContainerConst().contains(click::countKey)) return;

        // Geode stores each ID separately. Initialize the counter even at zero
        // so later changes and resets under the new ID always take precedence.
        auto legacy = geode::dirs::getModsSaveDir() / "lukashaas28.uselessbutton";
        std::uint64_t total = 0;
        if (auto saved = geode::utils::file::readJson(legacy / "saved.json").ok()) {
            total = (*saved)[click::countKey].as<std::uint64_t>().unwrapOr(0);
        }
        mod->getSavedValue<std::uint64_t>(click::countKey, total);

        // Geode saves every setting, including defaults. Carry over customizations.
        if (auto old = geode::utils::file::readJson(legacy / "settings.json").ok()) {
            importSetting<std::string>(*old, "sound", "Click");
            importSetting<std::string>(*old, "position", "Top right");
            importSetting<std::string>(*old, "shape", "Circle");
            importSetting(*old, "size", 39);
            importSetting(*old, "volume", old->contains("jump-click") ? 70 : 90);
            importSetting(*old, "pitch", 100);
            importSetting(*old, "color", ccColor3B{48, 232, 218});
            importSetting(*old, "custom-image", Path{});
            importSetting(*old, "custom-sound", Path{});
        }
    }
}

struct $modify(ClickMenu, MenuLayer) {
    struct Fields {
        std::unique_ptr<click::Audio> audio;
    };

    bool init() {
        if (!MenuLayer::init()) return false;
        importLegacyData();
        refreshButton();
        for (auto key : {"shape", "color", "size", "position", "custom-image"}) {
            this->addEventListener(SettingChangedEvent(Mod::get(), key),
                [this](std::shared_ptr<Setting>) { refreshButton(); });
        }
        for (auto key : {"sound", "custom-sound", "volume", "pitch"}) {
            this->addEventListener(SettingChangedEvent(Mod::get(), key),
                [this](std::shared_ptr<Setting>) { m_fields->audio.reset(); });
        }
        // Stop even long custom clips when leaving the menu.
        this->addOnExitCallback([this] { m_fields->audio.reset(); });
        return true;
    }

    void refreshButton() {
        auto position = Mod::get()->getSettingValue<std::string_view>("position");
        auto menu = this->getChildByID(click::menuID(position));
        if (!menu) menu = this->getChildByID("top-right-menu");
        if (!menu) {
            log::warn("Main menu layouts are unavailable");
            return;
        }

        auto icon = makeIcon();
        if (!icon) return;
        if (auto old = this->getChildByIDRecursive("click-button"_spr)) {
            auto parent = old->getParent();
            old->removeFromParentAndCleanup(true);
            if (parent != menu) parent->updateLayout();
        }
        auto control = makeControl(icon, menu != this->getChildByID("top-right-menu"));
        auto button = CCMenuItemSpriteExtra::create(control, this, menu_selector(ClickMenu::onClick));
        button->setID("click-button"_spr);
        button->m_scaleMultiplier = .92f;
        button->m_selectSound.clear();
        button->m_activateSound.clear();
        menu->addChild(button);
        menu->updateLayout();
    }

    void playClick() {
        auto mod = Mod::get();
        int volume = mod->getSettingValue<int>("volume");
        if (volume <= 0) return;
        auto& audio = m_fields->audio;
        if (!audio) {
            audio = std::make_unique<click::Audio>();
            int pitch = mod->getSettingValue<int>("pitch");
            auto load = [&](Path const& path) {
                return audio->load(readAsset(path, 2 * 1024 * 1024), pitch, volume);
            };
            auto custom = mod->getSettingValue<Path>("custom-sound");
            if (custom.empty() || !load(custom)) {
                if (!custom.empty()) {
                    Notification::create("Invalid sound. Using preset.", NotificationIcon::Warning)->show();
                }
                auto name = click::soundFile(mod->getSettingValue<std::string_view>("sound"));
                if (!load(mod->getResourcesDir() / name)) {
                    log::warn("Could not decode {}", name);
                    audio.reset();
                }
            }
        }
        if (audio && audio->open()) {
            audio->trigger();
        } else {
            // Use the game's normal effect route if the OS device is unavailable.
            auto path = mod->getResourcesDir() / click::soundFile(mod->getSettingValue<std::string_view>("sound"));
            log::warn("Using the game's SFX output for the click");
            FMODAudioEngine::get()->playEffect(path.string(), mod->getSettingValue<int>("pitch") / 100.f,
                                               0.f, volume / 100.f);
        }
    }

    void onClick(CCObject* sender) {
        auto mod = Mod::get();
        auto total = click::increment(mod->getSavedValue<std::uint64_t>(click::countKey));
        mod->setSavedValue(click::countKey, total);
        auto button = static_cast<CCMenuItemSpriteExtra*>(sender);
        if (auto number = button->getChildByIDRecursive("click-count"_spr)) {
            updateCount(static_cast<CCLabelBMFont*>(number), total, true);
        }
        playClick();
    }
};
