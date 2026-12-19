#define _CRT_SECURE_NO_WARNINGS

#include "event.h"

#include <string.h>

int read_line(FILE *pfile, char *pline) {
    int ch, len = 0, invalid = 0;
    while ((ch = fgetc(pfile)) != EOF && ch != '\n') {
        if (len >= LINE_SIZE - 1 || ch == 0) {
            invalid = 1;
        } else {
            pline[len++] = (char)ch;
        }
    }
    pline[len] = '\0';
    if (ferror(pfile)) {
        return -1;
    }
    if (invalid) {
        return -2;
    }
    return ch != EOF || len > 0;
}

int parse_event(const char *pline, Event *pevent) {
    int fields;
    char extra[2];

    if (strspn(pline, "0123456789: \t\r") != strlen(pline)) {
        return 0;
    }
    fields = sscanf(pline, " %2d:%2d%*[ \t]%2d%*[ \t]%6d%*[ \t]%6d %1s",
                    &(*pevent).hour, &(*pevent).minute, &(*pevent).node,
                    &(*pevent).messages, &(*pevent).failures, extra);
    if (fields != 5) {
        return 0;
    }
    if ((*pevent).hour < 0 || (*pevent).hour > MAX_HOUR) {
        return 0;
    }
    if ((*pevent).minute < 0 || (*pevent).minute > MAX_MINUTE) {
        return 0;
    }
    if ((*pevent).node < MIN_NODE || (*pevent).node > MAX_NODE) {
        return 0;
    }
    if ((*pevent).messages < 0 || (*pevent).messages > MAX_MESSAGES) {
        return 0;
    }
    if ((*pevent).failures < 0 || (*pevent).failures > (*pevent).messages) {
        return 0;
    }
    return 1;
}

int is_duplicate(const Event *pfirst, const Event *psecond) {
    return (*pfirst).node == (*psecond).node &&
           (*pfirst).messages == (*psecond).messages &&
           (*pfirst).failures == (*psecond).failures;
}

int print_row(Event event) {
    return printf("| %02d:%02d | %4d | %11d | %5d |\n",
        event.hour, event.minute, event.node, event.messages, event.failures);
}

int print_events(const Event* events, int count, const char* title) {
    printf("\n%s\n", title);
    if (count == 0) {
        printf("Буфер пуст. Загрузите файл или введите событие.\n");
    }
    else {
        printf("| Время | Узел | Уведомления |  Сбои |\n");
        printf("|-------|------|-------------|-------|\n");
        for (int i = 0; i < count; i++) {
            print_row(events[i]);
        }
    }
    return count;
}
