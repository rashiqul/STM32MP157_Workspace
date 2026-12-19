/**
 * @file    test_sampler.cpp
 * @brief   Unit tests for apps/sampler: sampler_init() and sampler_run().
 *
 * OpenAMP and VIRT_UART are mocked (fakes/openamp.h, fakes/virt_uart.h). The frame the
 * sampler sends is decoded through a copy of its packed layout (SamplerFrame below);
 * keep the two in step until the layout moves to a shared header.
 *
 * sampler.c keeps its handle and sequence counter in static storage, so state carries over
 * between tests: tests compare frames with each other, not with absolute sequence numbers.
 */
#include <cstring>
#include <vector>

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include "openamp.h"
#include "sampler.h"
#include "virt_uart.h"

using ::testing::_;
using ::testing::DoAll;
using ::testing::InSequence;
using ::testing::IsNull;
using ::testing::NotNull;
using ::testing::Return;
using ::testing::SaveArg;
using ::testing::StrictMock;

/*************************************************************************************************
 *                 Frame layout (copy of frame_t in sampler.c)
 ************************************************************************************************/
struct __attribute__((packed)) SamplerFrame
{
    uint16_t magic;
    uint8_t version;
    uint8_t count;
    uint32_t seq;
    uint32_t mcu_tick_ms;
    int16_t values[16];
};
static_assert(sizeof(SamplerFrame) == 44, "frame layout changed");

/*************************************************************************************************
 *                 Mocks
 ************************************************************************************************/
using RxCallback = void (*)(VIRT_UART_HandleTypeDef *);

class OpenAmpMock
{
public:
    MOCK_METHOD(int, MX_OPENAMP_Init, (int role, rpmsg_ns_bind_cb ns_bind_cb));
    MOCK_METHOD(void, OPENAMP_check_for_message, ());
    MOCK_METHOD(unsigned int, is_rpmsg_ept_ready, (struct rpmsg_endpoint * ept));
    MOCK_METHOD(VIRT_UART_StatusTypeDef, VIRT_UART_Init, (VIRT_UART_HandleTypeDef * huart));
    MOCK_METHOD(VIRT_UART_StatusTypeDef, VIRT_UART_RegisterCallback,
                (VIRT_UART_HandleTypeDef * huart, VIRT_UART_CallbackIDTypeDef id, RxCallback cb));
    MOCK_METHOD(VIRT_UART_StatusTypeDef, VIRT_UART_Transmit,
                (VIRT_UART_HandleTypeDef * huart, const void *data, uint16_t size));
};

static OpenAmpMock *g_amp = nullptr;

extern "C" int MX_OPENAMP_Init(int role, rpmsg_ns_bind_cb ns_bind_cb)
{
    return g_amp->MX_OPENAMP_Init(role, ns_bind_cb);
}
extern "C" void OPENAMP_check_for_message(void) { g_amp->OPENAMP_check_for_message(); }
extern "C" unsigned int is_rpmsg_ept_ready(struct rpmsg_endpoint *ept)
{
    return g_amp->is_rpmsg_ept_ready(ept);
}
extern "C" VIRT_UART_StatusTypeDef VIRT_UART_Init(VIRT_UART_HandleTypeDef *huart)
{
    return g_amp->VIRT_UART_Init(huart);
}
extern "C" VIRT_UART_StatusTypeDef VIRT_UART_RegisterCallback(VIRT_UART_HandleTypeDef *huart,
                                                              VIRT_UART_CallbackIDTypeDef id,
                                                              RxCallback cb)
{
    return g_amp->VIRT_UART_RegisterCallback(huart, id, cb);
}
extern "C" VIRT_UART_StatusTypeDef VIRT_UART_Transmit(VIRT_UART_HandleTypeDef *huart,
                                                      const void *data, uint16_t size)
{
    return g_amp->VIRT_UART_Transmit(huart, data, size);
}

/*************************************************************************************************
 *                 Fixture
 ************************************************************************************************/
class SamplerTest : public ::testing::Test
{
protected:
    void SetUp() override { g_amp = &amp; }
    void TearDown() override { g_amp = nullptr; }

