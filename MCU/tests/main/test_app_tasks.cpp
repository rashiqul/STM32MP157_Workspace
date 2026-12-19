/**
 * @file    test_app_tasks.cpp
 * @brief   Unit tests for platform/stm32mp157d-dk1/src/app_tasks.c: app_init() and the
 *          periodic task hooks.
 *
 * The feature modules (blinky, sampler) and the FreeRTOS tick (fakes/task.h) are mocked;
 * StrictMock makes any call a hook should not make fail the test.
 */
#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include "app_tasks.h"
#include "blinky.h"
#include "rtos/scheduler.h"
#include "sampler.h"
#include "task.h"

using ::testing::Return;
using ::testing::StrictMock;

/*************************************************************************************************
 *                 Mocks
 ************************************************************************************************/
class AppDepsMock
{
public:
    MOCK_METHOD(bool, blinky_init, ());
    MOCK_METHOD(void, blinky_run, (uint32_t now_ms));
    MOCK_METHOD(bool, sampler_init, ());
    MOCK_METHOD(void, sampler_run, (uint32_t now_ms));
    MOCK_METHOD(TickType_t, xTaskGetTickCount, ());
};

static AppDepsMock *g_deps = nullptr;

extern "C" bool blinky_init(void) { return g_deps->blinky_init(); }
extern "C" void blinky_run(uint32_t now_ms) { g_deps->blinky_run(now_ms); }
extern "C" bool sampler_init(void) { return g_deps->sampler_init(); }
extern "C" void sampler_run(uint32_t now_ms) { g_deps->sampler_run(now_ms); }
extern "C" TickType_t xTaskGetTickCount(void) { return g_deps->xTaskGetTickCount(); }

/*************************************************************************************************
 *                 Fixture
 ************************************************************************************************/
class AppTasksTest : public ::testing::Test
{
protected:
    void SetUp() override { g_deps = &deps; }
    void TearDown() override { g_deps = nullptr; }

    StrictMock<AppDepsMock> deps;
};

/*************************************************************************************************
 *                 app_init
 ************************************************************************************************/
TEST_F(AppTasksTest, InitSucceedsWhenAllModulesInitialize)
{
    EXPECT_CALL(deps, blinky_init()).WillOnce(Return(true));
    EXPECT_CALL(deps, sampler_init()).WillOnce(Return(true));

    EXPECT_TRUE(app_init());
}

TEST_F(AppTasksTest, InitFailsWhenBlinkyFails)
{
    EXPECT_CALL(deps, blinky_init()).WillOnce(Return(false));
    EXPECT_CALL(deps, sampler_init()).WillOnce(Return(true)); /* still initialized */

    EXPECT_FALSE(app_init());
}

TEST_F(AppTasksTest, InitFailsWhenSamplerFails)
{
    EXPECT_CALL(deps, blinky_init()).WillOnce(Return(true));
    EXPECT_CALL(deps, sampler_init()).WillOnce(Return(false));

    EXPECT_FALSE(app_init());
}

TEST_F(AppTasksTest, InitFailsWhenAllModulesFail)
{
    EXPECT_CALL(deps, blinky_init()).WillOnce(Return(false));
    EXPECT_CALL(deps, sampler_init()).WillOnce(Return(false));

    EXPECT_FALSE(app_init());
}

/*************************************************************************************************
 *                 Periodic task hooks
 ************************************************************************************************/
TEST_F(AppTasksTest, Task1msDoesNothing)
{
    app_task_1ms();
}

TEST_F(AppTasksTest, Task20msDoesNothing)
{
    app_task_20ms();
}

TEST_F(AppTasksTest, Task100msRunsSamplerWithCurrentTime)
{
    EXPECT_CALL(deps, xTaskGetTickCount()).WillOnce(Return(4200U));
    EXPECT_CALL(deps, sampler_run(4200U)); /* 1 tick = 1 ms */

    app_task_100ms();
}

TEST_F(AppTasksTest, Task1000msRunsBlinkyWithCurrentTime)
{
    EXPECT_CALL(deps, xTaskGetTickCount()).WillOnce(Return(73000U));
    EXPECT_CALL(deps, blinky_run(73000U));

    app_task_1000ms();
}

TEST_F(AppTasksTest, TaskHooksPassTimeAcrossTickWrapAround)
{
    EXPECT_CALL(deps, xTaskGetTickCount()).WillOnce(Return(UINT32_MAX));
    EXPECT_CALL(deps, sampler_run(UINT32_MAX));

    app_task_100ms();
}
