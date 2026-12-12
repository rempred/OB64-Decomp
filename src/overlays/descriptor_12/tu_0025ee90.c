#include "game/effect_math_e04.h"

typedef struct {
    float x;
    float y;
    float z;
} E04Vec3;

extern float sqrtf(float);
extern void func_00028C40(float matrix[4][4]);
extern float __builtin_sqrtf(float value);

void func_0025EE90(void *sourceView, float scale, void *resultView)
{
    float *source = (float *)sourceView;
    float *result = (float *)resultView;
    float temporary[3];
    int i;

    for (i = 0; i < 3; i++) {
        temporary[i] = source[i] * scale;
    }
    for (i--; i >= 0; i--) {
        result[i] = temporary[i];
    }
}

void func_0025EEF8(void *leftView, void *rightView, void *resultView)
{
    float *left = (float *)leftView;
    float *right = (float *)rightView;
    float *result = (float *)resultView;
    float temporary[3];

    temporary[0] = left[1] * right[2] - left[2] * right[1];
    temporary[1] = left[2] * right[0] - left[0] * right[2];
    temporary[2] = left[0] * right[1] - left[1] * right[0];
    result[0] = temporary[0];
    result[1] = temporary[1];
    result[2] = temporary[2];
}

float func_0025EF78(void *vectorView)
{
    float *vector = (float *)vectorView;
    return __builtin_sqrtf(vector[0] * vector[0]
                         + vector[1] * vector[1]
                         + vector[2] * vector[2]);
}

void func_0025EFC8(void *vector)
{
    float inverse;

    /* A local copy of the parameter changes KMC's save
     * scheduling around the possible sqrtf call. */
    inverse = 1.0f / __builtin_sqrtf(((E04Vec3 *)vector)->x * ((E04Vec3 *)vector)->x
                                  + ((E04Vec3 *)vector)->y * ((E04Vec3 *)vector)->y
                                  + ((E04Vec3 *)vector)->z * ((E04Vec3 *)vector)->z);
    ((E04Vec3 *)vector)->x *= inverse;
    ((E04Vec3 *)vector)->y *= inverse;
    ((E04Vec3 *)vector)->z *= inverse;
}

void func_0025F058(void *sourceView, void *resultView)
{
    float *source = (float *)sourceView;
    float *result = (float *)resultView;
    int i;

    for (i = 0; i < 16; i++) {
        result[i] = source[i];
    }
}

void func_0025F080(void *scaleView, void *matrixView, void *resultView)
{
    float *scale = (float *)scaleView;
    float (*matrix)[4] = (float (*)[4])matrixView;
    float *result = (float *)resultView;
    float temporary[4][4];
    int row;
    int column;
    int i;

    for (row = 0; row < 3; row++) {
        for (column = 0; column < 4; column++) {
            if (column != 3) {
                temporary[row][column] = matrix[row][column] * scale[row];
            } else {
                temporary[row][column] = matrix[row][column];
            }
        }
    }
    for (column = 0; column < 4; column++) {
        temporary[3][column] = matrix[3][column];
    }
    for (i = 0; i < 16; i++) {
        result[i] = ((float *)temporary)[i];
    }
}

void func_0025F150(void *matrixView, void *valuesView)
{
    float (*matrix)[4] = (float (*)[4])matrixView;
    float *values = (float *)valuesView;
    int i;

    for (i = 0; i < 3; i++) {
        matrix[3][i] = values[i];
    }
}

void func_0025F178(void *thirdView, void *firstView, void *secondView, void *matrixView)
{
    E04Vec3 *third = (E04Vec3 *)thirdView;
    E04Vec3 *first = (E04Vec3 *)firstView;
    E04Vec3 *second = (E04Vec3 *)secondView;
    float (*matrix)[4] = (float (*)[4])matrixView;
    float first_inverse;
    float second_inverse;
    float third_inverse;

    first_inverse = 1.0f / __builtin_sqrtf(first->x * first->x
                                  + first->y * first->y
                                  + first->z * first->z);
    first->x *= first_inverse;
    first->y *= first_inverse;
    first->z *= first_inverse;

    second_inverse = 1.0f / __builtin_sqrtf(second->x * second->x
                                  + second->y * second->y
                                  + second->z * second->z);
    second->x *= second_inverse;
    second->y *= second_inverse;
    second->z *= second_inverse;

    third_inverse = 1.0f / __builtin_sqrtf(third->x * third->x
                                  + third->y * third->y
                                  + third->z * third->z);
    third->x *= third_inverse;
    third->y *= third_inverse;
    third->z *= third_inverse;

    func_00028C40(matrix);
    matrix[0][0] = first->x;
    matrix[0][1] = first->y;
    matrix[0][2] = first->z;
    matrix[1][0] = second->x;
    matrix[1][1] = second->y;
    matrix[1][2] = second->z;
    matrix[2][0] = third->x;
    matrix[2][1] = third->y;
    matrix[2][2] = third->z;
}

