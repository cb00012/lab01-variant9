#ifndef BOARD_H
#define BOARD_H

#include <stdbool.h>
#include <stdint.h>
#include "stm32f4xx.h"

/* Custom register directives/macros used for the blue LED (PB7). */
#define LAB_REG32(address) (*(volatile uint32_t *)(address))
#define LAB_RCC_AHB1ENR    LAB_REG32(0x40023830UL)
#define LAB_GPIOB_MODER    LAB_REG32(0x40020400UL)
#define LAB_GPIOB_OTYPER   LAB_REG32(0x40020404UL)
#define LAB_GPIOB_OSPEEDR  LAB_REG32(0x40020408UL)
#define LAB_GPIOB_PUPDR    LAB_REG32(0x4002040CUL)
#define LAB_GPIOB_BSRR     LAB_REG32(0x40020418UL)

#define LAB_MODIFY_REG(reg, clear_mask, set_mask) \
    ((reg) = ((reg) & ~(clear_mask)) | (set_mask))

#define BLUE_LED_ON()  (LAB_GPIOB_BSRR = (1UL << 7))
#define BLUE_LED_OFF() (LAB_GPIOB_BSRR = (1UL << (7 + 16)))

void board_init(void);
void board_set_color_leds(uint32_t mask);
void board_set_mode_leds(uint32_t mode);
bool board_button_pressed(uint32_t button_index);

#endif