    /* Successful sampler_init(); remembers the VIRT_UART handle and RX callback it used. */
    void InitOk()
    {
        EXPECT_CALL(amp, MX_OPENAMP_Init(RPMSG_REMOTE, IsNull())).WillOnce(Return(0));
        EXPECT_CALL(amp, VIRT_UART_Init(NotNull()))
            .WillOnce(DoAll(SaveArg<0>(&huart), Return(VIRT_UART_OK)));
        EXPECT_CALL(amp, VIRT_UART_RegisterCallback(_, VIRT_UART_RXCPLT_CB_ID, NotNull()))
            .WillOnce(DoAll(SaveArg<2>(&rx_cb), Return(VIRT_UART_OK)));
        ASSERT_TRUE(sampler_init());
    }

    /* One sampler_run() with the endpoint ready; returns the frame it transmitted. */
    SamplerFrame RunAndCaptureFrame(uint32_t now_ms)
    {
        std::vector<uint8_t> sent;
        EXPECT_CALL(amp, OPENAMP_check_for_message());
        EXPECT_CALL(amp, is_rpmsg_ept_ready(&huart->ept)).WillOnce(Return(1U));
        EXPECT_CALL(amp, VIRT_UART_Transmit(huart, NotNull(), _))
            .WillOnce([&sent](VIRT_UART_HandleTypeDef *, const void *data, uint16_t size) {
                const auto *bytes = static_cast<const uint8_t *>(data);
                sent.assign(bytes, bytes + size);
                return VIRT_UART_OK;
            });

        sampler_run(now_ms);

        SamplerFrame frame{};
        EXPECT_EQ(sent.size(), sizeof(frame));
        std::memcpy(&frame, sent.data(), std::min(sent.size(), sizeof(frame)));
        return frame;
    }

    StrictMock<OpenAmpMock> amp;
    VIRT_UART_HandleTypeDef *huart = nullptr;
    RxCallback rx_cb = nullptr;
};

/*************************************************************************************************
 *                 sampler_init
 ************************************************************************************************/
TEST_F(SamplerTest, InitStartsOpenAmpThenVirtUartThenRegistersRxCallback)
{
    InSequence seq;
    VIRT_UART_HandleTypeDef *init_handle = nullptr;
    EXPECT_CALL(amp, MX_OPENAMP_Init(RPMSG_REMOTE, IsNull())).WillOnce(Return(0));
    EXPECT_CALL(amp, VIRT_UART_Init(NotNull()))
        .WillOnce(DoAll(SaveArg<0>(&init_handle), Return(VIRT_UART_OK)));
    EXPECT_CALL(amp, VIRT_UART_RegisterCallback(_, VIRT_UART_RXCPLT_CB_ID, NotNull()))
        .WillOnce([&init_handle](VIRT_UART_HandleTypeDef *h, VIRT_UART_CallbackIDTypeDef,
                                 RxCallback) {
            EXPECT_EQ(h, init_handle); /* callback registered on the handle just initialised */
            return VIRT_UART_OK;
        });

    EXPECT_TRUE(sampler_init());
}

TEST_F(SamplerTest, InitFailsWhenOpenAmpInitFails)
{
    EXPECT_CALL(amp, MX_OPENAMP_Init(RPMSG_REMOTE, IsNull())).WillOnce(Return(-1));
    /* StrictMock: VIRT_UART must not be touched after OpenAMP failed. */

    EXPECT_FALSE(sampler_init());
}

TEST_F(SamplerTest, InitFailsWhenVirtUartInitFails)
{
    EXPECT_CALL(amp, MX_OPENAMP_Init(RPMSG_REMOTE, IsNull())).WillOnce(Return(0));
    EXPECT_CALL(amp, VIRT_UART_Init(NotNull())).WillOnce(Return(VIRT_UART_ERROR));

    EXPECT_FALSE(sampler_init());
}

TEST_F(SamplerTest, InitFailsWhenRxCallbackRegistrationFails)
{
    EXPECT_CALL(amp, MX_OPENAMP_Init(RPMSG_REMOTE, IsNull())).WillOnce(Return(0));
    EXPECT_CALL(amp, VIRT_UART_Init(NotNull())).WillOnce(Return(VIRT_UART_OK));
    EXPECT_CALL(amp, VIRT_UART_RegisterCallback(_, VIRT_UART_RXCPLT_CB_ID, NotNull()))
        .WillOnce(Return(VIRT_UART_ERROR));

    EXPECT_FALSE(sampler_init());
}

