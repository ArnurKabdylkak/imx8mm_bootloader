// SPDX-License-Identifier: GPL-2.0
/*
 * Copyright 2019 NXP
 * Peng Fan <peng.fan@nxp.com>
 */
#include <common.h>
#include <clk.h>
#include <clk-uclass.h>
#include <dm.h>
#include <log.h>
#include <asm/arch/clock.h>
#include <asm/arch/imx-regs.h>
#include <dt-bindings/clock/imx8mm-clock.h>
#include "clk.h"

#define PLL_1416X_RATE(_rate, _m, _p, _s) \
	{ \
		.rate = (_rate), \
		.mdiv = (_m), \
		.pdiv = (_p), \
		.sdiv = (_s), \
	}

#define PLL_1443X_RATE(_rate, _m, _p, _s, _k) \
	{ \
		.rate = (_rate), \
		.mdiv = (_m), \
		.pdiv = (_p), \
		.sdiv = (_s), \
		.kdiv = (_k), \
	}

static const struct imx_pll14xx_rate_table imx8mm_pll1416x_tbl[] = {
	PLL_1416X_RATE(1800000000U, 225, 3, 0),
	PLL_1416X_RATE(1600000000U, 200, 3, 0),
	PLL_1416X_RATE(1200000000U, 300, 3, 1),
	PLL_1416X_RATE(1000000000U, 250, 3, 1),
	PLL_1416X_RATE(800000000U, 200, 3, 1),
	PLL_1416X_RATE(750000000U, 250, 2, 2),
	PLL_1416X_RATE(700000000U, 350, 3, 2),
	PLL_1416X_RATE(600000000U, 300, 3, 2),
};

static const struct imx_pll14xx_rate_table imx8mm_drampll_tbl[] = {
	PLL_1443X_RATE(650000000U, 325, 3, 2, 0),
};

/* Added for display support: general rate table for audio/video PLLs (1443X type with fractional support) */
static const struct imx_pll14xx_rate_table imx8mm_audvid_pll_tbl[] = {
	PLL_1443X_RATE(650000000U, 325, 3, 2, 0),
	PLL_1443X_RATE(594000000U, 99, 1, 2, 0),
	PLL_1443X_RATE(393216000U, 262, 2, 3, 9437),
	PLL_1443X_RATE(361267200U, 361, 3, 3, 17511),
	PLL_1443X_RATE(722534400U, 361, 3, 2, 17511),
	PLL_1443X_RATE(786432000U, 262, 2, 2, 9437),
};

static struct imx_pll14xx_clk imx8mm_dram_pll __initdata = {
	.type = PLL_1443X,
	.rate_table = imx8mm_drampll_tbl,
	.rate_count = ARRAY_SIZE(imx8mm_drampll_tbl),
};

/* Added for display support: PLL config for audio_pll1 (used in display clock sources) */
static struct imx_pll14xx_clk imx8mm_audio_pll1 __initdata = {
	.type = PLL_1443X,
	.rate_table = imx8mm_audvid_pll_tbl,
	.rate_count = ARRAY_SIZE(imx8mm_audvid_pll_tbl),
};

/* Added for display support: PLL config for audio_pll2 (used in display clock sources) */
static struct imx_pll14xx_clk imx8mm_audio_pll2 __initdata = {
	.type = PLL_1443X,
	.rate_table = imx8mm_audvid_pll_tbl,
	.rate_count = ARRAY_SIZE(imx8mm_audvid_pll_tbl),
};

/* Added for display support: PLL config for video_pll1 (used in display clock sources) */
static struct imx_pll14xx_clk imx8mm_video_pll1 __initdata = {
	.type = PLL_1443X,
	.rate_table = imx8mm_audvid_pll_tbl,
	.rate_count = ARRAY_SIZE(imx8mm_audvid_pll_tbl),
};

static struct imx_pll14xx_clk imx8mm_arm_pll __initdata = {
	.type = PLL_1416X,
	.rate_table = imx8mm_pll1416x_tbl,
	.rate_count = ARRAY_SIZE(imx8mm_pll1416x_tbl),
};

