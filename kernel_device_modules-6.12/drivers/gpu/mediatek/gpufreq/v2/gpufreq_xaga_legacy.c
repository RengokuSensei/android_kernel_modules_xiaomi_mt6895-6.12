// SPDX-License-Identifier: GPL-2.0
/* Translate the xaga GPUEB firmware ABI to the Linux 6.12 GPUFREQ API. */
#include <linux/build_bug.h>
#include <linux/io.h>
#include <linux/of.h>
#include <linux/spinlock.h>
#include <linux/soc/mediatek/mtk_tinysys_ipi.h>
#include <gpufreq_v2.h>
#include <gpufreq_ipi.h>
#include <gpufreq_xaga_legacy.h>
#include <gpueb_ipi.h>
#include <gpueb_reserved_mem.h>

#define XAGA_STATUS_SIZE 0x400

static struct xaga_gpufreq_shared_status __iomem *xaga_status;
static void __iomem *xaga_debug;
static unsigned int xaga_debug_size;
static struct xaga_gpufreq_ipi_data xaga_reply;
static struct gpufreq_shared_status xaga_shadow;
static DEFINE_RAW_SPINLOCK(xaga_ipi_lock);
static int xaga_channel;
static bool xaga_active;

static_assert(sizeof(struct xaga_gpufreq_ipi_data) == 32);
static_assert(offsetof(struct xaga_gpufreq_ipi_data, u) == 8);
static_assert(sizeof(struct xaga_gpufreq_shared_status) == 344);
static_assert(offsetof(struct xaga_gpufreq_shared_status, opp_num_stack) == 12);
static_assert(sizeof(struct gpufreq_opp_info) == 24);

/* New-only limiters must never become an unrelated firmware limiter. */
static int xaga_limiter_to_wire(unsigned int limiter)
{
	switch (limiter) {
	case LIMIT_SEGMENT: return 0;
	case LIMIT_DEBUG: return 1;
	case LIMIT_THERMAL_AP: return 2;
	case LIMIT_THERMAL_EB: return 3;
	case LIMIT_SRAMRC: return 4;
	case LIMIT_BATT_OC: return 5;
	case LIMIT_BATT_PERCENT: return 6;
	case LIMIT_LOW_BATT: return 7;
	case LIMIT_PBM: return 8;
	case LIMIT_APIBOOST: return 9;
	case LIMIT_POWERHAL: return 10; /* old firmware names this policy slot FPSGO */
	default: return -EOPNOTSUPP;
	}
}

static unsigned int xaga_limiter_from_wire(unsigned int limiter)
{
	static const unsigned int map[] = {
		LIMIT_SEGMENT, LIMIT_DEBUG, LIMIT_THERMAL_AP, LIMIT_THERMAL_EB,
		LIMIT_SRAMRC, LIMIT_BATT_OC, LIMIT_BATT_PERCENT, LIMIT_LOW_BATT,
		LIMIT_PBM, LIMIT_APIBOOST, LIMIT_POWERHAL,
	};

	return limiter < ARRAY_SIZE(map) ? map[limiter] : LIMIT_NUM;
}

/* Caller holds xaga_ipi_lock through both the reply and debug-buffer copy. */
static int xaga_xfer(struct xaga_gpufreq_ipi_data *msg)
{
	int ret;

	xaga_reply.cmd_id = XAGA_CMD_NUM;
	ret = mtk_ipi_send_compl(get_gpueb_ipidev(), xaga_channel,
		IPI_SEND_POLLING, msg, sizeof(*msg) / sizeof(u32), IPI_TIMEOUT_MS);
	if (ret != IPI_ACTION_DONE) {
		pr_err("[XAGA-GPUFREQ] command %u transport error %d\n", msg->cmd_id, ret);
		return ret < 0 ? ret : -EIO;
	}
	if (xaga_reply.cmd_id != msg->cmd_id) {
		pr_err("[XAGA-GPUFREQ] command %u got unexpected reply %u\n",
			msg->cmd_id, xaga_reply.cmd_id);
		return -EPROTO;
	}
	return 0;
}

