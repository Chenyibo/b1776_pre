#include "radio.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <curl/curl.h>
#include <ncurses.h>
#include "cJSON.h"

struct MemoryStruct {
  char *memory;
  size_t size;
};

static size_t
WriteMemoryCallback(void *contents, size_t size, size_t nmemb, void *userp)
{
  size_t realsize = size * nmemb;
  struct MemoryStruct *mem = (struct MemoryStruct *)userp;

  char *ptr = realloc(mem->memory, mem->size + realsize + 1);
  if(ptr == NULL) {
    /* out of memory! */
    printf("not enough memory (realloc returned NULL)\n");
    return 0;
  }

  mem->memory = ptr;
  memcpy(&(mem->memory[mem->size]), contents, realsize);
  mem->size += realsize;
  mem->memory[mem->size] = 0;

  return realsize;
}

int get_stations(Station stations[], int max_stations, const char *search_term) {
    CURL *curl;
    CURLcode res;
    struct MemoryStruct chunk;

    chunk.memory = malloc(1);
    chunk.size = 0;

    curl_global_init(CURL_GLOBAL_ALL);
    curl = curl_easy_init();
    if(curl) {
        char url[512];
        snprintf(url, sizeof(url), "https://de1.api.radio-browser.info/json/stations/byname/%s", search_term);
        curl_easy_setopt(curl, CURLOPT_URL, url);
        curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, WriteMemoryCallback);
        curl_easy_setopt(curl, CURLOPT_WRITEDATA, (void *)&chunk);
        res = curl_easy_perform(curl);

        if(res != CURLE_OK) {
            fprintf(stderr, "curl_easy_perform() failed: %s\n", curl_easy_strerror(res));
        } else {
            cJSON *json = cJSON_Parse(chunk.memory);
            if (json == NULL) {
                const char *error_ptr = cJSON_GetErrorPtr();
                if (error_ptr != NULL) {
                    fprintf(stderr, "Error before: %s\n", error_ptr);
                }
            } else {
                int count = 0;
                cJSON *station_json;
                cJSON_ArrayForEach(station_json, json) {
                    if (count >= max_stations) break;
                    cJSON *name = cJSON_GetObjectItemCaseSensitive(station_json, "name");
                    cJSON *url_resolved = cJSON_GetObjectItemCaseSensitive(station_json, "url_resolved");
                    if (cJSON_IsString(name) && (name->valuestring != NULL) &&
                        cJSON_IsString(url_resolved) && (url_resolved->valuestring != NULL)) {
                        strncpy(stations[count].name, name->valuestring, MAX_NAME_LENGTH - 1);
                        stations[count].name[MAX_NAME_LENGTH - 1] = '\0';
                        strncpy(stations[count].url, url_resolved->valuestring, MAX_URL_LENGTH - 1);
                        stations[count].url[MAX_URL_LENGTH - 1] = '\0';
                        count++;
                    }
                }
                cJSON_Delete(json);
                curl_easy_cleanup(curl);
                free(chunk.memory);
                curl_global_cleanup();
                return count;
            }
        }
        curl_easy_cleanup(curl);
    }
    free(chunk.memory);
    curl_global_cleanup();
    return 0;
}

int select_station(Station stations[], int count) {
    initscr();
    cbreak();
    noecho();
    keypad(stdscr, TRUE);

    int highlight = 0;
    int choice = -1;

    while(1) {
        clear();
        mvprintw(0, 0, "Select a station:");
        for(int i = 0; i < count; i++) {
            if(i == highlight) {
                attron(A_REVERSE);
            }
            mvprintw(i + 2, 2, "%s", stations[i].name);
            if(i == highlight) {
                attroff(A_REVERSE);
            }
        }
        refresh();

        int c = getch();
        switch(c) {
            case KEY_UP:
                highlight = (highlight == 0) ? count - 1 : highlight - 1;
                break;
            case KEY_DOWN:
                highlight = (highlight == count - 1) ? 0 : highlight + 1;
                break;
            case 10: // Enter
                choice = highlight;
                break;
            default:
                break;
        }
        if(choice != -1) {
            break;
        }
    }

    endwin();
    return choice;
}
