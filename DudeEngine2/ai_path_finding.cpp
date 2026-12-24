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
#include "ai_path_finding.h"
#include "r_main.h"
#include "game_data.h"
#include "input.h"
#include "math_helpers.h"
#include "cvector.h"
#include "log.h"
#include "camera.h"
#include <float.h>      // to get FLT_MAX value
#include <list>


//---------------------------------------------------------
// global instance of the path finder (I don't give a fuck)
//---------------------------------------------------------
AIPathFinding g_AIPathFinding;

//---------------------------------------------------------

struct Line
{
    Vec2i beg;
    Vec2i end;
};

struct AIPath
{
    cvector<Line> lines;
};

// accumulate each individual paths here so later we will render them
cvector<AIPath> s_AIPaths;


//---------------------------------------------------------
// default constructor
//---------------------------------------------------------
AIPathFinding::AIPathFinding()
{

}

//---------------------------------------------------------
// pass here a START or END node to check if we are able to find a path between them;
// if the node is surrounded by obstacles (all its neighbours) then 
// we won't be able to find a path :(
//---------------------------------------------------------
bool AIPathFinding::IsSurroundedByObstacles(const Node* pNode) const
{
    assert(pNode);

    // if node is an obstacles by itself we cannot reach it anyway...
    if (pNode->bObstacle)
        return true;

    for (int i = 0; i < MAX_NUM_NEIGHBOURS; ++i)
    {
        if (pNode->neighbours[i] && !pNode->neighbours[i]->bObstacle)
            return false;
    }

    // all the neighbours are obstacles
    return true;
}

//---------------------------------------------------------
// initialize the grid for AI pathfinding
//---------------------------------------------------------
void AIPathFinding::Init(const int worldSizeX, const int worldSizeY)
{
    // calc the number of nodes according to the world's size
    assert(worldSizeX > 0 && worldSizeY > 0);
    assert(NODE_SIZE > 0);

    numNodesByX_ = worldSizeX / NODE_SIZE;
    numNodesByY_ = worldSizeY / NODE_SIZE;

    // create a 2D array of nodes
    nodes_ = new Node[numNodesByX_ * numNodesByY_];

    for (int x = 0; x < numNodesByX_; ++x)
    {
        for (int y = 0; y < numNodesByY_; ++y)
        {
            Node* pNode = &nodes_[y * numNodesByX_ + x];
            pNode->x = x;
            pNode->y = y;
            pNode->parent = nullptr;
            pNode->bObstacle = false;
            pNode->bVisited = false;

            // currently no neighbours
            for (int i = 0; i < MAX_NUM_NEIGHBOURS; ++i)
                pNode->neighbours[i] = nullptr;
        }
    }

    // create connections between nodes
    for (int x = 0; x < numNodesByX_; ++x)
    {
        for (int y = 0; y < numNodesByY_; ++y)
        {
            const int i = y * numNodesByX_ + x;
            Node** neighbours = nodes_[i].neighbours;

            // upper...
            if (y > 0)
            {
                const int baseIdx = (y - 1) * numNodesByX_ + (x - 1);

                // ...left
                if (x > 0)
                    neighbours[NODE_UL] = &nodes_[baseIdx + 0];

                // ...above
                    neighbours[NODE_U] = &nodes_[baseIdx + 1];

                // ...right
                if (x < (numNodesByX_ - 1))
                    neighbours[NODE_UR] = &nodes_[baseIdx + 2];
            }

            // left
            if (x > 0)
                neighbours[NODE_L] = &nodes_[y * numNodesByX_ + (x - 1)];

            // right
            if (x < numNodesByX_ - 1)
                neighbours[NODE_R] = &nodes_[y * numNodesByX_ + (x + 1)];

            // bottom... 
            if (y < (numNodesByY_ - 1))
            {
                const int baseIdx = (y + 1) * numNodesByX_ + (x - 1);

                // ...left
                if (x > 0)
                    neighbours[NODE_BL] = &nodes_[baseIdx + 0];

                // ...below
                    neighbours[NODE_B] = &nodes_[baseIdx + 1];

                // ... right
                if (x < (numNodesByX_ - 1))
                    neighbours[NODE_BR] = &nodes_[baseIdx + 2];
            }
        }
    }

    // manually place the start and end marker so they are no null ptr
    pNodeStart_ = &nodes_[(numNodesByY_ / 2) * numNodesByX_ + 1];
    pNodeEnd_   = &nodes_[(numNodesByY_ / 2) * numNodesByX_ + numNodesByX_ - 2];
}

