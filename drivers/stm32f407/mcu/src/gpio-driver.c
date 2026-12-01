/**
 * File name: gpio-driver.c
 *
 * Created on: 20/04/2026
 * Author: Van Tung Dinh
 */

#include "stm32f407xx.h"
#include "gpio-driver.h"
#include "rcc-driver.h"

static uint8_t GPIO_IsValidInstance(const GPIO_RegDef_t *pGPIOx);


/* ================================================ STATIC HELPERS ================================================== */

/**
 * @brief Verify whether pGPIOx points to a valid STM32F407 GPIO port (GPIOA..GPIOI)
 */
static uint8_t GPIO_IsValidInstance(const GPIO_RegDef_t *pGPIOx)
{
    if (pGPIOx == GPIOA || pGPIOx == GPIOB || pGPIOx == GPIOC ||
        pGPIOx == GPIOD || pGPIOx == GPIOE || pGPIOx == GPIOF ||
        pGPIOx == GPIOG || pGPIOx == GPIOH || pGPIOx == GPIOI)
    {
        return SET;
    }

    return CLEAR;
}


/* ====================================================== APIs ====================================================== */

/**
 * @brief Enable or disable the AHB1 clock for the specified GPIO port
 */
GPIO_FunctionStatus_t GPIO_PeripheralClockControl(GPIO_RegDef_t *pGPIOx, uint8_t EN_or_DI)
{
    // Validate enable/disable state before touching RCC registers
    if (EN_or_DI != ENABLE && EN_or_DI != DISABLE)
        return GPIO_FUNC_STATUS_INVALID_PARAMETER;

    if (pGPIOx == GPIOA)
        RCC_PeripheralClockControl(RCC_PERIPHERAL_GPIOA, EN_or_DI);
    else if (pGPIOx == GPIOB)
        RCC_PeripheralClockControl(RCC_PERIPHERAL_GPIOB, EN_or_DI);
    else if (pGPIOx == GPIOC)
        RCC_PeripheralClockControl(RCC_PERIPHERAL_GPIOC, EN_or_DI);
    else if (pGPIOx == GPIOD)
        RCC_PeripheralClockControl(RCC_PERIPHERAL_GPIOD, EN_or_DI);
    else if (pGPIOx == GPIOE)
        RCC_PeripheralClockControl(RCC_PERIPHERAL_GPIOE, EN_or_DI);
    else if (pGPIOx == GPIOF)
        RCC_PeripheralClockControl(RCC_PERIPHERAL_GPIOF, EN_or_DI);
    else if (pGPIOx == GPIOG)
        RCC_PeripheralClockControl(RCC_PERIPHERAL_GPIOG, EN_or_DI);
    else if (pGPIOx == GPIOH)
        RCC_PeripheralClockControl(RCC_PERIPHERAL_GPIOH, EN_or_DI);
    else if (pGPIOx == GPIOI)
        RCC_PeripheralClockControl(RCC_PERIPHERAL_GPIOI, EN_or_DI);
    else
        return GPIO_FUNC_STATUS_ERROR;

    return GPIO_FUNC_STATUS_OK;
}


/**
 * @brief Validate and apply GPIO pin mode, speed, output type, pull resistors, and alternate function
 */
