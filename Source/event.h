#pragma once
#include <stdio.h>
int read_line(FILE *pfile, char *pline);

#define MAX_EVENTS 100
#define ARCHIVE_MINUTES 60
#define ARCHIVE_RECORDS 100
#define FILL_PERCENT 90
#define MIN_RULE_HITS 2
#define MINUTES_PER_HOUR 60
#define MINUTES_PER_DAY 1440
#define MAX_HOUR 23
#define MAX_MINUTE 59
#define MIN_NODE 1
#define MAX_NODE 99
#define MAX_MESSAGES 100000
#define LINE_SIZE 128
#define INPUT_FILE "input.txt"
#define ARCHIVE_FILE "archive.txt"

#define EVENT_MINUTES(e) ((e).hour * MINUTES_PER_HOUR + (e).minute)

#define MINUTES_BETWEEN(start, current) \
    (((current) - (start) + MINUTES_PER_DAY) % MINUTES_PER_DAY)

typedef struct event {
    int hour;
    int minute;
    int node;
    int messages;
    int failures;
} Event;

typedef struct stats {
    int received;
    int invalid;
    int duplicates;
    int archived;
    int periods;
    Event minimum;
} Stats;

int parse_event(const char *pline, Event *pevent);

int is_duplicate(const Event *pfirst, const Event *psecond);

int print_events(const Event* events, int count, const char* title);
int print_row(Event event);

enum { READ_ERROR = -1, INVALID_LINE = -2 };
