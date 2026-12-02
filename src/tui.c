#include "tui.h"

#include <stdio.h>
#include <string.h>
#include <stdarg.h>
#include <time.h>

#ifdef _WIN32
#include <direct.h>
#include <windows.h>
#else
#include <sys/stat.h>
#endif

#ifdef _WIN32
#include <windows.h>
#endif

#define EVENT_HISTORY_SIZE 5
#define EVENT_TEXT_SIZE 160

/* Purple Nebula palette */
#define C_RESET "\033[0m"
#define C_BOLD "\033[1m"
#define C_PURPLE "\033[38;2;177;140;255m"
#define C_LAVENDER "\033[38;2;208;184;255m"
#define C_GREEN "\033[38;2;114;241;184m"
#define C_RED "\033[38;2;255;130;155m"
#define C_YELLOW "\033[38;2;255;208;128m"
#define C_CYAN "\033[38;2;117;215;240m"
#define C_GRAY "\033[38;2;130;145;168m"

typedef struct
{
    char message[EVENT_TEXT_SIZE];
    const char *color;
} TelemetryEvent;

static TelemetryEvent events[EVENT_HISTORY_SIZE];
static size_t event_count = 0;

static FILE *log_file = NULL;

static char current_scenario[64] = "UNKNOWN";
static int mission_finished = 0;

/* Enable ANSI escape sequence support on Windows */
static void enable_terminal_colors(void)
{
#ifdef _WIN32
    HANDLE console = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD mode;

    if (console != INVALID_HANDLE_VALUE &&
        GetConsoleMode(console, &mode))
    {
        SetConsoleMode(
            console,
            mode | ENABLE_VIRTUAL_TERMINAL_PROCESSING);
    }
#endif
}

/* Generate a timestamp for persistent logs */
static void get_timestamp(char *buffer, size_t size)
{
    time_t now = time(NULL);
    struct tm *time_info = localtime(&now);

    if (time_info == NULL ||
        strftime(buffer, size, "%Y-%m-%d %H:%M:%S", time_info) == 0)
    {
        snprintf(buffer, size, "UNKNOWN-TIME");
    }
}

/* Append an event to the persistent log */
static void write_log(const char *message)
{
    if (log_file == NULL)
        return;

    char timestamp[32];
    get_timestamp(timestamp, sizeof(timestamp));

    fprintf(log_file, "[%s] %s\n", timestamp, message);
    fflush(log_file);
}

/* Store a recent event and persist it */
static void add_event(const char *color, const char *format, ...)
{
    if (event_count == EVENT_HISTORY_SIZE)
    {
        memmove(
            &events[0],
            &events[1],
            sizeof(events[0]) * (EVENT_HISTORY_SIZE - 1));

        event_count--;
    }

    TelemetryEvent *event = &events[event_count];

    event->color = color;

    va_list args;
    va_start(args, format);

    vsnprintf(
        event->message,
        sizeof(event->message),
        format,
        args);

    va_end(args);

    event_count++;

    write_log(event->message);
}

/* Create the log directory if it does not exist */
static void create_log_directory(void)
{
#ifdef _WIN32
    _mkdir("logs");
#else
    mkdir("logs", 0755);
#endif
}

/* Initialize the mission console */
void tui_init(const char *scenario_name)
{
    enable_terminal_colors();

    if (scenario_name != NULL)
    {
        snprintf(
            current_scenario,
            sizeof(current_scenario),
            "%s",
            scenario_name);
    }

    create_log_directory();

    log_file = fopen("logs/mission-log.txt", "a");

    if (log_file == NULL)
    {
        fprintf(stderr, "WARNING: Could not open logs/mission-log.txt\n");
    }
    else
    {
        write_log("========== NEW MISSION SESSION ==========");
    }

    /* Clear the terminal only once */
    printf("\033[2J\033[H");
    printf("\033[?25l");

    tui_update(0, 0, 0, 0, 0);
}

