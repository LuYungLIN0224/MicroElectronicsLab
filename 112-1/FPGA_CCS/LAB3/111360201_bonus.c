#include <stdint.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <pthread.h>  // Include the pthread header

/* Driver Header files */
#include <ti/drivers/GPIO.h>
#include <ti/drivers/UART2.h>

/* Driver configuration */
#include "ti_drivers_config.h"

/* Stack size in bytes */
#define THREADSTACKSIZE    1024

/* Function to calculate BMI */
float calculateBMI(float weight, float height_cm) {
    float height_m = height_cm / 100.0; // Convert height to meters
    return weight / (height_m * height_m);
}

/*
 *  ======== mainThread ========
 */
void *mainThread(void *arg0)
{
    UART2_Handle uart;
    UART2_Params uartParams;
    size_t       bytesRead;
    size_t       bytesWritten = 0;
    uint32_t     status = UART2_STATUS_SUCCESS;

    /* Call driver init functions */
    GPIO_init();

    /* Configure the LED pin */
    GPIO_setConfig(CONFIG_GPIO_LED_0, GPIO_CFG_OUT_STD | GPIO_CFG_OUT_LOW);

    /* Create a UART where the default read and write mode is BLOCKING */
    UART2_Params_init(&uartParams);
    uartParams.baudRate = 115200;

    uart = UART2_open(CONFIG_UART2_0, &uartParams);

    if (uart == NULL) {
        /* UART2_open() failed */
        while (1);
    }

    /* Turn on user LED to indicate successful initialization */
    GPIO_write(CONFIG_GPIO_LED_0, CONFIG_GPIO_LED_ON);

    /* Variables for BMI calculation */
    float height = 0.0;
    float weight = 0.0;
    char weightBuffer[20];
    char heightBuffer[20];
    int weightIndex = 0;
    int heightIndex = 0;

    UART2_write(uart, "\r\nPlease enter your weight (in kg): ", 36, &bytesWritten);

    /* Loop to read weight input */
    while (1) {
        bytesRead = 0;
        while (bytesRead == 0) {
            status = UART2_read(uart, &weightBuffer[weightIndex], 1, &bytesRead);

            if (status != UART2_STATUS_SUCCESS) {
                /* UART2_read() failed */
                while (1);
            }

            /* Check if Enter key is pressed (ASCII code 13) */
            if (weightBuffer[weightIndex] == '\r') {
                weightBuffer[weightIndex] = '\0';
                weight = atof(weightBuffer);
                break;
            }

            UART2_write(uart, &weightBuffer[weightIndex], 1, &bytesWritten);
            weightIndex++;
        }

        if (weight > 0.0) {
            break;
        }
    }

    UART2_write(uart, "\r\nPlease enter your height (in cm): ", 36, &bytesWritten);

    /* Loop to read height input */
    while (1) {
        bytesRead = 0;
        while (bytesRead == 0) {
            status = UART2_read(uart, &heightBuffer[heightIndex], 1, &bytesRead);

            if (status != UART2_STATUS_SUCCESS) {
                /* UART2_read() failed */
                while (1);
            }

            /* Check if Enter key is pressed (ASCII code 13) */
            if (heightBuffer[heightIndex] == '\r') {
                heightBuffer[heightIndex] = '\0';
                height = atof(heightBuffer);
                break;
            }

            UART2_write(uart, &heightBuffer[heightIndex], 1, &bytesWritten);
            heightIndex++;
        }

        if (height > 0.0) {
            break;
        }
    }

    /* Perform BMI calculation */
    float bmi = calculateBMI(weight, height);

    /* Display BMI result */
    char bmiResult[50];
    snprintf(bmiResult, sizeof(bmiResult), "\r\nYour BMI is: %.2f\r\n", bmi);
    UART2_write(uart, bmiResult, strlen(bmiResult), &bytesWritten);

    /* End of the program */
    while (1);
}
