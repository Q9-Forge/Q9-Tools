//-------------------------------------------------------------------------------------------------
// File:        calendar.c
//
// Description: Reminder service (UNIX calendar): print the lines of a calendar file that begin
//              with today's or tomorrow's date (on Fridays through Monday). Dates: "Dec 8",
//              "December 8", "8 Dec", "12/8" and "* 8" (every month).
// Owner:       afoe / ada
// Version:     0.11
//
// This file is part of the Q9-Forge repository. See https://github.com/Q9-Forge.
//
// Edition History
//---------+-----+--------------------------------------------------------------------------+------
// Date    | Ver.| Description                                                              | By
//---------+-----+--------------------------------------------------------------------------+------
// 26-12-08| 0.10| Initial version                                                          | ada
// 26-12-13| 0.11| Month names as a character table (no pointers, for x86 and ESP32)       | afoe
//---------+-----+--------------------------------------------------------------------------+------

#include <ctype.h>
#include <time.h>
#include "../common/unix.h"

#define LINE_BYTES      512     // longest calendar line
#define ANY_MONTH       0       // "*" in the month position

// A table of characters, not of pointers: x86 and ESP32 modules allow no absolute addresses.
static const char month_names[12][10] = { "january", "february", "march", "april", "may",
                                          "june", "july", "august", "september", "october",
                                          "november", "december" };

//-------------------------------------------------------------------------------------------------
// Function:    usage
// Description: Print the usage text to standard output.
// Parameter:   void                                    no parameter
// Return:      void                                    no return
//-------------------------------------------------------------------------------------------------
static void usage(void)
{
    fputs("Usage:    calendar [-A num] [-B num] [-f file] [-t [[[cc]yy]mm]dd]" U_NL, stdout);
    fputs("Purpose:  print the lines of the calendar file for today and tomorrow" U_NL, stdout);
    fputs("     -A num   print lines from today and the next num days (default 1," U_NL, stdout);
    fputs("              on Friday 3)" U_NL, stdout);
    fputs("     -B num   print lines from the previous num days as well" U_NL, stdout);
    fputs("     -f file  calendar file (default: ./calendar, then $HOME/calendar)" U_NL, stdout);
    fputs("     -t date  act as if today were date ([[[cc]yy]mm]dd)" U_NL, stdout);
    fputs("Dates at the start of a line: Dec 8, December 8, 8 Dec, 12/8, * 8" U_NL, stdout);
}

//-------------------------------------------------------------------------------------------------
// Function:    month_of
// Description: Month number of a name with at least three letters ("Dec", "december").
// Parameter:   const char *p                           start of the word
//              int *length                             receives the length of the word
// Return:      int                                     1..12, -1 if it is no month name
//-------------------------------------------------------------------------------------------------
static int month_of(const char *p, int *length)
{
    int count = 0;
    int month;
    int index;

    while (isalpha((unsigned char)p[count])) ++count;
    *length = count;
    if (count < 3) return -1;
    for (month = 0; month < 12; ++month) {
        for (index = 0; index < count; ++index)
            if (month_names[month][index] == 0 ||
                tolower((unsigned char)p[index]) != month_names[month][index])
                break;
        if (index == count || (index >= 3 && p[index] == '.')) return month + 1;
    }
    return -1;
}

//-------------------------------------------------------------------------------------------------
// Function:    line_date
// Description: Read the date at the start of a line.
// Parameter:   const char *line                        line
//              int *month                              receives the month (ANY_MONTH for *)
//              int *day                                receives the day
// Return:      int                                     1 if the line starts with a date
//-------------------------------------------------------------------------------------------------
static int line_date(const char *line, int *month, int *day)
{
    const char *p = line;
    int length;
    int number;

    while (*p == ' ' || *p == '\t') ++p;
    if (*p == '*') {
        ++p;
        while (*p == ' ' || *p == '\t') ++p;
        if (!isdigit((unsigned char)*p)) return 0;
        *month = ANY_MONTH;
        *day = atoi(p);
        return *day >= 1 && *day <= 31;
    }
    if (isalpha((unsigned char)*p)) {
        *month = month_of(p, &length);
        if (*month < 0) return 0;
        p += length;
        if (*p == '.') ++p;
        while (*p == ' ' || *p == '\t') ++p;
        if (!isdigit((unsigned char)*p)) return 0;
        *day = atoi(p);
        return *day >= 1 && *day <= 31;
    }
    if (!isdigit((unsigned char)*p)) return 0;
    number = atoi(p);
    while (isdigit((unsigned char)*p)) ++p;
    if (*p == '/') {
        *month = number;
        *day = atoi(p + 1);
        return *month >= 1 && *month <= 12 && *day >= 1 && *day <= 31;
    }
    while (*p == ' ' || *p == '\t') ++p;
    *month = month_of(p, &length);
    *day = number;
    return *month > 0 && *day >= 1 && *day <= 31;
}