GPIO_FunctionStatus_t GPIO_Init(GPIO_Handle_t *pGPIO_Handle)
{
    // Guard against NULL handle and invalid GPIO port base address
    if (pGPIO_Handle == NULL || GPIO_IsValidInstance(pGPIO_Handle->pGPIOx) == CLEAR)
        return GPIO_FUNC_STATUS_INVALID_PARAMETER;

    GPIO_RegDef_t *pGPIOx = pGPIO_Handle->pGPIOx; // (x = A, B, ..., I)
    GPIO_Pin_t PinNumber = pGPIO_Handle->GPIO_PinConfig.GPIO_PinNumber;
    GPIO_PinMode_t PinMode = pGPIO_Handle->GPIO_PinConfig.GPIO_PinMode;
    GPIO_PinSpeed_t PinOutputSpeed = pGPIO_Handle->GPIO_PinConfig.GPIO_PinOutputSpeed;
    GPIO_PinPuPd_t PinPuPd = pGPIO_Handle->GPIO_PinConfig.GPIO_PinPuPdControl;
    GPIO_PinOType_t PinOutputType = pGPIO_Handle->GPIO_PinConfig.GPIO_PinOutputType;
    GPIO_AltFn_t PinAltFuncMode = pGPIO_Handle->GPIO_PinConfig.GPIO_PinAltFunMode;

    // Validate all pin configuration ranges before enabling clock or modifying GPIO registers
    if ((uint32_t)PinNumber > (uint32_t)GPIO_PIN_15 ||
        (uint32_t)PinMode > (uint32_t)GPIO_PIN_MODE_ANALOG ||
        (uint32_t)PinPuPd > (uint32_t)GPIO_PIN_PULLDOWN) // 0b11 is Reserved in GPIOx_PUPDR (RM0090 Section 8.4.4)
    {
        return GPIO_FUNC_STATUS_INVALID_PARAMETER;
    }

    if ((PinMode == GPIO_PIN_MODE_OUTPUT || PinMode == GPIO_PIN_MODE_ALTFN) &&
        ((uint32_t)PinOutputSpeed > (uint32_t)GPIO_PIN_SPEED_VERYHIGH ||
         (uint32_t)PinOutputType > (uint32_t)GPIO_PIN_OTYPE_OPENDRAIN))
    {
        return GPIO_FUNC_STATUS_INVALID_PARAMETER;
    }

    if (PinMode == GPIO_PIN_MODE_ALTFN && (uint32_t)PinAltFuncMode > (uint32_t)GPIO_AF15)
        return GPIO_FUNC_STATUS_INVALID_PARAMETER;

    // Enable clock for the GPIO peripheral
    GPIO_PeripheralClockControl(pGPIOx, ENABLE);

    // Configure the mode of GPIO Pin
    uint32_t tempreg_moder = pGPIOx->MODER;
    tempreg_moder &= ~(3U << ((uint32_t)PinNumber * 2U));
    tempreg_moder |= ((uint32_t)PinMode << ((uint32_t)PinNumber * 2U));
    pGPIOx->MODER = tempreg_moder;

    // Configure the speed and output type (applicable only to Output and Alternate Function modes)
    if (PinMode == GPIO_PIN_MODE_OUTPUT || PinMode == GPIO_PIN_MODE_ALTFN)
    {
        uint32_t tempreg_ospeedr = pGPIOx->OSPEEDR;
        tempreg_ospeedr &= ~(3U << ((uint32_t)PinNumber * 2U));
        tempreg_ospeedr |= ((uint32_t)PinOutputSpeed << ((uint32_t)PinNumber * 2U));
        pGPIOx->OSPEEDR = tempreg_ospeedr;

        uint32_t tempreg_otyper = pGPIOx->OTYPER;
        tempreg_otyper &= ~(1U << (uint32_t)PinNumber);
        tempreg_otyper |= ((uint32_t)PinOutputType << (uint32_t)PinNumber);
        pGPIOx->OTYPER = tempreg_otyper;
    }

    // Configure the Pull-up/Pull-down resistors
    uint32_t tempreg_pupdr = pGPIOx->PUPDR;
    tempreg_pupdr &= ~(3U << ((uint32_t)PinNumber * 2U));
    tempreg_pupdr |= ((uint32_t)PinPuPd << ((uint32_t)PinNumber * 2U));
    pGPIOx->PUPDR = tempreg_pupdr;

    // Configure the alternate functionality
    if (PinMode == GPIO_PIN_MODE_ALTFN)
    {
        if ((uint32_t)PinNumber < (uint32_t)GPIO_PIN_8)
        {
            uint32_t tempreg_afrl = pGPIOx->AFRL;
            tempreg_afrl &= ~(15U << ((uint32_t)PinNumber * 4U));
            tempreg_afrl |= ((uint32_t)PinAltFuncMode << ((uint32_t)PinNumber * 4U));
            pGPIOx->AFRL = tempreg_afrl;
        }
        else
        {
            uint32_t shift = ((uint32_t)PinNumber % 8U) * 4U;
            uint32_t tempreg_afrh = pGPIOx->AFRH;
            tempreg_afrh &= ~(15U << shift);
            tempreg_afrh |= ((uint32_t)PinAltFuncMode << shift);
            pGPIOx->AFRH = tempreg_afrh;
        }
    }

    return GPIO_FUNC_STATUS_OK;
}


