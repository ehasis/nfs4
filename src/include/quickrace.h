/* quickrace.h: a race straight from the command line, without the menus (spec A13, src/runtime/quickrace.c). */
#ifndef QUICKRACE_H
#define QUICKRACE_H

/* seg130 main_parse_command_line: reads the arguments; 1 the game goes on, 0 it ends with quickrace_exit_code() */
int quickrace_parse(int argc, char **argv);
int quickrace_exit_code(void);
/* seg001 fatal_error: the exit code after the abort message: 0, as the original, but for a race of the command line */
int quickrace_fatal_code(void);

/* --race was given (from the start to the end of the process) */
int quickrace_wanted(void);

/* seg129 main_run_app_loop, once, before its loop: what the menu leaves ready for a race; returns the state to start
   in: 6 (race), or 10 (quit) when an argument is wrong */
int quickrace_start(void);

/* the race of the command line is on: nothing of it goes to the player's options and records */
int quickrace_active(void);

/* seg103 game_run_frontend, at its start: the player's choices back; 1 when it comes from the race of the command line
   (and the menus start from their first screen), else 0 */
int quickrace_front_end(void);

/* --node: seg036 carsetup_build_grid_slots, the node of a slot of the grid (seg: the game's); carsetup_place_car_at_start,
   the laps to go before the first one (Car.start_lap) of a car placed at a node */
int quickrace_grid_segment(int slot, int seg);
int quickrace_start_lap(int node);
/* the same for the player where Hot Pursuit has no grid: the getaway and the police */
int quickrace_player_segment(int seg);

/* seg129 main_load_game_resources: the arguments do not fit the track that was loaded (the message is out) */
int quickrace_failed(void);

/* seg153 sim_run_tick, before every tick of the race */
void quickrace_tick(void);

/* seg153 sim_main_loop, at the end of every turn (drawn: it drew a frame): --shot, --ticks and --summary */
void quickrace_frame(int drawn);

/* --exit, or a race that could not run: the game ends with the race (seg129 main_run_app_loop), without its replay (seg153) */
int quickrace_exits(void);

/* one line for the user: the terminal the game was started from, and the platform's log */
void quickrace_error(const char *fmt, ...);

#endif
