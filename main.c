#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <signal.h>

#include "daemon.h"
#include "player.h"
#include "radio.h"

int main(int argc, char *argv[]) {
  const char *music_dir = MUSIC_DIR;
  int opt;
  int radio_mode = 0;

  // Parse command line options
  while ((opt = getopt(argc, argv, "d:hr")) != -1) {
    switch (opt) {
    case 'd':
      music_dir = optarg;
      break;
    case 'r':
      radio_mode = 1;
      break;
    case 'h':
      printf("Usage: %s [-d directory] [-r] [-h] [next|status|stop]\n", argv[0]);
      printf("  -h: Show this help message\n");
      printf("  -d directory: Specify music directory\n");
      printf("  -r: Radio mode - select a radio station\n");
      printf("  status: Show current status\n");
      printf("  next: Skip to next song\n");
      printf("  stop: Stop the daemon\n");
      return 0;
    default:
      fprintf(stderr, "Usage: %s [-d directory] [-r] [-h] [stop|status|next]\n",
              argv[0]);
      return 1;
    }
  }

  argc -= optind - 1;
  argv += optind - 1;

  // Set up signal handlers
  signal(SIGTERM, signal_handler);
  signal(SIGINT, signal_handler);
  signal(SIGUSR1, signal_handler);

  // Check if daemon is already running
  FILE *pid_file = fopen(PID_FILE, "r");
  pid_t existing_pid = 0;
  if (pid_file) {
    if (fscanf(pid_file, "%d", &existing_pid) == 1) {
      if (kill(existing_pid, 0) == 0) {
        // Daemon is running
        if (argc == 1) { // No arguments (just "lofi")
          print_status();
          fclose(pid_file);
          return 0;
        }
      }
    }
    fclose(pid_file);
  }

  // Check command line arguments
  if (argc == 2) {
    if (strcmp(argv[1], "stop") == 0) {
      stop_daemon();
      return 0;
    } else if (strcmp(argv[1], "status") == 0) {
      print_status();
      return 0;
    } else if (strcmp(argv[1], "next") == 0) {
      if (existing_pid == 0) {
        printf("No running music daemon found\n");
        return 1;
      }
      if (kill(existing_pid, SIGUSR1) == 0) {
        printf("Skipping to next song\n");
      } else {
        printf("Failed to skip to next song\n");
      }
      return 0;
    }
  }

  // Handle radio mode
  if (radio_mode) {
    Station stations[MAX_STATIONS];
    int count = get_stations(stations, MAX_STATIONS, "lofi");
    if (count == 0) {
      printf("No stations found\n");
      return 1;
    }
    int selected = select_station(stations, count);
    if (selected < 0) {
      printf("No station selected\n");
      return 1;
    }
    start_radio_daemon(stations[selected].url, stations[selected].name);
  } else {
    // Start the daemon if no other commands and not running
    start_daemon(music_dir);
  }
  return 0;
}
