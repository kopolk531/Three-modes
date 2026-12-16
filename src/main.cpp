#include <Geode/Geode.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/PlayerObject.hpp>
#include <cmath>
#include <vector>

using namespace geode::prelude;

constexpr int WATER = 999, WORM = 998, AIRBALL = 997;
static bool s_worm = false;
static bool s_airBall = false;

static bool hasGroup(GameObject* obj, int id) {
    if (!obj->m_groups) return false;
    for (int i = 0; i < obj->m_groupCount; i++)
        if (obj->m_groups->at(i) == id) return true;
    return false;
}

class $modify(ModesLayer, PlayLayer) {
    struct Fields {
        std::vector<GameObject*> water;
        float time1 = 0.f;
        float time2 = 0.f;
    };

    void setupHasCompleted() {
        s_worm = s_airBall = false;
        m_fields->water.clear();
        for (auto obj : CCArrayExt<GameObject*>(m_objects)) {
            if (hasGroup(obj, WATER)) m_fields->water.push_back(obj);
            if (hasGroup(obj, WORM)) s_worm = true;
            if (hasGroup(obj, AIRBALL)) s_airBall = true;
        }
        PlayLayer::setupHasCompleted();
    }

    void resetLevel() {
        m_fields->time1 = m_fields->time2 = 0.f;
        PlayLayer::resetLevel();
    }

    void checkWater(PlayerObject* p, float& time, float dt) {
        if (!p || p->m_isDead) return;
        bool inWater = false;
        for (auto obj : m_fields->water) {
            if (obj->getObjectRect().containsPoint(p->getPosition())) {
                inWater = true;
                break;
            }
        }
        bool submarine = p->m_isShip && p->m_isPlatformer;
        if (!inWater) {
            time = 0.f;
        } else if (submarine) {
            time = 0.f;
            p->m_yVelocity *= std::pow(0.95, dt * 60.0); // сопротивление воды
        } else if ((time += dt) >= 3.f) {
            time = 0.f;
            this->destroyPlayer(p, nullptr);
        }
    }

    void postUpdate(float dt) {
        PlayLayer::postUpdate(dt);
        if (m_isPaused || m_hasCompletedLevel) return;
        checkWater(m_player1, m_fields->time1, dt);
        if (m_gameState.m_isDualMode) checkWater(m_player2, m_fields->time2, dt);
    }
};

class $modify(PlayerObject) {
    bool pushButton(PlayerButton button) {
        if (button == PlayerButton::Jump && PlayLayer::get() && !m_isDead) {
            if (s_worm && m_isRobot && m_isOnGround) {
                this->spiderTestJump(true); // переброс на другую сторону
                return true;
            }
            if (s_airBall && m_isBall && !m_isOnGround) {
                this->flipGravity(!m_isUpsideDown, true);
                return true;
            }
        }
        return PlayerObject::pushButton(button);
    }
};
