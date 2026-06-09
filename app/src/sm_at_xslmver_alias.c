/*
 * Copyright (c) 2026 eLock Tech
 *
 * SPDX-License-Identifier: LicenseRef-Nordic-5-Clause
 *
 * Backward-compatible AT command alias: AT#XSLMVER -> same response as
 * AT#XSMVER. Required because g7_ahb / g7_clcb host firmware (modem_chat
 * init script) issues AT#XSLMVER, which was renamed in upstream SM.
 *
 * Keeps the alias as an additive change so we can remove it once all hosts
 * migrate to AT#XSMVER.
 */

#include <stdint.h>
#include <modem/at_parser.h>
#include "ncs_version.h"
#include "sm_at_host.h"
#include "sm_version.h"

SM_AT_CMD_CUSTOM(xslmver, "AT#XSLMVER", handle_at_slmver);
STATIC int handle_at_slmver(enum at_parser_cmd_type cmd_type, struct at_parser *parser,
			    uint32_t param_count)
{
	ARG_UNUSED(parser);
	ARG_UNUSED(param_count);

	if (cmd_type != AT_PARSER_CMD_TYPE_SET) {
		return -EINVAL;
	}

	if (strlen(CONFIG_SM_CUSTOMER_VERSION) > 0) {
		rsp_send("\r\n#XSLMVER: %s,%s,\"%s\"\r\n",
			 STRINGIFY(SM_VERSION), STRINGIFY(NCS_VERSION_STRING),
			 CONFIG_SM_CUSTOMER_VERSION);
	} else {
		rsp_send("\r\n#XSLMVER: %s,%s\r\n",
			 STRINGIFY(SM_VERSION), STRINGIFY(NCS_VERSION_STRING));
	}
	return 0;
}
