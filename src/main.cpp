#include "Click.hpp"

#include <Geode/Geode.hpp>
#include <Geode/loader/GameEvent.hpp>
#include <Geode/modify/GJBaseGameLayer.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <asp/fs/File.hpp>
#include <fmod.hpp>
#include <memory>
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

    // FMOD copies OPENMEMORY samples. Each click gets its own channel so fast
    // taps can overlap, without opening files in the gameplay input hook.
    FMOD::Sound* loadSample(FMOD::System* system, Path const& path) {
        auto bytes = readAsset(path, 2 * 1024 * 1024);
        if (bytes.empty()) return nullptr;
        FMOD_CREATESOUNDEXINFO info{};
        info.cbsize = sizeof(info);
        info.length = static_cast<unsigned>(bytes.size());
        FMOD::Sound* sound = nullptr;
        auto mode = FMOD_OPENMEMORY | FMOD_CREATESAMPLE | FMOD_LOOP_OFF | FMOD_2D;
        if (system->createSound(reinterpret_cast<char const*>(bytes.data()), mode,
                                &info, &sound) != FMOD_OK) return nullptr;

        unsigned ms = 0;
        if (sound->getLength(&ms, FMOD_TIMEUNIT_MS) != FMOD_OK || !ms || ms > 3000) {
            sound->release();
            return nullptr;
        }
        return sound;
    }

    struct ClickAudio {
        FMOD::Sound* sample = nullptr;
        FMOD::System* owner = nullptr;

        void clear() {
            if (sample) {
                auto engine = FMODAudioEngine::get();
                if (engine && engine->m_system == owner) sample->release();
            }
            sample = nullptr;
            owner = nullptr;
        }

        void prepare() {
            auto engine = FMODAudioEngine::get();
            if (!engine || !engine->m_system) return;
            if (sample && owner == engine->m_system) return;
            // Sounds are owned by the system and expire if the system is replaced.
            owner = engine->m_system;
            sample = nullptr;
            auto mod = Mod::get();
            auto custom = mod->getSettingValue<Path>("custom-sound");
            if (!custom.empty()) {
                sample = loadSample(owner, custom);
                if (!sample) {
                    Notification::create("Sound ungültig. Nutze Vorgabe.", NotificationIcon::Warning)->show();
                }
            }
            if (!sample) {
                auto name = click::soundFile(mod->getSettingValue<std::string_view>("sound"));
                sample = loadSample(owner, mod->getResourcesDir() / name);
            }
            if (!sample) log::warn("Could not load the bundled click sample");
        }

        void play() const {
            auto engine = FMODAudioEngine::get();
            if (!sample || !engine || engine->m_system != owner) return;
            auto mod = Mod::get();
            float volume = click::gain(engine->m_sfxVolume, mod->getSettingValue<int>("volume"));
            if (volume <= 0.f) return;
            FMOD::Channel* channel = nullptr;
            if (owner->playSound(sample, nullptr, true, &channel) != FMOD_OK) return;
            channel->setVolume(volume);
            channel->setPitch(mod->getSettingValue<int>("pitch") / 100.f);
            channel->setPaused(false);
        }
    };

    ClickAudio audio;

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
                Notification::create("PNG ungültig. Nutze Vorgabe.", NotificationIcon::Warning)->show();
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
}

$on_game(Loaded) {
    listenForAllSettingChanges([](std::string_view key, std::shared_ptr<Setting>) {
        if (key == "sound" || key == "custom-sound") {
            audio.clear();
            audio.prepare();
        }
    });
}

$on_game(Exiting) {
    audio.clear();
}

class $modify(ClickMenu, MenuLayer) {
    bool init() {
        if (!MenuLayer::init()) return false;
        audio.prepare();
        refreshButton();
        // These listeners go away with this menu, even if a different mod
        // keeps the scene alive while Geode's settings are open.
        for (auto key : {"shape", "color", "size", "position", "custom-image"}) {
            this->addEventListener(SettingChangedEvent(Mod::get(), key),
                [this](std::shared_ptr<Setting>) { refreshButton(); });
        }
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
        auto button = CCMenuItemSpriteExtra::create(icon, this, menu_selector(ClickMenu::onClick));
        button->setID("click-button"_spr);
        button->m_scaleMultiplier = .87f;
        button->m_selectSound.clear();
        button->m_activateSound.clear();
        menu->addChild(button);
        menu->updateLayout();
    }

    void onClick(CCObject*) {
        audio.play();
    }
};

struct $modify(ClickPlayLayer, PlayLayer) {
    struct Fields { click::JumpPress jump; };

    void resetLevel() {
        m_fields->jump = {};
        PlayLayer::resetLevel();
    }

    void resume() {
        m_fields->jump = {};
        PlayLayer::resume();
    }
};

class $modify(ClickInput, GJBaseGameLayer) {
    void handleButton(bool down, int button, bool isPlayer1) {
        auto play = PlayLayer::get();
        bool pressed = false;
        if (play && static_cast<GJBaseGameLayer*>(this) == play && !play->m_isPaused) {
            auto& jump = static_cast<ClickPlayLayer*>(play)->m_fields->jump;
            pressed = jump.update(down, isPlayer1, button == static_cast<int>(PlayerButton::Jump));
        }
        // Always forward the original input once, before doing any audio work.
        GJBaseGameLayer::handleButton(down, button, isPlayer1);
        if (pressed && Mod::get()->getSettingValue<bool>("jump-click")) audio.play();
    }
};
