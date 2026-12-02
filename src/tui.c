/**
 * @file tui.c
 * @brief Real-time ANSI TrueColor Terminal User Interface and forensic logger.
 *
 * Maintains a fixed-size circular history of the five most recent events in
 * static memory (zero malloc) and writes an immutable, line-buffered audit log
 * under logs/mission-<PID>-<TIMESTAMP>.log for post-mission forensic review.
 */

#include "tui.h"

#include <stdio.h>
#include <string.h>
#include <stdarg.h>
#include <time.h>

#ifdef _WIN32
#include <direct.h>
#include <process.h>
#include <windows.h>

#define GET_PROCESS_ID _getpid
#define CREATE_DIR(path) _mkdir(path)

#else
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

#define GET_PROCESS_ID getpid
#define CREATE_DIR(path) mkdir(path, 0755)

#endif

/*Config */

#define EVENT_HISTORY_SIZE 5
#define EVENT_TEXT_SIZE 160

/* Purple Nebula color palette */

#define C_RESET "\033[0m"
#define C_BOLD "\033[1m"
#define C_PURPLE "\033[38;2;177;140;255m"
#define C_LAVENDER "\033[38;2;208;184;255m"
#define C_GREEN "\033[38;2;114;241;184m"
#define C_RED "\033[38;2;255;130;155m"
#define C_YELLOW "\033[38;2;255;208;128m"
#define C_CYAN "\033[38;2;117;215;240m"
#define C_GRAY "\033[38;2;130;145;168m"

/* Data Structures */

typedef struct
{
    char message[EVENT_TEXT_SIZE];
    const char *color;

} TelemetryEvent;

/* Global State */

static TelemetryEvent events[EVENT_HISTORY_SIZE];

static size_t event_count = 0;

static FILE *log_file = NULL;

static char current_scenario[64] = "UNKNOWN";

static char log_filename[256];

static unsigned long process_id = 0;

static time_t mission_start = 0;

static int mission_finished = 0;

/* terminal config
Enable ANSI escape sequence support on Windows */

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

/* Timestamp Management
Generate a human-readable timestamp */

static void get_timestamp(char *buffer, size_t size)
{
    time_t now = time(NULL);

    struct tm *time_info = localtime(&now);

    if (time_info == NULL ||
        strftime(
            buffer,
            size,
            "%Y-%m-%d %H:%M:%S",
            time_info) == 0)
    {
        snprintf(buffer, size, "UNKNOWN-TIME");
    }
}

/* Persistent Logging
Append a timestamped entry to the mission log */

static void write_log(const char *message)
{
    if (log_file == NULL)
        return;

    char timestamp[32];

    get_timestamp(timestamp, sizeof(timestamp));

    fprintf(
        log_file,
        "[%s] %s\n",
        timestamp,
        message);

    fflush(log_file);
}

/* Create the logs directory if it does not exist */

static void create_log_directory(void)
{
    if (CREATE_DIR("logs") != 0)
    {
        /*
         * The directory may already exist.
         * File creation below will verify whether it is usable.
         */
    }
}

/* Create a unique log file for the current execution */

static void create_mission_log(const char *scenario_name)
{
    create_log_directory();

    process_id = (unsigned long)GET_PROCESS_ID();

    mission_start = time(NULL);

    struct tm *time_info = localtime(&mission_start);

    char timestamp[32];

    if (time_info == NULL ||
        strftime(
            timestamp,
            sizeof(timestamp),
            "%Y%m%d-%H%M%S",
            time_info) == 0)
    {
        snprintf(
            timestamp,
            sizeof(timestamp),
            "unknown-time");
    }

    /*
     * Filename format:
     * mission-PID-YYYYMMDD-HHMMSS.log
     */

    snprintf(
        log_filename,
        sizeof(log_filename),
        "logs/mission-%05lu-%s.log",
        process_id,
        timestamp);

    /* Open a new file instead of appending to an old session */

    log_file = fopen(log_filename, "w");

    if (log_file == NULL)
    {
        fprintf(
            stderr,
            "WARNING: Could not create mission log: %s\n",
            log_filename);

        return;
    }

    /* Write mission identification header */

    write_log("============================================================");
    write_log("          MISSION CONTROL // OPERATIONS LOG");
    write_log("============================================================");

    char header[256];

    snprintf(
        header,
        sizeof(header),
        "MISSION ID: MCE-%05lu",
        process_id);

    write_log(header);

    snprintf(
        header,
        sizeof(header),
        "PROCESS ID: %lu",
        process_id);

    write_log(header);

    snprintf(
        header,
        sizeof(header),
        "EXECUTION MODE: %s",
        scenario_name != NULL ? scenario_name : "UNKNOWN");

    write_log(header);

    write_log("------------------------------------------------------------");
    write_log("MISSION SESSION INITIALIZED");
    write_log("------------------------------------------------------------");
}

