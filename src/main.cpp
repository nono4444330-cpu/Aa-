#include <Geode/Geode.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/PlayerObject.hpp>
#include <Geode/modify/CCScheduler.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/modify/GameManager.hpp>
#include <Geode/modify/GameStatsManager.hpp>
#include <Geode/modify/LevelInfoLayer.hpp>

using namespace geode::prelude;

// ---------------- Estado global ----------------
namespace State {
    bool noclip = false, hitbox = false, jump = false, copyLevel = false, icons = false;
    float speed = 1.f;

    void load() {
        auto m = Mod::get();
        noclip    = m->getSavedValue<bool>("noclip", false);
        hitbox    = m->getSavedValue<bool>("hitbox", false);
        jump      = m->getSavedValue<bool>("jump", false);
        copyLevel = m->getSavedValue<bool>("copy", false);
        icons     = m->getSavedValue<bool>("icons", false);
        speed     = m->getSavedValue<float>("speed", 1.f);
    }
    void save() {
        auto m = Mod::get();
        m->setSavedValue("noclip", noclip);
        m->setSavedValue("hitbox", hitbox);
        m->setSavedValue("jump", jump);
        m->setSavedValue("copy", copyLevel);
        m->setSavedValue("icons", icons);
        m->setSavedValue("speed", speed);
    }
}

$on_mod(Loaded) { State::load(); }

// ---------------- Hooks ----------------
class $modify(HMPlayLayer, PlayLayer) {
    void destroyPlayer(PlayerObject* player, GameObject* object) {
        if (State::noclip && object != m_anticheatSpike) return;
        PlayLayer::destroyPlayer(player, object);
    }
    void postUpdate(float dt) {
        PlayLayer::postUpdate(dt);
        GameManager::get()->setGameVariable("0166", State::hitbox);
        if (State::hitbox) this->updateDebugDraw();
    }
};

class $modify(HMPlayer, PlayerObject) {
    void update(float dt) {
        if (State::jump && PlayLayer::get()) m_isOnGround = true; // salto infinito
        PlayerObject::update(dt);
    }
};

class $modify(HMScheduler, CCScheduler) {
    void update(float dt) {
        CCScheduler::update(dt * State::speed);
    }
};

class $modify(HMGameManager, GameManager) {
    bool isIconUnlocked(int id, IconType type) {
        return State::icons ? true : GameManager::isIconUnlocked(id, type);
    }
    bool isColorUnlocked(int id, UnlockType type) {
        return State::icons ? true : GameManager::isColorUnlocked(id, type);
    }
};

class $modify(HMStats, GameStatsManager) {
    bool isItemUnlocked(UnlockType type, int id) {
        return State::icons ? true : GameStatsManager::isItemUnlocked(type, id);
    }
};

class $modify(HMLevelInfo, LevelInfoLayer) {
    bool init(GJGameLevel* level, bool challenge) {
        if (State::copyLevel && level) level->m_password = 1; // copia libre
        return LevelInfoLayer::init(level, challenge);
    }
};

// ---------------- Menú ----------------
class HackMenu : public geode::Popup {
protected:
    CCLabelBMFont* m_speedLabel = nullptr;

    bool init() {
        if (!Popup::init(280.f, 250.f)) return false;
        this->setTitle("Hack Menu");

        struct Row { const char* name; bool* val; };
        static Row rows[] = {
            {"Noclip", &State::noclip}, {"Hitbox", &State::hitbox},
            {"SaltaHack", &State::jump}, {"CopyLevel", &State::copyLevel},
            {"IconsUnlockedAll", &State::icons}
        };

        auto size = m_mainLayer->getContentSize();
        float y = size.height - 55.f;
        for (int i = 0; i < 5; i++) {
            auto lbl = CCLabelBMFont::create(rows[i].name, "bigFont.fnt");
            lbl->setScale(0.5f);
            lbl->setAnchorPoint({0, 0.5f});
            lbl->setPosition({25.f, y});
            m_mainLayer->addChild(lbl);

            auto t = CCMenuItemToggler::createWithStandardSprites(this, menu_selector(HackMenu::onToggle), 0.6f);
            t->setTag(i);
            t->toggle(*rows[i].val);
            t->setPosition({size.width - 40.f, y});
            m_buttonMenu->addChild(t);
            y -= 30.f;
        }

        // Speedhack
        auto sl = CCLabelBMFont::create("Speed", "bigFont.fnt");
        sl->setScale(0.5f);
        sl->setAnchorPoint({0, 0.5f});
        sl->setPosition({25.f, y});
        m_mainLayer->addChild(sl);

        m_speedLabel = CCLabelBMFont::create("", "goldFont.fnt");
        m_speedLabel->setScale(0.6f);
        m_speedLabel->setPosition({size.width - 90.f, y});
        m_mainLayer->addChild(m_speedLabel);

        auto minus = CCMenuItemSpriteExtra::create(ButtonSprite::create("-", 20, true, "bigFont.fnt", "GJ_button_01.png", 25.f, 0.6f), this, menu_selector(HackMenu::onSpeed));
        minus->setTag(-1);
        minus->setPosition({size.width - 140.f, y});
        m_buttonMenu->addChild(minus);
        auto plus = CCMenuItemSpriteExtra::create(ButtonSprite::create("+", 20, true, "bigFont.fnt", "GJ_button_01.png", 25.f, 0.6f), this, menu_selector(HackMenu::onSpeed));
        plus->setTag(1);
        plus->setPosition({size.width - 40.f, y});
        m_buttonMenu->addChild(plus);

        this->updateSpeed();
        return true;
    }

