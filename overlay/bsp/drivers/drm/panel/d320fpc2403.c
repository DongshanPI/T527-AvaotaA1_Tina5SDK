// SPDX-License-Identifier: GPL-2.0+
/*
 * d320fpc2403 MIPI-DSI panel driver, DRM panel framework (T527 / Tina 5.0)
 *
 * Ported from the A133 Tina5.0 disp2 driver:
 *   kernel/linux-4.9/drivers/video/fbdev/sunxi/disp2/disp/lcd/d320fpc2403.c
 *
 * Panel: 1024x768, 4-lane DSI, RGB888.
 */

#include "panels.h"
#include "../sunxi_device/sunxi_dsi.h"

#define REGFLAG_DELAY 0xFC
#define REGFLAG_END_OF_TABLE 0xFD /* END OF REGISTERS MARKER */

struct LCM_setting_table {
	u8 cmd;
	u32 count;
	u8 para_list[64];
};

/* add panel initialization below */
static struct LCM_setting_table lcm_initialization_setting[] = {
	{ 0xdf,  3, {0x91, 0x68, 0xf9} },
	{ 0xde,  1, {0x00} },
	{ 0xb2,  2, {0x00, 0x7e} },
	{ 0xb3,  2, {0x00, 0x7e} },
	{ 0xc1,  6, {0x00, 0x10, 0x00, 0x00, 0x00, 0x00} },
	{ 0xbb,  7, {0x02, 0x24, 0x07, 0x61, 0x19, 0x44, 0x44} },
	{ 0xbe,  2, {0x1a, 0xf2} },
	{ 0xc3, 14, {0x10, 0x17, 0x5a, 0x17, 0x5a, 0x05, 0x05, 0x05, 0x05,
		     0x15, 0x15, 0x31, 0x05, 0xdf} },
	{ 0xc4,  7, {0x11, 0x80, 0x00, 0xdf, 0x09, 0x06, 0x14} },
	{ 0xce, 23, {0x00, 0x03, 0x03, 0x03, 0x03, 0x03, 0x03, 0x03, 0x03,
		     0x03, 0x03, 0x03, 0x03, 0x03, 0x03, 0x03, 0x03, 0x03,
		     0x03, 0x03, 0x03, 0x0f, 0x03} },
	{ 0xcf,  9, {0x00, 0x01, 0x40, 0x01, 0xca, 0x01, 0xca, 0x01, 0xca} },
	{ 0xd0, 23, {0x00, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f,
		     0x1f, 0x1f, 0x03, 0x01, 0x05, 0x07, 0x09, 0x0b, 0x1e,
		     0x15, 0x1f, 0x1f, 0x15, 0x1f} },
	{ 0xd1, 23, {0x00, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f,
		     0x1f, 0x1f, 0x02, 0x00, 0x04, 0x06, 0x08, 0x0a, 0x1e,
		     0x15, 0x1f, 0x1f, 0x15, 0x1f} },
	{ 0xd2, 23, {0x00, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f,
		     0x1f, 0x1f, 0x00, 0x02, 0x0a, 0x08, 0x06, 0x04, 0x1f,
		     0x15, 0x1f, 0x1f, 0x15, 0x1e} },
	{ 0xd3, 23, {0x00, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f,
		     0x1f, 0x1f, 0x01, 0x03, 0x0b, 0x09, 0x07, 0x05, 0x1f,
		     0x15, 0x1f, 0x1f, 0x15, 0x1e} },
	{ 0xd4, 37, {0x30, 0x00, 0x00, 0x04, 0x00, 0x06, 0x00, 0x00, 0x00,
		     0x00, 0x00, 0x03, 0x03, 0x00, 0x11, 0x00, 0x01, 0xc0,
		     0x04, 0x01, 0x01, 0x11, 0x80, 0x01, 0xc0, 0x05, 0x01,
		     0x01, 0x00, 0x00, 0x00, 0x04, 0x00, 0x06, 0x18, 0x02,
		     0xe3} },
	{ 0xd5,  8, {0x68, 0x73, 0x00, 0x08, 0x08, 0x00, 0x03, 0x00} },
	{ 0xb7,  6, {0x00, 0xd8, 0x00, 0x00, 0xd8, 0x00} },
	{ 0xc8, 38, {0x7f, 0x69, 0x5a, 0x4e, 0x4a, 0x3b, 0x40, 0x2a, 0x44,
		     0x43, 0x44, 0x63, 0x51, 0x59, 0x4c, 0x48, 0x3a, 0x28,
		     0x0f, 0x7f, 0x69, 0x5a, 0x4e, 0x4a, 0x3b, 0x40, 0x2a,
		     0x44, 0x43, 0x44, 0x63, 0x51, 0x59, 0x4c, 0x48, 0x3a,
		     0x28, 0x0f} },
	{ 0xde,  1, {0x02} },
	{ 0xbb,  4, {0x00, 0x5b, 0x5c, 0x41} },
	{ 0xb5,  3, {0x00, 0x5a, 0x0a} },
	{ 0xc6,  1, {0x22} },
	{ 0xd7,  1, {0x12} },
	{ 0xe7,  2, {0x00, 0x00} },
	{ 0xde,  1, {0x04} },
	{ 0xcc,  1, {0x02} },
	{ 0xe7,  1, {0x01} },
	{ 0xde,  1, {0x00} },
	{ 0x35,  1, {0x00} },
	{ 0x11,  0, {} },
	{ REGFLAG_DELAY, REGFLAG_DELAY, {120} },
	{ 0x29,  0, {} },
	{ REGFLAG_DELAY, REGFLAG_DELAY, {20} },
	{ REGFLAG_END_OF_TABLE, REGFLAG_END_OF_TABLE, {} }
};

