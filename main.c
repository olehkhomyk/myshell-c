#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <sys/wait.h>

int findPipeIndex(char **args) {
    int i = 0;

    while (args[i] != NULL) {
        if (strcmp(args[i], "|") == 0) {
            return i;
        }
        i++;
    }

    return -1;
}

void recogniseAndParseArguments(char *line, char **args) {
    char *token = strtok(line, " ");

    int i = 0;
    while (token != NULL) {
        args[i] = token;

        token = strtok(NULL, " ");
        i++;
    }

    args[i] = NULL;
}

int shouldExit(char **args) {
    return strcmp(args[0], "exit") == 0;
}

int handleCD(char **args) {
    if (strcmp(args[0], "cd") != 0) {
        return 0;
    }

    if (args[1] == NULL) {
        printf("cd: missing argument\n");
        return 1;
    }

    int status = chdir(args[1]);

    if (status != 0) {
        perror("cd");
    }

    return 1;
}

int handleClear(char **args) {
    if (strcmp(args[0], "clear") != 0) {
        return 0;
    }

    printf("\033[2J\033[H");
    return 1;
}

void execute(char **args) {
    pid_t pid = fork();

    if (pid == 0) {
        execvp(args[0], args);
        perror("execvp");
        _exit(1);
    }

    wait(NULL);
}

void executeWithPipe(char **args, int pipeIndex) {
    int fd[2];
    pipe(fd);

    args[pipeIndex] = NULL;
    char **leftArgs = args;
    char **rightArgs = &args[pipeIndex + 1];

    pid_t pid1 = fork();

    if (pid1 == 0) {
        dup2(fd[1], STDOUT_FILENO);

        close(fd[0]);
        close(fd[1]);

        execvp(args[0], leftArgs);
        _exit(1);
    }

    pid_t pid2 = fork();

    if (pid2 == 0) {
        dup2(fd[0], STDIN_FILENO);

        close(fd[0]);
        close(fd[1]);

        execvp(rightArgs[0], rightArgs);
        _exit(1);
    }

    close(fd[1]);
    close(fd[0]);

    waitpid(pid1, NULL, 0);
    waitpid(pid2, NULL, 0);
}

int main(void) {
    char line[1024];
    char *args[64];

    while (1) {
        printf("myshell> ");

        if (fgets(line, sizeof(line), stdin) == NULL) {
            break;
        }

        // Replace \n with \0 to define it is end of the sting.
        size_t newline_pos = strcspn(line, "\n");
        line[newline_pos] = '\0';

        recogniseAndParseArguments(line, args);

        if (args[0] == NULL) {
            continue;
        }

        if (shouldExit(args)) {
            break;
        }

        if (handleCD(args)) {
            continue;
        }

        if (handleClear(args)) {
            continue;
        }

        int pipeIndex = findPipeIndex(args);

        if (pipeIndex != -1) {
            executeWithPipe(args, pipeIndex);
        } else {
            execute(args);
        }
    }

    return 0;
}
