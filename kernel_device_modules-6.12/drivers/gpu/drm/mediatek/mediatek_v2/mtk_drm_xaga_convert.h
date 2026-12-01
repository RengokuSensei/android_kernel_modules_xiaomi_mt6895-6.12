/* SPDX-License-Identifier: GPL-2.0 */
#ifndef MTK_DRM_XAGA_CONVERT_H
#define MTK_DRM_XAGA_CONVERT_H

/* Private copy mode: the layering engine reads and writes kernel buffers. */
#define XAGA_LAYERING_KERNEL_BUFFERS 2

static_assert(sizeof(struct xaga_layer_config) == 60);
static_assert(sizeof(struct xaga_layering_info) == 128);
static_assert(sizeof(struct xaga_mml_frame_info) == 288);
static_assert(offsetof(struct xaga_layer_config, compress) == 56);
static_assert(offsetof(struct drm_mtk_layer_config, buffer_alloc_id) == 56);

static inline void xaga_layer_to_native(struct drm_mtk_layer_config *dst,
	const struct xaga_layer_config *src)
{
	memset(dst, 0, sizeof(*dst));
	memcpy(dst, src, offsetof(struct xaga_layer_config, compress));
	dst->compress = src->compress;
	dst->secure = src->secure;
}

static inline void xaga_layer_from_native(struct xaga_layer_config *dst,
	const struct drm_mtk_layer_config *src)
{
	memcpy(dst, src, offsetof(struct xaga_layer_config, compress));
	dst->compress = src->compress;
	dst->secure = src->secure;
}

#include "../mml/mtk-mml-xaga-convert.h"
#endif
