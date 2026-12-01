/* SPDX-License-Identifier: GPL-2.0 */
#ifndef MTK_MML_XAGA_CONVERT_H
#define MTK_MML_XAGA_CONVERT_H
#include "../mediatek_v2/mtk_drm_xaga_legacy.h"
static_assert(sizeof(struct xaga_mml_frame_info) == 288);

#define XAGA_COPY_MML_DATA(dst, src) do { \
	(dst).width = (src).width; \
	(dst).height = (src).height; \
	(dst).y_stride = (src).y_stride; \
	(dst).uv_stride = (src).uv_stride; \
	(dst).vert_stride = (src).vert_stride; \
	(dst).format = (src).format; \
	(dst).modifier = (src).modifier; \
	(dst).profile = (src).profile; \
	memcpy((dst).plane_offset, (src).plane_offset, sizeof((dst).plane_offset)); \
	(dst).plane_cnt = (src).plane_cnt; \
	(dst).secure = (src).secure; \
} while (0)

#define XAGA_COPY_MML_PQ(dst, src) do { \
	(dst).en = (src).en; \
	(dst).en_sharp = (src).en_sharp; \
	(dst).en_ur = (src).en_ur; \
	(dst).en_dc = (src).en_dc; \
	(dst).en_color = (src).en_color; \
	(dst).en_hdr = (src).en_hdr; \
	(dst).en_ccorr = (src).en_ccorr; \
	(dst).en_dre = (src).en_dre; \
} while (0)

/* 6.12 inserted DECOUPLE2 and APUDC into the old numeric mode sequence. */
static inline int xaga_mml_mode_to_native(int mode)
{
	switch (mode) {
	case 4: return MML_MODE_MDP_DECOUPLE;
	case 5: return MML_MODE_DDP_ADDON;
	case 6: return MML_MODE_SRAM_READ;
	default: return mode >= -1 && mode <= 3 ? mode : MML_MODE_NOT_SUPPORT;
	}
}

static inline int xaga_mml_mode_from_native(int mode)
{
	switch (mode) {
	case MML_MODE_MDP_DECOUPLE: return 4;
	case MML_MODE_DDP_ADDON: return 5;
	case MML_MODE_SRAM_READ: return 6;
	default: return mode >= -1 && mode <= 3 ? mode : -1;
	}
}

static inline void xaga_mml_to_native(struct mml_frame_info *dst,
	const struct xaga_mml_frame_info *src)
{
	int i;

	memset(dst, 0, sizeof(*dst));
	XAGA_COPY_MML_DATA(dst->src, src->src);
	for (i = 0; i < 2; i++) {
		XAGA_COPY_MML_DATA(dst->dest[i].data, src->dest[i].data);
		memcpy(&dst->dest[i].crop, &src->dest[i].crop, sizeof(src->dest[i].crop));
		memcpy(&dst->dest[i].compose, &src->dest[i].compose, sizeof(src->dest[i].compose));
		dst->dest[i].rotate = src->dest[i].rotate;
		dst->dest[i].flip = src->dest[i].flip;
		XAGA_COPY_MML_PQ(dst->dest[i].pq_config, src->dest[i].pq_config);
	}
	dst->act_time = src->act_time;
	dst->dest_cnt = src->dest_cnt;
	dst->mode = xaga_mml_mode_to_native(src->mode);
	dst->alpha = src->alpha;
}

static inline void xaga_mml_from_native(struct xaga_mml_frame_info *dst,
	const struct mml_frame_info *src)
{
	int i;

	XAGA_COPY_MML_DATA(dst->src, src->src);
	for (i = 0; i < 2; i++) {
		XAGA_COPY_MML_DATA(dst->dest[i].data, src->dest[i].data);
		memcpy(&dst->dest[i].crop, &src->dest[i].crop, sizeof(dst->dest[i].crop));
		memcpy(&dst->dest[i].compose, &src->dest[i].compose, sizeof(dst->dest[i].compose));
		dst->dest[i].rotate = src->dest[i].rotate;
		dst->dest[i].flip = src->dest[i].flip;
		XAGA_COPY_MML_PQ(dst->dest[i].pq_config, src->dest[i].pq_config);
	}
	dst->act_time = src->act_time;
	dst->dest_cnt = src->dest_cnt;
	dst->mode = xaga_mml_mode_from_native(src->mode);
	dst->alpha = src->alpha;
	/* layer_id has no equivalent in the new ABI; retain the caller's value. */
}
#undef XAGA_COPY_MML_DATA
#undef XAGA_COPY_MML_PQ
#endif
