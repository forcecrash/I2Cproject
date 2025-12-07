//___ algemene include statements___________________________________________
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// RTOS includes
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

// My includes

#include "myGPIO.h"

//___________________________________________________________________________


TaskHandle_t TaakHandle_Blink;
TaskHandle_t TaakHandle_talk;

#define LED_GPIO 4
void Taak_Blink(void *pvParameters)
{
    myGPIO_Led_Setup(LED_GPIO);
    while (1)
    {   
        myGPIO_Led_Write(LED_GPIO,1); // Set LED on
        vTaskDelay(pdMS_TO_TICKS(1000)); // Delay for 1000 ms
        myGPIO_Led_Write(LED_GPIO,0); // Set LED off
        vTaskDelay(pdMS_TO_TICKS(1000)); // Delay for 1000 ms
    }
    vTaskDelete(TaakHandle_Blink); // Delete the task when done (not reached in this case)
    
}
void Taak_talk(void *pvParameters)
{
    for(int i = 0; i < 10; i++) // Loop 10 times
    {
        printf("Hello from Taak_talk!\n");
        vTaskDelay(pdMS_TO_TICKS(1000)); // Delay for 1000 ms
    }
    vTaskDelete(TaakHandle_talk); // Delete the task when done (not reached in this case)
}

void app_main(void)
{
    xTaskCreate(Taak_Blink, "Blink", 10*1024, NULL, 5, &TaakHandle_Blink);
    xTaskCreate(Taak_talk, "Talk", 10*1024, NULL, 5, &TaakHandle_talk);
    while(1)
    {
        vTaskDelay(pdMS_TO_TICKS(1000)); // Main task delay to keep the app running
        int stack_blink = uxTaskGetStackHighWaterMark2(TaakHandle_Blink); // Get stack high water mark for Taak_Blink
        int stack_talk = uxTaskGetStackHighWaterMark2(TaakHandle_talk); // Get stack high water mark for Taak_Blink
        printf("Stack high water mark for Taak_Blink: %d\n", stack_blink);
        printf("Stack high water mark for Taak_talk: %d\n", stack_talk);
        

    }
}