/**
 * @file    test_main.cpp
 * @brief   Unit tests for main() in platform/stm32mp157d-dk1/src/main.c.
 *
 * Everything main() calls is mocked or stubbed: the HAL (fakes/stm32mp1xx_hal.h),
 * app_init() and scheduler_start(). main.c is compiled with -Dmain=firmware_main (gtest
 * owns main) and -fexceptions, because main() never returns: the stubs leave it by
 * throwing.
 *   scheduler_start()  throws SchedulerStarted  -> main() reached the end of its start-up
 *   __disable_irq()    throws ErrorHandlerTrap  -> main() ended in Error_Handler()
 */
#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include "app_tasks.h"
#include "main.h"
#include "rtos/scheduler.h"

using ::testing::_;
using ::testing::Field;
using ::testing::InSequence;
using ::testing::NiceMock;
using ::testing::Return;

extern "C" int firmware_main(void);
extern "C" IPCC_HandleTypeDef hipcc;

struct SchedulerStarted
{
};
struct ErrorHandlerTrap
{
};

/*************************************************************************************************
 *                 Mocks
 ************************************************************************************************/
class MainDepsMock
{
public:
    /* HAL */
    MOCK_METHOD(HAL_StatusTypeDef, HAL_Init, ());
    MOCK_METHOD(bool, is_engineering_boot_mode, ());
    MOCK_METHOD(HAL_StatusTypeDef, HAL_RCC_DeInit, ());
    MOCK_METHOD(HAL_StatusTypeDef, HAL_RCC_OscConfig, (RCC_OscInitTypeDef * osc));
    MOCK_METHOD(HAL_StatusTypeDef, HAL_RCC_ClockConfig, (RCC_ClkInitTypeDef * clk));
    MOCK_METHOD(void, HAL_RCC_HSEM_CLK_ENABLE, ());
    MOCK_METHOD(HAL_StatusTypeDef, HAL_IPCC_Init, (IPCC_HandleTypeDef * handle));
    MOCK_METHOD(void, disable_irq, ());
    /* Application */
    MOCK_METHOD(bool, app_init, ());
    MOCK_METHOD(void, scheduler_start, ());
};

static MainDepsMock *g_deps = nullptr;

IPCC_TypeDef fake_ipcc_instance = {};

/* Mocked */
extern "C" HAL_StatusTypeDef HAL_Init(void) { return g_deps->HAL_Init(); }
extern "C" bool fake_IS_ENGINEERING_BOOT_MODE(void) { return g_deps->is_engineering_boot_mode(); }
extern "C" HAL_StatusTypeDef HAL_RCC_DeInit(void) { return g_deps->HAL_RCC_DeInit(); }
extern "C" HAL_StatusTypeDef HAL_RCC_OscConfig(RCC_OscInitTypeDef *osc)
{
    return g_deps->HAL_RCC_OscConfig(osc);
}
extern "C" HAL_StatusTypeDef HAL_RCC_ClockConfig(RCC_ClkInitTypeDef *clk)
{
    return g_deps->HAL_RCC_ClockConfig(clk);
}
extern "C" void fake_HAL_RCC_HSEM_CLK_ENABLE(void) { g_deps->HAL_RCC_HSEM_CLK_ENABLE(); }
extern "C" HAL_StatusTypeDef HAL_IPCC_Init(IPCC_HandleTypeDef *handle)
{
    return g_deps->HAL_IPCC_Init(handle);
}
extern "C" void __disable_irq(void)
{
    g_deps->disable_irq();
    throw ErrorHandlerTrap{};
}
extern "C" bool app_init(void) { return g_deps->app_init(); }
extern "C" void scheduler_start(void)
{
    g_deps->scheduler_start();
    throw SchedulerStarted{};
}

