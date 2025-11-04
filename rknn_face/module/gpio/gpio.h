/**
 * @file gpio.h
 * @author Your Name (you@domain.com)
 * @brief Provides functions for controlling GPIO pins on Rockchip RK3566 using sysfs interface for LED and relay operations
 * @version 0.1
 * @date 2025-08-13
 * 
 * @copyright Copyright (c) 2025
 * 
 */
#ifndef GPIO_H
#define GPIO_H

#ifdef __cplusplus
extern "C" {
#endif

#include <fcntl.h>

#define SYSFS_GPIO_DIR "/sys/class/gpio"
#define MAX_BUF 64

/**
 * @brief Initializes the LED GPIO pin
 * 
 * @param gpio The GPIO pin number (e.g., GPIO1_A4: bank=1, group=A (0), index=4 => pin = 1 * 32 + 0 * 8 + 4 = 36)
 * @return int 0 on success, -1 on failure
 */
int flashLedInit(unsigned int gpio);

/**
 * @brief Deinitializes the LED GPIO pin
 * 
 * @return int 0 on success, -1 on failure
 */
int flashLedDeinit(void);

/**
 * @brief Controls the LED GPIO pin state
 * 
 * @param value The value to set (0 for low, 1 for high)
 * @return int 0 on success, -1 on failure
 */
int flashLedControl(unsigned int value);

/**
 * @brief Initializes the relay GPIO pin
 * 
 * @param gpio The GPIO pin number (e.g., GPIO1_A4: bank=1, group=A (0), index=4 => pin = 1 * 32 + 0 * 8 + 4 = 36)
 * @return int 0 on success, -1 on failure
 */
int relayInit(unsigned int gpio);

/**
 * @brief Deinitializes the relay GPIO pin
 * 
 * @return int 0 on success, -1 on failure
 */
int relayDeinit(void);

/**
 * @brief Controls the relay GPIO pin state
 * 
 * @param value The value to set (0 for low, 1 for high)
 * @return int 0 on success, -1 on failure
 */
int relayControl(unsigned int value);

#ifdef __cplusplus
}
#endif

#endif
