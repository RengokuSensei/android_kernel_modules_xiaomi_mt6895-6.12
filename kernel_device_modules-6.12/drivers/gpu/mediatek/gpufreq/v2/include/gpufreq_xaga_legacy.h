/* SPDX-License-Identifier: GPL-2.0 */
/* Copyright (C) 2021 MediaTek Inc.
 * Wire ABI from XagaForge/android_kernel_xiaomi_mt6895, gpufreq/v2/include.
 * Keep the MT6895 firmware's 5.10 layout separate from the 6.12 kernel API.
 */
#ifndef __GPUFREQ_XAGA_LEGACY_H__
#define __GPUFREQ_XAGA_LEGACY_H__

struct xaga_gpufreq_debug_opp_info {
	int cur_oppidx;
	unsigned int cur_freq;
	unsigned int cur_volt;
	unsigned int cur_vsram;
	unsigned int fmeter_freq;
	unsigned int con1_freq;
	unsigned int regulator_volt;
	unsigned int regulator_vsram;
	int buck_count;
	int mtcmos_count;
	int cg_count;
	int power_count;
	unsigned int segment_id;
	int opp_num;
	int signed_opp_num;
	unsigned int dvfs_state;
	unsigned int shader_present;
	unsigned int aging_enable;
	unsigned int avs_enable;
	unsigned int gpm_enable;
	unsigned int sb_version;
	unsigned int ptp_version;
	unsigned int temp_compensate;
};

struct xaga_gpufreq_debug_limit_info {
	int ceiling;
	unsigned int c_limiter;
	unsigned int c_priority;
	int floor;
	unsigned int f_limiter;
	unsigned int f_priority;
};

struct xaga_gpufreq_asensor_info {
	unsigned int efuse1;
	unsigned int efuse2;
	unsigned int efuse3;
	unsigned int efuse4;
	unsigned int efuse1_addr;
	unsigned int efuse2_addr;
	unsigned int efuse3_addr;
	unsigned int efuse4_addr;
	unsigned int a_t0_efuse1;
	unsigned int a_t0_efuse2;
	unsigned int a_t0_efuse3;
	unsigned int a_t0_efuse4;
	unsigned int a_tn_sensor1;
	unsigned int a_tn_sensor2;
	unsigned int a_tn_sensor3;
	unsigned int a_tn_sensor4;
	int a_diff1;
	int a_diff2;
	int a_diff3;
	int a_diff4;
	int tj_max;
	unsigned int aging_table_idx;
	unsigned int aging_table_idx_agrresive;
	unsigned int leakage_power;
	unsigned int lvts5_0_y_temperature;
};

enum xaga_gpufreq_ipi_cmd {
	/* Common */
	XAGA_CMD_INIT_SHARED_MEM           = 0,
	XAGA_CMD_GET_FREQ_BY_IDX           = 1,
	XAGA_CMD_GET_POWER_BY_IDX          = 2,
	XAGA_CMD_GET_OPPIDX_BY_FREQ        = 3,
	XAGA_CMD_GET_LEAKAGE_POWER         = 4,
	XAGA_CMD_SET_LIMIT                 = 5,
	XAGA_CMD_POWER_CONTROL             = 6,
	XAGA_CMD_COMMIT                    = 7,
	/* Debug */
	XAGA_CMD_GET_DEBUG_OPP_INFO        = 8,
	XAGA_CMD_GET_DEBUG_LIMIT_INFO      = 9,
	XAGA_CMD_GET_WORKING_TABLE         = 10,
	XAGA_CMD_GET_SIGNED_TABLE          = 11,
	XAGA_CMD_GET_LIMIT_TABLE           = 12,
	XAGA_CMD_SWITCH_LIMIT              = 13,
	XAGA_CMD_FIX_TARGET_OPPIDX         = 14,
	XAGA_CMD_FIX_CUSTOM_FREQ_VOLT      = 15,
	XAGA_CMD_SET_STRESS_TEST           = 16,
	XAGA_CMD_SET_AGING_MODE            = 17,
	XAGA_CMD_SET_GPM_MODE              = 18,
	XAGA_CMD_SET_TEST_MODE             = 19,
	XAGA_CMD_NUM                       = 20,
};

/**************************************************
 * IPI Data Structure
 **************************************************/
struct xaga_gpufreq_ipi_data {
	enum xaga_gpufreq_ipi_cmd cmd_id;
	unsigned int target;
	union {
		int oppidx;
		int return_value;
		unsigned int freq;
		unsigned int volt;
		unsigned int power;
		unsigned int power_state;
		unsigned int mode;
		struct {
			unsigned long long status_base;
			unsigned long long debug_base;
			unsigned int status_size;
			unsigned int debug_size;
		} addr;
		struct {
			unsigned int freq;
			unsigned int volt;
		} custom;
		struct {
			unsigned int limiter;
			int ceiling_info;
			int floor_info;
		} setlimit;
	} u;
};

struct xaga_gpufreq_shared_status {
	int cur_oppidx_gpu;
	int cur_oppidx_stack;
	int opp_num_gpu;
	int opp_num_stack;
	unsigned int cur_fgpu;
	unsigned int cur_fstack;
	unsigned int cur_vgpu;
	unsigned int cur_vstack;
	unsigned int cur_vsram_gpu;
	unsigned int cur_vsram_stack;
	unsigned int cur_power_gpu;
	unsigned int cur_power_stack;
	unsigned int max_power_gpu;
	unsigned int max_power_stack;
	unsigned int min_power_gpu;
	unsigned int min_power_stack;
	unsigned int cur_ceiling_gpu;
	unsigned int cur_floor_gpu;
	unsigned int cur_ceiling_stack;
	unsigned int cur_floor_stack;
	unsigned int cur_c_limiter_gpu;
	unsigned int cur_f_limiter_gpu;
	unsigned int cur_c_limiter_stack;
	unsigned int cur_f_limiter_stack;
	unsigned int power_control;
	unsigned int dvfs_state;
	unsigned int shader_present;
	int power_count;
	unsigned int aging_enable;
	unsigned int avs_enable;
	unsigned int sb_version;
	unsigned int ptp_version;
	struct xaga_gpufreq_debug_opp_info opp_info;
	struct xaga_gpufreq_debug_limit_info limit_info;
	struct xaga_gpufreq_asensor_info asensor_info;
};


int gpufreq_xaga_legacy_init(struct gpufreq_shared_status **status);
bool gpufreq_xaga_legacy_active(void);
void gpufreq_xaga_legacy_refresh(void);
int gpufreq_xaga_legacy_send(const struct gpufreq_ipi_data *data,
                           struct gpufreq_ipi_data *reply);
#endif
