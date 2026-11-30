#include <stdint.h>
#include <stdio.h>
#include "tiny-string.h"
#include "stm32f407xx.h"
#include "gpio-driver.h"
#include "rcc-driver.h"
#include "i2c-driver.h"

#define MASTER_ADDR     (0x61)
#define SLAVE_ADDR      (0x68)

void delay(void);
void Configure_GPIOA_ButtonInit(void);
void Configure_GPIOB_for_I2C1(void);
void Configure_I2C1(void);

GPIO_Handle_t Button, I2C_Pin;
I2C_Handle_t I2C1_Handle;

// Data
uint8_t data_len;
uint8_t received_data[32];


int main(void)
{
    uint8_t command_code;

    // Configure button on board
    Configure_GPIOA_ButtonInit();

    // Configure GPIO pin for I2C
    Configure_GPIOB_for_I2C1();

    // Configure I2C
    Configure_I2C1();

    // Send some data
    while (1)
    {
        while (GPIO_ReadFrom_InputPin(GPIOA, GPIO_PIN_0) == CLEAR);
        delay();

        I2C_PeripheralControl(I2C1, ENABLE);

        command_code = 0x51;
        I2C_MasterSendData(&I2C1_Handle, &command_code, 1, SLAVE_ADDR, I2C_SR_ENABLE);
        I2C_MasterReceiveData(&I2C1_Handle, &data_len, 1, SLAVE_ADDR, I2C_SR_ENABLE);

        command_code = 0x52;
        I2C_MasterSendData(&I2C1_Handle, &command_code, 1, SLAVE_ADDR, I2C_SR_ENABLE);
        I2C_MasterReceiveData(&I2C1_Handle, received_data, data_len, SLAVE_ADDR, I2C_SR_DISABLE);

        received_data[data_len] = '\0';
        printf("%s", received_data);

        I2C_PeripheralControl(I2C1, DISABLE);
    }

    return 0;
}


void delay()
{
    for (uint32_t i = 0; i < 500000; i += 1);
}


void Configure_GPIOA_ButtonInit(void)
{
    memset(&Button, 0, sizeof(Button));

    Button.pGPIOx = GPIOA;
    Button.GPIO_PinConfig.GPIO_PinNumber = GPIO_PIN_0;
    Button.GPIO_PinConfig.GPIO_PinMode = GPIO_PIN_MODE_INPUT;

    GPIO_Init(&Button);
}


/**
 * PB6 -> I2C1_SCL
 * PB7 -> I2C1_SDA
 */
void Configure_GPIOB_for_I2C1(void)
{
    memset(&I2C_Pin, 0, sizeof(I2C_Pin));

    I2C_Pin.pGPIOx = GPIOB;
    I2C_Pin.GPIO_PinConfig.GPIO_PinMode = GPIO_PIN_MODE_ALTFN;
    I2C_Pin.GPIO_PinConfig.GPIO_PinAltFunMode = GPIO_AF4;
    I2C_Pin.GPIO_PinConfig.GPIO_PinOutputSpeed = GPIO_PIN_SPEED_HIGH;
    I2C_Pin.GPIO_PinConfig.GPIO_PinOutputType = GPIO_PIN_OTYPE_OPENDRAIN;
    I2C_Pin.GPIO_PinConfig.GPIO_PinPuPdControl = GPIO_PIN_NOPULL;

    I2C_Pin.GPIO_PinConfig.GPIO_PinNumber = GPIO_PIN_6;
    GPIO_Init(&I2C_Pin);

    I2C_Pin.GPIO_PinConfig.GPIO_PinNumber = GPIO_PIN_7;
    GPIO_Init(&I2C_Pin);
}


void Configure_I2C1(void)
{
    memset(&I2C1_Handle, 0, sizeof(I2C1_Handle));

    I2C1_Handle.pI2Cx = I2C1;
    I2C1_Handle.I2C_Config.I2C_ACKControl = I2C_ACK_CONTROL_ENABLE;
    I2C1_Handle.I2C_Config.I2C_DeviceAddress = MASTER_ADDR;
    I2C1_Handle.I2C_Config.I2C_FMDutyCycle = I2C_FM_DUTY_CYCLE_2;
    I2C1_Handle.I2C_Config.I2C_SCLSpeed = I2C_SCL_SPEED_STANDARD_MODE;

    I2C_Init(&I2C1_Handle);
}