/**
 * @brief Reset all registers of a GPIO port via RCC_AHB1RSTR
 */
GPIO_FunctionStatus_t GPIO_DeInit(GPIO_RegDef_t *pGPIOx)
{
    if (pGPIOx == GPIOA)
        RCC_ResetPeripheral(RCC_PERIPHERAL_GPIOA);
    else if (pGPIOx == GPIOB)
        RCC_ResetPeripheral(RCC_PERIPHERAL_GPIOB);
    else if (pGPIOx == GPIOC)
        RCC_ResetPeripheral(RCC_PERIPHERAL_GPIOC);
    else if (pGPIOx == GPIOD)
        RCC_ResetPeripheral(RCC_PERIPHERAL_GPIOD);
    else if (pGPIOx == GPIOE)
        RCC_ResetPeripheral(RCC_PERIPHERAL_GPIOE);
    else if (pGPIOx == GPIOF)
        RCC_ResetPeripheral(RCC_PERIPHERAL_GPIOF);
    else if (pGPIOx == GPIOG)
        RCC_ResetPeripheral(RCC_PERIPHERAL_GPIOG);
    else if (pGPIOx == GPIOH)
        RCC_ResetPeripheral(RCC_PERIPHERAL_GPIOH);
    else if (pGPIOx == GPIOI)
        RCC_ResetPeripheral(RCC_PERIPHERAL_GPIOI);
    else
        return GPIO_FUNC_STATUS_ERROR;

    return GPIO_FUNC_STATUS_OK;
}


uint8_t GPIO_ReadFrom_InputPin(GPIO_RegDef_t const *pGPIOx, GPIO_Pin_t PinNumber)
{
    if (GPIO_IsValidInstance(pGPIOx) == CLEAR || (uint32_t)PinNumber > (uint32_t)GPIO_PIN_15)
        return CLEAR;

    return (uint8_t)READ_BIT(pGPIOx->IDR, (uint32_t)PinNumber);
}


uint16_t GPIO_ReadFrom_InputPort(GPIO_RegDef_t const *pGPIOx)
{
    if (GPIO_IsValidInstance(pGPIOx) == CLEAR)
        return 0U;

    return (uint16_t)(pGPIOx->IDR);
}


/**
 * @brief Atomically drive a single GPIO output pin HIGH (SET) or LOW (CLEAR) via BSRR
 */
GPIO_FunctionStatus_t GPIO_WriteTo_OutputPin(GPIO_RegDef_t *pGPIOx, GPIO_Pin_t PinNumber, uint8_t Value)
{
    if (GPIO_IsValidInstance(pGPIOx) == CLEAR ||
        (uint32_t)PinNumber > (uint32_t)GPIO_PIN_15 ||
        (Value != SET && Value != CLEAR))
    {
        return GPIO_FUNC_STATUS_INVALID_PARAMETER;
    }

    // Use atomic BSRR register write (bits [15:0] set ODR bit, bits [31:16] reset ODR bit)
    if (Value == SET)
        pGPIOx->BSRR = (1U << (uint32_t)PinNumber);
    else
        pGPIOx->BSRR = (1U << ((uint32_t)PinNumber + 16U));

    return GPIO_FUNC_STATUS_OK;
}


/**
 * @brief Write a 16-bit pattern to the entire GPIO output data register (ODR)
 */
