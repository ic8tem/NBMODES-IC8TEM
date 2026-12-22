/* NBMODES-IC8TEM, item 566: runs the real lib/termios.c, patched by hamlib-windows-serial-wait.patch, on a fake
 * serial port. No COM port is opened. build-hamlib-windows.sh builds and runs it before Hamlib itself.
 *
 * Only what must hold on a busy machine is checked: the result of each wait, waits never shorter than the timeout
 * asked for, a balanced timeBeginPeriod()/timeEndPeriod(). Times and CPU use are printed, not checked.
 *
 *   test-hamlib-serial-wait.exe [THREADS] [TIMER] [COST]
 *     THREADS  busy threads, with the process kept on two cores; negative: at a lower priority, like the decoders
 *     TIMER    1: Sleep(1) stays coarse (Windows 11, minimized window); 2: timeBeginPeriod() fails
 *     COST     microseconds taken by ClearCommError()
 * HAMLIB_SERIAL_BUSY_WAIT=1 runs the old wait. With -DSTOCK_HAMLIB it also builds an unpatched lib/termios.c. */
#include <winsock2.h>
#include <windows.h>
#include <mmsystem.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define FAKE_PORT ((HANDLE) 0x1234)

static double due_us = -1;      /* when the answer of the rig is in the queue, -1: never */
static double cost_us;
static int timer_mode, port_fails, polls, timer_begun, timer_ended, errors;

static double now_us(void)
{
    static LARGE_INTEGER f;
    LARGE_INTEGER c;

    if (!f.QuadPart) { QueryPerformanceFrequency(&f); }

    QueryPerformanceCounter(&c);
    return c.QuadPart * 1e6 / f.QuadPart;
}

static BOOL fake_CloseHandle(HANDLE h)
{
    return h == FAKE_PORT ? TRUE : CloseHandle(h);
}

static BOOL fake_ClearCommError(HANDLE h, DWORD *error, COMSTAT *stat)
{
    double start = now_us();

    (void) h;
    ++polls;

    while (now_us() - start < cost_us) {}

    if (port_fails) { SetLastError(ERROR_BAD_COMMAND); return FALSE; }

    memset(stat, 0, sizeof(*stat));
    *error = 0;

    if (due_us >= 0 && now_us() >= due_us) { stat->cbInQue = 6; }

    return TRUE;
}

static MMRESULT fake_timeBeginPeriod(UINT ms)
{
    if (timer_mode == 2) { return TIMERR_NOCANDO; }

    ++timer_begun;
    return timeBeginPeriod(ms);
}

static MMRESULT fake_timeEndPeriod(UINT ms)
{
    ++timer_ended;
    return timeEndPeriod(ms);
}

static void fake_Sleep(DWORD ms)
{
    Sleep(timer_mode == 1 ? 15 : ms);
}

#undef CreateFile
#define CreateFile(...) FAKE_PORT
#define CloseHandle fake_CloseHandle
#define ClearCommError fake_ClearCommError
#define SetupComm(...) TRUE
#define GetCommProperties(h, p) (memset((p), 0, sizeof(*(p))), TRUE)
#define GetCommState(h, d) (memset((d), 0, sizeof(*(d))), TRUE)
#define SetCommState(...) TRUE
#define GetCommTimeouts(h, d) (memset((d), 0, sizeof(*(d))), TRUE)
#define SetCommTimeouts(...) TRUE
#define SetCommMask(...) TRUE
#define timeBeginPeriod fake_timeBeginPeriod
#define timeEndPeriod fake_timeEndPeriod
#define Sleep fake_Sleep
#ifndef TERMIOS_C
#define TERMIOS_C "../lib/termios.c"
#endif
#include TERMIOS_C
#ifdef STOCK_HAMLIB
#define SLEEPS(fd) 0
#define WANTED() 0
#else
#define SLEEPS(fd) (win32_serial_find_port(fd)->sleeping_wait)
#define WANTED() win32_serial_wait_sleeps()
#endif
#undef Sleep
#undef timeBeginPeriod
#undef timeEndPeriod

#define CHECK(c) do { if (!(c)) { ++errors; printf("FAILED line %d: %s\n", __LINE__, #c); } } while (0)

static double cpu_us(void)
{
    FILETIME created, ended, kernel, user;
    ULARGE_INTEGER k, u;

    GetThreadTimes(GetCurrentThread(), &created, &ended, &kernel, &user);
    k.LowPart = kernel.dwLowDateTime; k.HighPart = kernel.dwHighDateTime;
    u.LowPart = user.dwLowDateTime; u.HighPart = user.dwHighDateTime;
    return (k.QuadPart + u.QuadPart) / 10.0;
}

static volatile LONG stop;