/* Telemetry Event Management
Store a recent event and persist it to the mission log */

static void add_event(
    const char *color,
    const char *format,
    ...)
{
    /* Keep only the five most recent events */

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

    /* Persist the event immediately */

    write_log(event->message);
}

/* Mission Initialization
Initialize the mission console and logging system */

void tui_init(const char *scenario_name)
{
    enable_terminal_colors();

    event_count = 0;
    mission_finished = 0;

    memset(events, 0, sizeof(events));

    if (scenario_name != NULL)
    {
        snprintf(
            current_scenario,
            sizeof(current_scenario),
            "%s",
            scenario_name);
    }

    /* Create an independent log file for this execution */

    create_mission_log(scenario_name);

    /* Initialize terminal dashboard */

    printf("\033[2J\033[H");
    printf("\033[?25l");

    tui_update(0, 0, 0, 0, 0);
}

/* Dashboard Rendering
Render the real-time telemetry dashboard */

void tui_update(
    uint32_t received,
    uint32_t processed,
    uint32_t corrupted,
    uint32_t timeouts,
    uint32_t duplicates)
{
    printf("\033[H");

    printf(
        "\033[2K" C_PURPLE C_BOLD
        "MISSION CONTROL / DEEP SPACE NETWORK" C_RESET "\n");

    printf(
        "\033[2K" C_GRAY
        "TELEMETRY ENGINE | SCENARIO: " C_LAVENDER "%s" C_RESET "\n",
        current_scenario);

    printf(
        "\033[2K" C_PURPLE
        "-----------------------------------------------" C_RESET "\n");

    printf(
        "\033[2K" C_LAVENDER C_BOLD
        "MISSION STATUS" C_RESET "\n");

    printf(
        "\033[2K"
        "RECEIVED    : %06u\n",
        received);

    printf(
        "\033[2K" C_GREEN
        "PROCESSED   : %06u" C_RESET "\n",
        processed);

    printf(
        "\033[2K" C_RED
        "CORRUPTED   : %06u" C_RESET "\n",
        corrupted);

    printf(
        "\033[2K" C_YELLOW
        "TIMEOUTS    : %06u" C_RESET "\n",
        timeouts);

    printf(
        "\033[2K" C_CYAN
        "DUPLICATES  : %06u" C_RESET "\n",
        duplicates);

    printf(
        "\033[2K" C_PURPLE
        "-----------------------------------------------" C_RESET "\n");

    printf(
        "\033[2K" C_LAVENDER C_BOLD
        "RECENT TELEMETRY (LAST 5 EVENTS)" C_RESET "\n");

    /* Display the five most recent telemetry events */

    for (size_t i = 0; i < EVENT_HISTORY_SIZE; i++)
    {
        if (i < event_count)
        {
            printf(
                "\033[2K%s%s" C_RESET "\n",
                events[i].color,
                events[i].message);
        }
        else
        {
            printf(
                "\033[2K" C_GRAY "--" C_RESET "\n");
        }
    }

    printf(
        "\033[2K" C_PURPLE
        "-----------------------------------------------" C_RESET "\n");

    if (mission_finished)
    {
        printf(
            "\033[2K" C_GREEN C_BOLD
            "MISSION COMPLETE" C_RESET "\n");
    }
    else
    {
        printf(
            "\033[2K" C_CYAN C_BOLD
            "SYSTEM STATUS: LIVE" C_RESET "\n");
    }

    fflush(stdout);
}

/* Telemetry event types
Successfully processed packet */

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

/* Duplicate packet discarded by idempotency control */

void tui_log_dup(uint32_t seq_id)
{
    add_event(
        C_CYAN,
        "[DUP] Packet %u discarded",
        seq_id);
}

/* Mission Shutdown
 Generate the final execution report and close the log */

void tui_shutdown(
    uint32_t received,
    uint32_t processed,
    uint32_t corrupted,
    uint32_t timeouts,
    uint32_t duplicates)
{
    mission_finished = 1;

    /* Generate final mission report */

    write_log("============================================================");
    write_log("              MISSION EXECUTION REPORT");
    write_log("============================================================");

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

    write_log("MISSION STATUS: COMPLETED");
    write_log("END OF TRANSMISSION");
    write_log("============================================================");

    /* Render final dashboard state */

    tui_update(
        received,
        processed,
        corrupted,
        timeouts,
        duplicates);

    /* Close persistent log file */

    if (log_file != NULL)
    {
        fclose(log_file);
        log_file = NULL;
    }

    /* Restore terminal cursor visibility */

    printf("\033[?25h");
    fflush(stdout);
}