static void xaga_refresh_status(void)
{
	if (!xaga_status)
		return;

#define COPY_FIELD(field) \
	WRITE_ONCE(xaga_shadow.field, readl(&xaga_status->field))
	COPY_FIELD(cur_oppidx_gpu);
	COPY_FIELD(cur_oppidx_stack);
	COPY_FIELD(opp_num_gpu);
	COPY_FIELD(opp_num_stack);
	COPY_FIELD(cur_fgpu);
	COPY_FIELD(cur_fstack);
	COPY_FIELD(cur_vgpu);
	COPY_FIELD(cur_vstack);
	COPY_FIELD(cur_vsram_gpu);
	COPY_FIELD(cur_vsram_stack);
	COPY_FIELD(cur_power_gpu);
	COPY_FIELD(cur_power_stack);
	COPY_FIELD(max_power_gpu);
	COPY_FIELD(max_power_stack);
	COPY_FIELD(min_power_gpu);
	COPY_FIELD(min_power_stack);
	COPY_FIELD(power_control);
	COPY_FIELD(dvfs_state);
	COPY_FIELD(shader_present);
	COPY_FIELD(power_count);
	COPY_FIELD(avs_enable);
	COPY_FIELD(sb_version);
	COPY_FIELD(ptp_version);
#undef COPY_FIELD
	/* This firmware has no PRBC/FLL output-frequency domain. */
	WRITE_ONCE(xaga_shadow.cur_out_fgpu, readl(&xaga_status->cur_fgpu));
	WRITE_ONCE(xaga_shadow.cur_out_fstack, readl(&xaga_status->cur_fstack));
	WRITE_ONCE(xaga_shadow.prbc_info.avg_freq, readl(&xaga_status->cur_fstack));
	xaga_shadow.cur_ceiling = readl(&xaga_status->cur_ceiling_stack);
	xaga_shadow.cur_floor = readl(&xaga_status->cur_floor_stack);
	xaga_shadow.cur_c_limiter = xaga_limiter_from_wire(
		readl(&xaga_status->cur_c_limiter_stack));
	xaga_shadow.cur_f_limiter = xaga_limiter_from_wire(
		readl(&xaga_status->cur_f_limiter_stack));
	xaga_shadow.aging_margin = readl(&xaga_status->aging_enable);
}

bool gpufreq_xaga_legacy_active(void)
{
	return xaga_active;
}

void gpufreq_xaga_legacy_refresh(void)
{
	if (xaga_active)
		xaga_refresh_status();
}

static int xaga_debug_opp(unsigned int target)
{
	struct xaga_gpufreq_ipi_data msg = {
		.cmd_id = XAGA_CMD_GET_DEBUG_OPP_INFO, .target = target,
	};
	struct xaga_gpufreq_debug_opp_info info;
	int ret = xaga_xfer(&msg);

	if (ret)
		return ret;
	memcpy_fromio(&info, &xaga_status->opp_info, sizeof(info));
	if (info.signed_opp_num < 0 || info.signed_opp_num > GPUFREQ_MAX_OPP_NUM)
		return -EPROTO;
	if (target == TARGET_GPU) {
		xaga_shadow.signed_opp_num_gpu = info.signed_opp_num;
		xaga_shadow.cur_fmeter_fgpu = info.fmeter_freq;
		xaga_shadow.cur_out_fgpu = info.con1_freq;
		xaga_shadow.cur_regulator_vgpu = info.regulator_volt;
		xaga_shadow.cur_regulator_vsram_gpu = info.regulator_vsram;
	} else {
		xaga_shadow.signed_opp_num_stack = info.signed_opp_num;
		xaga_shadow.cur_fmeter_fstack = info.fmeter_freq;
		xaga_shadow.cur_out_fstack = info.con1_freq;
		xaga_shadow.cur_regulator_vstack = info.regulator_volt;
		xaga_shadow.cur_regulator_vsram_stack = info.regulator_vsram;
		xaga_shadow.buck_count = info.buck_count;
		xaga_shadow.mtcmos_count = info.mtcmos_count;
		xaga_shadow.cg_count = info.cg_count;
		xaga_shadow.segment_id = info.segment_id;
	}
	return 0;
}