//---------------------------------------------------------

void AIPathFinding::Update()
{
    s_AIPaths.clear();

    // use mouse to draw a maze, shift and ctrl to place start and end nodes
    if (GetMouseState().button[MOUSE_L].bPressed)
    {
        // get cursor position in node space
        const int selectedNodeX = g_GameData.mousePosW.x / NODE_SIZE;
        const int selectedNodeY = g_GameData.mousePosW.y / NODE_SIZE;

        const bool bShiftHeld = IsKeyPressed(KEY_LSHIFT);
        const bool bCtrlHeld = IsKeyPressed(KEY_LCTRL);

        // is within the grid?
        if ((selectedNodeX >= 0 && selectedNodeX < numNodesByX_) &&
            (selectedNodeY >= 0 && selectedNodeY < numNodesByY_))
        {
            const int idx = selectedNodeY * numNodesByX_ + selectedNodeX;
            Node* pNode = &nodes_[idx];

            // if hold shift -- setup the start node
            if (bShiftHeld)
                pNodeStart_ = pNode;

            // if hold ctrl -- setup the end node
            else if (bCtrlHeld)
                pNodeEnd_ = pNode;

            // toggle obstruction
            else
                pNode->bObstacle = !pNode->bObstacle;

            SolveAStar();
        }
    }
}

//---------------------------------------------------------
// 1. reset all the obstacles
// 2. set obstacles anew according to input array of rectangles 
//---------------------------------------------------------
void AIPathFinding::UpdateObstacles(const Recti* obstacles, const size_t numObstacles)
{
    assert(obstacles);
    assert(numObstacles > 0);

    // reset all the prev obstacles
    for (int i = 0; i < numNodesByX_*numNodesByY_; ++i)
        nodes_[i].bObstacle = false;


    for (size_t i = 0; i < numObstacles; ++i)
    {
        // get top-left and bottom-right position of the obstacles in node space
        int x0 = obstacles[i].x0 / NODE_SIZE;
        int y0 = obstacles[i].y0 / NODE_SIZE;

        int x1 = obstacles[i].x1 / NODE_SIZE + 1;
        int y1 = obstacles[i].y1 / NODE_SIZE + 1;

        // clamp to the grid
        x0 = Clamp(x0, 0, numNodesByX_);
        y0 = Clamp(y0, 0, numNodesByY_);
        x1 = Clamp(x1, 0, numNodesByX_);
        y1 = Clamp(y1, 0, numNodesByY_);

        for (int y = y0; y < y1; ++y)
        {
            for (int x = x0; x < x1; ++x)
            {
                const int idx = y * numNodesByX_ + x;
                nodes_[idx].bObstacle = true;
            }
        }
    }
}

//---------------------------------------------------------
// push the last resolved path for the rendering
//---------------------------------------------------------
void AIPathFinding::PushPathToRender()
{
    if (pNodeEnd_ == nullptr)
        return;

    const int offX = NODE_SIZE >> 1;
    const int offY = NODE_SIZE >> 1;

    s_AIPaths.push_back(AIPath());
    cvector<Line>& lines = s_AIPaths.back().lines;

    Node* p = pNodeEnd_;
    Vec2i beg = { 0,0 };
    Vec2i end = { 0,0 };

    while (p->parent != nullptr)
    {
        // calc a line from the current node to its parent
        beg.x = p->x * NODE_SIZE + offX;
        beg.y = p->y * NODE_SIZE + offY;
        end.x = p->parent->x * NODE_SIZE + offX;
        end.y = p->parent->y * NODE_SIZE + offY;
      
        lines.push_back(Line(beg, end));

        // set next node to this node's parent
        p = p->parent;
    }
}