static struct imx_pll14xx_clk imx8mm_sys_pll __initdata = {
	.type = PLL_1416X,
	.rate_table = imx8mm_pll1416x_tbl,
	.rate_count = ARRAY_SIZE(imx8mm_pll1416x_tbl),
};

static const char *pll_ref_sels[] = { "clock-osc-24m", "dummy", "dummy", "dummy", };

static const char *dram_pll_bypass_sels[] = {"dram_pll", "dram_pll_ref_sel", };
static const char *arm_pll_bypass_sels[] = {"arm_pll", "arm_pll_ref_sel", };
static const char *sys_pll1_bypass_sels[] = {"sys_pll1", "sys_pll1_ref_sel", };
static const char *sys_pll2_bypass_sels[] = {"sys_pll2", "sys_pll2_ref_sel", };
static const char *sys_pll3_bypass_sels[] = {"sys_pll3", "sys_pll3_ref_sel", };

/* Added for display support: bypass selections for audio_pll1 */
static const char *audio_pll1_bypass_sels[] = {"audio_pll1", "audio_pll1_ref_sel", };

/* Added for display support: bypass selections for audio_pll2 */
static const char *audio_pll2_bypass_sels[] = {"audio_pll2", "audio_pll2_ref_sel", };

/* Added for display support: bypass selections for video_pll1 */
static const char *video_pll1_bypass_sels[] = {"video_pll1", "video_pll1_ref_sel", };

static const char *imx8mm_a53_sels[] = {
	"clock-osc-24m", "arm_pll_out", "sys_pll2_500m", "sys_pll2_1000m",
	"sys_pll1_800m", "sys_pll1_400m", "audio_pll1_out", "sys_pll3_out",
};

static const char *imx8mm_ahb_sels[] = {
	"clock-osc-24m", "sys_pll1_133m", "sys_pll1_800m", "sys_pll1_400m",
	"sys_pll2_125m", "sys_pll3_out", "audio_pll1_out", "video_pll1_out",
};

static const char *imx8mm_enet_axi_sels[] = {
	"clock-osc-24m", "sys_pll1_266m", "sys_pll1_800m", "sys_pll2_250m",
	"sys_pll2_200m", "audio_pll1_out", "video_pll1_out", "sys_pll3_out",
};

#ifndef CONFIG_SPL_BUILD
static const char *imx8mm_enet_ref_sels[] = {
	"clock-osc-24m", "sys_pll2_125m", "sys_pll2_50m", "sys_pll2_100m",
	"sys_pll1_160m", "audio_pll1_out", "video_pll1_out", "clk_ext4",
};

static const char *imx8mm_enet_timer_sels[] = {
	"clock-osc-24m", "sys_pll2_100m", "audio_pll1_out", "clk_ext1", "clk_ext2",
	"clk_ext3", "clk_ext4", "video_pll1_out",
};

static const char *imx8mm_enet_phy_sels[] = {
	"clock-osc-24m", "sys_pll2_50m", "sys_pll2_125m", "sys_pll2_200m",
	"sys_pll2_500m", "video_pll1_out", "audio_pll2_out",
};

/* Added for display support: selections for disp_axi */
static const char *imx8mm_disp_axi_sels[] = {
	"clock-osc-24m", "sys_pll2_1000m", "sys_pll1_800m", "sys_pll3_out",
	"sys_pll1_40m", "audio_pll2_out", "clk_ext1", "clk_ext4",
};

/* Added for display support: selections for disp_apb */
static const char *imx8mm_disp_apb_sels[] = {
	"clock-osc-24m", "sys_pll2_125m", "sys_pll1_800m", "sys_pll3_out",
	"sys_pll1_40m", "audio_pll2_out", "clk_ext1", "clk_ext3",
};

/* Added for display support: selections for disp_dc8000 */
static const char *imx8mm_disp_dc8000_sels[] = {
	"clock-osc-24m", "dummy", "sys_pll1_800m", "sys_pll2_1000m",
	"sys_pll1_160m", "video_pll1_out", "sys_pll3_out", "audio_pll2_out",
};

