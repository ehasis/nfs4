/* seg049: copies the polled input state into a car (input_apply_state_to_car). */
#include "nfs4.h"


/* applies the current input bytes to car: steering, gear request, command flags, signal state,
   respawn / cop placement, then runs the cop AI update when cops exist */
/* 0x460a90 */
void input_apply_state_to_car(Car *car)
{
    replay_process_car(car);
    car->input_steer = (&g_accel)[g_in_byte0];
    car->input_steer_b = g_in_byte1;
    car->input_top_byte = g_in_dword >> 24;
    if (g_racer_setups[car->car_id].trans_mode == 1)
        car->gear_request = ctrlpoll_nav_step_value(car->gear);
    else
        car->gear_request = ctrlpoll_nav_step_index(car->gear, car->perf->gear_count);
    car->input_flag_455 = (g_in_cmd & 0x10) != 0;
    car->siren_flag = (g_in_cmd & 0x20) != 0;
    car->input_cmd_spikes = (g_in_cmd & 0xf) == 6;
    car->input_cmd_focus_cop = (g_in_cmd & 0xf) == 1;
    car->input_cmd_46c = (g_in_cmd & 0xf) == 7;
    car->input_cmd_46d = (g_in_cmd & 0xf) == 8;
    car->input_cmd_46e = (g_in_cmd & 0xf) == 9;
    if ((g_in_cmd & 0xf) == 5) {
        car->signal_state++;
        car->signal_state = car->signal_state % 3;
    }
    if ((g_in_cmd & 0xf) == 2) {
        if ((car->flags & 0x20) && g_hp_mode != 0 && g_conntype == 0)
            aicop_place_behind_last_racer(car);
        else
            carupd_respawn_car_offset(car, 1);
    }
    if (g_cops_a > 0 || g_num_cops > 0)
        aicop_update_car(car);
}