//---------------------------------------------------------
// draw AI navigation grid (to debug/visualize pathfinding of enemies and NPC's)
//---------------------------------------------------------
void AIPathFinding::RenderDebug()
{
    assert(numNodesByX_ > 0 && numNodesByY_ > 0);
    assert(NODE_SIZE > 0);

    const int borderWidth = 3;

    // setup blending, so we will be able to see the scene behind the grid
    g_Render.SetRenderDrawBlendMode(BLENDMODE_BLEND);

    // first of all, visualize connections between the nodes
    g_Render.SetDrawColor(COLOR_BLUE_HALF);
    
    const Vec2i camPos = GetCameraPos();
    const Recti camRect = GetCameraRect();

    //----------------------------
    // draw a nodes grid
    //----------------------------
    for (int x = 0; x < numNodesByX_; ++x)
    {
        for (int y = 0; y < numNodesByY_; ++y)
        {
            // do we need to render this particular node?
            int x0 = x * NODE_SIZE + borderWidth;
            int x1 = x0 + NODE_SIZE - 2 * borderWidth;
            int y0 = y * NODE_SIZE + borderWidth;
            int y1 = y0 + NODE_SIZE - 2 * borderWidth;

            // if we don't see it
            if (x0 > camRect.x1 || x1 < camRect.x0 || y0 > camRect.y1 || y1 < camRect.y0)
                continue;

            // to screen space
            x0 -= camPos.x;
            x1 -= camPos.x;
            y0 -= camPos.y;
            y1 -= camPos.y;

            const Node* pCurrNode = &nodes_[y * numNodesByX_ + x];

            // setup color
            if (pCurrNode == pNodeStart_)
                g_Render.SetDrawColor(0, 255, 0, 32);
            else if (pCurrNode == pNodeEnd_)
                g_Render.SetDrawColor(255, 0, 0, 32);
            else if (pCurrNode->bObstacle)
                g_Render.SetDrawColor(0, 0, 0, 128);
            else
                g_Render.SetDrawColor(0, 0, 255, 32);

            if (pCurrNode->bVisited)
                g_Render.DrawFillRect(x0, y0, x1, y1);

            g_Render.DrawFillRect(x0, y0, x1, y1);
        }
    }

    //----------------------------
    // visualize each individual path
    //----------------------------
    g_Render.SetDrawColor(COLOR_YELLOW);

    // draw a path by starting at the end, and following the parent node trail
    // back to the start - the start node will no have a parent path to follow
    for (const AIPath& path : s_AIPaths)
    {
        for (Line line : path.lines)
        {
            line.beg.x -= camPos.x;
            line.beg.y -= camPos.y;
            line.end.x -= camPos.x;
            line.end.y -= camPos.y;

            g_Render.DrawLine(line.beg.x, line.beg.y, 
                              line.end.x, line.end.y);
        }
    }
}

//---------------------------------------------------------
// setup a position of a "start node" in the world
//---------------------------------------------------------
void AIPathFinding::SetStart(const float posX, const float posY)
{
    pNodeStart_ = GetNode(posX, posY);

    if (pNodeStart_ == nullptr)
        LogErr(LOG, "can't find a node to set as the start");
}

//---------------------------------------------------------
// setup a position of a "end node" in the world
//---------------------------------------------------------
void AIPathFinding::SetEnd(const float posX, const float posY)
{
    pNodeEnd_ = GetNode(posX, posY);

    if (pNodeStart_ == nullptr)
        LogErr(LOG, "can't find a node to set as the end");
}