/* Stubbed: no behaviour main() depends on */
extern "C" void HAL_PWR_EnableBkUpAccess(void) {}
extern "C" void fake_HAL_RCC_LSEDRIVE_CONFIG(uint32_t) {}
extern "C" void fake_HAL_RCC_RTC_HSEDIV(uint32_t) {}
extern "C" void fake_HAL_RCC_IPCC_CLK_ENABLE(void) {}
extern "C" void HAL_NVIC_SetPriority(IRQn_Type, uint32_t, uint32_t) {}
extern "C" void HAL_NVIC_EnableIRQ(IRQn_Type) {}

/*************************************************************************************************
 *                 Fixture
 ************************************************************************************************/
class MainTest : public ::testing::Test
{
protected:
    void SetUp() override
    {
        g_deps = &deps;
        hipcc = IPCC_HandleTypeDef{};

        /* Defaults: production boot, every step succeeds. Tests override what they check. */
        ON_CALL(deps, HAL_Init()).WillByDefault(Return(HAL_OK));
        ON_CALL(deps, is_engineering_boot_mode()).WillByDefault(Return(false));
        ON_CALL(deps, HAL_RCC_DeInit()).WillByDefault(Return(HAL_OK));
        ON_CALL(deps, HAL_RCC_OscConfig(_)).WillByDefault(Return(HAL_OK));
        ON_CALL(deps, HAL_RCC_ClockConfig(_)).WillByDefault(Return(HAL_OK));
        ON_CALL(deps, HAL_IPCC_Init(_)).WillByDefault(Return(HAL_OK));
        ON_CALL(deps, app_init()).WillByDefault(Return(true));
    }
    void TearDown() override { g_deps = nullptr; }

    NiceMock<MainDepsMock> deps;
};

/*************************************************************************************************
 *                 Production boot (Linux loaded the firmware)
 ************************************************************************************************/
TEST_F(MainTest, ProductionBootInitializesInOrderThenStartsScheduler)
{
    {
        InSequence seq;
        EXPECT_CALL(deps, HAL_Init());
        EXPECT_CALL(deps, is_engineering_boot_mode()).WillOnce(Return(false));
        EXPECT_CALL(deps, HAL_RCC_HSEM_CLK_ENABLE());
        EXPECT_CALL(deps, HAL_IPCC_Init(Field(&IPCC_HandleTypeDef::Instance, IPCC)));
        EXPECT_CALL(deps, app_init()).WillOnce(Return(true));
        EXPECT_CALL(deps, scheduler_start());
    }
    EXPECT_CALL(deps, disable_irq()).Times(0);

    EXPECT_THROW(firmware_main(), SchedulerStarted);
}

TEST_F(MainTest, ProductionBootLeavesTheClockTreeToLinux)
{
    EXPECT_CALL(deps, is_engineering_boot_mode()).WillOnce(Return(false));
    EXPECT_CALL(deps, HAL_RCC_DeInit()).Times(0);
    EXPECT_CALL(deps, HAL_RCC_OscConfig(_)).Times(0);
    EXPECT_CALL(deps, HAL_RCC_ClockConfig(_)).Times(0);

    EXPECT_THROW(firmware_main(), SchedulerStarted);
}

TEST_F(MainTest, InitializesTheGlobalIpccHandle)
{
    EXPECT_CALL(deps, HAL_IPCC_Init(&hipcc));

    EXPECT_THROW(firmware_main(), SchedulerStarted);
    EXPECT_EQ(hipcc.Instance, IPCC); /* used later by ipc/mbox_ipcc.c and the IPCC IRQs */
}

/*************************************************************************************************
 *                 Engineering boot (loaded over JTAG, no Linux)
 ************************************************************************************************/
