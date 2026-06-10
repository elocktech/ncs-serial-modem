/*
 * Copyright (c) 2026 eLock Tech
 *
 * SPDX-License-Identifier: LicenseRef-Nordic-5-Clause
 *
 * Production pin self-test. At boot, briefly drives the modem's two
 * host-facing signal lines so a jig or scope can verify both traces:
 *   - UART RTS (P0.16) high for 100 ms,
 *   - the indicate line (P0.18) low for 100 ms,
 * then hands RTS back to UARTE and holds the indicate line high as the
 * "modem firmware alive" signal the host samples at boot.
 *
 * RTS is a UARTE pin: pinctrl routes UARTE's RTS signal to the pad via
 * PSEL.RTS, so a plain GPIO write is overridden by the peripheral and the
 * level barely moves. The test therefore parks UARTE's RTS/CTS PSEL for the
 * pulse, then writes the saved PSEL values back so UARTE reclaims the pad.
 */

#include <zephyr/init.h>
#include <zephyr/device.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>
#include <hal/nrf_uarte.h>

LOG_MODULE_REGISTER(sm_g7_pintest, CONFIG_SM_LOG_LEVEL);

#define USER_NODE DT_PATH(zephyr_user)

#if DT_NODE_HAS_PROP(USER_NODE, rts_test_gpios) && \
	DT_NODE_HAS_PROP(USER_NODE, indicate_gpios)

#define SM_G7_PINTEST_PULSE_MS 100

static const struct gpio_dt_spec rts = GPIO_DT_SPEC_GET(USER_NODE, rts_test_gpios);
static const struct gpio_dt_spec indicate = GPIO_DT_SPEC_GET(USER_NODE, indicate_gpios);

static int sm_g7_pintest_init(void)
{
	NRF_UARTE_Type *uarte = (NRF_UARTE_Type *)DT_REG_ADDR(DT_NODELABEL(uart0));
	uint32_t saved_rts_psel;
	uint32_t saved_cts_psel;

	if (!gpio_is_ready_dt(&rts) || !gpio_is_ready_dt(&indicate)) {
		LOG_ERR("pintest: GPIO not ready");
		return -ENODEV;
	}

	/* Free RTS/CTS from UARTE so the GPIO can actually drive the RTS pad.
	 * Safe here: uart0 is initialised (PRE_KERNEL_1) but the AT host has
	 * not started yet (POST_KERNEL/100), and HWFC is off at boot. */
	saved_rts_psel = uarte->PSEL.RTS;
	saved_cts_psel = uarte->PSEL.CTS;
	nrf_uarte_hwfc_pins_disconnect(uarte);

	(void)gpio_pin_configure_dt(&rts, GPIO_OUTPUT_ACTIVE);      /* RTS active = high */
	(void)gpio_pin_configure_dt(&indicate, GPIO_OUTPUT_ACTIVE); /* indicate active = low */

	k_msleep(SM_G7_PINTEST_PULSE_MS);

	/* Hand RTS/CTS back to UARTE; hold indicate inactive (high) = alive. */
	uarte->PSEL.RTS = saved_rts_psel;
	uarte->PSEL.CTS = saved_cts_psel;
	(void)gpio_pin_configure_dt(&indicate, GPIO_OUTPUT_INACTIVE);

	LOG_INF("pintest: pulsed RTS high + indicate low for %d ms", SM_G7_PINTEST_PULSE_MS);
	return 0;
}

SYS_INIT(sm_g7_pintest_init, POST_KERNEL, 50);

#endif /* rts_test_gpios && indicate_gpios */
