
#include "main.h"
#include <stdio.h>
#include <string.h>

/* Peripheral handles */
ADC_HandleTypeDef hadc1;
UART_HandleTypeDef huart2;

/* Private variables */
static uint32_t last_led_tick = 0;
static uint32_t last_log_tick = 0;
static uint8_t alarm_muted = 0;
static uint8_t prev_btn = GPIO_PIN_SET;
static char uart_buf[110];

/* Function prototypes */
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_USART2_UART_Init(void);
static void MX_ADC1_Init(void);
void Error_Handler(void);

/* UART print function */
static void UART_Print(const char *s)
{
    HAL_UART_Transmit(
        &huart2,
        (uint8_t *)s,
        (uint16_t)strlen(s),
        HAL_MAX_DELAY
    );
}

/* Read potentiometer */
static uint16_t Read_Pot_Raw(void)
{
    HAL_ADC_Start(&hadc1);

    HAL_ADC_PollForConversion(&hadc1, 10);

    uint16_t val =
        (uint16_t)HAL_ADC_GetValue(&hadc1);

    HAL_ADC_Stop(&hadc1);

    return val;
}

/* Blocking alarm function */
static void Run_Blocking_Alarm(void)
{
    for (int i = 0; i < 3; i++)
    {
        /* Buzzer ON */
        HAL_GPIO_WritePin(
            GPIOA, GPIO_PIN_4, GPIO_PIN_SET);

        /* Red LED ON */
        HAL_GPIO_WritePin(
            GPIOC, GPIO_PIN_0, GPIO_PIN_SET);

        HAL_Delay(250);

        /* Buzzer OFF */
        HAL_GPIO_WritePin(
            GPIOA, GPIO_PIN_4, GPIO_PIN_RESET);

        /* Red LED OFF */
        HAL_GPIO_WritePin(
            GPIOC, GPIO_PIN_0, GPIO_PIN_RESET);

        HAL_Delay(250);
    }
}

/* Main function */
int main(void)
{
    HAL_Init();

    SystemClock_Config();

    MX_GPIO_Init();
    MX_USART2_UART_Init();
    MX_ADC1_Init();

    UART_Print(
        "\r\n========================================\r\n");

    UART_Print(
        "TCE PHASE 4 DAY 2 - MILESTONE 1\r\n");

    UART_Print(
        "BARE-METAL BASELINE\r\n");

    UART_Print(
        "Turn Pot (PA0) above 70% to trigger alarm\r\n");

    UART_Print(
        "========================================\r\n");

    /* Infinite loop */
    while (1)
    {
        uint32_t now = HAL_GetTick();

        /* 1. Push button mute control */

        uint8_t btn =
            HAL_GPIO_ReadPin(GPIOC, GPIO_PIN_13);

        if ((btn == GPIO_PIN_RESET) &&
            (prev_btn == GPIO_PIN_SET))
        {
            alarm_muted ^= 1u;

            HAL_GPIO_WritePin(
                GPIOC,
                GPIO_PIN_1,
                alarm_muted ?
                GPIO_PIN_SET : GPIO_PIN_RESET
            );

            if (alarm_muted)
            {
                UART_Print(
                    "[BTN] Alarm MUTED!\r\n");
            }
            else
            {
                UART_Print(
                    "[BTN] Alarm UNMUTED!\r\n");
            }
        }

        prev_btn = btn;

        /* 2. Heartbeat LED every 200 ms */

        if ((now - last_led_tick) >= 200u)
        {
            last_led_tick = now;

            HAL_GPIO_TogglePin(
                GPIOA, GPIO_PIN_1);
        }

        /* 3. ADC reading every 500 ms */

        if ((now - last_log_tick) >= 500u)
        {
            last_log_tick = now;

            uint16_t raw = Read_Pot_Raw();

            uint32_t pct =
                ((uint32_t)raw * 100u) / 4095u;

            snprintf(
                uart_buf,
                sizeof(uart_buf),
                "[BAREMETAL t=%lu ms] Pot: %lu%% | Muted: %u\r\n",
                (unsigned long)now,
                (unsigned long)pct,
                (unsigned int)alarm_muted
            );

            UART_Print(uart_buf);

            /* 4. Alarm threshold */

            if ((pct > 70u) && (!alarm_muted))
            {
                UART_Print(
                    "[ALARM] Triggered!\r\n");

                UART_Print(
                    "LED and button freeze for 1.5 seconds\r\n");

                Run_Blocking_Alarm();
            }
        }
    }

} /* End of main function */


/* System Clock Configuration */

