/**********************************************************************************\

    ******    **    **  ******    ********
    **    **  **    **  **    **  **
    **    **  **    **  **    **  **
    **    **  **    **  **    **  ********
    **    **  **    **  **    **  **
    **    **  **    **  **    **  **
    ******     ******   ******    ********

    Name:     fog.h
    Desc:     initialize, update, and render the fog over the scene

    Created:  14.12.2026 by DimaSkup
\**********************************************************************************/

#include "types.h"

class Fog
{
public:
    void Init(const EntityID fogId);
    void Update();
    void Render();

    void CreateDefault();

    EntityID GetId() const;
};

extern Fog g_Fog;