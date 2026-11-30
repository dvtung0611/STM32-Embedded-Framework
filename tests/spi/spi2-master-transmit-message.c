#include <stdint.h>
#include <stdlib.h>
#include <stdio.h>
#include "tiny-string.h"
#include "stm32f407xx.h"
#include "nvic-driver.h"
#include "gpio-driver.h"
#include "spi-driver.h"


void delay();
void Configure_GPIOA_ButtonInit(void);
void Configure_GPIOB_for_SPI2(void);
void Configure_SPI2(void);
void Configure_SPI2_for_Interrupt(void);


GPIO_Handle_t Button;
GPIO_Handle_t SPI_Pin;
SPI_Handle_t SPI2_Handle;

uint32_t count_transmit = 0, count_receive = 0;


int main(void)
{
    // Initialize peripherals
    Configure_GPIOA_ButtonInit();
    Configure_GPIOB_for_SPI2();
    Configure_SPI2();
    Configure_SPI2_for_Interrupt();

    // Enable hardware NSS output
    SPI_SSOEConfig(SPI2, ENABLE);

    while (1)
    {
        // Wait for button press
        while (GPIO_ReadFrom_InputPin(GPIOA, GPIO_PIN_0) == CLEAR);
        delay();

        // Enable SPI2 peripheral (SPE = 1 -> NSS = 0)
        SPI_PeripheralControl(SPI2, ENABLE);

        char data[] = "Hello Embedded World! My name is Van Tung Dinh and I'm Embedded Engineer\n";

        uint8_t data_len = sizeof(data);

        // Send data len first
        SPI_TransmitIT(&SPI2_Handle, (uint8_t *)&data_len, sizeof(data_len));
        while (SPI_FinalProcess(&SPI2_Handle) == SPI_FUNC_STATUS_BUSY);

        // After, send data
        SPI_TransmitIT(&SPI2_Handle, (uint8_t *)(data), data_len);
        while (SPI_FinalProcess(&SPI2_Handle) == SPI_FUNC_STATUS_BUSY);

        // Disable SPI2 peripheral (SPE = 0 -> NSS = 1)
        SPI_PeripheralControl(SPI2, DISABLE);

        delay();

        printf("Count transmit: %ld\n", count_transmit);
        printf("Count receive: %ld\n", count_receive);
    }

    return 0;
}


void SPI2_IRQHandler(void)
{
    SPI_IRQHandling(&SPI2_Handle);
}


void SPI_ApplicationEventCallBack(SPI_Handle_t *pSPI_Handle, SPI_AppEvent_t SPI_AppEventFlag)
{
    (void)(pSPI_Handle);

    if (SPI_AppEventFlag == SPI_APP_EVENT_TX_COMPLETE)
    {
        count_transmit++;
    }
    else if (SPI_AppEventFlag == SPI_APP_EVENT_RX_COMPLETE)
    {
        count_receive++;
    }
    else if (SPI_AppEventFlag == SPI_APP_EVENT_ERROR_OVR)
    {
        printf("OVR ERROR\n");
        exit(0);
    }
}


void Configure_GPIOA_ButtonInit(void)
{
    memset(&Button, 0, sizeof(Button));

    Button.pGPIOx = GPIOA;
    Button.GPIO_PinConfig.GPIO_PinNumber = GPIO_PIN_0;
    Button.GPIO_PinConfig.GPIO_PinMode = GPIO_PIN_MODE_INPUT;

    GPIO_Init(&Button);
}


void Configure_GPIOB_for_SPI2(void)
{
    memset(&SPI_Pin, 0, sizeof(SPI_Pin));

    SPI_Pin.pGPIOx = GPIOB;
    SPI_Pin.GPIO_PinConfig.GPIO_PinMode = GPIO_PIN_MODE_ALTFN;
    SPI_Pin.GPIO_PinConfig.GPIO_PinAltFunMode = GPIO_AF5;
    SPI_Pin.GPIO_PinConfig.GPIO_PinOutputSpeed = GPIO_PIN_SPEED_HIGH;
    SPI_Pin.GPIO_PinConfig.GPIO_PinOutputType = GPIO_PIN_OTYPE_PUSHPULL;
    SPI_Pin.GPIO_PinConfig.GPIO_PinPuPdControl = GPIO_PIN_NOPULL;

    SPI_Pin.GPIO_PinConfig.GPIO_PinNumber = GPIO_PIN_12;
    GPIO_Init(&SPI_Pin);

    SPI_Pin.GPIO_PinConfig.GPIO_PinNumber = GPIO_PIN_13;
    GPIO_Init(&SPI_Pin);

    SPI_Pin.GPIO_PinConfig.GPIO_PinNumber = GPIO_PIN_14;
    GPIO_Init(&SPI_Pin);

    SPI_Pin.GPIO_PinConfig.GPIO_PinNumber = GPIO_PIN_15;
    GPIO_Init(&SPI_Pin);
}


void Configure_SPI2(void)
{
    memset(&SPI2_Handle, 0, sizeof(SPI2_Handle));

    SPI2_Handle.pSPIx = SPI2;

    SPI2_Handle.SPI_Config.SPI_BusConfig = SPI_BUSCONFIG_FULL_DUPLEX;
    SPI2_Handle.SPI_Config.SPI_DeviceMode = SPI_DEVICE_MODE_MASTER;
    SPI2_Handle.SPI_Config.SPI_DFF = SPI_DFF_8BITS;
    SPI2_Handle.SPI_Config.SPI_SCLKSpeed = SPI_SCLK_SPEED_DIV_8; // 2MHz
    SPI2_Handle.SPI_Config.SPI_CPOL = SPI_CPOL_LOW;
    SPI2_Handle.SPI_Config.SPI_CPHA = SPI_CPHA_FIRST_CLK;
    SPI2_Handle.SPI_Config.SPI_SSM = SPI_SSM_DISABLE;

    SPI2_Handle.Mode = SPI_TRANSFER_MODE_TRANSMIT_ONLY;
    SPI2_Handle.State = SPI_PERI_STATE_READY;

    SPI_Init(&SPI2_Handle);
}


void Configure_SPI2_for_Interrupt(void)
{
    NVIC_IRQ_InterruptConfig(IRQ_NO_SPI2, ENABLE);
    NVIC_IRQ_PriorityConfig(IRQ_NO_SPI2, NVIC_IRQ_PRIORITY_1);
}


void delay()
{
    for (uint32_t i = 0; i < 100000; i += 1);
}