#include "board.h"
#include "stm32f429i_discovery_lcd.h"

extern LTDC_HandleTypeDef LtdcHandler; /* CubeF4 1.28.3 BSP */
static TIM_HandleTypeDef timer;
static RNG_HandleTypeDef hrng;
static bool running;
volatile uint32_t rng_word, rng_status, rng_error, rng_sr;

/* A fault during an external memory access can bypass normal error returns. */
void HardFault_Handler(void)
{
    __HAL_RCC_GPIOG_CLK_ENABLE();
    MODIFY_REG(GPIOG->MODER, GPIO_MODER_MODER14, GPIO_MODER_MODER14_0);
    GPIOG->BSRR = GPIO_PIN_14;
    if (RCC->APB1ENR & RCC_APB1ENR_TIM3EN) TIM3->CCER = 0;
    for (;;) __NOP();
}

static bool system_clock(void)
{
    /* 16 MHz HSI avoids dependence on X3 versus ST-LINK MCO strapping. */
    __HAL_RCC_PWR_CLK_ENABLE();
    __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE1);
    RCC_OscInitTypeDef osc = {
        .OscillatorType = RCC_OSCILLATORTYPE_HSI, .HSIState = RCC_HSI_ON,
        .HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT,
        .PLL = {.PLLState = RCC_PLL_ON, .PLLSource = RCC_PLLSOURCE_HSI,
                .PLLM = 16, .PLLN = 336, .PLLP = RCC_PLLP_DIV2, .PLLQ = 7}
    };
    RCC_ClkInitTypeDef clk = {
        .ClockType = RCC_CLOCKTYPE_SYSCLK | RCC_CLOCKTYPE_HCLK |
                     RCC_CLOCKTYPE_PCLK1 | RCC_CLOCKTYPE_PCLK2,
        .SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK, .AHBCLKDivider = RCC_SYSCLK_DIV1,
        .APB1CLKDivider = RCC_HCLK_DIV4, .APB2CLKDivider = RCC_HCLK_DIV2
    };
    return HAL_RCC_OscConfig(&osc) == HAL_OK &&
           HAL_RCC_ClockConfig(&clk, FLASH_LATENCY_5) == HAL_OK &&
           HAL_RCC_GetHCLKFreq() == 168000000u && HAL_RCC_GetPCLK1Freq() == 42000000u;
}

static bool test_memory(volatile uint32_t *p)
{
    /* Scratch area beyond the reserved framebuffer. */
    for (unsigned i = 0; i < 256; ++i) p[i] = 0xa55aa55au ^ i;
    __DSB();
    for (unsigned i = 0; i < 256; ++i)
        if (p[i] != (0xa55aa55au ^ i)) return false;
    return true;
}

static Fault panel_init(volatile uint32_t **pixels)
{
    _Static_assert(LCD_FRAME_BUFFER == SDRAM_DEVICE_ADDR, "Unexpected SDRAM base");
    _Static_assert((PIXELS + 256) * 4 <= 8 * 1024 * 1024, "Framebuffer exceeds SDRAM");
    /* The BSP owns SPI5, ILI9341, PLLSAI, LTDC and SDRAM including FMC pins. */
    if (BSP_LCD_Init() != LCD_OK || LtdcHandler.State != HAL_LTDC_STATE_READY ||
        !(RCC->CR & RCC_CR_PLLSAIRDY) || !(LTDC->GCR & LTDC_GCR_LTDCEN) ||
        BSP_LCD_GetXSize() != SCREEN_W || BSP_LCD_GetYSize() != SCREEN_H)
        return LCD_FAULT;

    volatile uint32_t *fb = (volatile uint32_t *)LCD_FRAME_BUFFER;
    /* Adjust BSP refresh for SDCLK 84 MHz instead of 90 MHz. */
    if (FMC_SDRAM_ProgramRefreshRate(FMC_SDRAM_DEVICE, 1292u) != HAL_OK ||
        !test_memory(fb + PIXELS)) return SDRAM_FAULT;
    for (unsigned i = 0; i < PIXELS; ++i) fb[i] = 0x5aa55aa5u ^ i;
    __DSB();
    for (unsigned i = 0; i < PIXELS; ++i) {
        if (fb[i] != (0x5aa55aa5u ^ i)) return SDRAM_FAULT;
        fb[i] = 0xff071320u;
    }
    BSP_LCD_LayerDefaultInit(1, LCD_FRAME_BUFFER);
    BSP_LCD_SelectLayer(1);
    if (LtdcHandler.State != HAL_LTDC_STATE_READY ||
        LTDC_Layer2->CFBAR != LCD_FRAME_BUFFER ||
        LTDC_Layer2->PFCR != LTDC_PIXEL_FORMAT_ARGB8888 ||
        (LTDC_Layer2->CFBLR >> 16) != SCREEN_W * 4u) return LCD_FAULT;
    *pixels = fb;
    return NO_FAULT;
}

