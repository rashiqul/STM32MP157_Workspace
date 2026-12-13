#include <gtest/gtest.h>

#include "heartbeat/heartbeat.h"

TEST(Heartbeat, InitRejectsInvalidArguments)
{
    heartbeat_t hb{};
    EXPECT_FALSE(heartbeat_init(nullptr, 100, 100, 0));
    EXPECT_FALSE(heartbeat_init(&hb, 0, 0, 0));
    EXPECT_FALSE(heartbeat_update(nullptr, 0));
}

TEST(Heartbeat, TogglesAtPhaseBoundaries)
{
    heartbeat_t hb{};
    ASSERT_TRUE(heartbeat_init(&hb, 100, 400, 0));
    EXPECT_TRUE(heartbeat_update(&hb, 0));
    EXPECT_TRUE(heartbeat_update(&hb, 99));
    EXPECT_FALSE(heartbeat_update(&hb, 100));
    EXPECT_FALSE(heartbeat_update(&hb, 499));
    EXPECT_TRUE(heartbeat_update(&hb, 500));
}

TEST(Heartbeat, CatchesUpAfterLongGap)
{
    heartbeat_t hb{};
    ASSERT_TRUE(heartbeat_init(&hb, 100, 100, 0));
    EXPECT_TRUE(heartbeat_update(&hb, 1050)); /* 10 full phases elapsed -> on again */
    EXPECT_FALSE(heartbeat_update(&hb, 1100));
}

TEST(Heartbeat, SurvivesTickWrapAround)
{
    heartbeat_t hb{};
    ASSERT_TRUE(heartbeat_init(&hb, 100, 100, UINT32_MAX - 49U));
    EXPECT_TRUE(heartbeat_update(&hb, UINT32_MAX));
    EXPECT_FALSE(heartbeat_update(&hb, 50U)); /* 100 ms after start, across the wrap */
}

TEST(Heartbeat, ConstantOutputs)
{
    heartbeat_t hb{};
    ASSERT_TRUE(heartbeat_init(&hb, 100, 0, 0));
    EXPECT_TRUE(heartbeat_update(&hb, 12345));
    ASSERT_TRUE(heartbeat_init(&hb, 0, 100, 0));
    EXPECT_FALSE(heartbeat_update(&hb, 12345));
}
