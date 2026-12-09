#include <common.h>
#include <g3dhax.h>
#include <game.h>
#include <profile.h>
#include <profileid.h>
#include <sfx.h>

const char *CrabArcNameList[] = {"crab", 0};

class daEnCrab_c : public dEn_c {
public:
    int onCreate();
    int onExecute();
    int onDelete();
    int onDraw();

    void updateModelMatrices();
    void bindAnimChr_and_setUpdateRate(const char *name, u8 playMode, float blendFrame, float rate);

    void disappear();

    static dActor_c *build();

    bool preSpriteCollision(ActivePhysics *apThis, ActivePhysics *apOther);

    void playerCollision(ActivePhysics *apThis, ActivePhysics *apOther);
    void yoshiCollision(ActivePhysics *apThis, ActivePhysics *apOther);

    bool collisionCat3_StarPower(ActivePhysics *apThis, ActivePhysics *apOther);

    mHeapAllocator_c allocator;
    m3d::mdl_c bodyModel;
    m3d::anmChr_c animationChr;
    nw4r::g3d::ResFile resFile;

    u8 walkDistance;
    float speed;
    bool goingRight;
    float pointLeft;
    float pointRight;
    bool disappearing;

    USING_STATES(daEnCrab_c);
    DECLARE_STATE(Run);
    DECLARE_STATE(Wait);
    DECLARE_STATE(Disappear);
};

CREATE_STATE(daEnCrab_c, Run);
CREATE_STATE(daEnCrab_c, Wait);
CREATE_STATE(daEnCrab_c, Disappear);

void daEnCrab_c::updateModelMatrices() {
    matrix.translation(pos.x, pos.y, pos.z);
    matrix.applyRotationYXZ(&rot.x, &rot.y, &rot.z);

    bodyModel.setDrawMatrix(matrix);
    bodyModel.setScale(&scale);
    bodyModel.calcWorld(false);
}

void daEnCrab_c::bindAnimChr_and_setUpdateRate(const char *name, u8 playMode, float blendFrame, float rate) {
    nw4r::g3d::ResAnmChr anmChr = resFile.GetResAnmChr(name);
    animationChr.bind(&bodyModel, anmChr, playMode);
    bodyModel.bindAnim(&animationChr, blendFrame);
    animationChr.setUpdateRate(rate);
}

dActor_c *daEnCrab_c::build() {
    void *buffer = AllocFromGameHeap1(sizeof(daEnCrab_c));
    return new (buffer) daEnCrab_c;
}

const SpriteData CrabSpriteData = {ProfileId::EN_CRAB, 8, -16, 0, 0, 0x100, 0x100, 0, 0, 0, 0, 0b00000100};

Profile CrabProfile(&daEnCrab_c::build, SpriteId::EN_CRAB, &CrabSpriteData, ProfileId::EN_CRAB, ProfileId::EN_CRAB,
                    "Crab", CrabArcNameList);

int daEnCrab_c::onCreate() {
    allocator.link(-1, GameHeaps[0], 0, 0x20);

    resFile.data = getResource("crab", "g3d/crab.brres");
    nw4r::g3d::ResMdl mdl = resFile.GetResMdl("crab");
    bodyModel.setup(mdl, &allocator, 0x224, 1, 0);
    SetupTextures_Enemy(&bodyModel, 0);
    nw4r::g3d::ResAnmChr anmChr = resFile.GetResAnmChr("run");
    animationChr.setup(mdl, anmChr, &allocator, 0);

    allocator.unlink();

    scale.x = 1.0;
    scale.y = 1.0;
    scale.z = 1.0;

    pos.z = 1000;

    walkDistance = ((settings >> 4 & 7) + 1) * 8;
    speed = 1.25;
    goingRight = settings >> 7 & 1;
    pointLeft = pos.x - walkDistance;
    pointRight = pos.x + walkDistance;

    ActivePhysics::Info ap;
    ap.xDistToCenter = 0;
    ap.yDistToCenter = 6;
    ap.xDistToEdge = 20;
    ap.yDistToEdge = 20;
    ap.category1 = 0;
    ap.category2 = 0;
    ap.bitfield1 = 0x4f;
    ap.bitfield2 = 0;
    ap.unkShort1C = 0;
    ap.callback = &dEn_c::collisionCallback;
    aPhysics.initWithStruct(this, &ap);
    aPhysics.addToList();

    doStateChange(&StateID_Run);

    onExecute();

    return true;
}

int daEnCrab_c::onExecute() {
    acState.execute();

    updateModelMatrices();
    bodyModel._vf1C();

    return true;
}

int daEnCrab_c::onDelete() {
    return true;
}

int daEnCrab_c::onDraw() {
    bodyModel.scheduleForDrawing();

    return true;
}

void daEnCrab_c::disappear() {
    if (disappearing) {
        return;
    }

    doStateChange(&StateID_Disappear);
    disappearing = true;
}

// Collision Stuff

bool daEnCrab_c::preSpriteCollision(ActivePhysics *apThis, ActivePhysics *apOther) {
    disappear();
    return true;
}

void daEnCrab_c::playerCollision(ActivePhysics *apThis, ActivePhysics *apOther) {
    disappear();
}

void daEnCrab_c::yoshiCollision(ActivePhysics *apThis, ActivePhysics *apOther) {
    disappear();
}

bool daEnCrab_c::collisionCat3_StarPower(ActivePhysics *apThis, ActivePhysics *apOther) {
    disappear();
    return false;
}

// States

void daEnCrab_c::beginState_Run() {
    bindAnimChr_and_setUpdateRate("run", 0, 7.0, 1.0);
}
void daEnCrab_c::executeState_Run() {
    float newposX = pos.x + (goingRight ? speed : -speed);
    if ((!goingRight && pointLeft >= newposX) || (goingRight && newposX >= pointRight)) {
        doStateChange(&StateID_Wait);
    }
    pos.x = newposX;
}
void daEnCrab_c::endState_Run() {
}

void daEnCrab_c::beginState_Wait() {
    bindAnimChr_and_setUpdateRate("wait", 1, 7.0, 1.0);
    goingRight = !goingRight;
}
void daEnCrab_c::executeState_Wait() {
    if (animationChr.isAnimationDone()) {
        doStateChange(&StateID_Run);
    }
}
void daEnCrab_c::endState_Wait() {
}

void daEnCrab_c::beginState_Disappear() {
    bindAnimChr_and_setUpdateRate("disappear", 1, 0.0, 1.0);
    pos.z = -100.0f;
}
void daEnCrab_c::executeState_Disappear() {
    if (animationChr.getCurrentFrame() == 11) {
        // The exact frame the body hits the ground
        S16Vec animOffset = {0, 0, 0};
        Vec animSize = {1.0, 1.0, 1.0};
        SpawnEffect("Wm_ob_itemlandsmoke", 0, &pos, &animOffset, &animSize);
    }

    if (animationChr.isAnimationDone()) {
        Delete(true);
    }
}
void daEnCrab_c::endState_Disappear() {
}