/* Added for display support: selections for disp_rtrm */
static const char *imx8mm_disp_rtrm_sels[] = {
	"clock-osc-24m", "sys_pll1_800m", "sys_pll2_200m", "sys_pll2_1000m",
	"audio_pll1_out", "video_pll1_out", "clk_ext2", "clk_ext3",
};

/* Added for display support: selections for lcdif_pixel */
static const char *imx8mm_lcdif_pixel_sels[] = {
	"clock-osc-24m", "video_pll1_out", "audio_pll2_out", "audio_pll1_out",
	"sys_pll1_800m", "sys_pll2_1000m", "sys_pll3_out", "clk_ext4",
};

/* Added for display support: selections for dsi_core */
static const char *imx8mm_dsi_core_sels[] = {
	"clock-osc-24m", "sys_pll1_266m", "sys_pll2_250m", "sys_pll1_800m",
	"sys_pll2_1000m", "sys_pll3_out", "audio_pll2_out", "video_pll1_out",
};

/* Added for display support: selections for dsi_phy */
static const char *imx8mm_dsi_phy_sels[] = {
	"clock-osc-24m", "sys_pll2_125m", "sys_pll2_100m", "sys_pll1_800m",
	"sys_pll2_1000m", "clk_ext2", "audio_pll2_out", "video_pll1_out",
};

/* Added for display support: selections for dsi_dbi */
static const char *imx8mm_dsi_dbi_sels[] = {
	"clock-osc-24m", "sys_pll1_266m", "sys_pll2_100m", "sys_pll1_800m",
	"sys_pll2_1000m", "sys_pll3_out", "audio_pll2_out", "video_pll1_out",
};
#endif

static const char *imx8mm_nand_usdhc_sels[] = {
	"clock-osc-24m", "sys_pll1_266m", "sys_pll1_800m", "sys_pll2_200m",
	"sys_pll1_133m", "sys_pll3_out", "sys_pll2_250m", "audio_pll1_out",
};

static const char *imx8mm_usb_bus_sels[] = {
	"clock-osc-24m", "sys_pll2_500m", "sys_pll1_800m", "sys_pll2_100m",
	"sys_pll2_200m", "clk_ext2", "clk_ext4", "audio_pll2_out",
};

static const char *imx8mm_usdhc1_sels[] = {
	"clock-osc-24m", "sys_pll1_400m", "sys_pll1_800m", "sys_pll2_500m",
	"sys_pll3_out", "sys_pll1_266m", "audio_pll2_out", "sys_pll1_100m",
};

static const char *imx8mm_usdhc2_sels[] = {
	"clock-osc-24m", "sys_pll1_400m", "sys_pll1_800m", "sys_pll2_500m",
	"sys_pll3_out", "sys_pll1_266m", "audio_pll2_out", "sys_pll1_100m",
};

static const char *imx8mm_i2c1_sels[] = {
	"clock-osc-24m", "sys_pll1_160m", "sys_pll2_50m", "sys_pll3_out", "audio_pll1_out",
	"video_pll1_out", "audio_pll2_out", "sys_pll1_133m",
};

static const char *imx8mm_i2c2_sels[] = { /* same as i2c1 */ };
static const char *imx8mm_i2c3_sels[] = { /* same as i2c1 */ };
static const char *imx8mm_i2c4_sels[] = { /* same as i2c1 */ };

static const char *imx8mm_wdog_sels[] = {
	"clock-osc-24m", "sys_pll1_133m", "sys_pll1_160m", "vpu_pll_out",
	"sys_pll2_125m", "sys_pll3_out", "sys_pll1_80m", "sys_pll2_166m",
};

static const char *imx8mm_usdhc3_sels[] = {
	"clock-osc-24m", "sys_pll1_400m", "sys_pll1_800m", "sys_pll2_500m",
	"sys_pll3_out", "sys_pll1_266m", "audio_pll2_clk", "sys_pll1_100m",
};

