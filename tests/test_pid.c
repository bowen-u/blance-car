#include <assert.h>
#include <math.h>
#include <stdio.h>

#include "PID.h"

static void AssertFloatEqual(float actual, float expected)
{
    assert(fabsf(actual - expected) < 0.0001f);
}

int main(void)
{
    PID_t pid =
    {
        .Kp = 1.0f,
        .Ki = 0.0f,
        .Kd = 0.0f,
        .OutMax = 100.0f,
        .OutMin = -100.0f,
        .OutOffset = 0.0f,
        .ErrorIntMax = 100.0f,
        .ErrorIntMin = -100.0f
    };

    PID_Init(&pid);

    pid.Target = 0.0f;
    pid.Actual = 10.0f;
    PID_Update(&pid);

    AssertFloatEqual(pid.Error0, -10.0f);
    AssertFloatEqual(pid.Out, -10.0f);

    pid.Actual = 5.0f;
    PID_Update(&pid);

    AssertFloatEqual(pid.Error0, -5.0f);
    AssertFloatEqual(pid.Out, -5.0f);

    pid.Actual = 2.0f;
    PID_Update(&pid);

    AssertFloatEqual(pid.Error0, -2.0f);
    AssertFloatEqual(pid.Out, -2.0f);

    printf("test_pure_p: PASS\n");
    return 0;
}
