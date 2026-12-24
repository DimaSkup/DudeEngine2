/**********************************************************************************\

    ******    **    **  ******    ********
    **    **  **    **  **    **  **
    **    **  **    **  **    **  **
    **    **  **    **  **    **  ********
    **    **  **    **  **    **  **
    **    **  **    **  **    **  **
    ******     ******   ******    ********

    Filename:   ai_path_finding.h
    Desc:       functional for enemies/NPCs pathfinding
    Created:    18.11.2026 by DimaSkup
\**********************************************************************************/
#ifndef AI_PATH_FINDING_H
#define AI_PATH_FINDING_H

#include "rect.h"

class AIPathFinding
{
private:
    enum eNodeNeighbours
    {
        NODE_UL = 0,    // upper-left
        NODE_U,     // right above (upper)
        NODE_UR,    // upper-right
        NODE_L,     // left neighbour
        NODE_R,     // right neighbour
        NODE_BL,    // bottom-left
        NODE_B,     // right below (bottom)
        NODE_BR,    // bottom-right
    };

private:
    static const int NODE_SIZE = 25;
    static const int MAX_NUM_NEIGHBOURS = 8;

public:    
    struct Node
    {
        float globalGoal;                       // distance to goal so far
        float localGoal;                        // distance to goal if we tool the altenative
        int x;                                  // nodes position in 2D space (on grid)
        int y;
        Node* neighbours[MAX_NUM_NEIGHBOURS];   // connections to neighbours
        Node* parent;
        bool bObstacle = false;                 // is the node an obstruction?
        bool bVisited = false;                  // have we searched this node before?
    };

public:
    AIPathFinding();

    void Init(const int worldSizeX, const int worldSizeY);
    void Update();
    void UpdateObstacles(const Recti* obstacles, const size_t numObstacles);

    void RenderDebug();
    void PushPathToRender();

    void SetStart(const float posX, const float posY);
    void SetEnd(const float posX, const float posY);
    void SolveAStar();

private:
    Node* GetNode(const float posX, const float posY);
    bool IsSurroundedByObstacles(const Node* pNode) const;

private:
    Node* nodes_ = nullptr;
    int numNodesByX_ = 0;
    int numNodesByY_ = 0;

    Node* pNodeStart_ = nullptr;
    Node* pNodeEnd_ = nullptr;
};

//---------------------------------------------------------
// global instance of the path finder (I don't give a fuck)
//---------------------------------------------------------
extern AIPathFinding g_AIPathFinding;

#endif // AI_PATH_FINDING_H