//-------------------------------------------------------------------------------------------------
// Function:    parse_today
// Description: Apply a -t date [[[cc]yy]mm]dd to year, month and day.
// Parameter:   const char *text                        date text
//              int *year                               year, changed
//              int *month                              month, changed
//              int *mday                               day, changed
// Return:      int                                     1 on success, 0 if invalid
//-------------------------------------------------------------------------------------------------
static int parse_today(const char *text, int *year, int *month, int *mday)
{
    int length = (int)strlen(text);
    int value = atoi(text);
    int index;

    for (index = 0; index < length; ++index)
        if (!isdigit((unsigned char)text[index])) return 0;
    if (length == 2) {
        *mday = value;
    } else if (length == 4) {
        *month = value / 100;
        *mday = value % 100;
    } else if (length == 6) {
        *year = 2000 + value / 10000;
        *month = value / 100 % 100;
        *mday = value % 100;
    } else if (length == 8) {
        *year = value / 10000;
        *month = value / 100 % 100;
        *mday = value % 100;
    } else {
        return 0;
    }
    return *month >= 1 && *month <= 12 && *mday >= 1 && *mday <= 31;
}

//-------------------------------------------------------------------------------------------------
// Function:    main
// Description: Parse the options and print the matching lines of the calendar file.
// Parameter:   int argc                                number of command line arguments
//              char **argv                             command line arguments
// Return:      int                                     0 on success, 1 if the file is missing,
//                                                      2 on misuse
//-------------------------------------------------------------------------------------------------
int main(int argc, char **argv)
{
    char line[LINE_BYTES];
    char home_file[U_PATH_MAX];
    const char *file_name = NULL;
    const char *date_text = NULL;
    const char *home;
    const char *text;
    FILE *file;
    time_t now;
    struct tm *parts;
    int32_t today;
    int32_t day;
    int after = -1;
    int before = 0;
    int year;
    int month;
    int mday;
    int line_month;
    int line_day;
    int line_year;
    int length;
    int arg;

    for (arg = 1; arg < argc; ++arg) {
        text = argv[arg];
        if (strcmp(text, "-?") == 0) { usage(); return 0; }
        if (text[0] != '-' || text[1] == 0 || strchr("ABft", text[1]) == NULL) {
            if (text[0] == '-') return u_bad_option("calendar", text[1]);
            fprintf(stderr, "calendar: extra operand '%s'" U_NL, text);
            return 2;
        }
        if (text[2] == 0 && arg + 1 >= argc) {
            fprintf(stderr, "calendar: option -%c needs a value" U_NL, text[1]);
            return 2;
        }
        if (text[1] == 'A') after = atoi(text[2] ? text + 2 : argv[++arg]);
        else if (text[1] == 'B') before = atoi(text[2] ? text + 2 : argv[++arg]);
        else if (text[1] == 'f') file_name = text[2] ? text + 2 : argv[++arg];
        else date_text = text[2] ? text + 2 : argv[++arg];
    }
    now = time((time_t *)0);
    parts = localtime(&now);
    if (parts == NULL) {
        fputs("calendar: can't read the clock" U_NL, stderr);
        return 1;
    }
    year = parts->tm_year + 1900;
    month = parts->tm_mon + 1;
    mday = parts->tm_mday;
    if (date_text != NULL && !parse_today(date_text, &year, &month, &mday)) {
        fprintf(stderr, "calendar: invalid date '%s'" U_NL, date_text);
        return 2;
    }
    today = u_date_to_day(year, month, mday);
    if (after < 0) after = u_weekday(today) == 5 ? 3 : 1;
    if (file_name == NULL) {
        file = fopen("calendar", "r");
        file_name = "calendar";
        home = getenv("HOME");
        if (file == NULL && home != NULL && u_join(home_file, home, "calendar")) {
            file = fopen(home_file, "r");
            file_name = home_file;
        }
    } else {
        file = fopen(file_name, "r");
    }
    if (file == NULL) {
        u_fail("calendar", "cannot open", file_name, 0);
        return 1;
    }
    while (fgets(line, sizeof line, file) != NULL) {
        length = (int)strlen(line);
        while (length > 0 && (line[length - 1] == '\015' || line[length - 1] == '\012')) {
            line[length - 1] = 0;
            --length;
        }
        if (!line_date(line, &line_month, &line_day)) continue;
        for (day = today - before; day <= today + after; ++day) {
            u_day_to_date(day, &line_year, &month, &mday);
            if (mday == line_day && (line_month == ANY_MONTH || line_month == month)) {
                fputs(line, stdout);
                fputs(U_NL, stdout);
                break;
            }
        }
    }
    fclose(file);
    return 0;
}
