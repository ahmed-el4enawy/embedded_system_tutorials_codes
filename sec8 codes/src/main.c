/*
 * main.c
 *
 *  Created on: Feb 18, 2025
 *  Author: AbdullahDarwish
 */

#include "Rcc.h"
#include "Gpio.h"
#include "Adc.h"
#include "Usart.h"

// #define ADC_POLLING

#ifdef ADC_POLLING

#define POT_CHANNEL       ADC_CHANNEL_0
#define LM35_CHANNEL      ADC_CHANNEL_8
#define NUM_ADC_CHANNELS   2U

volatile uint16 adcResults[NUM_ADC_CHANNELS];
volatile uint16 potValue;
volatile uint16 lm35Raw;
volatile float32 temperatureC;

void floatToStr(float val, char data[]);

#define ONE_SHOT_CONVERSION

int main(void)
{
    Rcc_Init();
    Rcc_Enable(RCC_GPIOA);
    Rcc_Enable(RCC_GPIOB);
    Rcc_Enable(RCC_ADC1);
    Rcc_Enable(RCC_USART1);

    Gpio_Init(GPIO_A, 0, GPIO_ANALOG, GPIO_PUSH_PULL);
    Gpio_Init(GPIO_B, 0, GPIO_ANALOG, GPIO_PUSH_PULL);


    Usart1_Init();
    char uartData[] = {'-', ' ', ' ', ' ', ' ', '.', ' ', ' ', '\r', '\n', '\0'};
    Adc_Init(ADC_RES_12BIT);

#ifdef ONE_SHOT_CONVERSION
    uint16 data;
    Usart1_TransmitString("Start\r\n"); // printf(start\n);
    while (1)
    {
        Adc_ConfigSingleChannel_OneShot(POT_CHANNEL);
        Adc_StartConversion();
        data = Adc_ReadSingleChannel();
        Adc_StopConversion();


        // printf(data);
        floatToStr(data, uartData);
        Usart1_TransmitString(uartData);


        Adc_ConfigSingleChannel_OneShot(LM35_CHANNEL);
        Adc_StartConversion();
        data = Adc_ReadSingleChannel();
        Adc_StopConversion();

        /*
         * LM35 outputs 10 mV / °C.
         * With Vref = 3.3 V and 12-bit ADC:
         * Voltage (mV) = adcValue * 3300 / 4096
         * Temperature  = Voltage / 10
         * => Temperature (°C) = adcValue * 3300 / 40960
         */
        temperatureC = (float32)(data * 3300UL) / 40960.0f;
        floatToStr(temperatureC, uartData);
        Usart1_TransmitString(uartData);
    }
#else
    Adc_Init(ADC_RES_12BIT);

    uint8 channels[NUM_ADC_CHANNELS] = {POT_CHANNEL, LM35_CHANNEL};
    Adc_ConfigScanGroup_Continuous(channels, NUM_ADC_CHANNELS);
    Adc_StartConversion();

    Usart1_TransmitString("Start\r\n"); // printf(start\n);
    while (1)
    {
        Adc_ScanChannelGroup((uint16*)adcResults, NUM_ADC_CHANNELS);
        potValue = adcResults[0];
        lm35Raw = adcResults[1];


        /*
         * LM35 outputs 10 mV / °C.
         * With Vref = 3.3 V and 12-bit ADC:
         *   Voltage (mV) = adcValue * 3300 / 4096
         *   Temperature  = Voltage / 10
         *   => Temperature (°C) = adcValue * 3300 / 40960
         */
        temperatureC = (float32)(lm35Raw * 3300UL) / 40960.0f;
        floatToStr(temperatureC, uartData);
        Usart1_TransmitString(uartData);

        floatToStr(potValue, uartData);
        Usart1_TransmitString(uartData);
    }
#endif
    
}

void floatToStr(float val, char* data)
{
    if (val < 0)
    {
        *data = '-';
        data++;
        val *= -1;
    }

    int intVal = (int)(val * 100);
    data[6] = (intVal % 10) + '0';
    intVal /= 10;
    data[5] = (intVal % 10) + '0';
    intVal /= 10;

    data[4] = '.';

    data[3] = (intVal % 10) + '0';
    intVal /= 10;
    data[2] = (intVal % 10) + '0';
    intVal /= 10;
    data[1] = (intVal % 10) + '0';
    intVal /= 10;
    data[0] = (intVal % 10) + '0';

    data[7] = '\r';
    data[8] = '\n';
    data[9] = '\0';
}

#else

#define POT_CHANNEL       ADC_CHANNEL_0
#define LM35_CHANNEL      ADC_CHANNEL_8
#define NUM_ADC_CHANNELS   2U

volatile uint16 adcResults[NUM_ADC_CHANNELS];
volatile uint16 potValue;
volatile uint16 lm35Raw;
volatile float32 temperatureC;

void floatToStr(float val, char data[]);

void AdcCallbackOnShot(uint16 result)
{
    potValue = result;
}
 
// TODO: Try to test multi-channel mode with interrupts
void AdcCallbackContinuous(uint16* Results, uint8 NumChannels)
{
    potValue = adcResults[0];
    lm35Raw = adcResults[1];
    Adc_StartConversion();
}

int main(void)
{
    Rcc_Init();
    Rcc_Enable(RCC_GPIOA);
    Rcc_Enable(RCC_GPIOB);
    Rcc_Enable(RCC_ADC1);
    Rcc_Enable(RCC_USART1);

    Gpio_Init(GPIO_A, 0, GPIO_ANALOG, GPIO_PUSH_PULL);
    Gpio_Init(GPIO_B, 0, GPIO_ANALOG, GPIO_PUSH_PULL);


    Usart1_Init();
    char uartData[] = {'-', ' ', ' ', ' ', ' ', '.', ' ', ' ', '\r', '\n', '\0'};

    Adc_Init(ADC_RES_12BIT);
    Adc_ConfigSingleChannel_OneShot(POT_CHANNEL);
    Adc_ReadSingleChannelAsync(AdcCallbackOnShot);
    
    // uint8 channels[NUM_ADC_CHANNELS] = {POT_CHANNEL, LM35_CHANNEL};
    // Adc_ConfigScanGroup_Continuous(channels, NUM_ADC_CHANNELS);
    // Adc_ScanGroupAsync((uint16*)adcResults, NUM_ADC_CHANNELS, AdcCallbackContinuous);

    Usart1_TransmitString("Start\r\n");

    Adc_StartConversion();


    while (1)
    {
        floatToStr(potValue, uartData);
        Usart1_TransmitString(uartData);
    }
}


void floatToStr(float val, char* data)
{
    if (val < 0)
    {
        *data = '-';
        data++;
        val *= -1;
    }

    int intVal = (int)(val * 100);
    data[6] = (intVal % 10) + '0';
    intVal /= 10;
    data[5] = (intVal % 10) + '0';
    intVal /= 10;

    data[4] = '.';

    data[3] = (intVal % 10) + '0';
    intVal /= 10;
    data[2] = (intVal % 10) + '0';
    intVal /= 10;
    data[1] = (intVal % 10) + '0';
    intVal /= 10;
    data[0] = (intVal % 10) + '0';

    data[7] = '\r';
    data[8] = '\n';
    data[9] = '\0';
}
#endif
