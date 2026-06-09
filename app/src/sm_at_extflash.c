/*
 * Copyright (c) 2026 eLock Tech
 *
 * SPDX-License-Identifier: LicenseRef-Nordic-5-Clause
 *
 * AT#XEXTFLASH — external SPI NOR status command.
 *
 * Reports the runtime state of the chip referenced by the
 * `nordic,pm-ext-flash` devicetree chosen (used as full-modem-FOTA storage):
 *   - device-ready bit,
 *   - JEDEC ID (manufacturer + memory type + density),
 *   - SFDP-derived parameters (size, page, write block, erase value),
 *   - a sample read from offset 0.
 *
 * Used both for board bring-up (verifying interchangeable chip variants such
 * as W25Q64JV / BY25Q64ESSIG / AT25SF641B) and for production diagnostics
 * from the host MCU. Read-only — safe in production builds.
 *
 * Enable with CONFIG_SM_G7_EXTFLASH=y (default y).
 */

#include <stdint.h>
#include <zephyr/device.h>
#include <zephyr/drivers/flash.h>
#include <modem/at_parser.h>
#include "sm_at_host.h"

#define EXT_FLASH_DEV DEVICE_DT_GET(DT_CHOSEN(nordic_pm_ext_flash))

SM_AT_CMD_CUSTOM(xextflash, "AT#XEXTFLASH", handle_at_extflash);
STATIC int handle_at_extflash(enum at_parser_cmd_type cmd_type, struct at_parser *parser,
			      uint32_t param_count)
{
	ARG_UNUSED(parser);
	ARG_UNUSED(param_count);

	if (cmd_type != AT_PARSER_CMD_TYPE_SET && cmd_type != AT_PARSER_CMD_TYPE_READ) {
		return -EINVAL;
	}

	const struct device *dev = EXT_FLASH_DEV;

	if (!device_is_ready(dev)) {
		rsp_send("\r\n#XEXTFLASH: ready=0,name=\"%s\"\r\n", dev->name);
		return 0;
	}

	uint8_t jedec[3] = {0, 0, 0};
	int jedec_err = flash_read_jedec_id(dev, jedec);

	uint64_t size = 0;
	int size_err = flash_get_size(dev, &size);

	const struct flash_parameters *p = flash_get_parameters(dev);

	struct flash_pages_info page = {0};
	int page_err = flash_get_page_info_by_offs(dev, 0, &page);

	rsp_send("\r\n#XEXTFLASH: ready=1,name=\"%s\",jedec=%02x%02x%02x"
		 ",size=%llu,page=%u,write_block=%u,erase_value=0x%02x\r\n",
		 dev->name, jedec[0], jedec[1], jedec[2],
		 (unsigned long long)size,
		 (unsigned int)page.size,
		 p ? (unsigned int)p->write_block_size : 0,
		 p ? p->erase_value : 0);

	if (jedec_err) {
		rsp_send("\r\n#XEXTFLASH: jedec_read_err=%d\r\n", jedec_err);
	}
	if (size_err) {
		rsp_send("\r\n#XEXTFLASH: size_err=%d\r\n", size_err);
	}
	if (page_err) {
		rsp_send("\r\n#XEXTFLASH: page_err=%d\r\n", page_err);
	}

	uint8_t buf[16] = {0};
	int rerr = flash_read(dev, 0, buf, sizeof(buf));

	if (rerr == 0) {
		rsp_send("\r\n#XEXTFLASH: read@0="
			 "%02x %02x %02x %02x %02x %02x %02x %02x "
			 "%02x %02x %02x %02x %02x %02x %02x %02x\r\n",
			 buf[0], buf[1], buf[2], buf[3], buf[4], buf[5], buf[6], buf[7],
			 buf[8], buf[9], buf[10], buf[11], buf[12], buf[13], buf[14], buf[15]);
	} else {
		rsp_send("\r\n#XEXTFLASH: read_err=%d\r\n", rerr);
	}

	return 0;
}