static const char *imx8mm_qspi_sels[] = {
	"clock-osc-24m", "sys_pll1_400m", "sys_pll2_333m", "sys_pll2_500m",
	"audio_pll2_out", "sys_pll1_266m", "sys_pll3_out", "sys_pll1_100m",
};

static const char *imx8mm_usb_core_sels[] = {
	"clock-osc-24m", "sys_pll1_100m", "sys_pll1_40m", "sys_pll2_100m",
	"sys_pll2_200m", "clk_ext2", "clk_ext3", "audio_pll2_out",
};

static const char *imx8mm_usb_phy_sels[] = { /* same as usb_core */ };

static const char *imx8mm_ecspi1_sels[] = {
	"clock-osc-24m", "sys_pll2_200m", "sys_pll1_40m", "sys_pll1_160m",
	"sys_pll1_800m", "sys_pll3_out", "sys_pll2_250m", "audio_pll2_out",
};

static const char *imx8mm_ecspi2_sels[] = { /* same as ecspi1 */ };
static const char *imx8mm_ecspi3_sels[] = { /* same as ecspi1 */ };

static ulong imx8mm_clk_get_rate(struct clk *clk)
{
	struct clk *c;
	int ret;

	debug("%s(#%lu)\n", __func__, clk->id);

	ret = clk_get_by_id(clk->id, &c);
	if (ret)
		return ret;

	return clk_get_rate(c);
}

static ulong imx8mm_clk_set_rate(struct clk *clk, unsigned long rate)
{
	struct clk *c;
	int ret;

	debug("%s(#%lu), rate: %lu\n", __func__, clk->id, rate);

	ret = clk_get_by_id(clk->id, &c);
	if (ret)
		return ret;

	return clk_set_rate(c, rate);
}

static int __imx8mm_clk_enable(struct clk *clk, bool enable)
{
	struct clk *c;
	int ret;

	debug("%s(#%lu) en: %d\n", __func__, clk->id, enable);

	ret = clk_get_by_id(clk->id, &c);
	if (ret)
		return ret;

	if (enable)
		ret = clk_enable(c);
	else
		ret = clk_disable(c);

	return ret;
}

static int imx8mm_clk_disable(struct clk *clk)
{
	return __imx8mm_clk_enable(clk, 0);
}

static int imx8mm_clk_enable(struct clk *clk)
{
	return __imx8mm_clk_enable(clk, 1);
}

static int imx8mm_clk_set_parent(struct clk *clk, struct clk *parent)
{
	struct clk *c, *cp;
	int ret;

	debug("%s(#%lu), parent: %lu\n", __func__, clk->id, parent->id);

	ret = clk_get_by_id(clk->id, &c);
	if (ret)
		return ret;

	ret = clk_get_by_id(parent->id, &cp);
	if (ret)
		return ret;

	ret = clk_set_parent(c, cp);
	c->dev->parent = cp->dev;

	return ret;
}

static struct clk_ops imx8mm_clk_ops = {
	.set_rate = imx8mm_clk_set_rate,
	.get_rate = imx8mm_clk_get_rate,
	.enable = imx8mm_clk_enable,
	.disable = imx8mm_clk_disable,
	.set_parent = imx8mm_clk_set_parent,
};