void SystemClock_Config(void)
{
    RCC_OscInitTypeDef RCC_OscInitStruct = {0};
    RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

    __HAL_RCC_PWR_CLK_ENABLE();

    __HAL_PWR_VOLTAGESCALING_CONFIG(
        PWR_REGULATOR_VOLTAGE_SCALE2);

    RCC_OscInitStruct.OscillatorType =
        RCC_OSCILLATORTYPE_HSI;

    RCC_OscInitStruct.HSIState = RCC_HSI_ON;

    RCC_OscInitStruct.HSICalibrationValue =
        RCC_HSICALIBRATION_DEFAULT;

    RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;

    RCC_OscInitStruct.PLL.PLLSource =
        RCC_PLLSOURCE_HSI;

    RCC_OscInitStruct.PLL.PLLM = 16;
    RCC_OscInitStruct.PLL.PLLN = 336;
    RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV4;
    RCC_OscInitStruct.PLL.PLLQ = 7;

    if (HAL_RCC_OscConfig(
        &RCC_OscInitStruct) != HAL_OK)
    {
        Error_Handler();
    }

    RCC_ClkInitStruct.ClockType =
        RCC_CLOCKTYPE_HCLK |
        RCC_CLOCKTYPE_SYSCLK |
        RCC_CLOCKTYPE_PCLK1 |
        RCC_CLOCKTYPE_PCLK2;

    RCC_ClkInitStruct.SYSCLKSource =
        RCC_SYSCLKSOURCE_PLLCLK;

    RCC_ClkInitStruct.AHBCLKDivider =
        RCC_SYSCLK_DIV1;

    RCC_ClkInitStruct.APB1CLKDivider =
        RCC_HCLK_DIV2;

    RCC_ClkInitStruct.APB2CLKDivider =
        RCC_HCLK_DIV1;

    if (HAL_RCC_ClockConfig(
        &RCC_ClkInitStruct,
        FLASH_LATENCY_2) != HAL_OK)
    {
        Error_Handler();
    }
}


/* ADC1 Initialization */

static void MX_ADC1_Init(void)
{
    ADC_ChannelConfTypeDef sConfig = {0};

    hadc1.Instance = ADC1;

    hadc1.Init.ClockPrescaler =
        ADC_CLOCK_SYNC_PCLK_DIV4;

    hadc1.Init.Resolution =
        ADC_RESOLUTION_12B;

    hadc1.Init.ScanConvMode = DISABLE;

    hadc1.Init.ContinuousConvMode = DISABLE;

    hadc1.Init.DiscontinuousConvMode = DISABLE;

    hadc1.Init.ExternalTrigConvEdge =
        ADC_EXTERNALTRIGCONVEDGE_NONE;

    hadc1.Init.ExternalTrigConv =
        ADC_SOFTWARE_START;

    hadc1.Init.DataAlign =
        ADC_DATAALIGN_RIGHT;

    hadc1.Init.NbrOfConversion = 1;

    hadc1.Init.DMAContinuousRequests = DISABLE;

    hadc1.Init.EOCSelection =
        ADC_EOC_SINGLE_CONV;

    if (HAL_ADC_Init(&hadc1) != HAL_OK)
    {
        Error_Handler();
    }

    sConfig.Channel = ADC_CHANNEL_0;

    sConfig.Rank = 1;

    sConfig.SamplingTime =
        ADC_SAMPLETIME_3CYCLES;

    if (HAL_ADC_ConfigChannel(
        &hadc1, &sConfig) != HAL_OK)
    {
        Error_Handler();
    }
}


/* USART2 Initialization */

static void MX_USART2_UART_Init(void)
{
    huart2.Instance = USART2;

    huart2.Init.BaudRate = 115200;

    huart2.Init.WordLength =
        UART_WORDLENGTH_8B;

    huart2.Init.StopBits =
        UART_STOPBITS_1;

    huart2.Init.Parity =
        UART_PARITY_NONE;

    huart2.Init.Mode =
        UART_MODE_TX_RX;

    huart2.Init.HwFlowCtl =
        UART_HWCONTROL_NONE;

    huart2.Init.OverSampling =
        UART_OVERSAMPLING_16;

    if (HAL_UART_Init(&huart2) != HAL_OK)
    {
        Error_Handler();
    }
}


/* GPIO Initialization */

static void MX_GPIO_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStruct = {0};

    /* Enable GPIO clocks */

    __HAL_RCC_GPIOA_CLK_ENABLE();
    __HAL_RCC_GPIOB_CLK_ENABLE();
    __HAL_RCC_GPIOC_CLK_ENABLE();
    __HAL_RCC_GPIOH_CLK_ENABLE();

    /* Initial output states */

    HAL_GPIO_WritePin(
        GPIOA,
        GPIO_PIN_1 | GPIO_PIN_4 | GPIO_PIN_5,
        GPIO_PIN_RESET
    );

    HAL_GPIO_WritePin(
        GPIOC,
        GPIO_PIN_0 | GPIO_PIN_1,
        GPIO_PIN_RESET
    );

    /* PC13 push button */

    GPIO_InitStruct.Pin = GPIO_PIN_13;

    GPIO_InitStruct.Mode =
        GPIO_MODE_IT_FALLING;

    GPIO_InitStruct.Pull = GPIO_NOPULL;

    HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);

    /* PC0 and PC1 LEDs */

    GPIO_InitStruct.Pin =
        GPIO_PIN_0 | GPIO_PIN_1;

    GPIO_InitStruct.Mode =
        GPIO_MODE_OUTPUT_PP;

    GPIO_InitStruct.Pull = GPIO_NOPULL;

    GPIO_InitStruct.Speed =
        GPIO_SPEED_FREQ_LOW;

    HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);

    /* PA1, PA4 and PA5 outputs */

    GPIO_InitStruct.Pin =
        GPIO_PIN_1 | GPIO_PIN_4 | GPIO_PIN_5;

    GPIO_InitStruct.Mode =
        GPIO_MODE_OUTPUT_PP;

    GPIO_InitStruct.Pull = GPIO_NOPULL;

    GPIO_InitStruct.Speed =
        GPIO_SPEED_FREQ_LOW;

    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);
}


/* Error Handler */

void Error_Handler(void)
{
    __disable_irq();

    while (1)
    {
    }
}


#ifdef USE_FULL_ASSERT

void assert_failed(uint8_t *file, uint32_t line)
{
    (void)file;
    (void)line;
}

#endif
