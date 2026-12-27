#include <Geode/Geode.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/GJBaseGameLayer.hpp>
#include <Geode/modify/PlayerObject.hpp>
#include <Geode/modify/PauseLayer.hpp>
#include "Settings.hpp"
#include "UI.hpp"
#include <cmath>
#include <optional>
using namespace geode::prelude;
namespace {
struct Motion {
    bool have = false, velocity = false;
    CCPoint pos{};
    double dt = 0, vx = 0, vy = 0;
};
struct Session {
    PlayLayer* layer = nullptr;
    CCNode* overlay = nullptr;
    Motion motion;
    bool down = false, consumed = true;
    std::optional<timing::Window> pending;
} s;
void clearAttempt() {
    s.motion = {}; s.down = false; s.consumed = true; s.pending.reset();
}
}
void refreshActiveOverlay() { refreshOverlay(s.overlay); }
class $modify(IntervalPlayLayer, PlayLayer) {
    bool init(GJGameLevel* level, bool replay, bool noObjects) {
        if (!PlayLayer::init(level, replay, noObjects)) return false;
        s = {}; s.layer = this;
        sessionCounter().reset(preferences().ranges.size());
        s.overlay = makeOverlay();
        if (m_uiLayer && s.overlay) m_uiLayer->addChild(s.overlay, 1000);
        else s.overlay = nullptr;
        refreshOverlay(s.overlay);
        return true;
    }
    void postUpdate(float dt) {
        PlayLayer::postUpdate(dt);
        if (s.layer != this) return;
        if (s.pending) {
            if (m_player1 && !m_player1->m_isDead) {
                auto n = timing::ticks(*s.pending, preferences().tps, 0);
                if (n) {
                    if (*n > 0) sessionCounter().add(preferences().ranges, *n);
                    refreshOverlay(s.overlay);
                    showInformation(s.overlay, *s.pending);
                }
            }
            s.pending.reset();
        }
    }
    void resetLevel() {
        if (s.layer == this) clearAttempt();
        PlayLayer::resetLevel();
    }
    void destroyPlayer(PlayerObject* p, GameObject* object) {
        if (s.layer == this && p == m_player1) clearAttempt();
        PlayLayer::destroyPlayer(p, object);
    }
    void onExit() {
        if (s.layer == this) s = {};
        PlayLayer::onExit();
    }
};
class $modify(IntervalInput, GJBaseGameLayer) {
    void handleButton(bool down, int button, bool player1) {
        if (s.layer && this == static_cast<GJBaseGameLayer*>(s.layer) && player1 && button == 1) {
            if (down && !s.down) s.consumed = false;
            s.down = down;
        }
        GJBaseGameLayer::handleButton(down, button, player1);
    }
};
class $modify(IntervalPlayer, PlayerObject) {
    void update(float dt) {
        if (s.layer && s.layer->m_player1 == this && std::isfinite(dt) && dt > 0) {
            auto pos = getPosition();
            auto& m = s.motion;
            m.velocity = m.have && m.dt > 0;
            if (m.velocity) {
                m.vx = (pos.x-m.pos.x)/m.dt;
                m.vy = (pos.y-m.pos.y)/m.dt;
                // Discard teleports and stationary samples.
                if (!std::isfinite(m.vx) || !std::isfinite(m.vy) ||
                    std::hypot(pos.x-m.pos.x,pos.y-m.pos.y)>100 ||
                    (m.vx == 0 && m.vy == 0)) m.velocity = false;
            }
            m.pos = pos; m.dt = dt; m.have = true;
        }
        PlayerObject::update(dt);
    }
    void ringJump(RingObject* ring, bool skipCheck) {
        // A ringJump call is the game's activation path. Estimate the interval
        // of geometric overlap using the last observed motion, then confirm
        // survival after the game update. Never alter game state.
        std::optional<timing::Window> candidate;
        auto oldVelocity = m_yVelocity;
        auto oldGravity = m_isUpsideDown;
        if (s.layer && s.layer->m_player1 == this && ring && s.down &&
            !s.consumed && s.motion.velocity) {
            auto p = getObjectRect();
            auto r = ring->getObjectRect();
            auto w = timing::sweep(p.getMidX(), p.getMidY(), s.motion.vx, s.motion.vy,
                r.getMinX()-p.size.width/2, r.getMinY()-p.size.height/2,
                r.getMaxX()+p.size.width/2, r.getMaxY()+p.size.height/2);
            s.consumed = true;
            if (w && w->start <= 0 && w->end >= 0) candidate = *w;
        }
        PlayerObject::ringJump(ring, skipCheck);
        if (candidate && (m_yVelocity != oldVelocity || m_isUpsideDown != oldGravity))
            s.pending = candidate;
    }
};
class $modify(IntervalPause, PauseLayer) {
    void customSetup() {
        PauseLayer::customSetup();
        auto size = CCDirector::sharedDirector()->getWinSize();
        auto menu = CCMenu::create();
        menu->setPosition({size.width-25, 25});
        auto label = CCLabelBMFont::create("T", "bigFont.fnt");
        label->setScale(.55f);
        menu->addChild(CCMenuItemSpriteExtra::create(label, this, menu_selector(IntervalPause::onInterval)));
        addChild(menu, 1000);
    }
    void onInterval(CCObject*) { openSettings(); }
};
