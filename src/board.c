#include "board.h"

enum {
    LED_GREEN_PIN = 0,
    LED_BLUE_PIN = 7,
    LED_RED_PIN = 14,
    MODE_BASE_PIN = 13,   /* D3 / PE13 */
    MODE_SHIFT1_PIN = 14, /* D4 / PF14 */
    MODE_SHIFT2_PIN = 11, /* D5 / PE11 */
    BUTTON1_PIN = 13,     /* On-board B1 / PC13 */
    BUTTON2_PIN = 9,      /* D6 / PE9 */
    BUTTON3_PIN = 13,     /* D7 / PF13 */
    BUTTON4_PIN = 12      /* D8 / PF12 */
};

static void green_led_init_direct_memory(void)
{
    volatile uint32_t *const rcc_ahb1enr = (volatile uint32_t *)0x40023830UL;
    volatile uint32_t *const gpiob_moder = (volatile uint32_t *)0x40020400UL;
    volatile uint32_t *const gpiob_otyper = (volatile uint32_t *)0x40020404UL;
    volatile uint32_t *const gpiob_ospeedr = (volatile uint32_t *)0x40020408UL;
    volatile uint32_t *const gpiob_pupdr = (volatile uint32_t *)0x4002040CUL;

    *rcc_ahb1enr |= (1UL << 1);
    *gpiob_moder = (*gpiob_moder & ~(3UL << (LED_GREEN_PIN * 2))) |
                   (1UL << (LED_GREEN_PIN * 2));
    *gpiob_otyper &= ~(1UL << LED_GREEN_PIN);
    *gpiob_ospeedr &= ~(3UL << (LED_GREEN_PIN * 2));
    *gpiob_pupdr &= ~(3UL << (LED_GREEN_PIN * 2));
}

static void blue_led_init_custom_macros(void)
{
    LAB_RCC_AHB1ENR |= (1UL << 1);
    LAB_MODIFY_REG(LAB_GPIOB_MODER, 3UL << (LED_BLUE_PIN * 2),
                   1UL << (LED_BLUE_PIN * 2));
    LAB_MODIFY_REG(LAB_GPIOB_OTYPER, 1UL << LED_BLUE_PIN, 0UL);
    LAB_MODIFY_REG(LAB_GPIOB_OSPEEDR, 3UL << (LED_BLUE_PIN * 2), 0UL);
    LAB_MODIFY_REG(LAB_GPIOB_PUPDR, 3UL << (LED_BLUE_PIN * 2), 0UL);
}

static void cmsis_outputs_init(void)
{
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOBEN | RCC_AHB1ENR_GPIOEEN |
                    RCC_AHB1ENR_GPIOFEN;
    __DSB();

    GPIOB->MODER = (GPIOB->MODER & ~(3UL << (LED_RED_PIN * 2))) |
                   (1UL << (LED_RED_PIN * 2));
    GPIOB->OTYPER &= ~(1UL << LED_RED_PIN);
    GPIOB->OSPEEDR &= ~(3UL << (LED_RED_PIN * 2));
    GPIOB->PUPDR &= ~(3UL << (LED_RED_PIN * 2));

    /* External mode LEDs: D3/PE13, D4/PF14, D5/PE11. */
    GPIOE->MODER = (GPIOE->MODER & ~((3UL << (MODE_BASE_PIN * 2)) |
                                     (3UL << (MODE_SHIFT2_PIN * 2)))) |
                    (1UL << (MODE_BASE_PIN * 2)) |
                    (1UL << (MODE_SHIFT2_PIN * 2));
    GPIOE->OTYPER &= ~((1UL << MODE_BASE_PIN) | (1UL << MODE_SHIFT2_PIN));
    GPIOE->PUPDR &= ~((3UL << (MODE_BASE_PIN * 2)) |
                      (3UL << (MODE_SHIFT2_PIN * 2)));

    GPIOF->MODER = (GPIOF->MODER & ~(3UL << (MODE_SHIFT1_PIN * 2))) |
                    (1UL << (MODE_SHIFT1_PIN * 2));
    GPIOF->OTYPER &= ~(1UL << MODE_SHIFT1_PIN);
    GPIOF->PUPDR &= ~(3UL << (MODE_SHIFT1_PIN * 2));
}

static void buttons_init_cmsis(void)
{
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOCEN | RCC_AHB1ENR_GPIOEEN |
                    RCC_AHB1ENR_GPIOFEN;
    __DSB();

    GPIOC->MODER &= ~(3UL << (BUTTON1_PIN * 2));
    GPIOC->PUPDR &= ~(3UL << (BUTTON1_PIN * 2));

    GPIOE->MODER &= ~(3UL << (BUTTON2_PIN * 2));
    GPIOE->PUPDR = (GPIOE->PUPDR & ~(3UL << (BUTTON2_PIN * 2))) |
                   (1UL << (BUTTON2_PIN * 2));

    GPIOF->MODER &= ~((3UL << (BUTTON3_PIN * 2)) |
                      (3UL << (BUTTON4_PIN * 2)));
    GPIOF->PUPDR = (GPIOF->PUPDR & ~((3UL << (BUTTON3_PIN * 2)) |
                                     (3UL << (BUTTON4_PIN * 2)))) |
                   (1UL << (BUTTON3_PIN * 2)) |
                   (1UL << (BUTTON4_PIN * 2));
}

void board_init(void)
{
    green_led_init_direct_memory();
    blue_led_init_custom_macros();
    cmsis_outputs_init();
    buttons_init_cmsis();
    board_set_color_leds(0UL);
    board_set_mode_leds(0UL);
}

void board_set_color_leds(uint32_t mask)
{
    volatile uint32_t *const gpiob_bsrr = (volatile uint32_t *)0x40020418UL;

    *gpiob_bsrr = ((mask & (1UL << 0)) != 0UL)
                      ? (1UL << LED_GREEN_PIN)
                      : (1UL << (LED_GREEN_PIN + 16));

    if ((mask & (1UL << 1)) != 0UL) {
        BLUE_LED_ON();
    } else {
        BLUE_LED_OFF();
    }

    GPIOB->BSRR = ((mask & (1UL << 2)) != 0UL)
                      ? (1UL << LED_RED_PIN)
                      : (1UL << (LED_RED_PIN + 16));
}

void board_set_mode_leds(uint32_t mode)
{
    GPIOE->BSRR = ((mode == 0UL) ? (1UL << MODE_BASE_PIN)
                                 : (1UL << (MODE_BASE_PIN + 16))) |
                  ((mode == 2UL) ? (1UL << MODE_SHIFT2_PIN)
                                 : (1UL << (MODE_SHIFT2_PIN + 16)));
    GPIOF->BSRR = (mode == 1UL) ? (1UL << MODE_SHIFT1_PIN)
                                : (1UL << (MODE_SHIFT1_PIN + 16));
}

bool board_button_pressed(uint32_t button_index)
{
    switch (button_index) {
    case 0UL:
        return (GPIOC->IDR & (1UL << BUTTON1_PIN)) != 0UL;
    case 1UL:
        return (GPIOE->IDR & (1UL << BUTTON2_PIN)) == 0UL;
    case 2UL:
        return (GPIOF->IDR & (1UL << BUTTON3_PIN)) == 0UL;
    case 3UL:
        return (GPIOF->IDR & (1UL << BUTTON4_PIN)) == 0UL;
    default:
        return false;
    }
}