//---------------------------------------------------------
// find a node by input position in world
//---------------------------------------------------------
AIPathFinding::Node* AIPathFinding::GetNode(const float posX, const float posY)
{
    // clamp position to world's boundings
    const int px = (int)clampf(posX, 0, g_GameData.fWorldSize.x);
    const int py = (int)clampf(posY, 0, g_GameData.fWorldSize.y);

    // define node's index
    const int nx = px / NODE_SIZE;
    const int ny = py / NODE_SIZE;
    const int i = ny * numNodesByX_ + nx;
    assert(i < numNodesByX_ * numNodesByY_);

    Node* pNode = &nodes_[i];

    if (!pNode->bObstacle)
        return pNode;

    // the found node is the obstacle, so try to find the nearest available node
    for (int i = 0; i < MAX_NUM_NEIGHBOURS; ++i)
    {
        Node* n = pNode->neighbours[i];

        // set this neighbour as the end node
        if (n && !n->bObstacle)
            return n;
    }
    
    return nullptr;
}

//---------------------------------------------------------
// calculate distance between 2 input nodes using The Pythagorean theorem 
//---------------------------------------------------------
inline float GetDistance(const AIPathFinding::Node* a, const AIPathFinding::Node* b)
{
    assert(a && b);
    return sqrtf((float)(SQR(a->x - b->x) + SQR(a->y - b->y)));
}

//---------------------------------------------------------
// calculate path from the start node to the end node by A* algorithm
//---------------------------------------------------------
void AIPathFinding::SolveAStar()
{
    // make sure that we have a start and end points
    if (pNodeStart_ == nullptr || pNodeEnd_ == nullptr)
        return;

    // reset navigation graph - default all node states
    const int numNodes = numNodesByX_ * numNodesByY_;

    for (int i = 0; i < numNodes; ++i)
    {
        Node* pNode = &nodes_[i];
        pNode->bVisited = false;
        pNode->globalGoal = FLT_MAX;
        pNode->localGoal = FLT_MAX;
        pNode->parent = nullptr;
    }

    // check if we are able to find any path at all 
    // (if start/end point is completely surrounded by obstacles - we ARE NOT ABLE)
    if (IsSurroundedByObstacles(pNodeStart_) || IsSurroundedByObstacles(pNodeEnd_))
        return;

    // setup starting conditions
    Node* pCurrNode = pNodeStart_;
    pNodeStart_->localGoal = 0.0f;
    pNodeStart_->globalGoal = GetDistance(pNodeStart_, pNodeEnd_);

    // list of nodes that will be tested
    std::list<Node*> listNotTestedNodes;
    listNotTestedNodes.push_back(pNodeStart_);

    // when pCurrNode == pNodeEnd, we've found the first path so we've done here;
    // NOTE: this first found path may not be optimal/shortest
    while (!listNotTestedNodes.empty() && pCurrNode != pNodeEnd_)
    {
        // sort untested nodes by global goal, so lowest is first
        listNotTestedNodes.sort([](const Node* a, const Node* b) { return a->globalGoal < b->globalGoal; });

        // front of listNotTestedNodes is potentially the lowest distance node. 
        // Our list may also contain nodes that have been visited, so ditch these...
        while (!listNotTestedNodes.empty() && listNotTestedNodes.front()->bVisited)
            listNotTestedNodes.pop_front();

        // ...or abort because there are no valid nodes left to test
        if (listNotTestedNodes.empty())
            break;

        pCurrNode = listNotTestedNodes.front();
        pCurrNode->bVisited = true;     // we only explore a node once

        // check each of this node's neighbours...
        for (int i = 0; i < MAX_NUM_NEIGHBOURS; ++i)
        {
            Node* n = pCurrNode->neighbours[i];

            if (n == nullptr)
                continue;

            if (!n->bVisited && !n->bObstacle)
                listNotTestedNodes.push_back(n);

            // calc the neighbours potential lowest parent distance
            const float possiblyLowerGoal = pCurrNode->localGoal + GetDistance(pCurrNode, n);

            // if choosing to path through this node is a lower distance than what
            // the neighbour currently has set, update the neighbour to use this node
            // as the path source, and set its distance scores as necessary
            if (possiblyLowerGoal < n->localGoal)
            {
                n->parent     = pCurrNode;
                n->localGoal  = possiblyLowerGoal;
                n->globalGoal = n->localGoal + GetDistance(n, pNodeEnd_);
            }
        }
    }
}