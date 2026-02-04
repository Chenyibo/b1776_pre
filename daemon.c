#include "daemon.h"
#include "player.h"

#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>
#include <sys/wait.h>

// Global variables
pid_t daemon_pid = 0;
pid_t ffplay_pid = 0;
volatile sig_atomic_t keep_running = 1;
volatile sig_atomic_t play_next = 0;
int is_radio_mode = 0;

void start_daemon(const char *music_dir) {
  pid_t pid = fork();

  if (pid < 0) {
    perror("Fork failed");
    exit(1);
  }

  if (pid > 0) {
    // Parent process
    printf("Music daemon started with PID %d\n", pid);
    printf("Use 'lofi' or lofi status' to check if running\n \
        Use 'lofi next' to skip to next track\n \
        Use 'lofi stop' to stop the daemon\n");
    exit(0);
  }

  // Child process (daemon)
  umask(0);
  daemon_pid = setsid();

  // Close standard file descriptors
  close(STDIN_FILENO);
  close(STDOUT_FILENO);
  close(STDERR_FILENO);

  // Save PID to file
  FILE *pid_file = fopen(PID_FILE, "w");
  if (pid_file) {
    fprintf(pid_file, "%d", getpid());
    fclose(pid_file);
  }

  // Create player and start playing music
  Player *player = init_player(music_dir);
  if (player) {
    play_music(player);
    destroy_player(player);
  }
}

void play_radio_stream(const char *stream_url, const char *station_name) {
  is_radio_mode = 1;
  
  while (keep_running) {
    play_next = 0;
    update_status(station_name);

    ffplay_pid = fork();
    if (ffplay_pid == 0) {
      execlp("ffplay", "ffplay", "-nodisp", "-autoexit",
             stream_url, NULL);
      perror("Failed to execute ffplay");
      exit(1);
    } else if (ffplay_pid > 0) {
      int status;
      waitpid(ffplay_pid, &status, 0);
      ffplay_pid = 0;
      
      // In radio mode, "next" should just restart the same stream
      // If play_next is set, we restart; otherwise we exit
      if (!play_next && !keep_running) {
        break;
      }
    }
  }
  remove(STATUS_FILE);
}

void start_radio_daemon(const char *stream_url, const char *station_name) {
  pid_t pid = fork();

  if (pid < 0) {
    perror("Fork failed");
    exit(1);
  }

  if (pid > 0) {
    // Parent process
    printf("Radio daemon started with PID %d\n", pid);
    printf("Station: %s\n", station_name);
    printf("Use 'lofi' or 'lofi status' to check if running\n \
        Use 'lofi next' to restart the stream\n \
        Use 'lofi stop' to stop the daemon\n");
    exit(0);
  }

  // Child process (daemon)
  umask(0);
  daemon_pid = setsid();

  // Close standard file descriptors
  close(STDIN_FILENO);
  close(STDOUT_FILENO);
  close(STDERR_FILENO);

  // Save PID to file
  FILE *pid_file = fopen(PID_FILE, "w");
  if (pid_file) {
    fprintf(pid_file, "%d", getpid());
    fclose(pid_file);
  }

  // Play the radio stream
  play_radio_stream(stream_url, station_name);
}

void stop_daemon() {
  FILE *pid_file = fopen(PID_FILE, "r");
  if (!pid_file) {
    printf("No running music daemon found\n");
    return;
  }

  pid_t pid;
  if (fscanf(pid_file, "%d", &pid) != 1) {
    printf("Error reading PID file\n");
    fclose(pid_file);
    return;
  }
  fclose(pid_file);

  if (kill(pid, SIGTERM) == 0) {
    printf("Music daemon (PID %d) stopped\n", pid);
    remove(PID_FILE);
    remove(STATUS_FILE);
  } else {
    perror("Failed to stop daemon");
  }
}

void signal_handler(int sig) {
  if (sig == SIGUSR1) {
    play_next = 1;
    if (ffplay_pid > 0) {
      kill(ffplay_pid, SIGTERM);
    }
  } else {
    keep_running = 0;
    if (ffplay_pid > 0) {
      kill(ffplay_pid, SIGTERM);
    }
  }
}

void update_status(const char *path) {
  FILE *status_file = fopen(STATUS_FILE, "w");
  if (status_file) {
    const char *filename = strrchr(path, '/');
    if (filename) {
      fprintf(status_file, "Now Playing: %s\n", filename + 1);
    } else {
      fprintf(status_file, "Now Playing: %s\n", path);
    }
    fclose(status_file);
  }
}

void print_status() {
  FILE *status_file = fopen(STATUS_FILE, "r");
  if (!status_file) {
    printf("No music daemon is currently running\n");
    return;
  }

  char buffer[1024];
  if (fgets(buffer, sizeof(buffer), status_file)) {
    printf("%s", buffer);
  } else {
    printf("Unable to read current track status\n");
  }
  fclose(status_file);
}
