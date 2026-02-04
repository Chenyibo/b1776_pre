#define MUSIC_DIR "/home/philip/Shared/Music/ALACs/flughand"
#define MAX_PATH 1024
#define MAX_SONGS 1000

// Structure to hold song information
typedef struct {
  char path[MAX_PATH];
  char *filename;
} Song;

// Structure to hold player state
typedef struct {
  char music_dir[MAX_PATH];
  Song songs[MAX_SONGS];
  int song_count;
  int current_song;
} Player;

// Function declarations
Player* init_player(const char *music_dir);
void destroy_player(Player *player);
void play_music(Player *player);
int is_audio_file(const char *filename);
void collect_songs_recursive(Player *player, const char *path);
void shuffle_songs(Player *player);
