/*
 * Copyright (c) 2026 eLock Tech
 *
 * SPDX-License-Identifier: LicenseRef-Nordic-5-Clause
 *
 * Drives a single GPIO HIGH after boot. The g7_ahb / g7_clcb host MCU
 * reads this pin to detect that the modem firmware is alive.
 *
 * This is independent of the upstream SM ctrl-pin / DTR / RI mechanisms.
 */

#include <zephyr/init.h>
#include <zephyr/device.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/logging/log.h>

LOG_MODULE_REGISTER(sm_g7_indicator, CONFIG_SM_LOG_LEVEL);

#define G7_INDICATOR_GPIO_NODE DT_NODELABEL(gpio0)

static int sm_g7_indicator_init(void)
{
	const struct device *gpio = DEVICE_DT_GET(G7_INDICATOR_GPIO_NODE);
	int rc;

	if (!device_is_ready(gpio)) {
		LOG_ERR("g7 indicator: gpio0 not ready");
		return -ENODEV;
	}

	rc = gpio_pin_configure(gpio, CONFIG_SM_G7_INDICATOR_GPIO_PIN,
				GPIO_OUTPUT_HIGH);
	if (rc) {
		LOG_ERR("g7 indicator: pin P0.%d config failed (%d)",
			CONFIG_SM_G7_INDICATOR_GPIO_PIN, rc);
		return rc;
	}

	LOG_INF("g7 indicator: P0.%d driven HIGH",
		CONFIG_SM_G7_INDICATOR_GPIO_PIN);
	return 0;
}

SYS_INIT(sm_g7_indicator_init, APPLICATION, CONFIG_KERNEL_INIT_PRIORITY_DEFAULT);