static int xaga_load_table(unsigned int target, bool signed_table)
{
	struct xaga_gpufreq_ipi_data msg = {
		.cmd_id = signed_table ? XAGA_CMD_GET_SIGNED_TABLE : XAGA_CMD_GET_WORKING_TABLE,
		.target = target,
	};
	struct gpufreq_opp_info *table;
	int count, ret;

	if (target == TARGET_GPU) {
		table = signed_table ? xaga_shadow.signed_table_gpu : xaga_shadow.working_table_gpu;
		count = signed_table ? xaga_shadow.signed_opp_num_gpu : xaga_shadow.opp_num_gpu;
	} else {
		table = signed_table ? xaga_shadow.signed_table_stack : xaga_shadow.working_table_stack;
		count = signed_table ? xaga_shadow.signed_opp_num_stack : xaga_shadow.opp_num_stack;
	}
	if (count <= 0 || count > GPUFREQ_MAX_OPP_NUM ||
		count * sizeof(*table) > xaga_debug_size)
		return -EPROTO;
	ret = xaga_xfer(&msg);
	if (ret)
		return ret;
	if (xaga_reply.u.return_value)
		return -EIO;
	/* vaging and margin occupy the same 32-bit wire field. */
	memcpy_fromio(table, xaga_debug, count * sizeof(*table));
	return 0;
}

int gpufreq_xaga_legacy_init(struct gpufreq_shared_status **status)
{
	struct xaga_gpufreq_ipi_data msg = { .cmd_id = XAGA_CMD_INIT_SHARED_MEM };
	phys_addr_t base, va, size;
	unsigned long flags;
	int ret, target;

	base = gpueb_get_reserve_mem_phys_by_name("MEM_ID_GPUFREQ");
	va = gpueb_get_reserve_mem_virt_by_name("MEM_ID_GPUFREQ");
	size = gpueb_get_reserve_mem_size_by_name("MEM_ID_GPUFREQ");
	if (!base || !va || size <= XAGA_STATUS_SIZE)
		return -ENODEV;
	xaga_status = (void __iomem *)(uintptr_t)va;
	xaga_debug = (void __iomem *)(uintptr_t)(va + XAGA_STATUS_SIZE);
	xaga_debug_size = size - XAGA_STATUS_SIZE;
	xaga_channel = gpueb_get_send_PIN_ID_by_name("IPI_ID_GPUFREQ");
	if (xaga_channel < 0)
		return xaga_channel;
	ret = mtk_ipi_register(get_gpueb_ipidev(), xaga_channel, NULL, NULL, &xaga_reply);
	if (ret)
		return ret < 0 ? ret : -EIO;

	msg.u.addr.status_base = base;
	msg.u.addr.status_size = XAGA_STATUS_SIZE;
	msg.u.addr.debug_base = base + XAGA_STATUS_SIZE;
	msg.u.addr.debug_size = xaga_debug_size;
	raw_spin_lock_irqsave(&xaga_ipi_lock, flags);
	ret = xaga_xfer(&msg);
	if (ret)
		goto unlock;
	if (xaga_reply.u.return_value) {
		ret = -EIO;
		goto unlock;
	}
	xaga_refresh_status();
	if (xaga_shadow.opp_num_gpu <= 0 || xaga_shadow.opp_num_stack <= 0 ||
		xaga_shadow.opp_num_gpu > GPUFREQ_MAX_OPP_NUM ||
		xaga_shadow.opp_num_stack > GPUFREQ_MAX_OPP_NUM ||
		!xaga_shadow.shader_present) {
		ret = -EPROTO;
		goto unlock;
	}
	for (target = TARGET_GPU; target <= TARGET_STACK; target++) {
		ret = xaga_debug_opp(target);
		if (!ret)
			ret = xaga_load_table(target, false);
		if (!ret)
			ret = xaga_load_table(target, true);
		if (ret)
			goto unlock;
	}
	xaga_shadow.dual_buck = 1;
	*status = &xaga_shadow;
	xaga_active = true;
unlock:
	raw_spin_unlock_irqrestore(&xaga_ipi_lock, flags);
	pr_info("[XAGA-GPUFREQ] legacy GPUEB ABI init ret=%d, GPU/STACK OPP=%d/%d, shader=%#x\n",
		ret, xaga_shadow.opp_num_gpu, xaga_shadow.opp_num_stack, xaga_shadow.shader_present);
	return ret;
}