/* Render the dashboard in fixed terminal positions */
void tui_update(
    uint32_t received,
    uint32_t processed,
    uint32_t corrupted,
    uint32_t timeouts,
    uint32_t duplicates)
{
    printf("\033[H");

    printf("\033[2K" C_PURPLE C_BOLD
           "MISSION CONTROL / DEEP SPACE NETWORK" C_RESET "\n");

    printf("\033[2K" C_GRAY
           "TELEMETRY ENGINE | SCENARIO: " C_LAVENDER "%s" C_RESET "\n",
           current_scenario);

    printf("\033[2K" C_PURPLE
           "-----------------------------------------------" C_RESET "\n");

    printf("\033[2K" C_LAVENDER C_BOLD
           "MISSION STATUS" C_RESET "\n");

    printf("\033[2K"
           "RECEIVED    : %06u\n",
           received);

    printf("\033[2K" C_GREEN
           "PROCESSED   : %06u" C_RESET "\n",
           processed);

    printf("\033[2K" C_RED
           "CORRUPTED   : %06u" C_RESET "\n",
           corrupted);

    printf("\033[2K" C_YELLOW
           "TIMEOUTS    : %06u" C_RESET "\n",
           timeouts);

    printf("\033[2K" C_CYAN
           "DUPLICATES  : %06u" C_RESET "\n",
           duplicates);

    printf("\033[2K" C_PURPLE
           "-----------------------------------------------" C_RESET "\n");

    printf("\033[2K" C_LAVENDER C_BOLD
           "RECENT TELEMETRY (LAST 5 EVENTS)" C_RESET "\n");

    for (size_t i = 0; i < EVENT_HISTORY_SIZE; i++)
    {
        if (i < event_count)
        {
            printf("\033[2K%s%s" C_RESET "\n",
                   events[i].color,
                   events[i].message);
        }
        else
        {
            printf("\033[2K" C_GRAY "--" C_RESET "\n");
        }
    }

    printf("\033[2K" C_PURPLE
           "-----------------------------------------------" C_RESET "\n");

    if (mission_finished)
    {
        printf("\033[2K" C_GREEN C_BOLD
               "MISSION COMPLETE" C_RESET "\n");
    }
    else
    {
        printf("\033[2K" C_CYAN C_BOLD
               "SYSTEM STATUS: LIVE" C_RESET "\n");
    }

    fflush(stdout);
}

/* Successful packet */
void tui_log_ok(uint32_t seq_id)
{
    add_event(
        C_GREEN,
        "[OK] Packet %u processed successfully",
        seq_id);
}

/* Packet isolated in the Dead-Letter Queue */
void tui_log_dlq(uint32_t seq_id, const char *reason)
{
    add_event(
        C_RED,
        "[DLQ] Packet %u isolated: %s",
        seq_id,
        reason != NULL ? reason : "UNKNOWN");
}

/* Duplicate packet */
void tui_log_dup(uint32_t seq_id)
{
    add_event(
        C_CYAN,
        "[DUP] Packet %u discarded",
        seq_id);
}

/* Finish the mission and close the persistent log */
void tui_shutdown(
    uint32_t received,
    uint32_t processed,
    uint32_t corrupted,
    uint32_t timeouts,
    uint32_t duplicates)
{
    mission_finished = 1;

    if (log_file != NULL)
    {
        write_log("========== MISSION SUMMARY ==========");

        char summary[256];

        snprintf(
            summary,
            sizeof(summary),
            "Received: %u | Processed: %u | Corrupted: %u | Timeouts: %u | Duplicates: %u",
            received,
            processed,
            corrupted,
            timeouts,
            duplicates);

        write_log(summary);
        write_log("========== MISSION COMPLETE ==========");

        fclose(log_file);
        log_file = NULL;
    }

    tui_update(
        received,
        processed,
        corrupted,
        timeouts,
        duplicates);

    /* Restore terminal cursor visibility */
    printf("\033[?25h");
    fflush(stdout);
}