static int d320_panel_init(struct sunxi_panel *panel)
{
	__u32 i;
	struct device *dsi = panel->dsi;
	int ret;

	/* Send the initialization in LP mode before starting the HS clock. */
	ret = sunxi_dsi_d320_prepare_lp11(dsi);
	if (ret)
		return ret;

	/* The panel helpers use physical low for assert and high for release. */
	sunxi_panel_reset_deassert(panel);
	msleep(5);
	sunxi_panel_reset_assert(panel);
	msleep(10);
	sunxi_panel_reset_deassert(panel);
	msleep(120);

	for (i = 0;; i++) {
		u32 delay_ms;

		if (lcm_initialization_setting[i].cmd == REGFLAG_END_OF_TABLE)
			break;

		if (lcm_initialization_setting[i].cmd == REGFLAG_DELAY) {
			delay_ms = lcm_initialization_setting[i].count;
			if (delay_ms == REGFLAG_DELAY)
				delay_ms = lcm_initialization_setting[i].para_list[0];
			msleep(delay_ms);
			continue;
		}

		ret = sunxi_dsi_d320_dcs_wr_checked(dsi,
				lcm_initialization_setting[i].cmd,
				lcm_initialization_setting[i].para_list,
				lcm_initialization_setting[i].count);
		if (ret == -ETIMEDOUT || ret == -EIO) {
			dev_warn(panel->dev,
				 "init command %u (0x%02x) failed: %d; retrying once\n",
				 i, lcm_initialization_setting[i].cmd, ret);
			ret = sunxi_dsi_d320_prepare_lp11(dsi);
			if (!ret)
				ret = sunxi_dsi_d320_dcs_wr_checked(dsi,
					lcm_initialization_setting[i].cmd,
					lcm_initialization_setting[i].para_list,
					lcm_initialization_setting[i].count);
		}
		if (ret) {
			dev_err(panel->dev,
				"init command %u (0x%02x) failed: %d\n", i,
				lcm_initialization_setting[i].cmd, ret);
			return ret;
		}
	}

	/* The existing output path starts TCON, then the HSD sequence. */
	ret = sunxi_dsi_clk_enable(dsi);
	if (ret)
		return ret;

	ret = sunxi_dsi_d320_wait_idle(dsi);
	if (ret)
		dev_err(panel->dev, "HS clock did not complete: %d\n", ret);

	return ret;
}

static void d320_panel_exit(struct sunxi_panel *panel)
{
	struct device *dsi = panel->dsi;

	sunxi_dsi_dcs_write_0para(dsi, DSI_DCS_SET_DISPLAY_OFF);
	msleep(80);
	sunxi_dsi_dcs_write_0para(dsi, DSI_DCS_ENTER_SLEEP_MODE);
	msleep(50);
}

