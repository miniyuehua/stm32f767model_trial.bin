#ifndef BSP_LED_H
#define BSP_LED_H

typedef enum {
    BSP_LED1 = 0,
    BSP_LED2 = 1
} bsp_led_id_t;

void bsp_led_init(void);
void bsp_led_on(bsp_led_id_t led);
void bsp_led_off(bsp_led_id_t led);
void bsp_led_toggle(bsp_led_id_t led);

#endif