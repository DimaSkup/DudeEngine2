/**********************************************************************************\

    ******    **    **  ******    ********
    **    **  **    **  **    **  **
    **    **  **    **  **    **  **
    **    **  **    **  **    **  ********
    **    **  **    **  **    **  **
    **    **  **    **  **    **  **
    ******     ******   ******    ********

    Filename: enemy.h

    Created:  24.05.2026 by DimaSkup
\**********************************************************************************/
#ifndef ENEMY_H
#define ENEMY_H

#include "../vec2.h"
#include "../game_data.h"
#include "../math_helpers.h"
#include "../macros.h"
#include "component.h"
#include "transform.h"
#include <stdlib.h>
#include <math.h>
#include <assert.h>


//---------------------------------------------------------
// enemies types
//---------------------------------------------------------
enum eEnemyType : uint8
{
    ENEMY_TYPE_BAT = 0,
    ENEMY_TYPE_SKELETON,
    ENEMY_TYPE_SPIDER,
    ENEMY_TYPE_GOBLIN,
    
    NUM_ENEMY_TYPES,
};

static const char* s_EnemyTypeNames[] = {
    "bat",
    "skeleton",
    "spider",
    "goblin",
};

//---------------------------------------------------------
// enumeration of AI states
//---------------------------------------------------------
enum eAIState : uint8
{
    AI_IDLE,      // default state 
    AI_MOVE,      // (patrol)
    AI_ATTACK,
    AI_DEATH,     // dies
    AI_DAMAGE,    // takes damage
    AI_BLOCK,     // block income attacks
    AI_CHASE,     // chase the player

    NUM_AI_STATES
};

static const char* s_AIStateNames[] = {
    "idle",
    "move",
    "attack",
    "death",
    "damage",
    "block",
    "chase"
};

struct EnemyInitParams
{
    eEnemyType type;
    int attackRadius;
    int speed;
    int visibilityRadius;
};

//-------------------------------------
// component
//-------------------------------------
class Enemy : public Component
{
public:
    Enemy()
    {
        STATIC_ASSERT(ARRAY_SIZE(s_EnemyTypeNames) == NUM_ENEMY_TYPES);
    }

    // for cloning the component
    Enemy(const Enemy* pEnemy) : 
        currStateAI_(eAIState(0)),
        moveTo_{ 0,0 },
        idlingTimer_(-1),
        bActive_(pEnemy->bActive_)
    {
        assert(pEnemy);
        type_             = pEnemy->type_;
        attackRadius_     = pEnemy->attackRadius_;
        speed_            = pEnemy->speed_;
        visibilityRadius_ = pEnemy->visibilityRadius_;
    }

    // for component initialization
    Enemy(const EnemyInitParams& init) :
        currStateAI_(eAIState(0)),
        moveTo_{0,0},
        idlingTimer_(-1),
        bActive_(true)
    {
        STATIC_ASSERT(NUM_AI_STATES == ARRAY_SIZE(s_AIStateNames));
        assert(init.type >= 0 && init.type < NUM_ENEMY_TYPES);
        assert(init.attackRadius > 0);
        assert(init.speed > 0);
        assert(init.visibilityRadius > init.attackRadius);

        type_             = init.type;
        attackRadius_     = init.attackRadius;
        speed_            = init.speed;
        visibilityRadius_ = init.visibilityRadius;
    }

    //-----------------------------------------------------

    virtual const char* GetComponentName() const override
    {
        return s_ComponentNames[COMPONENT_ENEMY];
    }

    virtual eComponentType GetComponentType() const override
    {
        return COMPONENT_ENEMY;
    }
    
    //-----------------------------------------------------

    virtual void Init() override {}
    virtual void Render() override {}

    //-----------------------------------------------------

    static Vec2 RandDir()
    {
        const float angle = ((float)rand() / (float)RAND_MAX) * (float)M_2PI;
        return Vec2{ cosf(angle), sinf(angle) };
    }

