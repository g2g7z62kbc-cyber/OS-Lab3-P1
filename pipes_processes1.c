#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

#define MAX_LEN 256
#define BUF_SIZE 1024

static void strip_newline(char *str) {
    size_t len = strlen(str);
    if (len > 0 && str[len - 1] == '\n') {
        str[len - 1] = '\0';
    }
}

int main(void) {
    int p1_to_p2[2]; /* P1 writes [1], P2 reads [0] */
    int p2_to_p1[2]; /* P2 writes [1], P1 reads [0] */
    pid_t pid;

    if (pipe(p1_to_p2) == -1 || pipe(p2_to_p1) == -1) {
        perror("pipe failed");
        exit(EXIT_FAILURE);
    }

    pid = fork();
    if (pid < 0) {
        perror("fork failed");
        exit(EXIT_FAILURE);
    }

    if (pid > 0) {
        /* Parent process: P1 */
        close(p1_to_p2[0]); /* P1 does not read from P1->P2 */
        close(p2_to_p1[1]); /* P1 does not write to P2->P1 */

        char input1[MAX_LEN];
        printf("Other string is: howard.edu\n");
        printf("Input : ");
        fflush(stdout);

        if (fgets(input1, sizeof(input1), stdin) == NULL) {
            close(p1_to_p2[1]);
            close(p2_to_p1[0]);
            wait(NULL);
            return 0;
        }
        strip_newline(input1);

        size_t len1 = strlen(input1);
        if (write(p1_to_p2[1], &len1, sizeof(len1)) != sizeof(len1) ||
            (len1 > 0 && write(p1_to_p2[1], input1, len1) != (ssize_t)len1)) {
            perror("write to p2 failed");
        }
        close(p1_to_p2[1]); /* Signal EOF to P2 */

        size_t reply_len = 0;
        ssize_t nread = read(p2_to_p1[0], &reply_len, sizeof(reply_len));
        if (nread == (ssize_t)sizeof(reply_len)) {
            char from_p2[BUF_SIZE];
            if (reply_len >= sizeof(from_p2)) {
                reply_len = sizeof(from_p2) - 1;
            }
            size_t total = 0;
            while (total < reply_len) {
                ssize_t r = read(p2_to_p1[0], from_p2 + total, reply_len - total);
                if (r <= 0) {
                    break;
                }
                total += (size_t)r;
            }
            from_p2[total] = '\0';

            char final_str[BUF_SIZE];
            snprintf(final_str, sizeof(final_str), "%sgobison.org", from_p2);
            printf("Output : %s\n", final_str);
            fflush(stdout);
        }

        close(p2_to_p1[0]);
        wait(NULL);
    } else {
        /* Child process: P2 */
        close(p1_to_p2[1]); /* P2 does not write to P1->P2 */
        close(p2_to_p1[0]); /* P2 does not read from P2->P1 */

        size_t len1 = 0;
        if (read(p1_to_p2[0], &len1, sizeof(len1)) != (ssize_t)sizeof(len1)) {
            close(p1_to_p2[0]);
            close(p2_to_p1[1]);
            _exit(EXIT_FAILURE);
        }

        char from_p1[BUF_SIZE];
        if (len1 >= MAX_LEN) {
            len1 = MAX_LEN - 1;
        }
        size_t total = 0;
        while (total < len1) {
            ssize_t r = read(p1_to_p2[0], from_p1 + total, len1 - total);
            if (r <= 0) {
                break;
            }
            total += (size_t)r;
        }
        from_p1[total] = '\0';
        close(p1_to_p2[0]);

        char combined1[BUF_SIZE];
        snprintf(combined1, sizeof(combined1), "%showard.edu", from_p1);
        printf("Output : %s\n", combined1);

        char input2[MAX_LEN];
        printf("Input : ");
        fflush(stdout);

        if (fgets(input2, sizeof(input2), stdin) == NULL) {
            input2[0] = '\0';
        } else {
            strip_newline(input2);
        }

        char combined2[BUF_SIZE];
        snprintf(combined2, sizeof(combined2), "%s%s", combined1, input2);

        size_t out_len = strlen(combined2);
        if (write(p2_to_p1[1], &out_len, sizeof(out_len)) != sizeof(out_len) ||
            (out_len > 0 && write(p2_to_p1[1], combined2, out_len) != (ssize_t)out_len)) {
            perror("write to p1 failed");
        }

        close(p2_to_p1[1]);
        _exit(EXIT_SUCCESS);
    }

    return 0;
}
