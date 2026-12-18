#pragma once

#include "isandbox.h"
#include "vec.h"

struct Joint
{
public:
    Vec2  pos;
    float length;	// fixed distance to its parent (if 0 then this joint is a root for IK)
};

class Limb : public ISandbox
{
public:

public:
    virtual void Init() override;
    virtual void Update(const float dt) override;
    virtual void Render() override;

private:
    void FabrikForward();
    void FabrikBackward();
};