static void sunxi_panel_extend_para_populate(struct sunxi_panel *sunxi_panel)
{
	struct panel_extend_para *info = &sunxi_panel->extend_para;
	u32 i = 0, j = 0;
	u32 items;
	u8 lcd_gamma_tbl[][2] = {
		{ 0, 0 },     { 15, 15 },   { 30, 30 },   { 45, 45 },
		{ 60, 60 },   { 75, 75 },   { 90, 90 },   { 105, 105 },
		{ 120, 120 }, { 135, 135 }, { 150, 150 }, { 165, 165 },
		{ 180, 180 }, { 195, 195 }, { 210, 210 }, { 225, 225 },
		{ 240, 240 }, { 255, 255 },
	};
	u32 lcd_cmap_tbl[2][3][4] = {
		{
			{ LCD_CMAP_G0, LCD_CMAP_B1, LCD_CMAP_G2, LCD_CMAP_B3 },
			{ LCD_CMAP_B0, LCD_CMAP_R1, LCD_CMAP_B2, LCD_CMAP_R3 },
			{ LCD_CMAP_R0, LCD_CMAP_G1, LCD_CMAP_R2, LCD_CMAP_G3 },
		},
		{
			{ LCD_CMAP_B3, LCD_CMAP_G2, LCD_CMAP_B1, LCD_CMAP_G0 },
			{ LCD_CMAP_R3, LCD_CMAP_B2, LCD_CMAP_R1, LCD_CMAP_B0 },
			{ LCD_CMAP_G3, LCD_CMAP_R2, LCD_CMAP_G1, LCD_CMAP_R0 },
		},
	};

	items = sizeof(lcd_gamma_tbl) / 2;
	for (i = 0; i < items - 1; i++) {
		u32 num = lcd_gamma_tbl[i + 1][0] - lcd_gamma_tbl[i][0];

		for (j = 0; j < num; j++) {
			u32 value;

			value = lcd_gamma_tbl[i][1] +
				((lcd_gamma_tbl[i + 1][1] -
				  lcd_gamma_tbl[i][1]) * j) / num;
			info->lcd_gamma_tbl[lcd_gamma_tbl[i][0] + j] =
				(value << 16) + (value << 8) + value;
		}
	}
	info->lcd_gamma_tbl[255] = (lcd_gamma_tbl[items - 1][1] << 16) +
				   (lcd_gamma_tbl[items - 1][1] << 8) +
				   lcd_gamma_tbl[items - 1][1];

	memcpy(info->lcd_cmap_tbl, lcd_cmap_tbl, sizeof(lcd_cmap_tbl));
}

static int d320_panel_unprepare(struct drm_panel *panel)
{
	struct sunxi_panel *sunxi_panel = to_sunxi_panel(panel);

	sunxi_panel_reset_assert(sunxi_panel);
	msleep(5);
	if (sunxi_panel->supply[0]) {
		regulator_disable(sunxi_panel->supply[0]);
		msleep(20);
	}
	return 0;
}

static int d320_panel_prepare(struct drm_panel *panel)
{
	struct sunxi_panel *sunxi_panel = to_sunxi_panel(panel);
	int ret;

	if (sunxi_panel->supply[0]) {
		ret = regulator_enable(sunxi_panel->supply[0]);
		if (ret < 0) {
			dev_err(sunxi_panel->dev, "failed to enable supply: %d\n",
				ret);
			return ret;
		}
	}
	msleep(50);

	return 0;
}

static int d320_panel_enable(struct drm_panel *panel)
{
	struct sunxi_panel *sunxi_panel = to_sunxi_panel(panel);
	int ret;

	ret = d320_panel_init(sunxi_panel);
	if (ret)
		return ret;
	msleep(10);
	sunxi_panel_enable_gpio(sunxi_panel);

	return 0;
}

static int d320_panel_disable(struct drm_panel *panel)
{
	struct sunxi_panel *sunxi_panel = to_sunxi_panel(panel);

	d320_panel_exit(sunxi_panel);
	msleep(20);

	return 0;
}