GPIO_FunctionStatus_t GPIO_WriteTo_OutputPort(GPIO_RegDef_t *pGPIOx, uint16_t Value)
{
    if (GPIO_IsValidInstance(pGPIOx) == CLEAR)
        return GPIO_FUNC_STATUS_INVALID_PARAMETER;

    pGPIOx->ODR = Value;
    return GPIO_FUNC_STATUS_OK;
}


/**
 * @brief Toggle a single GPIO output pin via BSRR to avoid whole-port ODR read-modify-write races
 */
GPIO_FunctionStatus_t GPIO_Toggle_OutputPin(GPIO_RegDef_t *pGPIOx, GPIO_Pin_t PinNumber)
{
    if (GPIO_IsValidInstance(pGPIOx) == CLEAR || (uint32_t)PinNumber > (uint32_t)GPIO_PIN_15)
        return GPIO_FUNC_STATUS_INVALID_PARAMETER;

    if (READ_BIT(pGPIOx->ODR, (uint32_t)PinNumber) == SET)
        pGPIOx->BSRR = (1U << ((uint32_t)PinNumber + 16U));
    else
        pGPIOx->BSRR = (1U << (uint32_t)PinNumber);

    return GPIO_FUNC_STATUS_OK;
}


/**
 * @brief Execute the RM0090 LCKK lock sequence and verify hardware lock confirmation
 */
GPIO_FunctionStatus_t GPIO_LockPinConfig(GPIO_RegDef_t *pGPIOx, GPIO_Pin_t PinNumber)
{
    if (GPIO_IsValidInstance(pGPIOx) == CLEAR || (uint32_t)PinNumber > (uint32_t)GPIO_PIN_15)
        return GPIO_FUNC_STATUS_INVALID_PARAMETER;

    // Preserve any previously locked pins while locking PinNumber via LCKK write sequence (RM0090 Section 8.4.8)
    uint32_t pin_mask = (pGPIOx->LCKR & 0xFFFFU) | (1U << (uint32_t)PinNumber);

    pGPIOx->LCKR = pin_mask | (1U << GPIO_LCKR_LCKK_Pos); // Write 1: LCKK = '1' + LCK[15:0]
    pGPIOx->LCKR = pin_mask;                              // Write 0: LCKK = '0' + LCK[15:0]
    pGPIOx->LCKR = pin_mask | (1U << GPIO_LCKR_LCKK_Pos); // Write 1: LCKK = '1' + LCK[15:0]

    (void)pGPIOx->LCKR; // Mandatory read 1
    uint32_t lock_state = pGPIOx->LCKR; // Confirmation read 2

    if (READ_BIT(lock_state, GPIO_LCKR_LCKK_Pos) == CLEAR ||
        READ_BIT(lock_state, (uint32_t)PinNumber) == CLEAR)
    {
        return GPIO_FUNC_STATUS_ERROR;
    }

    return GPIO_FUNC_STATUS_OK;
}


/**
 * @brief Translate GPIO port pointer to SYSCFG EXTI port code (returns GPIO_PORT_CODE_INVALID on unknown port)
 */
GPIO_PortCode_t GPIO_GetPortCode(const GPIO_RegDef_t *pGPIOx)
{
    if (pGPIOx == GPIOA)
        return GPIO_PORT_CODE_GPIOA;
    else if (pGPIOx == GPIOB)
        return GPIO_PORT_CODE_GPIOB;
    else if (pGPIOx == GPIOC)
        return GPIO_PORT_CODE_GPIOC;
    else if (pGPIOx == GPIOD)
        return GPIO_PORT_CODE_GPIOD;
    else if (pGPIOx == GPIOE)
        return GPIO_PORT_CODE_GPIOE;
    else if (pGPIOx == GPIOF)
        return GPIO_PORT_CODE_GPIOF;
    else if (pGPIOx == GPIOG)
        return GPIO_PORT_CODE_GPIOG;
    else if (pGPIOx == GPIOH)
        return GPIO_PORT_CODE_GPIOH;
    else if (pGPIOx == GPIOI)
        return GPIO_PORT_CODE_GPIOI;

    return GPIO_PORT_CODE_INVALID;
}