int gpufreq_xaga_legacy_send(const struct gpufreq_ipi_data *data,
	struct gpufreq_ipi_data *reply)
{
	struct xaga_gpufreq_ipi_data msg = { .target = data->target };
	unsigned long flags;
	int ret = 0;

	/* The new header and command numbers must never reach the old firmware. */
	memcpy(&msg.u, &data->u, min(sizeof(msg.u), sizeof(data->u)));
	switch (data->cmd_id) {
	case CMD_GET_FREQ_BY_IDX: msg.cmd_id = XAGA_CMD_GET_FREQ_BY_IDX; break;
	case CMD_GET_POWER_BY_IDX: msg.cmd_id = XAGA_CMD_GET_POWER_BY_IDX; break;
	case CMD_GET_OPPIDX_BY_FREQ: msg.cmd_id = XAGA_CMD_GET_OPPIDX_BY_FREQ; break;
	case CMD_GET_LEAKAGE_POWER: msg.cmd_id = XAGA_CMD_GET_LEAKAGE_POWER; break;
	case CMD_POWER_CONTROL: msg.cmd_id = XAGA_CMD_POWER_CONTROL; break;
	case CMD_COMMIT: msg.cmd_id = XAGA_CMD_COMMIT; break;
	case CMD_SET_LIMIT:
	case CMD_SWITCH_LIMIT:
		ret = xaga_limiter_to_wire(data->u.set_limit.limiter);
		if (ret < 0)
			return ret;
		msg.u.setlimit.limiter = ret;
		msg.cmd_id = data->cmd_id == CMD_SET_LIMIT ? XAGA_CMD_SET_LIMIT : XAGA_CMD_SWITCH_LIMIT;
		break;
	case CMD_FIX_TARGET_OPPIDX: msg.cmd_id = XAGA_CMD_FIX_TARGET_OPPIDX; break;
	case CMD_FIX_CUSTOM_FREQ_VOLT: msg.cmd_id = XAGA_CMD_FIX_CUSTOM_FREQ_VOLT; break;
	case CMD_SET_MFGSYS_CONFIG:
		if (data->u.mfg_cfg.target == CONFIG_STRESS_TEST)
			msg.cmd_id = XAGA_CMD_SET_STRESS_TEST;
		else if (data->u.mfg_cfg.target == CONFIG_GPM1)
			msg.cmd_id = XAGA_CMD_SET_GPM_MODE;
		else if (data->u.mfg_cfg.target == CONFIG_TEST_MODE)
			msg.cmd_id = XAGA_CMD_SET_TEST_MODE;
		else
			return -EOPNOTSUPP;
		msg.u.mode = data->u.mfg_cfg.val;
		break;
	case CMD_UPDATE_DEBUG_OPP_INFO:
		raw_spin_lock_irqsave(&xaga_ipi_lock, flags);
		ret = xaga_debug_opp(TARGET_GPU);
		if (!ret)
			ret = xaga_debug_opp(TARGET_STACK);
		xaga_refresh_status();
		raw_spin_unlock_irqrestore(&xaga_ipi_lock, flags);
		return ret;
	default:
		return -EOPNOTSUPP;
	}
	raw_spin_lock_irqsave(&xaga_ipi_lock, flags);
	ret = xaga_xfer(&msg);
	if (!ret) {
		memset(reply, 0, sizeof(*reply));
		reply->cmd_id = data->cmd_id;
		reply->target = data->target;
		memcpy(&reply->u, &xaga_reply.u, min(sizeof(reply->u), sizeof(xaga_reply.u)));
		xaga_refresh_status();
	}
	raw_spin_unlock_irqrestore(&xaga_ipi_lock, flags);
	return ret;
}
