#include <stdint.h>
#include <stdio.h>
#include "tiny-string.h"
#include "stm32f407xx.h"
#include "gpio-driver.h"
#include "rcc-driver.h"
#include "i2c-driver.h"
#include "nvic-driver.h"

#define MY_ADDR     (0x68)

void delay(void);
void Configure_GPIOA_ButtonInit(void);
void Configure_GPIOB_for_I2C1(void);
void Configure_I2C1(void);

GPIO_Handle_t Button, I2C_Pin;
I2C_Handle_t I2C1_Handle;

// Data
uint8_t data[] = "TiHiHiHiHiHiHiHiHiHiHiHiHiHTTTTTTTTTTTTTiHiHiHiHiHiHiHKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKiHiHiHiHiHiHiHiHiHiHiHiHiHiHiHiHiHiHiHiHiHiHiHiHiHiHiHiHiHiHiHiHiHiHiHiHiHiHiHiHiHiHiHiHiHiHiHiHiHiHiHiHiHiHiHiHiHiHiHiHiHiHiHiHiHiHiHiHiHiHiHiHiHiHiHiHiHiHiHiHiHiHiHiHiHiHiH()()()()()()()iHiHiHiHiHiHiHiHiHiHiHiHiHiHiHiHiHiHiHiHiHiHiHiHiHiHiHiHiHiHiHiHiHiHiHiHiHiHiHiHVVVVVVVVVVVVVVVVVVVVViHiHiHiHiHiHiHiHiHiHiHiHiHiHiHiHi...123456";
uint32_t szdata = sizeof(data);
uint32_t count = 0;
uint8_t command_code = 0;
uint8_t temp = 0;


int main(void)
{
    // Configure button on board
    Configure_GPIOA_ButtonInit();

    // Configure GPIO pin for I2C
    Configure_GPIOB_for_I2C1();

    // Configure I2C
    Configure_I2C1();

    // Configure IRQ I2C
    NVIC_IRQ_InterruptConfig(IRQ_NO_I2C1_EV, ENABLE);
    NVIC_IRQ_InterruptConfig(IRQ_NO_I2C1_ER, ENABLE);

    // Active Slave Mode
    I2C_ActiveSlaveModeInterrupt(I2C1, ENABLE);

    // Enable I2C1
    I2C_PeripheralControl(I2C1, ENABLE);
    
    // Enable ACK bit
    I2C_ACKConfig(I2C1, ENABLE);

    while (1);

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
    I2C1_Handle.I2C_Config.I2C_DeviceAddress = MY_ADDR;
    I2C1_Handle.I2C_Config.I2C_FMDutyCycle = I2C_FM_DUTY_CYCLE_2;
    I2C1_Handle.I2C_Config.I2C_SCLSpeed = I2C_SCL_SPEED_STANDARD_MODE;

    I2C_Init(&I2C1_Handle);
}


void I2C1_EV_IRQHandler(void)
{
    I2C_EV_IRQHandling(&I2C1_Handle);
}


void I2C1_ER_IRQHandler(void)
{
    I2C_ER_IRQHandling(&I2C1_Handle);
}


void I2C_AppEventCallBack(I2C_Handle_t *pI2C_Handle, I2C_AppState_t AppState)
{
    if (AppState == I2C_APP_STATUS_EV_TX_COMPLETE)
        printf("Tx Complete!\n");
    else if (AppState == I2C_APP_STATUS_EV_RX_COMPLETE)
        printf("Rx Complete!\n");
    else if (AppState == I2C_APP_STATUS_EV_STOP_DETECTION)
        printf("Stop detection\n");
    else if (AppState == I2C_APP_STATUS_EV_AF_DETECTION)
    {
        printf("AF detection:\n");
        printf("temp = %d\n", temp);

        if (command_code == 0x51)
        {
            temp = 0;
            count = 0;
        }
        else if (command_code == 0x52)
        {
            temp = 0;
            count -= 1;
        }

        if (count >= szdata)
            count = 0;

        printf("count = %d\n", count);
    }
    else if (AppState == I2C_APP_STATUS_EV_TX_REQUEST)
    {
        if (command_code == 0x51)
        {
            I2C_SlaveSendData(pI2C_Handle, ((uint8_t *)(&szdata) + temp));
            temp += 1;
        }
        else if (command_code == 0x52)
            I2C_SlaveSendData(pI2C_Handle, &data[count++]);
    }
    else if (AppState == I2C_APP_STATUS_EV_RX_REQUEST)
    {
        I2C_SlaveReceiveData(pI2C_Handle, &command_code);
    }
}


void I2C_AppErrorCallBack(I2C_Handle_t *pI2C_Handle, I2C_AppState_t AppState)
{
    if (AppState == I2C_APP_STATUS_ER_BERR)
        printf("Error: BERR\n");
    else if (AppState == I2C_APP_STATUS_ER_ARLO)
        printf("Error: ARLO\n");
    else if (AppState == I2C_APP_STATUS_ER_AF)
        printf("Error: AF\n");
    else if (AppState == I2C_APP_STATUS_ER_OVR)
        printf("Error: OVR\n");
    else if (AppState == I2C_APP_STATUS_ER_PECERR)
        printf("Error: PECERR\n");
    else if (AppState == I2C_APP_STATUS_ER_TIMEOUT)
        printf("Error: TIMEOUT\n");
    else if (AppState == I2C_APP_STATUS_ER_SMBALERT)
        printf("Error: SMBALERT\n");
    
    if (pI2C_Handle->TxRxState == I2C_APP_STATUS_EV_TX)
        I2C_CloseTx(pI2C_Handle);
    else if (pI2C_Handle->TxRxState == I2C_APP_STATUS_EV_RX)
        I2C_CloseRx(pI2C_Handle);
    
    while(1);
}