static bool timer_init(void)
{
    __HAL_RCC_TIM3_CLK_ENABLE();
    __HAL_RCC_GPIOC_CLK_ENABLE();
    GPIO_InitTypeDef pin = {.Pin = GPIO_PIN_8, .Mode = GPIO_MODE_AF_PP,
        .Pull = GPIO_PULLDOWN, .Speed = GPIO_SPEED_FREQ_LOW, .Alternate = GPIO_AF2_TIM3};
    HAL_GPIO_Init(GPIOC, &pin);
    timer.Instance = TIM3;
    timer.Init.Prescaler = 83;
    timer.Init.Period = 999;
    timer.Init.CounterMode = TIM_COUNTERMODE_UP;
    timer.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
    TIM_OC_InitTypeDef channel = {.OCMode = TIM_OCMODE_PWM1, .Pulse = 0,
        .OCPolarity = TIM_OCPOLARITY_HIGH, .OCFastMode = TIM_OCFAST_DISABLE};
    return HAL_TIM_PWM_Init(&timer) == HAL_OK &&
           HAL_TIM_PWM_ConfigChannel(&timer, &channel, TIM_CHANNEL_3) == HAL_OK;
}

bool board_pwm(void *context, unsigned hz)
{
    (void)context;
    if (running) {
        __HAL_TIM_SET_COMPARE(&timer, TIM_CHANNEL_3, 0);
        if (HAL_TIM_PWM_Stop(&timer, TIM_CHANNEL_3) != HAL_OK) return false;
        running = false;
    }
    if (!hz) return true;
    unsigned period = 1000000u / hz;
    __HAL_TIM_SET_AUTORELOAD(&timer, period - 1u);
    __HAL_TIM_SET_COMPARE(&timer, TIM_CHANNEL_3, period / 2u);
    timer.Instance->EGR = TIM_EGR_UG;
    running = HAL_TIM_PWM_Start(&timer, TIM_CHANNEL_3) == HAL_OK;
    return running;
}

Fault board_init(volatile uint32_t **pixels)
{
    HAL_StatusTypeDef init = HAL_Init();
    BSP_LED_Init(LED3);
    BSP_LED_Init(LED4);
    if (init != HAL_OK || !system_clock()) return CLOCK_FAULT;
    Fault fault = panel_init(pixels);
    if (fault) return fault;
    __HAL_RCC_GPIOE_CLK_ENABLE();
    GPIO_InitTypeDef buttons = {.Pin = GPIO_PIN_2 | GPIO_PIN_3 | GPIO_PIN_4 |
                                      GPIO_PIN_5 | GPIO_PIN_6,
        .Mode = GPIO_MODE_INPUT, .Pull = GPIO_PULLUP, .Speed = GPIO_SPEED_FREQ_LOW};
    HAL_GPIO_Init(GPIOE, &buttons);
    BSP_PB_Init(BUTTON_KEY, BUTTON_MODE_GPIO);
    if (!timer_init()) return PWM_FAULT;
    __HAL_RCC_RNG_CLK_ENABLE();
    hrng.Instance = RNG;
    rng_status = HAL_RNG_Init(&hrng);
    rng_error = hrng.ErrorCode;
    if (rng_status != HAL_OK) return RNG_FAULT;
    BSP_LED_On(LED3);
    return NO_FAULT;
}

unsigned board_pins(void)
{
    uint32_t low = ~GPIOE->IDR;
    unsigned pins = 0;
    if (low & GPIO_PIN_2) pins |= MOVE_LEFT;
    if (low & GPIO_PIN_3) pins |= MOVE_RIGHT;
    if (low & GPIO_PIN_4) pins |= ROTATE;
    if (low & GPIO_PIN_5) pins |= DOWN_PRESS;
    if (low & GPIO_PIN_6) pins |= DROP;
    if (BSP_PB_GetState(BUTTON_KEY)) pins |= USER;
    return pins;
}

bool board_word(void *context, uint32_t *out)
{
    (void)context;
    rng_status = HAL_RNG_GenerateRandomNumber(&hrng, out);
    rng_error = hrng.ErrorCode;
    rng_sr = RNG->SR;
    if (rng_status != HAL_OK || rng_error ||
        (rng_sr & (RNG_SR_CECS | RNG_SR_SECS | RNG_SR_CEIS | RNG_SR_SEIS))) return false;
    rng_word = *out;
    return true;
}

void board_indicate(Fault fault, uint32_t now)
{
    uint32_t phase = now % 3000u;
    BSP_LED_Off(LED3);
    if (phase < (uint32_t)fault * 300u && phase % 300u < 150u) BSP_LED_On(LED4);
    else BSP_LED_Off(LED4);
}
