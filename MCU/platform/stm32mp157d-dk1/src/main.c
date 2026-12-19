/**
 * @file    main.c
 * @brief   STM32MP157D-DK1 Cortex-M4 entry point: HAL, clock and IPCC init, then the
 *          fixed-rate scheduler (1/20/100/1000 ms tasks). Features run from app_tasks.c.
 */

#ifdef __cplusplus
extern "C"{
#endif

/*************************************************************************************************
 *                 Includes
 ************************************************************************************************/
#include "main.h"

#include "app_tasks.h"
#include "rtos/scheduler.h"

/*************************************************************************************************
 *                 Public Data
 ************************************************************************************************/
/**
 * @brief   IPCC handle, shared with the OpenAMP mailbox (ipc/mbox_ipcc.c) and the
 *          IPCC interrupt handlers (stm32mp1xx_it.c).
 */
IPCC_HandleTypeDef hipcc;

/*************************************************************************************************
 *                 Private Function Prototypes
 ************************************************************************************************/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_IPCC_Init(void);

/*************************************************************************************************
 *                 Function Definitions
 ************************************************************************************************/
/*-----------------------------------------------------------------------------------------------
 *
 * FUNCTION NAME: main
 *
 * FUNCTION ARGUMENTS:
 * void
 *
 * RETURN VALUE:
 * int (never returns)
 *
 * FUNCTION DESCRIPTION AND RESTRICTIONS:
 * Application entry point. Initializes the HAL, the system clock (engineering boot only;
 * otherwise Linux has already configured it), the HW semaphore and IPCC peripherals and
 * the application modules, then hands over to the FreeRTOS scheduler.
 *
 *----------------------------------------------------------------------------------------------*/
int main(void)
{
    /* Reset of all peripherals, initializes the SysTick */
    HAL_Init();

    /* In engineering boot no Linux is running, so the M4 configures the clocks itself */
    if (IS_ENGINEERING_BOOT_MODE())
    {
        HAL_RCC_DeInit();
        SystemClock_Config();
    }

    /* HW semaphore clock enable */
    __HAL_RCC_HSEM_CLK_ENABLE();

    /* Initialize all configured peripherals */
    MX_GPIO_Init();
    MX_IPCC_Init();

    /* Initialize the application modules */
    if (!app_init())
    {
        Error_Handler();
    }

    /* Hand over to FreeRTOS; never returns */
    scheduler_start();

    /* Background loop; Should never be reached as scheduler_start() never returns */
    while (1); 
}

/*-----------------------------------------------------------------------------------------------
 *
 * FUNCTION NAME: SystemClock_Config
 *
 * FUNCTION ARGUMENTS:
 * void
 *
 * RETURN VALUE:
 * void
 *
 * FUNCTION DESCRIPTION AND RESTRICTIONS:
 * Configures the oscillators, PLL1-4 and the bus clocks. Called only in engineering boot
 * mode; in production boot the clock tree belongs to Linux and must not be touched.
 *
 *----------------------------------------------------------------------------------------------*/
void SystemClock_Config(void)
{
    RCC_OscInitTypeDef RCC_OscInitStruct = {0};
    RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

    /* Configure LSE drive capability */
    HAL_PWR_EnableBkUpAccess();
    __HAL_RCC_LSEDRIVE_CONFIG(RCC_LSEDRIVE_MEDIUMHIGH);

    /* Initialize the CPU, AHB and APB bus clocks */
    RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI | RCC_OSCILLATORTYPE_HSE
                                     | RCC_OSCILLATORTYPE_LSE;
    RCC_OscInitStruct.HSEState = RCC_HSE_BYPASS_DIG;
    RCC_OscInitStruct.LSEState = RCC_LSE_ON;
    RCC_OscInitStruct.HSIState = RCC_HSI_ON;
    RCC_OscInitStruct.HSICalibrationValue = 16;
    RCC_OscInitStruct.HSIDivValue = RCC_HSI_DIV1;

    /* PLL1 config */
    RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
    RCC_OscInitStruct.PLL.PLLSource = RCC_PLL12SOURCE_HSE;
    RCC_OscInitStruct.PLL.PLLM = 3;
    RCC_OscInitStruct.PLL.PLLN = 81;
    RCC_OscInitStruct.PLL.PLLP = 1;
    RCC_OscInitStruct.PLL.PLLQ = 1;
    RCC_OscInitStruct.PLL.PLLR = 1;
    RCC_OscInitStruct.PLL.PLLFRACV = 0x800;
    RCC_OscInitStruct.PLL.PLLMODE = RCC_PLL_FRACTIONAL;
    RCC_OscInitStruct.PLL.RPDFN_DIS = RCC_RPDFN_DIS_DISABLED;
    RCC_OscInitStruct.PLL.TPDFN_DIS = RCC_TPDFN_DIS_DISABLED;

    /* PLL2 config */
    RCC_OscInitStruct.PLL2.PLLState = RCC_PLL_ON;
    RCC_OscInitStruct.PLL2.PLLSource = RCC_PLL12SOURCE_HSE;
    RCC_OscInitStruct.PLL2.PLLM = 3;
    RCC_OscInitStruct.PLL2.PLLN = 66;
    RCC_OscInitStruct.PLL2.PLLP = 2;
    RCC_OscInitStruct.PLL2.PLLQ = 1;
    RCC_OscInitStruct.PLL2.PLLR = 1;
    RCC_OscInitStruct.PLL2.PLLFRACV = 0x1400;
    RCC_OscInitStruct.PLL2.PLLMODE = RCC_PLL_FRACTIONAL;
    RCC_OscInitStruct.PLL2.RPDFN_DIS = RCC_RPDFN_DIS_DISABLED;
    RCC_OscInitStruct.PLL2.TPDFN_DIS = RCC_TPDFN_DIS_DISABLED;

    /* PLL3 config */
    RCC_OscInitStruct.PLL3.PLLState = RCC_PLL_ON;
    RCC_OscInitStruct.PLL3.PLLSource = RCC_PLL3SOURCE_HSE;
    RCC_OscInitStruct.PLL3.PLLM = 2;
    RCC_OscInitStruct.PLL3.PLLN = 34;
    RCC_OscInitStruct.PLL3.PLLP = 2;
    RCC_OscInitStruct.PLL3.PLLQ = 17;
    RCC_OscInitStruct.PLL3.PLLR = 37;
    RCC_OscInitStruct.PLL3.PLLRGE = RCC_PLL3IFRANGE_1;
    RCC_OscInitStruct.PLL3.PLLFRACV = 0x1A04;
    RCC_OscInitStruct.PLL3.PLLMODE = RCC_PLL_FRACTIONAL;
    RCC_OscInitStruct.PLL3.RPDFN_DIS = RCC_RPDFN_DIS_DISABLED;
    RCC_OscInitStruct.PLL3.TPDFN_DIS = RCC_TPDFN_DIS_DISABLED;

    /* PLL4 config */
    RCC_OscInitStruct.PLL4.PLLState = RCC_PLL_ON;
    RCC_OscInitStruct.PLL4.PLLSource = RCC_PLL4SOURCE_HSE;
    RCC_OscInitStruct.PLL4.PLLM = 4;
    RCC_OscInitStruct.PLL4.PLLN = 99;
    RCC_OscInitStruct.PLL4.PLLP = 6;
    RCC_OscInitStruct.PLL4.PLLQ = 8;
    RCC_OscInitStruct.PLL4.PLLR = 8;
    RCC_OscInitStruct.PLL4.PLLRGE = RCC_PLL4IFRANGE_0;
    RCC_OscInitStruct.PLL4.PLLFRACV = 0;
    RCC_OscInitStruct.PLL4.PLLMODE = RCC_PLL_INTEGER;
    RCC_OscInitStruct.PLL4.RPDFN_DIS = RCC_RPDFN_DIS_DISABLED;
    RCC_OscInitStruct.PLL4.TPDFN_DIS = RCC_TPDFN_DIS_DISABLED;

    if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
    {
        Error_Handler();
    }

    /* RCC clock config */
    RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK | RCC_CLOCKTYPE_ACLK
                                | RCC_CLOCKTYPE_PCLK1 | RCC_CLOCKTYPE_PCLK2
                                | RCC_CLOCKTYPE_PCLK3 | RCC_CLOCKTYPE_PCLK4
                                | RCC_CLOCKTYPE_PCLK5 | RCC_CLOCKTYPE_MPU;
    RCC_ClkInitStruct.MPUInit.MPU_Clock = RCC_MPUSOURCE_PLL1;
    RCC_ClkInitStruct.MPUInit.MPU_Div = RCC_MPU_DIV2;
    RCC_ClkInitStruct.AXISSInit.AXI_Clock = RCC_AXISSOURCE_PLL2;
    RCC_ClkInitStruct.AXISSInit.AXI_Div = RCC_AXI_DIV1;
    RCC_ClkInitStruct.MCUInit.MCU_Clock = RCC_MCUSSOURCE_PLL3;
    RCC_ClkInitStruct.MCUInit.MCU_Div = RCC_MCU_DIV1;
    RCC_ClkInitStruct.APB4_Div = RCC_APB4_DIV2;
    RCC_ClkInitStruct.APB5_Div = RCC_APB5_DIV4;
    RCC_ClkInitStruct.APB1_Div = RCC_APB1_DIV2;
    RCC_ClkInitStruct.APB2_Div = RCC_APB2_DIV2;
    RCC_ClkInitStruct.APB3_Div = RCC_APB3_DIV2;

    if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct) != HAL_OK)
    {
        Error_Handler();
    }

    /* Set the HSE division factor for the RTC clock */
    __HAL_RCC_RTC_HSEDIV(24);
}

