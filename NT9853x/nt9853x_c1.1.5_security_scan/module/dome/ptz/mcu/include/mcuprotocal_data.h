#pragma once

#include <tuple>

typedef enum
{
    arg_pos_none = 0,
    arg_pos_4 = 4,
    arg_pos_5 = 5,
}codeargpos;

typedef enum
{
    mcu_dcmd_up = 0x08,
    mcu_dcmd_down = 0x10,
    mcu_dcmd_left = 0x04,
    mcu_dcmd_right = 0x02,
    mcu_dcmd_leftup = 0x0c,
    mcu_dcmd_leftdown = 0x14,
    mcu_dcmd_rightup = 0x0a,
    mcu_dcmd_rightdown = 0x12,
    mcu_dcmd_stop = 0x00,
    mcu_dcmd_iris_open = 0x02,
    mcu_dcmd_iris_close = 0x04,
    mcu_dcmd_zoom_in = 0x20,
    mcu_dcmd_zoom_out = 0x40,
    mcu_dcmd_focus_near = 0x01,
    mcu_dcmd_focus_far = 0x80,
    mcu_dcmd_preset_delete = 0x05,
    mcu_dcmd_preset_set = 0x03,
    mcu_dcmd_cruise = 0x61,
    mcu_dcmd_clearpreset = 0x05,
    mcu_dcmd_start_record_pattern0 = 0x1f,
    mcu_dcmd_run_pattern = 0x23,
    mcu_dcmd_tour_add_preset = 0x33,
    mcu_dcmd_autopan_start = 0x04,
    mcu_dcmd_load_default_data = 0xfd,
    mcu_dcmd_irled = 0xe3,
    mcu_dcmd_irledtype = 0xe4,
    mcu_dcmd_fw_info_req = 0xe1,
    mcu_dcmd_tour_delete = 0x35,
    mcu_dcmd_tour_start = 0x31,
    mcu_dcmd_preset_go = 0x07,
    mcu_dcmd_watch_point_set = 0x5b,
    mcu_dcmd_line_scan_set_a = 0x11,
    mcu_dcmd_line_scan_set_b = 0x13,
    mcu_dcmd_line_scan_start = 0x1b,
    mcu_dcmd_pattern_record_start = 0x1f,
    mcu_dcmd_pattern_record_stop = 0x21,
    mcu_dcmd_pattern_start = 0x23,
    mcu_dcmd_ircut_mode = 0xe7,
    mcu_dcmd_reset = 0xf1,
    mcu_dcmd_belts_times_clear = 0xf3,
    mcu_dcmd_lens_type = 0xec,
    mcu_dcmd_mcu_heartbeat = 0xbe,
    mcu_dcmd_zoom_complete = 0x37,
    mcu_dcmd_power_uppro = 0xf9,
    mcu_dcmd_tour_add_speed_time = 0x34,
    mcu_dcmd_private_preset = 0xad,
    mcu_dcmd_parameter_export = 0xd7,
    mcu_dcmd_parameter_import = 0xd5,
    mcu_dcmd_mcu_upgrad = 0xf5,
    mcu_dcmd_mcu_pos_rad_get = 0x8a,
}mcucodecmd;

typedef struct _pelco_cmd_parm_t_
{
    mcucodecmd maincode;
    std::tuple<codeargpos, codeargpos> argpos;/*arg1,,,,arg2*/
} PelcoCmdParm_T;