    void updateSpeed() {
        m_speedLabel->setString(fmt::format("{:.2f}x", State::speed).c_str());
    }

    void onToggle(CCObject* s) {
        // el toggler cambia de estado después del callback → valor invertido
        bool on = !static_cast<CCMenuItemToggler*>(s)->isToggled();
        switch (s->getTag()) {
            case 0: State::noclip = on; break;
            case 1: State::hitbox = on; break;
            case 2: State::jump = on; break;
            case 3: State::copyLevel = on; break;
            case 4: State::icons = on; break;
        }
        State::save();
    }

    void onSpeed(CCObject* s) {
        float v = State::speed + 0.1f * s->getTag();
        State::speed = std::clamp(std::round(v * 10.f) / 10.f, 0.1f, 5.f);
        State::save();
        this->updateSpeed();
    }

public:
    static HackMenu* create() {
        auto ret = new HackMenu();
        if (ret->init()) { ret->autorelease(); return ret; }
        delete ret;
        return nullptr;
    }
};

// ---------------- Botón flotante movible ----------------
class FloatingButton : public CCNode, public CCTouchDelegate {
    bool m_moved = false;
    float m_dist = 0.f;

public:
    static FloatingButton* create() {
        auto ret = new FloatingButton();
        if (ret->init()) { ret->autorelease(); return ret; }
        delete ret;
        return nullptr;
    }

    bool init() override {
        if (!CCNode::init()) return false;
        auto spr = CCSprite::createWithSpriteFrameName("GJ_optionsBtn_001.png");
        if (!spr) spr = CCSprite::createWithSpriteFrameName("GJ_button_01.png");
        spr->setOpacity(200);
        spr->setScale(0.8f);
        this->setContentSize({40.f, 40.f});
        this->setAnchorPoint({0.5f, 0.5f});
        spr->setPosition({20.f, 20.f});
        this->addChild(spr);

        auto win = CCDirector::get()->getWinSize();
        auto x = Mod::get()->getSavedValue<float>("btn-x", 40.f);
        auto y = Mod::get()->getSavedValue<float>("btn-y", win.height - 60.f);
        this->setPosition({x, y});
        this->setZOrder(10000);

        CCDirector::get()->getTouchDispatcher()->addTargetedDelegate(this, -600, true);
        return true;
    }

    bool ccTouchBegan(CCTouch* t, CCEvent*) override {
        if (!this->isVisible()) return false;
        auto p = this->convertToNodeSpace(t->getLocation());
        if (p.x < -10 || p.y < -10 || p.x > 50 || p.y > 50) return false;
        m_moved = false;
        m_dist = 0.f;
        return true;
    }

    void ccTouchMoved(CCTouch* t, CCEvent*) override {
        auto d = t->getLocation() - t->getPreviousLocation();
        m_dist += std::abs(d.x) + std::abs(d.y);
        if (m_dist > 10.f) m_moved = true;
        if (!m_moved) return;
        auto win = CCDirector::get()->getWinSize();
        auto np = this->getPosition() + d;
        np.x = std::clamp(np.x, 20.f, win.width - 20.f);
        np.y = std::clamp(np.y, 20.f, win.height - 20.f);
        this->setPosition(np);
    }

    void ccTouchEnded(CCTouch*, CCEvent*) override {
        if (m_moved) {
            Mod::get()->setSavedValue("btn-x", this->getPositionX());
            Mod::get()->setSavedValue("btn-y", this->getPositionY());
        } else if (auto m = HackMenu::create()) {
            m->show();
        }
    }
    void ccTouchCancelled(CCTouch*, CCEvent*) override {}
};

class $modify(HMMenuLayer, MenuLayer) {
    bool init() {
        if (!MenuLayer::init()) return false;
        static bool created = false;
        if (!created) {
            created = true;
            auto btn = FloatingButton::create();
            SceneManager::get()->keepAcrossScenes(btn); // visible en todas las escenas
        }
        return true;
    }
};
