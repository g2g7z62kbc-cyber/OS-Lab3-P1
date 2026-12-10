#include <stdio.h>
#include <stdlib.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

int main(int argc, char *argv[]) {
    if (argc != 2) {
        fprintf(stderr, "Usage: %s <search_term>\n", argv[0]);
        return EXIT_FAILURE;
    }

    int pipe1[2]; /* P1 (cat) -> P2 (grep) */
    int pipe2[2]; /* P2 (grep) -> P3 (sort) */

    if (pipe(pipe1) == -1) {
        perror("pipe1 failed");
        return EXIT_FAILURE;
    }

    if (pipe(pipe2) == -1) {
        perror("pipe2 failed");
        return EXIT_FAILURE;
    }

    /* P1: Parent runs "cat scores" */
    pid_t pid1 = fork();
    if (pid1 < 0) {
        perror("fork for P1 failed");
        return EXIT_FAILURE;
    }

    if (pid1 == 0) {
        /* P1 child runs cat scores, writing stdout to pipe1[1] */
        if (dup2(pipe1[1], STDOUT_FILENO) == -1) {
            perror("dup2 P1 stdout failed");
            _exit(EXIT_FAILURE);
        }

        close(pipe1[0]);
        close(pipe1[1]);
        close(pipe2[0]);
        close(pipe2[1]);

        execlp("cat", "cat", "scores", (char *)NULL);
        perror("execlp cat failed");
        _exit(EXIT_FAILURE);
    }

    /* P2: Child runs "grep <argv[1]>" */
    pid_t pid2 = fork();
    if (pid2 < 0) {
        perror("fork for P2 failed");
        return EXIT_FAILURE;
    }

    if (pid2 == 0) {
        /* P2 reads stdin from pipe1[0] and writes stdout to pipe2[1] */
        if (dup2(pipe1[0], STDIN_FILENO) == -1) {
            perror("dup2 P2 stdin failed");
            _exit(EXIT_FAILURE);
        }
        if (dup2(pipe2[1], STDOUT_FILENO) == -1) {
            perror("dup2 P2 stdout failed");
            _exit(EXIT_FAILURE);
        }

        close(pipe1[0]);
        close(pipe1[1]);
        close(pipe2[0]);
        close(pipe2[1]);

        execlp("grep", "grep", argv[1], (char *)NULL);
        perror("execlp grep failed");
        _exit(EXIT_FAILURE);
    }

    /* P3: Child's child runs "sort" */
    pid_t pid3 = fork();
    if (pid3 < 0) {
        perror("fork for P3 failed");
        return EXIT_FAILURE;
    }

    if (pid3 == 0) {
        /* P3 reads stdin from pipe2[0] and writes sorted output to terminal stdout */
        if (dup2(pipe2[0], STDIN_FILENO) == -1) {
            perror("dup2 P3 stdin failed");
            _exit(EXIT_FAILURE);
        }

        close(pipe1[0]);
        close(pipe1[1]);
        close(pipe2[0]);
        close(pipe2[1]);

        execlp("sort", "sort", (char *)NULL);
        perror("execlp sort failed");
        _exit(EXIT_FAILURE);
    }

    /* Original parent closes all pipe ends and waits for all three processes */
    close(pipe1[0]);
    close(pipe1[1]);
    close(pipe2[0]);
    close(pipe2[1]);

    wait(NULL);
    wait(NULL);
    wait(NULL);

    return EXIT_SUCCESS;
}
