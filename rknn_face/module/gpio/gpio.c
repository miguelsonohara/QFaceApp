#include "gpio.h"

#include <stdio.h>
#include <string.h>
#include <unistd.h>

static int flashLedGpio;
static int relayGpio;

/**
 * @brief Exports a GPIO pin to sysfs
 * 
 * @param gpio The GPIO pin number
 * @return int 0 on success, -1 on failure
 */
static int gpio_export(unsigned int gpio) {
    int fd, len;
    char buf[MAX_BUF];

    fd = open(SYSFS_GPIO_DIR "/export", O_WRONLY);
    if (fd < 0) {
        perror("Error opening export");
        return -1;
    }

    len = snprintf(buf, sizeof(buf), "%d", gpio);
    write(fd, buf, len);
    close(fd);
    return 0;
}

/**
 * @brief Sets the direction of a GPIO pin
 * 
 * @param gpio The GPIO pin number
 * @param direction The direction to set ("in" or "out")
 * @return int 0 on success, -1 on failure
 */
static int gpio_set_direction(unsigned int gpio, const char *direction) {
    int fd, len;
    char buf[MAX_BUF];

    len = snprintf(buf, sizeof(buf), SYSFS_GPIO_DIR "/gpio%d/direction", gpio);
    fd = open(buf, O_WRONLY);
    if (fd < 0) {
        perror("Error opening direction");
        return -1;
    }

    write(fd, direction, strlen(direction) + 1);
    close(fd);
    return 0;
}

/**
 * @brief Sets the value of a GPIO pin
 * 
 * @param gpio The GPIO pin number
 * @param value The value to set (0 for low, 1 for high)
 * @return int 0 on success, -1 on failure
 */
static int gpio_set_value(unsigned int gpio, unsigned int value) {
    int fd, len;
    char buf[MAX_BUF];

    len = snprintf(buf, sizeof(buf), SYSFS_GPIO_DIR "/gpio%d/value", gpio);
    fd = open(buf, O_WRONLY);
    if (fd < 0) {
        perror("Error opening value");
        return -1;
    }

    write(fd, value ? "1" : "0", 2);
    close(fd);
    return 0;
}

/**
 * @brief Unexports a GPIO pin from sysfs
 * 
 * @param gpio The GPIO pin number
 * @return int 0 on success, -1 on failure
 */
static int gpio_unexport(unsigned int gpio) {
    int fd, len;
    char buf[MAX_BUF];

    fd = open(SYSFS_GPIO_DIR "/unexport", O_WRONLY);
    if (fd < 0) {
        perror("Error opening unexport");
        return -1;
    }

    len = snprintf(buf, sizeof(buf), "%d", gpio);
    write(fd, buf, len);
    close(fd);
    return 0;
}

int flashLedInit(unsigned int gpio) {
    flashLedGpio = gpio;
    if (gpio_export(flashLedGpio) < 0) {
        return -1;
    }

    if (gpio_set_direction(flashLedGpio, "out") < 0) {
        gpio_unexport(flashLedGpio);
        return -1;
    }
    return 0;
}

int flashLedDeinit() {
    if (gpio_unexport(flashLedGpio) < 0) {
        return -1;
    }
    return 0;
}

int flashLedControl(unsigned int value) {
    if (value < 0 || value > 1) {
        return -1;
    }
    if (gpio_set_value(flashLedGpio, value) < 0) {
        gpio_unexport(flashLedGpio);
        return -1;
    }
    return 0;
}

int relayInit(unsigned int gpio) {
    relayGpio = gpio;
    if (gpio_export(relayGpio) < 0) {
        return -1;
    }

    if (gpio_set_direction(relayGpio, "out") < 0) {
        gpio_unexport(relayGpio);
        return -1;
    }
    return 0;
}

int relayDeinit() {
    if (gpio_unexport(relayGpio) < 0) {
        return -1;
    }
    return 0;
}

int relayControl(unsigned int value) {
    if (value < 0 || value > 1) {
        return -1;
    }
    if (gpio_set_value(relayGpio, value) < 0) {
        gpio_unexport(relayGpio);
        return -1;
    }
    return 0;
}
