#include "systemclock.h"
#include "stm32g030xx.h"

void SystemClock_Init(void)
{
    /* Enable HSI16 and use it as the system clock before configuring the PLL. */
    RCC->CR |= RCC_CR_HSION;
    while ((RCC->CR & RCC_CR_HSIRDY) == 0U) {}

    RCC->CFGR &= ~RCC_CFGR_SW;
    while ((RCC->CFGR & RCC_CFGR_SWS) != 0U) {}

    /* Disable PLL. */
    RCC->CR &= ~RCC_CR_PLLON;
    while ((RCC->CR & RCC_CR_PLLRDY) != 0U) {}

    /* Configure Flash: 2 wait states and prefetch before increasing the clock frequency. */
    FLASH->ACR = (FLASH->ACR & ~FLASH_ACR_LATENCY) |
                 FLASH_ACR_LATENCY_2 |
                 FLASH_ACR_PRFTEN;

    /* PLL = 16 MHz / 1 * 8 / 2 = 64 MHz. */
    RCC->PLLCFGR = RCC_PLLCFGR_PLLSRC_HSI |
                   (0U << RCC_PLLCFGR_PLLM_Pos) |   /* M = 1 */
                   (8U << RCC_PLLCFGR_PLLN_Pos) |   /* N = 8 */
                   RCC_PLLCFGR_PLLREN |
                   (1U << RCC_PLLCFGR_PLLR_Pos);    /* R = 2 */

    /* Enable PLL and wait until it is ready. */
    RCC->CR |= RCC_CR_PLLON;
    while ((RCC->CR & RCC_CR_PLLRDY) == 0U) {}

    /* Switch the system clock source to PLL. */
    RCC->CFGR = (RCC->CFGR & ~RCC_CFGR_SW) | RCC_CFGR_SW_1;
    while ((RCC->CFGR & RCC_CFGR_SWS) != RCC_CFGR_SWS_1) {}
}

uint32_t SystemClock_GetFrequency(void)
{
    return SYSTEMCLOCK_FREQ_HZ;
}