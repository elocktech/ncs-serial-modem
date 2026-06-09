/*
 * Copyright (c) 2023 Nordic Semiconductor ASA
 *
 * SPDX-License-Identifier: LicenseRef-Nordic-5-Clause
 */

#ifndef SM_UART_HANDLER_
#define SM_UART_HANDLER_

/** @file sm_uart_handler.h
 *
 * @brief pure UART handler for Serial Modem
 * @{
 */
#include "sm_trap_macros.h"
#include <zephyr/device.h>
#include <zephyr/drivers/uart.h>
#include <zephyr/modem/pipe.h>

#define UART_RX_MARGIN_MS	10

extern const struct device *const sm_uart_dev;
extern uint32_t sm_uart_baudrate;

/**
 * @brief UART pipe transmit callback type.
 *
 * @retval Amount of bytes written on success, otherwise a negative error code.
 */
typedef int (*sm_pipe_tx_t)(const uint8_t *data, size_t len, bool urc);

/**
 * @brief Get the UART pipe instance.
 *
 * @retval Pointer to the UART modem_pipe, or NULL if not initialized.
 */
struct modem_pipe *sm_uart_pipe_get(void);

/**
 * @brief Reconfigure the UART (baudrate, flow control, framing) at runtime.
 *
 * Closes the modem pipe, applies @p cfg via uart_configure(), reopens the
 * modem pipe. Mirrors the sequence in handle_at_ipr so out-of-file AT command
 * handlers (AT+IFC) can switch UART parameters without leaving the modem_pipe
 * state out of sync.
 *
 * @param cfg New UART configuration to apply.
 *
 * @retval 0 on success, negative errno on failure.
 */
int sm_uart_handler_reconfigure(const struct uart_config *cfg);

/** @} */

#endif /* SM_UART_HANDLER_ */
