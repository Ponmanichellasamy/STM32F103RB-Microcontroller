#include "dht11.h"

static void delay_us(uint32_t us)
{
    uint32_t start = DWT->CYCCNT;
    uint32_t cycles = us * (SystemCoreClock / 1000000U);

    while ((DWT->CYCCNT - start) < cycles);
}

static void DHT11_Pin_Output(void)
{
    GPIO_InitTypeDef GPIO_InitStruct = {0};

    GPIO_InitStruct.Pin = DHT11_PIN;
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_OD;
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;

    HAL_GPIO_Init(DHT11_PORT, &GPIO_InitStruct);
}

static void DHT11_Pin_Input(void)
{
    GPIO_InitTypeDef GPIO_InitStruct = {0};

    GPIO_InitStruct.Pin = DHT11_PIN;
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    GPIO_InitStruct.Pull = GPIO_PULLUP;

    HAL_GPIO_Init(DHT11_PORT, &GPIO_InitStruct);
}

static uint8_t wait_pin(uint8_t state, uint32_t timeout)
{
    uint32_t start = DWT->CYCCNT;
    uint32_t max_cycles =
        timeout * (SystemCoreClock / 1000000U);

    while (HAL_GPIO_ReadPin(DHT11_PORT, DHT11_PIN) != state)
    {
        if ((DWT->CYCCNT - start) > max_cycles)
            return 0;
    }

    return 1;
}

void DHT11_Init(void)
{
    CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
    DWT->CYCCNT = 0;
    DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;

    __HAL_RCC_GPIOB_CLK_ENABLE();

    DHT11_Pin_Output();

    HAL_GPIO_WritePin(DHT11_PORT,
                      DHT11_PIN,
                      GPIO_PIN_SET);

    HAL_Delay(1000);
}

uint8_t DHT11_ReadData(uint8_t *temperature,
                       uint8_t *humidity)
{
    uint8_t data[5] = {0};

    // Send start signal
    DHT11_Pin_Output();

    HAL_GPIO_WritePin(DHT11_PORT,
                      DHT11_PIN,
                      GPIO_PIN_RESET);

    HAL_Delay(20);

    HAL_GPIO_WritePin(DHT11_PORT,
                      DHT11_PIN,
                      GPIO_PIN_SET);

    delay_us(30);

    // Receive mode
    DHT11_Pin_Input();

    // Sensor response
    if (!wait_pin(GPIO_PIN_RESET, 100))
        return 0;

    if (!wait_pin(GPIO_PIN_SET, 100))
        return 0;

    if (!wait_pin(GPIO_PIN_RESET, 100))
        return 0;

    // Read 40 bits
    for (int i = 0; i < 40; i++)
    {
        if (!wait_pin(GPIO_PIN_SET, 100))
            return 0;

        delay_us(40);

        if (HAL_GPIO_ReadPin(DHT11_PORT,
                             DHT11_PIN) == GPIO_PIN_SET)
        {
            data[i / 8] |= (1 << (7 - (i % 8)));
        }

        if (!wait_pin(GPIO_PIN_RESET, 100))
            return 0;
    }

    // Checksum validation
    if ((uint8_t)(data[0] + data[1] +
                  data[2] + data[3]) != data[4])
    {
        return 0;
    }

    *humidity = data[0];
    *temperature = data[2];

    return 1;
}
