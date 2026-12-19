/**
 * @file    stm32mp1xx_hal.h
 * @brief   Host fake of the STM32MP1xx HAL, covering what platform/.../src/main.c (and the
 *          main.h / lock_resource.h it includes) uses, for unit tests.
 *
 * Types keep the HAL's field names; constant values are arbitrary but distinct. The
 * __HAL_RCC_* and IS_ENGINEERING_BOOT_MODE macros map to fake_* functions so tests can
 * mock them. Declarations only; test_main.cpp implements every function.
 */
#ifndef FAKE_STM32MP1XX_HAL_H
#define FAKE_STM32MP1XX_HAL_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/*************************************************************************************************
 *                 Common
 ************************************************************************************************/
typedef enum
{
    HAL_OK      = 0x00U,
    HAL_ERROR   = 0x01U,
    HAL_BUSY    = 0x02U,
    HAL_TIMEOUT = 0x03U
} HAL_StatusTypeDef;

HAL_StatusTypeDef HAL_Init(void);

/* CMSIS intrinsic: in Error_Handler() it is the last call before the infinite loop. */
void __disable_irq(void);

/*************************************************************************************************
 *                 Boot mode, PWR, NVIC
 ************************************************************************************************/
#define IS_ENGINEERING_BOOT_MODE() fake_IS_ENGINEERING_BOOT_MODE()
bool fake_IS_ENGINEERING_BOOT_MODE(void);

void HAL_PWR_EnableBkUpAccess(void);

typedef enum
{
    IPCC_RX1_IRQn = 100,
    IPCC_TX1_IRQn = 101
} IRQn_Type;

void HAL_NVIC_SetPriority(IRQn_Type IRQn, uint32_t PreemptPriority, uint32_t SubPriority);
void HAL_NVIC_EnableIRQ(IRQn_Type IRQn);

/*************************************************************************************************
 *                 IPCC
 ************************************************************************************************/
typedef struct
{
    uint32_t C1CR;
} IPCC_TypeDef;

extern IPCC_TypeDef fake_ipcc_instance;
#define IPCC (&fake_ipcc_instance)

typedef struct
{
    IPCC_TypeDef *Instance;
} IPCC_HandleTypeDef;

HAL_StatusTypeDef HAL_IPCC_Init(IPCC_HandleTypeDef *hipcc);

/*************************************************************************************************
 *                 RCC
 ************************************************************************************************/
#define __HAL_RCC_HSEM_CLK_ENABLE()  fake_HAL_RCC_HSEM_CLK_ENABLE()
#define __HAL_RCC_IPCC_CLK_ENABLE()  fake_HAL_RCC_IPCC_CLK_ENABLE()
#define __HAL_RCC_LSEDRIVE_CONFIG(x) fake_HAL_RCC_LSEDRIVE_CONFIG(x)
#define __HAL_RCC_RTC_HSEDIV(x)      fake_HAL_RCC_RTC_HSEDIV(x)
void fake_HAL_RCC_HSEM_CLK_ENABLE(void);
void fake_HAL_RCC_IPCC_CLK_ENABLE(void);
void fake_HAL_RCC_LSEDRIVE_CONFIG(uint32_t drive);
void fake_HAL_RCC_RTC_HSEDIV(uint32_t div);

HAL_StatusTypeDef HAL_RCC_DeInit(void);

typedef struct
{
    uint32_t PLLState;
    uint32_t PLLSource;
    uint32_t PLLM;
    uint32_t PLLN;
    uint32_t PLLP;
    uint32_t PLLQ;
    uint32_t PLLR;
    uint32_t PLLRGE;
    uint32_t PLLFRACV;
    uint32_t PLLMODE;
    uint32_t RPDFN_DIS;
    uint32_t TPDFN_DIS;
} RCC_PLLInitTypeDef;