/*-----------------------------------------------------------------------------------------------
 *
 * FUNCTION NAME: MX_GPIO_Init
 *
 * FUNCTION ARGUMENTS:
 * void
 *
 * RETURN VALUE:
 * void
 *
 * FUNCTION DESCRIPTION AND RESTRICTIONS:
 * Enables the GPIO port clocks used by the firmware. Empty for now: the BSP enables the
 * LED port itself (BSP_LED_Init).
 *
 *----------------------------------------------------------------------------------------------*/
static void MX_GPIO_Init(void)
{

}

/*-----------------------------------------------------------------------------------------------
 *
 * FUNCTION NAME: MX_IPCC_Init
 *
 * FUNCTION ARGUMENTS:
 * void
 *
 * RETURN VALUE:
 * void
 *
 * FUNCTION DESCRIPTION AND RESTRICTIONS:
 * Initializes the IPCC peripheral, the mailbox between the M4 and the A7 used by OpenAMP /
 * RPMsg. HAL_IPCC_Init() calls HAL_IPCC_MspInit() below for the clock and interrupts.
 * Must run before app_init(), which starts OpenAMP.
 *
 *----------------------------------------------------------------------------------------------*/
static void MX_IPCC_Init(void)
{
    hipcc.Instance = IPCC;
    if (HAL_IPCC_Init(&hipcc) != HAL_OK)
    {
        Error_Handler();
    }
}

