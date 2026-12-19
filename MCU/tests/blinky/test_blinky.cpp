/**
 * @file    test_blinky.cpp
 * @brief   Unit tests for apps/blinky: blinky_init() and blinky_run().
 *
 * The BSP LED API is mocked (fakes/stm32mp15xx_disco.h); the blink pattern comes from the
 * real libs/heartbeat, so these tests check the LED7 1 s ON / 1 s OFF behaviour end to end.
 */
#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include "blinky.h"
#include "stm32mp15xx_disco.h"

using ::testing::InSequence;
using ::testing::Return;
using ::testing::StrictMock;

/*************************************************************************************************
 *                 Mocks
 ************************************************************************************************/
class BspMock
{
public:
    MOCK_METHOD(int32_t, BSP_LED_Init, (Led_TypeDef led));
    MOCK_METHOD(int32_t, BSP_LED_On, (Led_TypeDef led));
    MOCK_METHOD(int32_t, BSP_LED_Off, (Led_TypeDef led));
};

static BspMock *g_bsp = nullptr;

extern "C" int32_t BSP_LED_Init(Led_TypeDef led) { return g_bsp->BSP_LED_Init(led); }
extern "C" int32_t BSP_LED_On(Led_TypeDef led) { return g_bsp->BSP_LED_On(led); }
extern "C" int32_t BSP_LED_Off(Led_TypeDef led) { return g_bsp->BSP_LED_Off(led); }

/*************************************************************************************************
 *                 Fixture
 ************************************************************************************************/
class BlinkyTest : public ::testing::Test
{
protected:
    void SetUp() override { g_bsp = &bsp; }
    void TearDown() override { g_bsp = nullptr; }

    /* Successful init: the blink pattern starts in the ON phase at t = 0 ms. */
    void InitOk()
    {
        EXPECT_CALL(bsp, BSP_LED_Init(LED7)).WillOnce(Return(BSP_ERROR_NONE));
        ASSERT_TRUE(blinky_init());
    }

    StrictMock<BspMock> bsp;
};

/*************************************************************************************************
 *                 blinky_init
 ************************************************************************************************/
TEST_F(BlinkyTest, InitSucceedsWhenLed7InitSucceeds)
{
    EXPECT_CALL(bsp, BSP_LED_Init(LED7)).WillOnce(Return(BSP_ERROR_NONE));

    EXPECT_TRUE(blinky_init());
}

TEST_F(BlinkyTest, InitFailsWhenLed7InitFails)
{
    EXPECT_CALL(bsp, BSP_LED_Init(LED7)).WillOnce(Return(BSP_ERROR_WRONG_PARAM));

    EXPECT_FALSE(blinky_init());
}

TEST_F(BlinkyTest, InitDoesNotDriveTheLed)
{
    /* StrictMock: any BSP_LED_On/Off call during init fails the test. */
    InitOk();
}

/*************************************************************************************************
 *                 blinky_run
 ************************************************************************************************/
TEST_F(BlinkyTest, RunTurnsLed7OnDuringFirstSecond)
{
    InitOk();
    EXPECT_CALL(bsp, BSP_LED_On(LED7)).Times(2).WillRepeatedly(Return(BSP_ERROR_NONE));

    blinky_run(0U);
    blinky_run(999U);
}

TEST_F(BlinkyTest, RunTurnsLed7OffDuringSecondSecond)
{
    InitOk();
    EXPECT_CALL(bsp, BSP_LED_Off(LED7)).Times(2).WillRepeatedly(Return(BSP_ERROR_NONE));

    blinky_run(1000U);
    blinky_run(1999U);
}

TEST_F(BlinkyTest, RunTogglesLed7EverySecond)
{
    InitOk();
    {
        InSequence seq;
        EXPECT_CALL(bsp, BSP_LED_On(LED7)).WillOnce(Return(BSP_ERROR_NONE));
        EXPECT_CALL(bsp, BSP_LED_Off(LED7)).WillOnce(Return(BSP_ERROR_NONE));
        EXPECT_CALL(bsp, BSP_LED_On(LED7)).WillOnce(Return(BSP_ERROR_NONE));
        EXPECT_CALL(bsp, BSP_LED_Off(LED7)).WillOnce(Return(BSP_ERROR_NONE));
    }

    /* Called from the 1000 ms task. */
    blinky_run(0U);
    blinky_run(1000U);
    blinky_run(2000U);
    blinky_run(3000U);
}

TEST_F(BlinkyTest, RunIgnoresLedDriverErrors)
{
    InitOk();
    EXPECT_CALL(bsp, BSP_LED_On(LED7)).WillOnce(Return(BSP_ERROR_WRONG_PARAM));

    blinky_run(0U); /* must not crash or retry */
}
