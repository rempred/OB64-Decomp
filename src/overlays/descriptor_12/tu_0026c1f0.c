#include "common/bcopy.h"
#include "game/battle_predicates.h"
#include "game/effect_math_e04.h"

typedef struct {
    float x;
    float y;
    float z;
} E04Vec3;

typedef struct Func001F0E64Record Func001F0E64Record;

extern float D_80220610;
extern float D_80220614;
extern float D_80220618;
extern float D_801D06F0;
extern float D_801D0740;
extern float D_801D0764;
/* Only the halfword store widths are established for these two globals. */
extern unsigned short D_801D0820;
extern unsigned short D_801D071C;

extern void func_00028C40(float [4][4]);
extern int battle_actor_is_side_one(void *);
extern int func_0025F770(void *);
extern int func_0025F7C0(void *);
extern int func_0025F798(void *);
extern void *battle_roster_lookup_actor(unsigned int);
extern void func_001F0E64(Func001F0E64Record *, unsigned int);
extern void *func_00001330(unsigned int);
extern void *func_000016C4(void *);

void func_0026C1F0(void *firstView, void *secondView, void *matrixView)
{
    E04Vec3 *first = (E04Vec3 *)firstView;
    E04Vec3 *second = (E04Vec3 *)secondView;
    float (*matrix)[4] = (float (*)[4])matrixView;
    E04Vec3 temporary;

    temporary.x = -first->x;
    temporary.y = -first->y;
    temporary.z = -first->z;
    func_0025F530(&temporary, second, matrix);
}

void func_0026C230(void *vectorView, void *matrixView)
{
    E04Vec3 *vector = (E04Vec3 *)vectorView;
    float (*matrix)[4] = (float (*)[4])matrixView;
    float basis[3][3];
    int row;
    int column;
    int i;

    basis[2][0] = vector->x;
    basis[2][1] = vector->y;
    basis[2][2] = vector->z;
    func_0025EFC8((E04Vec3 *)basis[2]);
    basis[1][0] = 0.0f;
    basis[1][1] = 1.0f;
    basis[1][2] = 0.0f;
    func_0025EEF8(basis[1], basis[2], basis[0]);
    func_0025EEF8(basis[2], basis[0], basis[1]);
    func_00028C40(matrix);
    for (row = 0, i = 0; row < 3; row++) {
        for (column = 0; column < 3; column++) {
            matrix[row][column] = ((float *)basis)[i++];
        }
    }
}

static __inline__ void e04_c230_inline(E04Vec3 *vector, float matrix[4][4])
{
    float basis[3][3];
    int row;
    int column;
    int i;

    basis[2][0] = vector->x;
    basis[2][1] = vector->y;
    basis[2][2] = vector->z;
    func_0025EFC8((E04Vec3 *)basis[2]);
    basis[1][0] = 0.0f;
    basis[1][1] = 1.0f;
    basis[1][2] = 0.0f;
    func_0025EEF8(basis[1], basis[2], basis[0]);
    func_0025EEF8(basis[2], basis[0], basis[1]);
    func_00028C40(matrix);
    for (row = 0, i = 0; row < 3; row++) {
        for (column = 0; column < 3; column++) {
            matrix[row][column] = ((float *)basis)[i++];
        }
    }
}

void func_0026C310(void *vectorView, void *matrixView)
{
    E04Vec3 *vector = (E04Vec3 *)vectorView;
    float (*matrix)[4] = (float (*)[4])matrixView;
    E04Vec3 temporary;

    temporary.x = -vector->x;
    temporary.y = -vector->y;
    temporary.z = -vector->z;
    e04_c230_inline(&temporary, matrix);
}

void func_0026C3F8(void *matrixView)
{
    float (*matrix)[4] = (float (*)[4])matrixView;
    E04Vec3 temporary;

    temporary.x = -D_80220610;
    temporary.y = -D_80220614;
    temporary.z = -D_80220618;
    e04_c230_inline(&temporary, matrix);
}

void func_0026C4EC(void *actor, void *outputView)
{
    E04Vec3 *output = (E04Vec3 *)outputView;
    int flag8 = battle_actor_is_side_one(actor);

    if (flag8 != battle_actor_has_flag_5(actor)) {
        output->x = 1.0f;
    } else {
        output->x = -1.0f;
    }
    output->y = 0.0f;
    output->z = 0.0f;
}

static __inline__ void e04_flag_vector(void *actor, E04Vec3 *output)
{
    int flag8 = battle_actor_is_side_one(actor);

    if (flag8 != battle_actor_has_flag_5(actor)) {
        output->x = 1.0f;
    } else {
        output->x = -1.0f;
    }
    output->y = 0.0f;
    output->z = 0.0f;
}

