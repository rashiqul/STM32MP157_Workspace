/**
 * @file    stm32mp15xx_disco.h
 * @brief   Host fake of the STM32MP15xx_DISCO BSP LED API, for unit tests of apps/blinky.
 *
 * Declarations only; test_blinky.cpp implements them on top of a gmock mock.
 */
#ifndef FAKE_STM32MP15XX_DISCO_H
#define FAKE_STM32MP15XX_DISCO_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum
{
    LED5 = 0U,
    LED6 = 1U,
    LED7 = 2U,
    LED8 = 3U
} Led_TypeDef;

#define BSP_ERROR_NONE           0
#define BSP_ERROR_WRONG_PARAM   -2

int32_t BSP_LED_Init(Led_TypeDef Led);
int32_t BSP_LED_On(Led_TypeDef Led);
int32_t BSP_LED_Off(Led_TypeDef Led);

#ifdef __cplusplus
}
#endif

#endif /* FAKE_STM32MP15XX_DISCO_H */
