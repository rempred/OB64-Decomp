#ifndef OB64_GAME_SCENE_PROJECTION_H
#define OB64_GAME_SCENE_PROJECTION_H

#include "game/camera_f63_view.h"

typedef struct SceneVec3f {
    float x;
    float y;
    float z;
} SceneVec3f;

void func_0029CBDC(float *screen, SceneVec3f *point, float model[4][4],
                   SceneVec3f *at, SceneVec3f *eye, SceneVec3f *up, float angle);
void func_002A1484(SceneVec3f *point, float *screen, void *fixedModel, CamF63 *camera);

#endif