TEST_F(SamplerTest, RxCallbackAcceptsLinuxFirstMessage)
{
    InitOk();
    ASSERT_NE(rx_cb, nullptr);

    rx_cb(huart); /* Linux's first write: must be accepted without side effects */
}

/*************************************************************************************************
 *                 sampler_run
 ************************************************************************************************/
TEST_F(SamplerTest, RunPollsRpmsgBeforeCheckingTheEndpoint)
{
    InitOk();
    InSequence seq;
    EXPECT_CALL(amp, OPENAMP_check_for_message());
    EXPECT_CALL(amp, is_rpmsg_ept_ready(&huart->ept)).WillOnce(Return(0U));

    sampler_run(100U);
}

TEST_F(SamplerTest, RunSendsNothingUntilLinuxHasWritten)
{
    InitOk();
    EXPECT_CALL(amp, OPENAMP_check_for_message()).Times(3);
    EXPECT_CALL(amp, is_rpmsg_ept_ready(&huart->ept)).Times(3).WillRepeatedly(Return(0U));
    /* StrictMock: any VIRT_UART_Transmit fails the test. */

    sampler_run(100U);
    sampler_run(200U);
    sampler_run(300U);
}

TEST_F(SamplerTest, RunSendsOneFrameWithHeaderAndTimestamp)
{
    InitOk();

    const SamplerFrame frame = RunAndCaptureFrame(12345U);

    EXPECT_EQ(frame.magic, 0xA55A);
    EXPECT_EQ(frame.version, 1U);
    EXPECT_EQ(frame.count, 2U);
    EXPECT_EQ(frame.mcu_tick_ms, 12345U);
}

TEST_F(SamplerTest, RunIncrementsSequenceByOnePerFrame)
{
    InitOk();

    const SamplerFrame first = RunAndCaptureFrame(100U);
    const SamplerFrame second = RunAndCaptureFrame(200U);

    EXPECT_EQ(second.seq, first.seq + 1U);
}

TEST_F(SamplerTest, RunDoesNotAdvanceSequenceWhenNothingIsSent)
{
    InitOk();
    const SamplerFrame before = RunAndCaptureFrame(100U);

    EXPECT_CALL(amp, OPENAMP_check_for_message());
    EXPECT_CALL(amp, is_rpmsg_ept_ready(&huart->ept)).WillOnce(Return(0U));
    sampler_run(200U);

    const SamplerFrame after = RunAndCaptureFrame(300U);
    EXPECT_EQ(after.seq, before.seq + 1U);
}

TEST_F(SamplerTest, RunFirstValueCountsUpByOnePerFrame)
{
    InitOk();

    const SamplerFrame first = RunAndCaptureFrame(100U);
    const SamplerFrame second = RunAndCaptureFrame(200U);

    EXPECT_EQ(second.values[0], first.values[0] + 1);
}

TEST_F(SamplerTest, RunLeavesValuesPastCountZero)
{
    InitOk();

    /* Several frames, so a waveform that starts at 0 has moved away from it. */
    SamplerFrame frame{};
    for (uint32_t i = 0U; i < 10U; i++)
    {
        frame = RunAndCaptureFrame(100U * i);
    }

    for (size_t i = frame.count; i < 16U; i++)
    {
        EXPECT_EQ(frame.values[i], 0) << "values[" << i << "] is past count = " << +frame.count;
    }
}

TEST_F(SamplerTest, RunIgnoresTransmitErrors)
{
    InitOk();
    EXPECT_CALL(amp, OPENAMP_check_for_message());
    EXPECT_CALL(amp, is_rpmsg_ept_ready(&huart->ept)).WillOnce(Return(1U));
    EXPECT_CALL(amp, VIRT_UART_Transmit(huart, NotNull(), sizeof(SamplerFrame)))
        .WillOnce(Return(VIRT_UART_ERROR));

    sampler_run(100U); /* must not crash or retry */
}
