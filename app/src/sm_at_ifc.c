/*
 * Copyright (c) 2026 eLock Tech
 *
 * SPDX-License-Identifier: LicenseRef-Nordic-5-Clause
 *
 * AT+IFC — DTE-DCE local data flow control (3GPP TS 27.007 §6.2 / V.250
 * §6.2.10).
 *
 * Mirror to AT+IPR (which only changes baudrate). Lets the host bring the
 * UART link up at the 3GPP factory default (115200, no flow control) and
 * then upgrade to RTS/CTS hardware flow control before raising the
 * baudrate via AT+IPR. This is the standard "boot 115200 NONE → switch to
 * 460800 + HWFC" pattern used by Zephyr's modem_cellular driver
 * set_baudrate_chat_script.
 *
 * Syntax (3GPP):
 *   AT+IFC=<dce_by_dte>,<dte_by_dce>     set
 *     0,0  no flow control on either direction
 *     2,2  RTS/CTS hardware flow control (only supported variant)
 *   AT+IFC?                               read, e.g. "+IFC: 2,2"
 *   AT+IFC=?                              list, "+IFC: (0,2),(0,2)"
 *
 * Restrictions:
 *   - The two parameters must match (asymmetric flow control is not
 *     supported by the underlying nRF UARTE peripheral / Zephyr UART API).
 *   - XON/XOFF (value 1) is not supported.
 *   - Cannot be changed while CMUX is active. Issue before AT#XCMUX=1.
 *
 * The new RTS/CTS behaviour relies on RTS and CTS pins being already
 * assigned to UARTE in the board pinctrl. The board's common.dts ships
 * them in `uart0_default` regardless of the boot-time hw-flow-control
 * setting, so toggling the flow_ctrl flag at runtime is sufficient.
 */

#include <stdint.h>
#include <zephyr/device.h>
#include <zephyr/drivers/uart.h>
#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>
#include <modem/at_parser.h>

#include "sm_at_host.h"
#include "sm_cmux.h"
#include "sm_defines.h"
#include "sm_uart_handler.h"

LOG_MODULE_REGISTER(sm_at_ifc, CONFIG_SM_LOG_LEVEL);

SM_AT_CMD_CUSTOM(ifc, "AT+IFC", handle_at_ifc);
static int handle_at_ifc(enum at_parser_cmd_type cmd_type, struct at_parser *parser,
			 uint32_t param_count)
{
	int err;
	struct uart_config cfg;

	err = uart_config_get(sm_uart_dev, &cfg);
	if (err) {
		LOG_ERR("uart_config_get: %d", err);
		return err;
	}

	if (cmd_type == AT_PARSER_CMD_TYPE_READ) {
		unsigned int v = (cfg.flow_ctrl == UART_CFG_FLOW_CTRL_RTS_CTS) ? 2 : 0;

		rsp_send("\r\n+IFC: %u,%u\r\n", v, v);
		return 0;
	}

	if (cmd_type == AT_PARSER_CMD_TYPE_TEST) {
		/* (DCE_by_DTE supported), (DTE_by_DCE supported) */
		rsp_send("\r\n+IFC: (0,2),(0,2)\r\n");
		return 0;
	}

	if (cmd_type != AT_PARSER_CMD_TYPE_SET || param_count != 3) {
		return -EINVAL;
	}

	if (sm_cmux_is_started()) {
		LOG_ERR("AT+IFC: cannot change flow control while CMUX is active");
		return -EBUSY;
	}

	uint16_t dce_by_dte;
	uint16_t dte_by_dce;

	err = at_parser_num_get(parser, 1, &dce_by_dte);
	if (err) {
		return err;
	}
	err = at_parser_num_get(parser, 2, &dte_by_dce);
	if (err) {
		return err;
	}

	if (dce_by_dte != dte_by_dce) {
		LOG_ERR("AT+IFC: asymmetric flow control not supported (got %u,%u)",
			dce_by_dte, dte_by_dce);
		return -EINVAL;
	}

	enum uart_config_flow_control new_flow;

	switch (dce_by_dte) {
	case 0:
		new_flow = UART_CFG_FLOW_CTRL_NONE;
		break;
	case 2:
		new_flow = UART_CFG_FLOW_CTRL_RTS_CTS;
		break;
	default:
		LOG_ERR("AT+IFC: only values 0 (none) and 2 (RTS/CTS) are supported");
		return -EINVAL;
	}

	if (cfg.flow_ctrl == new_flow) {
		/* No change — let the framework send OK at the existing config. */
		return 0;
	}

	/* Send OK on the OLD config first, then briefly let the UART TX flush
	 * so the host actually sees the OK before we reconfigure underneath it.
	 */
	rsp_send_ok();
	k_sleep(SM_UART_RESPONSE_DELAY);

	cfg.flow_ctrl = new_flow;
	err = sm_uart_handler_reconfigure(&cfg);
	if (err) {
		LOG_ERR("AT+IFC: sm_uart_handler_reconfigure failed (%d)", err);
		return err;
	}

	LOG_INF("UART flow control: %s",
		(new_flow == UART_CFG_FLOW_CTRL_RTS_CTS) ? "RTS/CTS" : "none");

	/* OK has already been sent above at the old config. Tell the framework
	 * not to send another one at the new config.
	 */
	return -SILENT_AT_COMMAND_RET;
}