/*-----------------------------------------------------------------------------------------------
 *
 * FUNCTION NAME: HAL_IPCC_MspInit
 *
 * FUNCTION ARGUMENTS:
 * handle - IPCC handle being initialized
 *
 * RETURN VALUE:
 * void
 *
 * FUNCTION DESCRIPTION AND RESTRICTIONS:
 * Overrides the HAL's weak MSP hook: enables the IPCC clock and its RX1/TX1 interrupts
 * (handlers in stm32mp1xx_it.c). Priority 5 is the highest that may call FreeRTOS
 * *FromISR() APIs (configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY).
 *
 *----------------------------------------------------------------------------------------------*/
void HAL_IPCC_MspInit(IPCC_HandleTypeDef *handle)
{
    if (handle->Instance == IPCC)
    {
        __HAL_RCC_IPCC_CLK_ENABLE();

        HAL_NVIC_SetPriority(IPCC_RX1_IRQn, 5, 0);
        HAL_NVIC_EnableIRQ(IPCC_RX1_IRQn);
        HAL_NVIC_SetPriority(IPCC_TX1_IRQn, 5, 0);
        HAL_NVIC_EnableIRQ(IPCC_TX1_IRQn);
    }
}

/*-----------------------------------------------------------------------------------------------
 *
 * FUNCTION NAME: Error_Handler
 *
 * FUNCTION ARGUMENTS:
 * void
 *
 * RETURN VALUE:
 * void (never returns)
 *
 * FUNCTION DESCRIPTION AND RESTRICTIONS:
 * Called on a fatal init error. Traps here with interrupts disabled so a debugger halts
 * on the failure instead of running on.
 *
 *----------------------------------------------------------------------------------------------*/
void Error_Handler(void)
{
    __disable_irq();
    while (1)
    {
    }
}

#ifdef USE_FULL_ASSERT
/*-----------------------------------------------------------------------------------------------
 *
 * FUNCTION NAME: assert_failed
 *
 * FUNCTION ARGUMENTS:
 * file - source file name where assert_param failed
 * line - source line number where assert_param failed
 *
 * RETURN VALUE:
 * void
 *
 * FUNCTION DESCRIPTION AND RESTRICTIONS:
 * Called by the HAL's assert_param when USE_FULL_ASSERT is defined.
 *
 *----------------------------------------------------------------------------------------------*/
void assert_failed(uint8_t *file, uint32_t line)
{
    (void)file;
    (void)line;
}
#endif /* USE_FULL_ASSERT */

#ifdef __cplusplus
}
#endif
