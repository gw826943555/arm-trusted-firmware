/*
 * Copyright (c) 2015-2024, ARM Limited and Contributors. All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include <platform_def.h>

#include <arch.h>
#include <arch_helpers.h>
#include <common/bl_common.h>
#include <common/debug.h>
#include <lib/mmio.h>
#include <lib/xlat_tables/xlat_mmu_helpers.h>
#include <lib/xlat_tables/xlat_tables_defs.h>
#include <drivers/generic_delay_timer.h>
#include <plat/common/platform.h>

#include <rpi_shared.h>

/* Data structure which holds the extents of the trusted SRAM for BL1 */
static meminfo_t bl1_tzram_layout;

meminfo_t *bl1_plat_sec_mem_layout(void)
{
	return &bl1_tzram_layout;
}

static void ldelay(register_t delay)
{
	__asm__ volatile (
		"1:\tcbz %0, 2f\n\t"
		"sub %0, %0, #1\n\t"
		"b 1b\n"
		"2:"
		: "=&r" (delay) : "0" (delay)
	);
}

/*******************************************************************************
 * Perform any BL1 specific platform actions.
 ******************************************************************************/
void bl1_early_platform_setup(void)
{
	/*
	 * LOCAL_CONTROL:
	 * Bit 9 clear: Increment by 1 (vs. 2).
	 * Bit 8 clear: Timer source is 19.2MHz crystal (vs. APB).
	 */
	mmio_write_32(RPI4_LOCAL_CONTROL_BASE_ADDRESS, 0);

	/* LOCAL_PRESCALER; divide-by (0x80000000 / register_val) == 1 */
	mmio_write_32(RPI4_LOCAL_CONTROL_PRESCALER, 0x80000000);

	/* Early GPU firmware revisions need a little break here. */
	ldelay(100000);

	/* Initialize the console to provide early debug support */
	rpi3_console_init();

	/*
	 * Write the System Timer Frequency to CNTFRQ manually, this
	 * is required to use the delay_timer functionality.
	 */
	write_cntfrq_el0(plat_get_syscnt_freq2());

	/* Enable arch timer */
	generic_delay_timer_init();

	/* Allow BL1 to see the whole Trusted RAM */
	bl1_tzram_layout.total_base = BL_RAM_BASE;
	bl1_tzram_layout.total_size = BL_RAM_SIZE;
}

/******************************************************************************
 * Perform the very early platform specific architecture setup.  This only
 * does basic initialization. Later architectural setup (bl1_arch_setup())
 * does not do anything platform specific.
 *****************************************************************************/
void bl1_plat_arch_setup(void)
{
	rpi3_setup_page_tables(bl1_tzram_layout.total_base,
			       bl1_tzram_layout.total_size,
			       BL_CODE_BASE, BL1_CODE_END,
			       BL1_RO_DATA_BASE, BL1_RO_DATA_END
#if USE_COHERENT_MEM
			       , BL_COHERENT_RAM_BASE, BL_COHERENT_RAM_END
#endif
			      );

	enable_mmu_el3(0);
}

void bl1_platform_setup(void)
{
	uint32_t __unused rev;
	int __unused rc;

	rc = rpi3_vc_hardware_get_board_revision(&rev);

	if (rc == 0) {
		const char __unused *model, __unused *info;

		switch (rev) {
		/* 1GB */
		case 0xa03111:
			model = "Raspberry Pi 4 Model B Rev 1.1";
			info = "(1GB, Sony, UK)";
			break;
		case 0xa03112:
			model = "Raspberry Pi 4 Model B Rev 1.2";
			info = "(1GB, Sony, UK)";
			break;
		case 0xa03114:
			model = "Raspberry Pi 4 Model B Rev 1.4";
			info = "(1GB, Sony, UK)";
			break;
		case 0xa03115:
			model = "Raspberry Pi 4 Model B Rev 1.5";
			info = "(1GB, Sony, UK)";
			break;
		/* 2GB */
		case 0xb03111:
			model = "Raspberry Pi 4 Model B Rev 1.1";
			info = "(2GB, Sony, UK)";
			break;
		case 0xb03112:
			model = "Raspberry Pi 4 Model B Rev 1.2";
			info = "(2GB, Sony, UK)";
			break;
		case 0xb03114:
			model = "Raspberry Pi 4 Model B Rev 1.4";
			info = "(2GB, Sony, UK)";
			break;
		case 0xb03115:
			model = "Raspberry Pi 4 Model B Rev 1.5";
			info = "(2GB, Sony, UK)";
			break;
		/* 4GB */
		case 0xc03111:
			model = "Raspberry Pi 4 Model B Rev 1.1";
			info = "(4GB, Sony, UK)";
			break;
		case 0xc03112:
			model = "Raspberry Pi 4 Model B Rev 1.2";
			info = "(4GB, Sony, UK)";
			break;
		case 0xc03114:
			model = "Raspberry Pi 4 Model B Rev 1.4";
			info = "(4GB, Sony, UK)";
			break;
		case 0xc03115:
			model = "Raspberry Pi 4 Model B Rev 1.5";
			info = "(4GB, Sony, UK)";
			break;
		/* 8GB */
		case 0xd03111:
			model = "Raspberry Pi 4 Model B Rev 1.1";
			info = "(8GB, Sony, UK)";
			break;
		case 0xd03112:
			model = "Raspberry Pi 4 Model B Rev 1.2";
			info = "(8GB, Sony, UK)";
			break;
		case 0xd03114:
			model = "Raspberry Pi 4 Model B Rev 1.4";
			info = "(8GB, Sony, UK)";
			break;
		case 0xd03115:
			model = "Raspberry Pi 4 Model B Rev 1.5";
			info = "(8GB, Sony, UK)";
			break;
		default:
			model = "Unknown";
			info = "(Unknown)";
			ERROR("rpi4: Unknown board revision 0x%08x\n", rev);
			break;
		}

		NOTICE("rpi4: Detected: %s %s [0x%08x]\n", model, info, rev);
	} else {
		ERROR("rpi4: Unable to detect board revision\n");
	}

	/* Initialise the IO layer and register platform IO devices */
	plat_rpi3_io_setup();
}
