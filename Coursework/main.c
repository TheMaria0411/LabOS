#include <unistd.h>
#include <fcntl.h>
#include <string.h>
#include <sys/wait.h>
#include <signal.h>
#include <stdlib.h>

#define MAX 100
#define SIZE 65536

typedef struct {
    char id[32];
    char cmd[256];
    char barrier[32];
    int deps[MAX];
    int cnt;
    int state;
    pid_t pid;
} Job;

Job jobs[MAX];
int n = 0, limit = 1;

int getkey(char *job, char *key, char *out, int size) {
    char k[32];
    strcpy(k, "\"");
    strcat(k, key);
    strcat(k, "\"");

    char *p = strstr(job, k);
    if (!p) return 0;

    p = strchr(p, ':') + 1;
    while (*p == ' ') p++;
    if (*p == 'n') return 0;
    if (*p != '"') return 0;

    p++;
    int i = 0;
    while (*p && *p != '"' && i < size - 1) out[i++] = *p++;
    out[i] = '\0';
    return 1;
}

int parse(char *buf) {
    char *p = strstr(buf, "\"max_parallel\"");
    if (p) limit = atoi(strchr(p, ':') + 1);

    p = strstr(buf, "\"jobs\"");
    if (!p) return 0;

    p = strchr(p, '[') + 1;

    while ((p = strchr(p, '{')) != NULL) {
        char job[2048];
        char *end = strchr(p, '}');
        if (!end || n == MAX) return 0;

        int len = end - p + 1;
        if (len >= sizeof(job)) return 0;
        memcpy(job, p, len);
        job[len] = '\0';

        if (!getkey(job, "id", jobs[n].id, 32) || !getkey(job, "command", jobs[n].cmd, 256)) return 0;
        getkey(job, "barrier", jobs[n].barrier, 32);

        char *d = strstr(job, "\"deps\"");
        if (!d) return 0;
        d = strchr(d, '[') + 1;

        while (*d != ']') {
            if (*d == '\0') return 0;
            if (jobs[n].cnt == MAX) return 0;

            if (*d >= '0' && *d <= '9') {
                jobs[n].deps[jobs[n].cnt++] = atoi(d);
                while (*d >= '0' && *d <= '9') d++;
            }
            else if (*d == ',' || *d == ' ') d++;
            else return 0;
        }
        n++;
        p = end + 1;
    }
    return n > 0 && limit > 0;
}

int check() {
    int in[MAX] = {0}, out[MAX] = {0};
    int used[MAX] = {0}, q[MAX];
    int h = 0, t = 0;

    for (int i = 0; i < n; i++) {
        for (int j = 0; j < jobs[i].cnt; j++) {
            int d = jobs[i].deps[j];
            if (d < 0 || d >= n || d == i) return 0;
            in[i]++;
            out[d]++;
        }

        for (int j = 0; j < i; j++){
            if (!strcmp(jobs[i].id, jobs[j].id)) return 0;
        }
    }

    int starts = 0, ends = 0;

    for (int i = 0; i < n; i++) {
        if (!in[i]) {
            q[t++] = i;
            starts++;
        }
        if (!out[i]) ends++;
    }

    if (!starts || !ends) return 0;

    int count = 0;
    while (h < t) {
        int v = q[h++];
        count++;

        for (int i = 0; i < n; i++) {
            for (int j = 0; j < jobs[i].cnt; j++) {
                if (jobs[i].deps[j] == v && --in[i] == 0) q[t++] = i;
            }
        }
    }

    if (count != n) return 0;

    h = 0;
    t = 0;
    q[t++] = 0;
    used[0] = 1;

    while (h < t) {
        int v = q[h++];
        for (int i = 0; i < n; i++){
            for (int j = 0; j < jobs[i].cnt; j++) {
                int d = jobs[i].deps[j];
                int x = -1;
                if (i == v) x = d;
                else if (d == v) x = i;

                if (x >= 0 && !used[x]) {
                    used[x] = 1;
                    q[t++] = x;
                }
            }
        }
    }

    for (int i = 0; i < n; i++) {
        if (!used[i]) return 0;
    }
    return 1;
}

int ready(int i) {
    for (int j = 0; j < jobs[i].cnt; j++) {
        int d = jobs[i].deps[j];

        if (jobs[d].state != 2) return 0;

        if (jobs[d].barrier[0]) {
            for (int k = 0; k < n; k++) {
                if (!strcmp(jobs[k].barrier, jobs[d].barrier) && jobs[k].state != 2) return 0;
            }
        }
    }
    return 1;
}

void stop() {
    for (int i = 0; i < n; i++) {
        if (jobs[i].state == 1) kill(-jobs[i].pid, SIGKILL);
    }

    for (int i = 0; i < n; i++){
        if (jobs[i].state == 1) {
            waitpid(jobs[i].pid, NULL, 0);
            jobs[i].state = 3;
        }
    }
}

int main() {
    char buf[SIZE];
    int fd = open("jobs.json", O_RDONLY);

    if (fd < 0) {
        const char msg[] = "open jobs.json failed\n";
        write(STDERR_FILENO, msg, sizeof(msg) - 1);
        exit(EXIT_FAILURE);
    }

    int len = read(fd, buf, SIZE - 1);
    close(fd);
 
    if (len <= 0) {
        const char msg[] = "read jobs.json failed\n";
        write(STDERR_FILENO, msg, sizeof(msg) - 1);
        exit(EXIT_FAILURE);
    }
    buf[len] = '\0';

    if (!parse(buf) || !check()) {
        const char msg[] = "invalid DAG\n";
        write(STDERR_FILENO, msg, sizeof(msg) - 1);
        exit(EXIT_FAILURE);
    }

    int done = 0, running = 0;

    while (done < n) {
        for (int i = 0; i < n && running < limit; i++) {
            if (jobs[i].state == 0 && ready(i)) {
                pid_t pid = fork();

                if (pid == 0) {
                    setpgid(0, 0);
                    execl("/bin/sh", "sh", "-c", jobs[i].cmd, NULL);
                    _exit(1);
                }

                if (pid < 0) {
                    const char msg[] = "fork failed\n";
                    write(STDERR_FILENO, msg, sizeof(msg) - 1);
                    stop();
                    exit(EXIT_FAILURE);
                }

                setpgid(pid, pid);
                jobs[i].pid = pid;
                jobs[i].state = 1;
                running++;
            }
        }

        if (!running) {
            const char msg[] = "no running jobs\n";
            write(STDERR_FILENO, msg, sizeof(msg) - 1);
            exit(EXIT_FAILURE);
        }

        int status;
        pid_t pid = waitpid(-1, &status, 0);

        if (pid < 0) {
            const char msg[] = "waitpid failed\n";
            write(STDERR_FILENO, msg, sizeof(msg) - 1);
            stop();
            exit(EXIT_FAILURE);
        }

        for (int i = 0; i < n; i++) {
            if (jobs[i].pid == pid) {
                running--;

                if (!WIFEXITED(status) || WEXITSTATUS(status) != 0) {
                    jobs[i].state = 3;
                    const char msg[] = "Job failed\n";
                    write(STDERR_FILENO, msg, sizeof(msg) - 1);
                    stop();
                    exit(EXIT_FAILURE);
                }

                jobs[i].state = 2;
                done++;
                break;
            }
        }
    }
    const char msg[] = "all jobs finished\n";
    write(STDOUT_FILENO, msg, sizeof(msg) - 1);
    return 0;
}