static DWORD WINAPI busy_thread(void *unused)
{
    volatile double x = 1;

    (void) unused;

    while (!stop) { x = x * 1.0000001; }

    return 0;
}

static int by_value(const void *a, const void *b)
{
    double d = *(const double *) a - *(const double *) b;
    return d < 0 ? -1 : d > 0;
}

static int wait_once(int fd, double answer_ms, int timeout_ms, double *took_ms)
{
    fd_set readfds;
    struct timeval tv;
    double start;
    int result;

    tv.tv_sec = timeout_ms / 1000;
    tv.tv_usec = timeout_ms % 1000 * 1000;
    FD_ZERO(&readfds);
    start = now_us();
    due_us = answer_ms < 0 ? -1 : start + answer_ms * 1000;
    result = win32_serial_select(fd + 1, &readfds, NULL, NULL, &tv);
    *took_ms = (now_us() - start) / 1000;
    return result;
}

static void waits(int fd, double answer_ms, int timeout_ms, int count)
{
    double took[400], sum = 0, start, cpu;
    int i;
    char label[24] = "never";

    if (answer_ms >= 0) { snprintf(label, sizeof(label), "after %g ms", answer_ms); }

    polls = 0;
    start = now_us();
    cpu = cpu_us();

    for (i = 0; i < count; ++i)
    {
        int result = wait_once(fd, answer_ms, timeout_ms, &took[i]);

        CHECK(result == (answer_ms >= 0));
        CHECK(took[i] >= (answer_ms >= 0 ? answer_ms : timeout_ms));
        sum += took[i];
    }

    cpu = 100 * (cpu_us() - cpu) / (now_us() - start);
    qsort(took, count, sizeof(*took), by_value);
    printf("answer %-13s timeout %4d ms: mean %8.2f  min %8.2f  p95 %8.2f  max %8.2f ms, CPU %5.1f %%, polls %6.1f\n",
           label, timeout_ms, sum / count, took[0], took[(int)(0.95 * (count - 1))], took[count - 1], cpu,
           polls / (double) count);
    fflush(stdout);
}

int main(int argc, char **argv)
{
    int load = argc > 1 ? atoi(argv[1]) : 0, threads = abs(load), i, fd;
    HANDLE thread[8];
    double took;

    timer_mode = argc > 2 ? atoi(argv[2]) : 0;
    cost_us = argc > 3 ? atof(argv[3]) : 0;

    if (threads > 8) { threads = 8; }

    if (threads) { SetProcessAffinityMask(GetCurrentProcess(), 3); }

    for (i = 0; i < threads; ++i)
    {
        thread[i] = CreateThread(NULL, 0, busy_thread, NULL, 0, NULL);

        if (load < 0) { SetThreadPriority(thread[i], THREAD_PRIORITY_BELOW_NORMAL); }
    }

    fd = win32_serial_open("COM_FAKE", O_RDWR | O_NONBLOCK);
    CHECK(fd > 0);
    CHECK(timer_begun - timer_ended == SLEEPS(fd));
    CHECK(!SLEEPS(fd) || (!timer_mode && WANTED()));

    if (!SLEEPS(fd) && !timer_mode && WANTED()) { puts("Warning: no 1 ms timer here, the busy wait is used"); }

    printf("%s wait, %d busy threads, timer mode %d, ClearCommError %g us\n",
           SLEEPS(fd) ? "sleeping" : "busy", load, timer_mode, cost_us);

    waits(fd, 0, 1000, 200);
    waits(fd, 1, 1000, 300);
    waits(fd, 5, 1000, 200);
    waits(fd, 20, 1000, 100);
    waits(fd, 100, 1000, 20);
    waits(fd, -1, 0, 3);
    waits(fd, -1, 1, 50);
    waits(fd, -1, 50, 20);
    waits(fd, -1, 1000, 5);

    port_fails = 1;
    CHECK(wait_once(fd, -1, 100, &took) == -1);
    port_fails = 0;
    CHECK(wait_once(fd, 0, 100, &took) == 1);

    if (SLEEPS(fd))
    {
        timer_mode = 1; /* the timer gets coarse with the port open */
        CHECK(wait_once(fd, -1, 1000, &took) == 0 && took >= 1000);
        printf("coarse timer after opening: a 1000 ms timeout lasts %.0f ms\n", took);
    }

    win32_serial_close(fd);
    CHECK(timer_begun == timer_ended);
    CHECK(GetThreadPriority(GetCurrentThread()) == THREAD_PRIORITY_NORMAL);

    InterlockedExchange(&stop, 1);

    for (i = 0; i < threads; ++i) { WaitForSingleObject(thread[i], INFINITE); }

    puts(errors ? "Hamlib serial wait: FAILED" : "Hamlib serial wait: ok");
    return errors != 0;
}