void func_0026C55C(void *actor, void *matrixView)
{
    float (*matrix)[4] = (float (*)[4])matrixView;
    E04Vec3 temporary;

    e04_flag_vector(actor, &temporary);
    e04_c230_inline(&temporary, matrix);
}

static __inline__ void e04_c310_inline(E04Vec3 *vector, float matrix[4][4])
{
    E04Vec3 temporary;

    temporary.x = -vector->x;
    temporary.y = -vector->y;
    temporary.z = -vector->z;
    e04_c230_inline(&temporary, matrix);
}

void func_0026C684(void *actor, void *matrixView)
{
    float (*matrix)[4] = (float (*)[4])matrixView;
    E04Vec3 temporary;

    e04_flag_vector(actor, &temporary);
    e04_c310_inline(&temporary, matrix);
}

void func_0026C7C4(void *object, void *outputView)
{
    E04Vec3 *output = (E04Vec3 *)outputView;
    output->x = (float)func_0025F770(object);
    output->z = (float)func_0025F7C0(object);
    output->y = (float)func_0025F798(object);
}

void func_0026C834(unsigned int actor_index, void *outputView)
{
    E04Vec3 *output = (E04Vec3 *)outputView;
    void *actor = battle_roster_lookup_actor(actor_index);

    output->x = (float)func_0025F770(actor);
    output->z = (float)func_0025F7C0(actor);
    output->y = (float)func_0025F798(actor);
}

void func_0026C8AC(void **objects, unsigned int value)
{
    unsigned int i;

    for (i = 0; i < 3; i++) {
        if (objects[i] != 0) {
            func_001F0E64(
                (Func001F0E64Record *)((unsigned char *)objects[i] + 0x44),
                value);
        }
    }
}

void func_0026C90C(unsigned int actor_index, unsigned int value)
{
    void **primary_children = battle_roster_lookup_actor(actor_index);
    unsigned int child_index;

    for (child_index = 0; child_index < 3; child_index++) {
        if (primary_children[child_index] != 0) {
            func_001F0E64(
                (Func001F0E64Record *)((unsigned char *)primary_children[child_index] + 0x44),
                value);
        }
    }
}

void func_0026C970(void **objects, void *destination)
{
    func_00023460((unsigned char *)objects[0] + 0x44, destination, 0x50);
}

void func_0026C994(unsigned int actor_index, void *destination)
{
    void **primary_children = battle_roster_lookup_actor(actor_index);

    func_00023460((unsigned char *)primary_children[0] + 0x44, destination, 0x50);
}

void func_0026C9CC(int count, float *a, float *b, float *output)
{
    void *allocation;
    float *h;
    float *d;
    int i;

    /* In the accepted placement, each guard jumps to its own instruction. */
    if (count < 3) {
        for (;;) {
        }
    }
    allocation = func_00001330((unsigned int)count * 8);
    if (allocation == 0) {
        for (;;) {
        }
    }
    h = allocation;
    d = (float *)allocation + count;
    output[0] = 0.0f;
    output[count - 1] = 0.0f;
    for (i = 0; i < count - 1; i++) {
        h[i] = a[i + 1] - a[i];
        d[i + 1] = (b[i + 1] - b[i]) / h[i];
    }
    output[1] = d[2] - d[1] - h[0] * output[0];
    d[1] = 2.0f * (a[2] - a[0]);
    for (i = 1; i < count - 2; i++) {
        float ratio = h[i] / d[i];

        output[i + 1] = d[i + 2] - d[i + 1] - output[i] * ratio;
        d[i + 1] = 2.0f * (a[i + 2] - a[i]) - h[i] * ratio;
    }
    /* The retail body contains both this subtraction and the backward pass. */
    output[count - 2] -= h[count - 2] * output[count - 1];
    for (i = count - 2; i > 0; i--) {
        output[i] = (output[i] - h[i] * output[i + 1]) / d[i];
    }
    func_000016C4(allocation);
}

float func_0026CBDC(float value, int count, float *a, float *b, float *c)
{
    int lower = 0;
    int upper = count - 1;
    int middle;
    float offset;
    float width;

    while (lower < upper) {
        middle = (lower + upper) / 2;
        if (a[middle] < value) {
            lower = middle + 1;
        } else {
            upper = middle;
        }
    }
    lower -= lower > 0;
    offset = value - a[lower];
    width = a[lower + 1] - a[lower];
    return (((c[lower + 1] - c[lower]) * offset / width
             + 3.0f * c[lower]) * offset
            + ((b[lower + 1] - b[lower]) / width
               - (2.0f * c[lower] + c[lower + 1]) * width)) * offset
           + b[lower];
}

void func_0026CCB4(float first, float second, float third, int value)
{
    unsigned int inverse = 255u - (unsigned int)value;

    D_801D06F0 = first;
    D_801D0740 = second;
    D_801D0764 = third;
    D_801D0820 = value;
    D_801D071C = inverse;
}
