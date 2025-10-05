#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <ncurses.h>
#include <time.h>

typedef struct {
    int id;
    int priority;
    int size;
    int deadline;
    int arrival;
    int serverAssigned;
    int remaining;
    int started;
    int finished;
} Task;

typedef struct {
    int id;
    int busy;
    int currentTask;
    int load;
} Server;

static int servers, tasks;
static int assigned = 0, completed = 0, currentTime = 0;

// === Draw header ===
void drawHeader() {
    mvprintw(1, 2, "+----------------------------------------------+");
    mvprintw(2, 2, "|   DISTRIBUTED TASK SCHEDULER DASHBOARD       |");
    mvprintw(3, 2, "+----------------------------------------------+");
    mvprintw(4, 2, "| Time: t=%-3d                                 |", currentTime);
    mvprintw(5, 2, "|----------------------------------------------|");
    mvprintw(6, 2, "| Server ID | Status | Current Task | ETA (s)  |");
    mvprintw(7, 2, "|----------------------------------------------|");
}

// === Draw servers ===
void drawServers(Server *srv, Task *tsk) {
    for (int i = 0; i < servers; i++) {
        char taskStr[16];
        char etaStr[8];

        if (srv[i].busy && srv[i].currentTask >= 0) {
            Task *t = &tsk[srv[i].currentTask];
            snprintf(taskStr, sizeof(taskStr), "Task-%d", t->id);
            snprintf(etaStr, sizeof(etaStr), "%d", t->remaining);
        } else {
            snprintf(taskStr, sizeof(taskStr), "-");
            snprintf(etaStr, sizeof(etaStr), "-");
        }

    mvprintw(8 + i, 2, "| %-9d | %-6s | %-12s | %-8s |",
         srv[i].id,
         srv[i].busy ? "Busy" : "Idle",
         taskStr,
         etaStr);
    }
    mvprintw(8 + servers, 2, "|----------------------------------------------|");
}

// === Draw footer ===
void drawStats() {
    mvprintw(9 + servers, 2, "| Assigned: %-3d | Completed: %-3d | Pending: %-3d     |",
             assigned, completed, tasks - completed);
    mvprintw(10 + servers, 2, "+----------------------------------------------+");
    mvprintw(12 + servers, 2, "Press 'q' to quit.");
}

// === Simulation step ===
void updateSimulation(Server *srv, Task *tsk) {
    currentTime++;

    // Task arrivals
    for (int i = 0; i < tasks; i++) {
        if (!tsk[i].started && currentTime >= tsk[i].arrival) {
            // Assign to first idle server
            for (int s = 0; s < servers; s++) {
                if (!srv[s].busy) {
                    srv[s].busy = 1;
                    srv[s].currentTask = i;
                    tsk[i].serverAssigned = s;
                    tsk[i].started = 1;
                    assigned++;
                    break;
                }
            }
        }
    }

    // Progress running tasks
    for (int s = 0; s < servers; s++) {
        if (srv[s].busy) {
            Task *t = &tsk[srv[s].currentTask];
            t->remaining--;
            if (t->remaining <= 0) {
                t->finished = 1;
                completed++;
                srv[s].busy = 0;
                srv[s].currentTask = -1;
            }
        }
    }
}

// === Main Simulation Loop ===
void runSimulation(Server *srv, Task *tsk) {
    nodelay(stdscr, TRUE);
    int ch = 0;

    while (ch != 'q' && completed < tasks) {
        clear();
        drawHeader();
        drawServers(srv, tsk);
        drawStats();
        refresh();

        updateSimulation(srv, tsk);

        ch = getch();
    usleep(3000000); // update every 1.5s
    }

    nodelay(stdscr, FALSE);
    mvprintw(14 + servers, 2, "Simulation complete. Press any key to exit...");
    refresh();
    getch();
}

// === Main ===
int main() {
    srand(time(NULL));

    initscr();
    srand(time(NULL));

    initscr();
    cbreak();
    noecho();
    keypad(stdscr, TRUE);

    mvprintw(2, 2, "Enter number of servers: ");
    refresh();
    echo();
    scanw("%d", &servers);
    noecho();

    mvprintw(3, 2, "Enter number of tasks: ");
    refresh();
    echo();
    scanw("%d", &tasks);
    noecho();

    Server *srv = calloc(servers, sizeof(Server));
    Task *tsk = calloc(tasks, sizeof(Task));

    for (int i = 0; i < servers; i++) {
        srv[i].id = i;
        srv[i].busy = 0;
        srv[i].currentTask = -1;
    }

    // Get task details
    for (int i = 0; i < tasks; i++) {
        clear();
        mvprintw(2, 2, "--- Enter details for Task %d ---", i + 1);

        mvprintw(4, 2, "Priority (1-10): ");
        refresh();
        echo();
        scanw("%d", &tsk[i].priority);
        noecho();

        mvprintw(5, 2, "Size (processing time): ");
        refresh();
        echo();
        scanw("%d", &tsk[i].size);
        noecho();

        mvprintw(6, 2, "Deadline: ");
        refresh();
        echo();
        scanw("%d", &tsk[i].deadline);
        noecho();

        mvprintw(7, 2, "Arrival time: ");
        refresh();
        echo();
        scanw("%d", &tsk[i].arrival);
        noecho();

        tsk[i].id = i + 1;
        tsk[i].remaining = tsk[i].size;
    }

    // Run simulation
    runSimulation(srv, tsk);

    // Cleanup
    free(srv);
    free(tsk);
    endwin();
    return 0;
}
