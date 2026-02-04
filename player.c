#include "player.h"
#include "daemon.h"
#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

// Supported audio extensions
const char *audio_extensions[] = {".mp3", ".wav", ".flac",
                                  ".ogg", ".m4a", NULL};

// Create and initialize a new Player instance
Player* init_player(const char *music_dir) {
  Player *player = malloc(sizeof(Player));
  if (!player) {
    perror("Failed to allocate memory for Player");
    return NULL;
  }
  
  // Initialize player fields
  strncpy(player->music_dir, music_dir, MAX_PATH - 1);
  player->music_dir[MAX_PATH - 1] = '\0';
  player->song_count = 0;
  player->current_song = 0;
  
  // Collect songs from the music directory
  collect_songs_recursive(player, music_dir);
  
  return player;
}

// Free resources associated with the Player
void destroy_player(Player *player) {
  if (player) {
    free(player);
  }
}

void play_music(Player *player) {
  if (player->song_count == 0) {
    exit(1);
  }

  srand(time(NULL));
  shuffle_songs(player);

  while (keep_running) {
    // Reshuffle if we've played all songs
    if (player->current_song >= player->song_count) {
      shuffle_songs(player);
      player->current_song = 0;
    }

    while (player->current_song < player->song_count && keep_running) {
      play_next = 0;
      update_status(player->songs[player->current_song].path);

      ffplay_pid = fork();
      if (ffplay_pid == 0) {
        execlp("ffplay", "ffplay", "-nodisp", "-autoexit",
               player->songs[player->current_song].path, NULL);
        perror("Failed to execute ffplay");
        exit(1);
      } else if (ffplay_pid > 0) {
        int status;
        waitpid(ffplay_pid, &status, 0);
        ffplay_pid = 0;

        player->current_song++;
      }
    }
  }
  remove(STATUS_FILE);
}

void collect_songs_recursive(Player *player, const char *path) {
  DIR *dir = opendir(path);
  if (!dir)
    return;

  struct dirent *entry;
  char full_path[MAX_PATH];

  while ((entry = readdir(dir)) != NULL && player->song_count < MAX_SONGS) {
    if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0) {
      continue;
    }

    snprintf(full_path, MAX_PATH, "%s/%s", path, entry->d_name);

    struct stat st;
    if (stat(full_path, &st) == -1)
      continue;

    if (S_ISDIR(st.st_mode)) {
      collect_songs_recursive(player, full_path);
    } else if (is_audio_file(entry->d_name)) {
      strncpy(player->songs[player->song_count].path, full_path, MAX_PATH);
      player->songs[player->song_count].filename = 
          strrchr(player->songs[player->song_count].path, '/') + 1;
      player->song_count++;
    }
  }
  closedir(dir);
}

int is_audio_file(const char *filename) {
  const char *ext = strrchr(filename, '.');
  if (!ext)
    return 0;

  for (int i = 0; audio_extensions[i] != NULL; i++) {
    if (strcasecmp(ext, audio_extensions[i]) == 0) {
      return 1;
    }
  }
  return 0;
}

void shuffle_songs(Player *player) {
  for (int i = player->song_count - 1; i > 0; i--) {
    int j = rand() % (i + 1);
    Song temp = player->songs[i];
    player->songs[i] = player->songs[j];
    player->songs[j] = temp;
  }
}
