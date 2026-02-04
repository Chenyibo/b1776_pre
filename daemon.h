#include <signal.h>
#include <sys/types.h>

#define PID_FILE "/tmp/lofi_daemon.pid"
#define STATUS_FILE "/tmp/lofi_daemon.status"

// Global variables
extern pid_t daemon_pid;
extern pid_t ffplay_pid;
extern volatile sig_atomic_t keep_running;
extern volatile sig_atomic_t play_next;
extern int is_radio_mode;

void start_daemon(const char *music_dir);
void start_radio_daemon(const char *stream_url, const char *station_name);
void stop_daemon();
void signal_handler(int sig);
void update_status(const char *path);
void print_status();
