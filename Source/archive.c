#define _CRT_SECURE_NO_WARNINGS

#include "archive.h"

#include <stdio.h>
#include <stdlib.h>

static int compare_messages_desc(const void *pfirst, const void *psecond);

int load_events_file(const char *pfilename, Event *pbuffer, int *pcount,
                     Stats *pstats) {
    FILE *pfile;
    char line[LINE_SIZE];
    int lines_read;
    int status;

    pfile = fopen(pfilename, "r");
    if (pfile == NULL) {
        return -1;
    }
    lines_read = 0;
    while ((status = read_line(pfile, line)) != 0) {
        if (status == -1) {
            fclose(pfile);
            return -1;
        }
        if (status == -2) {
            lines_read++;
            (*pstats).invalid++;
            continue;
        }
        if (line[0] == '\n' || line[0] == '\r' || line[0] == '\0') {
            continue;
        }
        lines_read++;
        status = ingest_line(line, pbuffer, pcount, pstats);
        if (status == ingest_archive_error || status == ingest_overflow) {
            fclose(pfile);
            return -2;
        }
    }
    fclose(pfile);
    return lines_read;
}

int ingest_line(const char *pline, Event *pbuffer, int *pcount, Stats *pstats) {
    Event event;
    int start_minutes;
    int last_minutes;

    if (parse_event(pline, &event) == 0) {
        (*pstats).invalid++;
        return ingest_invalid;
    }
    if (*pcount >= MAX_EVENTS) {
        return ingest_overflow;
    }
    pbuffer[*pcount] = event;
    (*pcount)++;
    (*pstats).received++;
    start_minutes = EVENT_MINUTES(pbuffer[0]);
    last_minutes = EVENT_MINUTES(pbuffer[*pcount - 1]);
    if (should_archive(*pcount, MAX_EVENTS, start_minutes, last_minutes)) {
        if (process_buffer(pbuffer, pcount, pstats) < 0) {
            return ingest_archive_error;
        }
        return ingest_archived;
    }
    return ingest_added;
}

int should_archive(int count, int capacity, int start_minutes,
                   int last_minutes) {
    int hits;
    int elapsed;

    if (count <= 0) {
        return 0;
    }
    elapsed = MINUTES_BETWEEN(start_minutes, last_minutes);
    hits = 0;
    if (elapsed >= ARCHIVE_MINUTES) {
        hits++;
    }
    if (count >= ARCHIVE_RECORDS) {
        hits++;
    }

    if (count * 100 >= capacity * FILL_PERCENT) {
        hits++;
    }
    return hits >= MIN_RULE_HITS;
}

int process_buffer(Event *pbuffer, int *pcount, Stats *pstats) {
    Event archive_buffer[MAX_EVENTS];
    int archive_count;
    int written;

    if (*pcount <= 0) {
        return 0;
    }
    archive_count = filter_duplicates(pbuffer, *pcount, archive_buffer);

    Event minimum = archive_buffer[find_min_messages(archive_buffer, archive_count)];
    qsort(archive_buffer, archive_count, sizeof(Event), compare_messages_desc);
    written = write_archive(ARCHIVE_FILE, archive_buffer, archive_count);
    if (written < 0) {
        return -1;
    }
    (*pstats).minimum = minimum;
    (*pstats).periods++;
    (*pstats).duplicates += *pcount - archive_count;
    (*pstats).archived += written;
    *pcount = 0;
    return written;
}

int filter_duplicates(const Event *pbuffer, int count, Event *parchive) {
    int archive_count;
    int duplicate;
    int i, j;

    archive_count = 0;
    for (i = 0; i < count; i++) {
        duplicate = 0;
        for (j = 0; j < archive_count; j++) {
            if (is_duplicate(&parchive[j], &pbuffer[i])) {
                duplicate = 1;
                break;
            }
        }
        if (duplicate == 0) {
            parchive[archive_count] = pbuffer[i];
            archive_count++;
        }
    }
    return archive_count;
}

static int compare_messages_desc(const void *pfirst, const void *psecond) {
    const Event *pleft;
    const Event *pright;

    pleft = (const Event *)pfirst;
    pright = (const Event *)psecond;
    if ((*pleft).messages > (*pright).messages) {
        return -1;
    }
    if ((*pleft).messages < (*pright).messages) {
        return 1;
    }
    if (EVENT_MINUTES(*pleft) < EVENT_MINUTES(*pright)) {
        return -1;
    }
    if (EVENT_MINUTES(*pleft) > EVENT_MINUTES(*pright)) {
        return 1;
    }
    return 0;
}

int write_archive(const char *pfilename, const Event *pevents, int count) {
    FILE *pfile;
    int written;
    int i;

    pfile = fopen(pfilename, "a");
    if (pfile == NULL) {
        return -1;
    }
    written = 0;
    for (i = 0; i < count; i++) {
        if (fprintf(pfile, "%02d:%02d %d %d %d\n",
                    pevents[i].hour, pevents[i].minute, pevents[i].node,
                    pevents[i].messages, pevents[i].failures) < 0) {
            fclose(pfile);
            return -1;
        }
        written++;
    }
    return fclose(pfile) == 0 ? written : -1;
}

int find_min_messages(const Event *pevents, int count) {
    int min_index;
    int i;

    if (count <= 0) {
        return -1;
    }
    min_index = 0;
    for (i = 1; i < count; i++) {
        if (pevents[i].messages < pevents[min_index].messages) {
            min_index = i;
        }
    }
    return min_index;
}

int print_archive_file(const char* filename) {
    FILE* file = fopen(filename, "r");
    if (!file) return READ_ERROR;

    char line[LINE_SIZE];
    int count = 0;
    int skipped = 0;
    int status;
    Event event;

    while ((status = read_line(file, line)) != 0 && status != READ_ERROR) {
        if (status == INVALID_LINE || !parse_event(line, &event)) {
            skipped++;
            continue;
        }
        if (count == 0) {
            print_events(&event, 1, "Архив. Узел - номер источника, сбои входят в число уведомлений.");
        }
        else {
            print_row(event);
        }
        count++;
    }
    fclose(file);
    if (skipped > 0) {
        printf("Пропущено строк с ошибками в archive.txt: %d.\n", skipped);
    }
    return status == READ_ERROR ? READ_ERROR : count;
}
