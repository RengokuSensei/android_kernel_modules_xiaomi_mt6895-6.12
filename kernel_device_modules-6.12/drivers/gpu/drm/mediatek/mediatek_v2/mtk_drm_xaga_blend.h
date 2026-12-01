/* SPDX-License-Identifier: GPL-2.0 */
#ifndef MTK_DRM_XAGA_BLEND_H
#define MTK_DRM_XAGA_BLEND_H

/* xaga's 5.10 HAL predates the DRM pixel blend mode property. Its private
 * modifier encodes premultiplied/secure flags instead. Native 6.12 OVL starts
 * with modifier=0 and sets CONST_BLD for the default pixel blend mode NONE,
 * making transparent animation pixels opaque black. Decode the old flags
 * before selecting both the hardware color format and CONST_BLD bit.
 */
static inline unsigned int xaga_ovl_pixel_blend_mode(bool legacy,
	bool has_alpha, u64 modifier, unsigned int mode)
{
	const u64 vendor = 0x0aULL << 56;

	if (!legacy || !has_alpha || mode != DRM_MODE_BLEND_PIXEL_NONE ||
	    (modifier & ~3ULL) != vendor)
		return mode;

	return modifier & MTK_FMT_PREMULTIPLIED ?
		DRM_MODE_BLEND_PREMULTI : DRM_MODE_BLEND_COVERAGE;
}
#endif