    //-----------------------------------------------------

    virtual void Update(const float dt)
    {
        idlingTimer_ -= dt;
    }

    //-----------------------------------------------------

    float GetIdleTime() const
    {
        return idlingTimer_;
    }

    //-----------------------------------------------------

    void SetMoveTo(Vec2 to)
    {
        Vec2Clamp(to, { 0,0 }, g_GameData.fWorldSize);   // clamp to world boundings
        moveTo_ = to;
        idlingTimer_ = 0;
    }

    //-----------------------------------------------------
    
    bool IsIdling() const
    {
        return (idlingTimer_ > 0.0f);
    }
    
    //-----------------------------------------------------
    
    void SetIdlingForMs(const float ms)
    {
        idlingTimer_ = ms * 0.001f;
    }
    
    //-----------------------------------------------------

    Vec2 GetMoveTo() const
    {
        return moveTo_;
    }

    //-----------------------------------------------------

    bool IsInDestPoint() const
    {
        const Vec2 p = pOwner_->GetComponent<Transform>()->GetPos();
        return (Vec2Dot(Vec2Sub(p, moveTo_)) < 100.0f);
    }

    //-----------------------------------------------------
    // check if input point (in world) is in visibility range of this enemy
    //-----------------------------------------------------
    bool IsSeePoint(const Vec2 p) const
    {
        const Vec2 enemyPos = pOwner_->GetComponent<Transform>()->GetCenter();
        return (Vec2SqrDist(&p, &enemyPos) < SQR(visibilityRadius_));
    }
    
    //-----------------------------------------------------
    
    void SetState(eAIState state)
    {
        assert(state >= 0 && state < NUM_AI_STATES);
        currStateAI_ = state;
    }

    //-----------------------------------------------------
    
    Vec2 GetVelocity(void) const
    {
        return Vec2Scale(dir_, (float)speed_);
    }

    //-----------------------------------------------------
    
    void SetDir(const Vec2 dir)
    {
        dir_ = dir;
    }

    Vec2 GetDir(void) const
    {
        return dir_;
    }
    
    //-----------------------------------------------------

    eAIState GetCurrState() const
    {
        return currStateAI_;
    }

    //-----------------------------------------------------
    
    const char* GetCurrStateName() const
    {
        return s_AIStateNames[currStateAI_];
    }
    
    //-----------------------------------------------------

    int GetAttackRadius() const
    {
        return attackRadius_;
    }

    //-----------------------------------------------------
    
    int GetSpeed() const
    {
        return speed_;
    }
    
    //-----------------------------------------------------

    int GetVisibilityRadius() const
    {
        return visibilityRadius_;
    }

    //-----------------------------------------------------
    // define an enemy type by its typename
    //-----------------------------------------------------
    static eEnemyType GetTypeByTypeName(const char* typeName)
    {
        assert(typeName && typeName[0] != '\0');

        for (int i = 0; i < NUM_ENEMY_TYPES; ++i)
        {
            if (strcmp(typeName, s_EnemyTypeNames[i]) == 0)
                return eEnemyType(i);
        }

        return NUM_ENEMY_TYPES;
    }

    //-----------------------------------------------------
    // get typename of enemy by its type
    //-----------------------------------------------------
    const char* GetTypeAsStr() const
    {
        assert(type_ >= 0 && type_ < NUM_ENEMY_TYPES);
        return s_EnemyTypeNames[type_];
    }

    //-----------------------------------------------------

    eEnemyType GetType() const { return type_; }


private:
    Vec2       moveTo_;                // target point
    Vec2       dir_;                   // movement direction (if <0,0> then enemy don't move)
    float      idlingTimer_;           // enemy will be in IDLE for this number of seconds

    int        attackRadius_;
    int        speed_;
    int        visibilityRadius_;

    eEnemyType type_;                  // which kind of enemies does this eneity belongs to
    eAIState   currStateAI_;
    bool       bActive_;
};

#endif