static int imx8mm_clk_probe(struct udevice *dev)
{	

	void __iomem *base;
	struct clk osc_24m_clk;
	int ret;
	

	base = (void *)ANATOP_BASE_ADDR;


	ret = clk_get_by_index(dev, 1, &osc_24m_clk);
	if (ret) {
		log_err("Failed to get 24M oscillator clock\n");
		return ret;
	}

	clk_dm(IMX8MM_CLK_24M, dev_get_clk_ptr(osc_24m_clk.dev));

	/* Added for display support: register audio_pll1 ref_sel, pll, bypass, and out gate */
	clk_dm(IMX8MM_AUDIO_PLL1_REF_SEL,
	       imx_clk_mux("audio_pll1_ref_sel", base + 0x0, 0, 2,
			   pll_ref_sels, ARRAY_SIZE(pll_ref_sels)));

	clk_dm(IMX8MM_AUDIO_PLL1,
	       imx_clk_pll14xx("audio_pll1", "audio_pll1_ref_sel",
			       base + 0x0, &imx8mm_audio_pll1));

	clk_dm(IMX8MM_AUDIO_PLL1_BYPASS,
	       imx_clk_mux_flags("audio_pll1_bypass", base + 0x0, 16, 1,
				 audio_pll1_bypass_sels,
				 ARRAY_SIZE(audio_pll1_bypass_sels),
				 CLK_SET_RATE_PARENT));

	clk_dm(IMX8MM_AUDIO_PLL1_OUT,
	       imx_clk_gate("audio_pll1_out", "audio_pll1_bypass",
			    base + 0x0, 13));

	/* Added for display support: register audio_pll2 ref_sel, pll, bypass, and out gate */
	clk_dm(IMX8MM_AUDIO_PLL2_REF_SEL,
	       imx_clk_mux("audio_pll2_ref_sel", base + 0x14, 0, 2,
			   pll_ref_sels, ARRAY_SIZE(pll_ref_sels)));

	clk_dm(IMX8MM_AUDIO_PLL2,
	       imx_clk_pll14xx("audio_pll2", "audio_pll2_ref_sel",
			       base + 0x14, &imx8mm_audio_pll2));

	clk_dm(IMX8MM_AUDIO_PLL2_BYPASS,
	       imx_clk_mux_flags("audio_pll2_bypass", base + 0x14, 16, 1,
				 audio_pll2_bypass_sels,
				 ARRAY_SIZE(audio_pll2_bypass_sels),
				 CLK_SET_RATE_PARENT));

	clk_dm(IMX8MM_AUDIO_PLL2_OUT,
	       imx_clk_gate("audio_pll2_out", "audio_pll2_bypass",
			    base + 0x14, 13));
	
	
	/* Added for display support: register video_pll1 pll, bypass, and out gate */

	clk_dm(IMX8MM_VIDEO_PLL1_REF_SEL,
	       imx_clk_mux("video_pll1_ref_sel", base + 0x28, 0, 2,
			   pll_ref_sels, ARRAY_SIZE(pll_ref_sels)));
	clk_dm(IMX8MM_VIDEO_PLL1,
	       imx_clk_pll14xx("video_pll1", "video_pll1_ref_sel",
			       base + 0x28, &imx8mm_video_pll1));

	clk_dm(IMX8MM_VIDEO_PLL1_BYPASS,
	       imx_clk_mux_flags("video_pll1_bypass", base + 0x28, 16, 1,
				 video_pll1_bypass_sels,
				 ARRAY_SIZE(video_pll1_bypass_sels),
				 CLK_SET_RATE_PARENT));

	clk_dm(IMX8MM_VIDEO_PLL1_OUT,
	       imx_clk_gate("video_pll1_out", "video_pll1_bypass",
			    base + 0x28, 13));

	/* Register SYS_PLL1/2/3 ref_sel, pll, bypass, out, and fixed dividers */
	clk_dm(IMX8MM_SYS_PLL1_REF_SEL,
	       imx_clk_mux("sys_pll1_ref_sel", base + 0x94, 0, 2,
			   pll_ref_sels, ARRAY_SIZE(pll_ref_sels)));
	clk_dm(IMX8MM_SYS_PLL2_REF_SEL,
	       imx_clk_mux("sys_pll2_ref_sel", base + 0x104, 0, 2,
			   pll_ref_sels, ARRAY_SIZE(pll_ref_sels)));
	clk_dm(IMX8MM_SYS_PLL3_REF_SEL,
	       imx_clk_mux("sys_pll3_ref_sel", base + 0x114, 0, 2,
			   pll_ref_sels, ARRAY_SIZE(pll_ref_sels)));

	clk_dm(IMX8MM_SYS_PLL1,
	       imx_clk_pll14xx("sys_pll1", "sys_pll1_ref_sel",
			       base + 0x94, &imx8mm_sys_pll));
	clk_dm(IMX8MM_SYS_PLL2,
	       imx_clk_pll14xx("sys_pll2", "sys_pll2_ref_sel",
			       base + 0x104, &imx8mm_sys_pll));
	clk_dm(IMX8MM_SYS_PLL3,
	       imx_clk_pll14xx("sys_pll3", "sys_pll3_ref_sel",
			       base + 0x114, &imx8mm_sys_pll));

	/* PLL bypass out */
	clk_dm(IMX8MM_SYS_PLL1_BYPASS,
	       imx_clk_mux_flags("sys_pll1_bypass", base + 0x94, 4, 1,
				 sys_pll1_bypass_sels,
				 ARRAY_SIZE(sys_pll1_bypass_sels),
				 CLK_SET_RATE_PARENT));
	clk_dm(IMX8MM_SYS_PLL2_BYPASS,
	       imx_clk_mux_flags("sys_pll2_bypass", base + 0x104, 4, 1,
				 sys_pll2_bypass_sels,
				 ARRAY_SIZE(sys_pll2_bypass_sels),
				 CLK_SET_RATE_PARENT));
	clk_dm(IMX8MM_SYS_PLL3_BYPASS,
	       imx_clk_mux_flags("sys_pll3_bypass", base + 0x114, 4, 1,
				 sys_pll3_bypass_sels,
				 ARRAY_SIZE(sys_pll3_bypass_sels),
				 CLK_SET_RATE_PARENT));

	/* PLL out gate */
	clk_dm(IMX8MM_SYS_PLL1_OUT,
	       imx_clk_gate("sys_pll1_out", "sys_pll1_bypass",
			    base + 0x94, 11));
	clk_dm(IMX8MM_SYS_PLL2_OUT,
	       imx_clk_gate("sys_pll2_out", "sys_pll2_bypass",
			    base + 0x104, 11));
	clk_dm(IMX8MM_SYS_PLL3_OUT,
	       imx_clk_gate("sys_pll3_out", "sys_pll3_bypass",
			    base + 0x114, 11));

	/* SYS PLL1 fixed output */
	clk_dm(IMX8MM_SYS_PLL1_40M,
	       imx_clk_fixed_factor("sys_pll1_40m", "sys_pll1_out", 1, 20));
	clk_dm(IMX8MM_SYS_PLL1_80M,
	       imx_clk_fixed_factor("sys_pll1_80m", "sys_pll1_out", 1, 10));
	clk_dm(IMX8MM_SYS_PLL1_100M,
	       imx_clk_fixed_factor("sys_pll1_100m", "sys_pll1_out", 1, 8));
	clk_dm(IMX8MM_SYS_PLL1_133M,
	       imx_clk_fixed_factor("sys_pll1_133m", "sys_pll1_out", 1, 6));
	clk_dm(IMX8MM_SYS_PLL1_160M,
	       imx_clk_fixed_factor("sys_pll1_160m", "sys_pll1_out", 1, 5));
	clk_dm(IMX8MM_SYS_PLL1_200M,
	       imx_clk_fixed_factor("sys_pll1_200m", "sys_pll1_out", 1, 4));
	clk_dm(IMX8MM_SYS_PLL1_266M,
	       imx_clk_fixed_factor("sys_pll1_266m", "sys_pll1_out", 1, 3));
	clk_dm(IMX8MM_SYS_PLL1_400M,
	       imx_clk_fixed_factor("sys_pll1_400m", "sys_pll1_out", 1, 2));
	clk_dm(IMX8MM_SYS_PLL1_800M,
	       imx_clk_fixed_factor("sys_pll1_800m", "sys_pll1_out", 1, 1));

	/* SYS PLL2 fixed output */
	clk_dm(IMX8MM_SYS_PLL2_50M,
	       imx_clk_fixed_factor("sys_pll2_50m", "sys_pll2_out", 1, 20));
	clk_dm(IMX8MM_SYS_PLL2_100M,
	       imx_clk_fixed_factor("sys_pll2_100m", "sys_pll2_out", 1, 10));
	clk_dm(IMX8MM_SYS_PLL2_125M,
	       imx_clk_fixed_factor("sys_pll2_125m", "sys_pll2_out", 1, 8));
	clk_dm(IMX8MM_SYS_PLL2_166M,
	       imx_clk_fixed_factor("sys_pll2_166m", "sys_pll2_out", 1, 6));
	clk_dm(IMX8MM_SYS_PLL2_200M,
	       imx_clk_fixed_factor("sys_pll2_200m", "sys_pll2_out", 1, 5));
	clk_dm(IMX8MM_SYS_PLL2_250M,
	       imx_clk_fixed_factor("sys_pll2_250m", "sys_pll2_out", 1, 4));
	clk_dm(IMX8MM_SYS_PLL2_333M,
	       imx_clk_fixed_factor("sys_pll2_333m", "sys_pll2_out", 1, 3));
	clk_dm(IMX8MM_SYS_PLL2_500M,
	       imx_clk_fixed_factor("sys_pll2_500m", "sys_pll2_out", 1, 2));
	clk_dm(IMX8MM_SYS_PLL2_1000M,
	       imx_clk_fixed_factor("sys_pll2_1000m", "sys_pll2_out", 1, 1));

	base = dev_read_addr_ptr(dev);
	if (!base)
		return -EINVAL;

#ifndef CONFIG_SPL_BUILD
	clk_dm(IMX8MM_CLK_DISP_AXI,
	       imx8m_clk_composite("disp_axi", imx8mm_disp_axi_sels, base + 0x8a00));
	clk_dm(IMX8MM_CLK_DISP_APB,
	       imx8m_clk_composite("disp_apb", imx8mm_disp_apb_sels, base + 0x8a80));
	clk_dm(IMX8MM_CLK_LCDIF_PIXEL,
	       imx8m_clk_composite("lcdif_pixel", imx8mm_lcdif_pixel_sels, base + 0xa500));
	clk_dm(IMX8MM_CLK_DISP_RTRM,
	       imx8m_clk_composite("disp_rtrm", imx8mm_disp_rtrm_sels, base + 0x8b00));
	clk_dm(IMX8MM_CLK_DISP_DC8000,
	       imx8m_clk_composite("disp_dc8000", imx8mm_disp_dc8000_sels, base + 0xa280));
	clk_dm(IMX8MM_CLK_DSI_CORE,
	       imx8m_clk_composite("dsi_core", imx8mm_dsi_core_sels, base + 0xbb00));
	clk_dm(IMX8MM_CLK_DSI_PHY_REF,
	       imx8m_clk_composite("dsi_phy_ref", imx8mm_dsi_phy_sels, base + 0xbb80));
	clk_dm(IMX8MM_CLK_DSI_DBI,
	       imx8m_clk_composite("dsi_dbi", imx8mm_dsi_dbi_sels, base + 0xbc00));

	clk_dm(IMX8MM_CLK_DISP_ROOT,
	       imx_clk_gate4("disp_root_clk", "disp_dc8000", base + 0x45d0, 0));

	clk_dm(IMX8MM_CLK_DISP_AXI_ROOT,
	       imx_clk_gate4("disp_axi_root_clk", "disp_axi", base + 0x45d0, 0));

	clk_dm(IMX8MM_CLK_DISP_APB_ROOT,
	       imx_clk_gate4("disp_apb_root_clk", "disp_apb", base + 0x45d0, 0));

	clk_dm(IMX8MM_CLK_DISP_RTRM_ROOT,
	       imx_clk_gate4("disp_rtrm_root_clk", "disp_rtrm", base + 0x45d0, 0));
#endif

	return 0;
}

static const struct udevice_id imx8mm_clk_ids[] = {
	{ .compatible = "fsl,imx8mm-ccm" },
	{ },
};

U_BOOT_DRIVER(imx8mm_clk) = {
	.name		= "clk_imx8mm",
	.id		= UCLASS_CLK,
	.of_match	= imx8mm_clk_ids,
	.ops		= &imx8mm_clk_ops,
	.probe		= imx8mm_clk_probe,
	.flags		= DM_FLAG_PRE_RELOC,
};