TEST_F(MainTest, EngineeringBootConfiguresClocksBeforePeripherals)
{
    {
        InSequence seq;
        EXPECT_CALL(deps, HAL_Init());
        EXPECT_CALL(deps, is_engineering_boot_mode()).WillOnce(Return(true));
        EXPECT_CALL(deps, HAL_RCC_DeInit());
        EXPECT_CALL(deps, HAL_RCC_OscConfig(_));
        EXPECT_CALL(deps, HAL_RCC_ClockConfig(_));
        EXPECT_CALL(deps, HAL_RCC_HSEM_CLK_ENABLE());
        EXPECT_CALL(deps, HAL_IPCC_Init(_));
        EXPECT_CALL(deps, app_init());
        EXPECT_CALL(deps, scheduler_start());
    }

    EXPECT_THROW(firmware_main(), SchedulerStarted);
}

TEST_F(MainTest, EngineeringBootRunsTheM4FromPll3)
{
    RCC_OscInitTypeDef osc{};
    RCC_ClkInitTypeDef clk{};
    EXPECT_CALL(deps, is_engineering_boot_mode()).WillOnce(Return(true));
    EXPECT_CALL(deps, HAL_RCC_OscConfig(_)).WillOnce([&osc](RCC_OscInitTypeDef *o) {
        osc = *o;
        return HAL_OK;
    });
    EXPECT_CALL(deps, HAL_RCC_ClockConfig(_)).WillOnce([&clk](RCC_ClkInitTypeDef *c) {
        clk = *c;
        return HAL_OK;
    });

    EXPECT_THROW(firmware_main(), SchedulerStarted);

    EXPECT_EQ(osc.PLL3.PLLState, RCC_PLL_ON);
    EXPECT_EQ(osc.PLL3.PLLSource, RCC_PLL3SOURCE_HSE);
    EXPECT_EQ(clk.MCUInit.MCU_Clock, RCC_MCUSSOURCE_PLL3);
    EXPECT_EQ(clk.MCUInit.MCU_Div, RCC_MCU_DIV1);
}

TEST_F(MainTest, EngineeringBootOscillatorFailureEndsInErrorHandler)
{
    EXPECT_CALL(deps, is_engineering_boot_mode()).WillOnce(Return(true));
    EXPECT_CALL(deps, HAL_RCC_OscConfig(_)).WillOnce(Return(HAL_ERROR));
    EXPECT_CALL(deps, disable_irq());
    EXPECT_CALL(deps, HAL_RCC_ClockConfig(_)).Times(0);
    EXPECT_CALL(deps, app_init()).Times(0);
    EXPECT_CALL(deps, scheduler_start()).Times(0);

    EXPECT_THROW(firmware_main(), ErrorHandlerTrap);
}

TEST_F(MainTest, EngineeringBootClockConfigFailureEndsInErrorHandler)
{
    EXPECT_CALL(deps, is_engineering_boot_mode()).WillOnce(Return(true));
    EXPECT_CALL(deps, HAL_RCC_ClockConfig(_)).WillOnce(Return(HAL_ERROR));
    EXPECT_CALL(deps, disable_irq());
    EXPECT_CALL(deps, app_init()).Times(0);
    EXPECT_CALL(deps, scheduler_start()).Times(0);

    EXPECT_THROW(firmware_main(), ErrorHandlerTrap);
}

/*************************************************************************************************
 *                 Init failures
 ************************************************************************************************/
TEST_F(MainTest, IpccInitFailureEndsInErrorHandler)
{
    EXPECT_CALL(deps, HAL_IPCC_Init(_)).WillOnce(Return(HAL_ERROR));
    EXPECT_CALL(deps, disable_irq());
    EXPECT_CALL(deps, app_init()).Times(0); /* OpenAMP would use a dead mailbox */
    EXPECT_CALL(deps, scheduler_start()).Times(0);

    EXPECT_THROW(firmware_main(), ErrorHandlerTrap);
}

TEST_F(MainTest, AppInitFailureEndsInErrorHandler)
{
    EXPECT_CALL(deps, app_init()).WillOnce(Return(false));
    EXPECT_CALL(deps, disable_irq());
    EXPECT_CALL(deps, scheduler_start()).Times(0);

    EXPECT_THROW(firmware_main(), ErrorHandlerTrap);
}
