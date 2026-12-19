#pragma once

#include "event.h"

typedef enum {
    ingest_invalid = 0,
    ingest_added = 1,
    ingest_archived = 2,
    ingest_overflow = 3,
    ingest_archive_error = 4
} ingest_t;

int ingest_line(const char *pline, Event *pbuffer, int *pcount, Stats *pstats);

int should_archive(int count, int capacity, int start_minutes, int last_minutes);

int filter_duplicates(const Event *pbuffer, int count, Event *parchive);

int find_min_messages(const Event *pevents, int count);

int write_archive(const char *pfilename, const Event *pevents, int count);

int process_buffer(Event *pbuffer, int *pcount, Stats *pstats);

int load_events_file(const char *pfilename, Event *pbuffer, int *pcount,
                     Stats *pstats);

int print_archive_file(const char *pfilename);



enum { WRITE_ERROR = -1, LOAD_STOPPED = -2, NOT_FOUND = -1 };