typedef struct
{
    uint32_t OscillatorType;
    uint32_t HSEState;
    uint32_t LSEState;
    uint32_t HSIState;
    uint32_t HSICalibrationValue;
    uint32_t HSIDivValue;
    RCC_PLLInitTypeDef PLL;
    RCC_PLLInitTypeDef PLL2;
    RCC_PLLInitTypeDef PLL3;
    RCC_PLLInitTypeDef PLL4;
} RCC_OscInitTypeDef;

typedef struct
{
    uint32_t MPU_Clock;
    uint32_t MPU_Div;
} RCC_MPUInitTypeDef;

typedef struct
{
    uint32_t AXI_Clock;
    uint32_t AXI_Div;
} RCC_AXISSInitTypeDef;

typedef struct
{
    uint32_t MCU_Clock;
    uint32_t MCU_Div;
} RCC_MCUInitTypeDef;

typedef struct
{
    uint32_t ClockType;
    RCC_MPUInitTypeDef MPUInit;
    RCC_AXISSInitTypeDef AXISSInit;
    RCC_MCUInitTypeDef MCUInit;
    uint32_t APB4_Div;
    uint32_t APB5_Div;
    uint32_t APB1_Div;
    uint32_t APB2_Div;
    uint32_t APB3_Div;
} RCC_ClkInitTypeDef;

HAL_StatusTypeDef HAL_RCC_OscConfig(RCC_OscInitTypeDef *RCC_OscInitStruct);
HAL_StatusTypeDef HAL_RCC_ClockConfig(RCC_ClkInitTypeDef *RCC_ClkInitStruct);

/* Oscillators */
#define RCC_OSCILLATORTYPE_HSI   0x01U
#define RCC_OSCILLATORTYPE_HSE   0x02U
#define RCC_OSCILLATORTYPE_LSE   0x04U
#define RCC_HSE_BYPASS_DIG       0x11U
#define RCC_LSE_ON               0x12U
#define RCC_HSI_ON               0x13U
#define RCC_HSI_DIV1             0x14U
#define RCC_LSEDRIVE_MEDIUMHIGH  0x15U

/* PLLs */
#define RCC_PLL_ON               0x21U
#define RCC_PLL12SOURCE_HSE      0x22U
#define RCC_PLL3SOURCE_HSE       0x23U
#define RCC_PLL4SOURCE_HSE       0x24U
#define RCC_PLL3IFRANGE_1        0x25U
#define RCC_PLL4IFRANGE_0        0x26U
#define RCC_PLL_FRACTIONAL       0x27U
#define RCC_PLL_INTEGER          0x28U
#define RCC_RPDFN_DIS_DISABLED   0x29U
#define RCC_TPDFN_DIS_DISABLED   0x2AU

/* Bus clocks */
#define RCC_CLOCKTYPE_HCLK       0x0001U
#define RCC_CLOCKTYPE_ACLK       0x0002U
#define RCC_CLOCKTYPE_PCLK1      0x0004U
#define RCC_CLOCKTYPE_PCLK2      0x0008U
#define RCC_CLOCKTYPE_PCLK3      0x0010U
#define RCC_CLOCKTYPE_PCLK4      0x0020U
#define RCC_CLOCKTYPE_PCLK5      0x0040U
#define RCC_CLOCKTYPE_MPU        0x0080U
#define RCC_MPUSOURCE_PLL1       0x31U
#define RCC_MPU_DIV2             0x32U
#define RCC_AXISSOURCE_PLL2      0x33U
#define RCC_AXI_DIV1             0x34U
#define RCC_MCUSSOURCE_PLL3      0x35U
#define RCC_MCU_DIV1             0x36U
#define RCC_APB1_DIV2            0x37U
#define RCC_APB2_DIV2            0x38U
#define RCC_APB3_DIV2            0x39U
#define RCC_APB4_DIV2            0x3AU
#define RCC_APB5_DIV4            0x3BU

#ifdef __cplusplus
}
#endif

#endif /* FAKE_STM32MP1XX_HAL_H */
