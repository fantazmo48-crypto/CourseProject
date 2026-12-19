#define _CRT_SECURE_NO_WARNINGS

#include <windows.h>
#include <stdlib.h>
#include "archive.h"

int main(void) {
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);

    Event buffer[MAX_EVENTS];
    Stats stats = {0};
    int count = 0;
    char line[LINE_SIZE];

    printf("Архив событий сервиса уведомлений. Вариант 31\n\n");
    printf("Программа собирает отчёты об отправке уведомлений и сбоях доставки.\n");
    printf("Принятые записи хранятся в памяти (буфере). Перед сохранением\n");
    printf("программа исключает повторы и сортирует записи по числу уведомлений.\n");
    printf("Для первого запуска выберите 1, чтобы загрузить пример из input.txt.\n");

    const char separator[] = "--------------------------------------------------------------------";
    while (1) {
        printf("\n%s\n", separator);
        printf("\nВ буфере %d из %d записей\n\n", count, MAX_EVENTS);
        printf("1 - Загрузить события из input.txt\n");
        printf("2 - Ввести событие вручную\n\n");
        printf("3 - Показать записи в буфере\n");
        printf("4 - Найти запись с наименьшим числом уведомлений\n");
        printf("5 - Сохранить записи из буфера в archive.txt\n");
        printf("6 - Показать сохранённые записи из archive.txt\n");
        printf("7 - Показать статистику текущего запуска\n\n");
        printf("8 - Справка\n");
        printf("0 - Выход с сохранением\n\n");
        printf("Выберите пункт (1–8) или 0 для выхода: ");
        fflush(stdout);

        char command, extra;
        int status = read_line(stdin, line);
        printf("\n%s\n\n", separator);
        if (status == READ_ERROR) {
            printf("Ошибка чтения команды. В буфере осталось записей: %d.\n", count);
            return EXIT_FAILURE;
        }
        if (status == 0) {
            command = '0';
        }
        else if (status != 1 || sscanf(line, " %c %c", &command, &extra) != 1) {
            printf("Введите одну цифру от 1 до 8 или 0.\n");
            continue;
        }

        int before = stats.periods;
        switch (command) {
        case '1': {
            int invalidBefore = stats.invalid;
            int receivedBefore = stats.received;
            status = load_events_file(INPUT_FILE, buffer, &count, &stats);
            if (status == READ_ERROR) {
                printf("Не удалось прочитать input.txt. Проверьте файл в папке запуска.\n");
            }
            else if (status == LOAD_STOPPED) {
                printf("Загрузка прервана. Проверьте доступ к archive.txt и сохраните буфер командой 5.\n");
            }
            else {
                printf("Непустых строк: %d. Принято: %d. Ошибок: %d.\n",
                    status, stats.received - receivedBefore, stats.invalid - invalidBefore);
                if (stats.invalid > invalidBefore) {
                    printf("Строки с ошибками пропущены. Формат и допустимые значения указаны в пункте 8.\n");
                }
            }
            break;
        }
        case '2':
            printf("Введите время, номер узла, число уведомлений и число сбоев.\n\n");
            printf("Пример: 09:15 5 200 4\n\nВаша запись: ");
            fflush(stdout);
            status = read_line(stdin, line);
            if (status == READ_ERROR || status == 0) {
                printf("Запись не получена.\n");
                break;
            }
            if (status == INVALID_LINE) {
                line[0] = '\0';
            }
            status = ingest_line(line, buffer, &count, &stats);
            if (status == ingest_invalid) {
                printf("Запись отклонена. Проверьте формат по пункту 8. Сбоев не может быть больше, чем уведомлений.\n");
            }
            else if (status == ingest_added) {
                printf("Запись добавлена в буфер.\n");
            }
            else if (status == ingest_overflow) {
                printf("Буфер заполнен. Сохраните его командой 5 и повторите ввод.\n");
            }
            else if (status == ingest_archive_error) {
                printf("Запись осталась в буфере. Не удалось сохранить архив.\n");
            }
            break;
        case '3':
            print_events(buffer, count, "Записи в памяти до исключения повторов");
            break;
        case '4': {
            int pos = find_min_messages(buffer, count);
            if (pos == NOT_FOUND) {
                printf("Буфер пуст. Загрузите файл или введите событие.\n");
            }
            else {
                print_events(&buffer[pos], 1, "Минимальное число уведомлений в буфере");
            }
            break;
        }
        case '0':
        case '5':
            status = process_buffer(buffer, &count, &stats);
            if (status == WRITE_ERROR) {
                printf("Ошибка записи в archive.txt. Проверьте конец файла перед повторным сохранением.\n");
                if (feof(stdin)) return EXIT_FAILURE;
                printf("Записи остались в буфере. Для повторной попытки выберите 5.\n");
            }
            else {
                if (status > 0) printf("Записано: %d. Файл архива: archive.txt.\n", status);
                else printf("Записано: 0. В буфере нет новых записей.\n");
                if (command == '0') return EXIT_SUCCESS;
            }
            break;
        case '6':
            status = print_archive_file(ARCHIVE_FILE);
            if (status == READ_ERROR) {
                printf("Не удалось прочитать archive.txt. Сначала сохраните записи командой 5.\n");
            }
            else if (status == 0) {
                printf("В архиве пока нет записей.\n");
            }
            break;
        case '7':
            printf("Статистика текущего запуска\n");
            printf("Принято: %d, ошибок: %d, дублей: %d, записано: %d\n",
                stats.received, stats.invalid, stats.duplicates, stats.archived);
            printf("Периодов: %d. Один период соответствует одному сохранению непустого буфера.\n", stats.periods);
            if (stats.periods > 0) {
                print_events(&stats.minimum, 1, "Минимальное число уведомлений за последний сохранённый период");
            }
            break;
        case '8':
            printf("Справка. Как читать запись\n\n");
            printf("Пример: 09:15 5 200 4\n");
            printf("09:15 - время события в формате ЧЧ:ММ (от 00:00 до 23:59).\n");
            printf("5 - номер узла, то есть источника сообщения (от 1 до 99).\n");
            printf("200 - всего уведомлений (от 0 до 100000).\n");
            printf("4 - число сбоев доставки. Оно не может превышать число уведомлений.\n");
            printf("\n%s\n\nКогда и как сохраняются записи\n\n", separator);
            printf("Для автоматического сохранения нужны хотя бы два условия из трёх:\n");
            printf("- между первой и последней записью прошло не менее 60 минут;\n");
            printf("- принято не менее 100 записей в текущем периоде;\n");
            printf("- буфер заполнен не менее чем на 90 %%.\n");
            printf("Если узел, число уведомлений и сбоев совпадают, сохраняется первая запись периода.\n");
            printf("Записи добавляются в archive.txt по убыванию числа уведомлений.\n");
            printf("Команды 5 и 0 сохраняют буфер досрочно.\n");
            break;
        default:
            printf("Неизвестная команда. Введите цифру от 1 до 8 или 0.\n");
        }
        if (stats.periods > before) {
            printf("Сохранено периодов в archive.txt: %d.\n", stats.periods - before);
        }
    }
}