static int d320_panel_get_modes(struct drm_panel *panel,
				struct drm_connector *connector)
{
	struct sunxi_panel *sunxi_panel = to_sunxi_panel(panel);
	struct drm_display_mode *mode;

	mode = drm_mode_create(connector->dev);
	if (!mode)
		return 0;

	drm_display_mode_from_videomode(&sunxi_panel->video_mode, mode);
	mode->type |= DRM_MODE_TYPE_DRIVER | DRM_MODE_TYPE_PREFERRED;
	drm_mode_probed_add(connector, mode);

	return 1;
}

static const struct drm_panel_funcs d320_panel_funcs = {
	.prepare = d320_panel_prepare,
	.unprepare = d320_panel_unprepare,
	.get_modes = d320_panel_get_modes,
	.enable = d320_panel_enable,
	.disable = d320_panel_disable,
};

static int d320_panel_parse_dt(struct sunxi_panel *sunxi_panel)
{
	int ret;

	ret = sunxi_panel_parse_timings(sunxi_panel);
	if (ret) {
		dev_err(sunxi_panel->dev, "sunxi panel parse timings failed\n");
		return ret;
	}

	ret = sunxi_panel_parse_misc(sunxi_panel);
	if (ret) {
		dev_err(sunxi_panel->dev, "sunxi panel parse misc failed\n");
		return ret;
	}

	ret = sunxi_panel_parse_dsi(sunxi_panel);
	if (ret) {
		dev_err(sunxi_panel->dev, "sunxi panel parse dsi failed\n");
		return ret;
	}

	return 0;
}

static int d320_panel_probe(struct mipi_dsi_device *dsi)
{
	struct sunxi_panel *sunxi_panel;
	int ret;

	sunxi_panel = devm_kzalloc(&dsi->dev, sizeof(struct sunxi_panel),
				   GFP_KERNEL);
	if (!sunxi_panel)
		return -ENOMEM;

	sunxi_panel->dev = &dsi->dev;
	sunxi_panel->num_timings = 1;

	ret = d320_panel_parse_dt(sunxi_panel);
	if (ret)
		return ret;

	sunxi_panel_extend_para_populate(sunxi_panel);

	ret = sunxi_panel_get_power(sunxi_panel);
	if (ret)
		return ret;

	ret = sunxi_panel_get_enable_gpio(sunxi_panel);
	if (ret)
		return ret;

	ret = sunxi_panel_get_reset_gpio(sunxi_panel);
	if (ret)
		return ret;

	drm_panel_init(&sunxi_panel->panel, sunxi_panel->dev,
		       &d320_panel_funcs, DRM_MODE_CONNECTOR_DSI);

	ret = drm_panel_of_backlight(&sunxi_panel->panel);
	if (ret)
		return ret;

	drm_panel_add(&sunxi_panel->panel);

	dev_set_drvdata(sunxi_panel->dev, sunxi_panel);
	dev_info(sunxi_panel->dev, "d320fpc2403 panel probed\n");

	return 0;
}

static int d320_panel_remove(struct mipi_dsi_device *dsi)
{
	struct sunxi_panel *sunxi_panel = dev_get_drvdata(&dsi->dev);

	drm_panel_remove(&sunxi_panel->panel);
	drm_panel_disable(&sunxi_panel->panel);

	return 0;
}

static const struct of_device_id d320_of_table[] = {
	{ .compatible = "allwinner,d320fpc2403" },
	{ /* Sentinel */ },
};

static struct mipi_dsi_driver d320_dsi_panel_driver = {
	.driver = {
		.name = "panel-d320fpc2403",
		.of_match_table = d320_of_table,
	},
	.probe = d320_panel_probe,
	.remove = d320_panel_remove,
};

static int __init panel_init(void)
{
	int err = -EINVAL;

	if (IS_ENABLED(CONFIG_DRM_MIPI_DSI))
		err = mipi_dsi_driver_register(&d320_dsi_panel_driver);

	return err;
}

module_init(panel_init);
MODULE_DESCRIPTION("D320FPC2403 MIPI-DSI Panel Driver");
MODULE_LICENSE("GPL");