void func_0025F350(void *firstView, void *secondView, void *matrixView)
{
    E04Vec3 *first = (E04Vec3 *)firstView;
    E04Vec3 *second = (E04Vec3 *)secondView;
    float (*matrix)[4] = (float (*)[4])matrixView;
    E04Vec3 third;
    E04Vec3 temporary;
    float old_x;

    temporary.x = first->y * second->z - first->z * second->y;
    temporary.y = first->z * second->x - first->x * second->z;
    temporary.z = first->x * second->y - first->y * second->x;
    third.y = temporary.y;
    third.z = temporary.z;
    old_x = temporary.x;

    temporary.x = third.y * first->z - third.z * first->y;
    third.x = old_x;
    temporary.y = third.z * first->x - third.x * first->z;
    temporary.z = third.x * first->y - third.y * first->x;
    second->x = temporary.x;
    second->y = temporary.y;
    second->z = temporary.z;

    func_0025F178(first, second, &third, matrix);
}

void func_0025F438(void *firstView, void *secondView, void *matrixView)
{
    E04Vec3 *first = (E04Vec3 *)firstView;
    E04Vec3 *second = (E04Vec3 *)secondView;
    float (*matrix)[4] = (float (*)[4])matrixView;
    E04Vec3 third;
    E04Vec3 temporary;
    float old_x;
    float y_product;

    temporary.x = first->y * second->z - first->z * second->y;
    temporary.y = first->z * second->x - first->x * second->z;
    temporary.z = first->x * second->y - first->y * second->x;
    third.y = temporary.y;
    third.z = temporary.z;
    old_x = temporary.x;

    temporary.x = second->y * third.z - second->z * third.y;
    y_product = second->z * old_x;
    third.x = old_x;
    temporary.y = y_product - second->x * third.z;
    temporary.z = second->x * third.y - second->y * third.x;
    first->x = temporary.x;
    first->y = temporary.y;
    first->z = temporary.z;

    func_0025F178(&third, first, second, matrix);
}

void func_0025F530(void *firstView, void *secondView, void *matrixView)
{
    E04Vec3 *first = (E04Vec3 *)firstView;
    E04Vec3 *second = (E04Vec3 *)secondView;
    float (*matrix)[4] = (float (*)[4])matrixView;
    E04Vec3 third;
    E04Vec3 temporary;
    float old_x;
    float y_product;

    temporary.x = second->y * first->z - second->z * first->y;
    temporary.y = second->z * first->x - second->x * first->z;
    temporary.z = second->x * first->y - second->y * first->x;
    third.y = temporary.y;
    third.z = temporary.z;
    old_x = temporary.x;

    temporary.x = first->y * third.z - first->z * third.y;
    y_product = first->z * old_x;
    third.x = old_x;
    temporary.y = y_product - first->x * third.z;
    temporary.z = first->x * third.y - first->y * third.x;
    second->x = temporary.x;
    second->y = temporary.y;
    second->z = temporary.z;

    func_0025F178(first, &third, second, matrix);
}

void func_0025F620(void *matrixView, void *vectorView, void *resultView)
{
    float (*matrix)[4] = (float (*)[4])matrixView;
    float *vector = (float *)vectorView;
    float *result = (float *)resultView;
    float temporary[4];
    int column;
    int row;

    for (column = 0; column < 4; column++) {
        temporary[column] = 0.0f;
        for (row = 0; row < 4; row++) {
            temporary[column] += matrix[row][column] * vector[row];
        }
    }
    for (row = 0; row < 4; row++) {
        result[row] = temporary[row];
    }
}
