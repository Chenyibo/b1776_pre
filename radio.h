#ifndef RADIO_H
#define RADIO_H

#define MAX_STATIONS 100
#define MAX_URL_LENGTH 256
#define MAX_NAME_LENGTH 128

typedef struct {
    char name[MAX_NAME_LENGTH];
    char url[MAX_URL_LENGTH];
} Station;

int get_stations(Station stations[], int max_stations, const char *search_term);
int select_station(Station stations[], int count);

#endif // RADIO_H
