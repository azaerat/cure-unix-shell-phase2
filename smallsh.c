/* smallsh.c - Simple Unix shell */

#include "smallsh.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <signal.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>

#define MAXLINE 512

int main(void)
{
    char input[MAXLINE];
    char *args[MAXARG];
    int background;
    pid_t pid;
    int status = 0;

    /* Ignore Ctrl+C in the shell itself */
    signal(SIGINT, SIG_IGN);

    while (1)
    {
        printf("smallsh> ");
        fflush(stdout);

        if (fgets(input, sizeof(input), stdin) == NULL)
        {
            printf("\n");
            break;
        }

        /* Remove newline */
        input[strcspn(input, "\n")] = '\0';

        if (input[0] == '\0')
            continue;

        /* Check for background execution */
        background = 0;

        int length = strlen(input);

        if (length > 0 && input[length - 1] == '&')
        {
            background = 1;
            input[length - 1] = '\0';
        }

        /* Parse command and arguments */
        int i = 0;
        char *token = strtok(input, " \t");

        while (token != NULL && i < MAXARG - 1)
        {
            args[i++] = token;
            token = strtok(NULL, " \t");
        }

        args[i] = NULL;

        if (args[0] == NULL)
            continue;

        /* Built-in exit command */
        if (strcmp(args[0], "exit") == 0)
        {
            break;
        }

        /* Built-in cd command */
        if (strcmp(args[0], "cd") == 0)
        {
            if (args[1] == NULL)
            {
                if (chdir(getenv("HOME")) != 0)
                    perror("cd");
            }
            else
            {
                if (chdir(args[1]) != 0)
                    perror("cd");
            }

            continue;
        }

        /* Built-in status command */
        if (strcmp(args[0], "status") == 0)
        {
            if (WIFEXITED(status))
            {
                printf("Exit status: %d\n", WEXITSTATUS(status));
            }
            else if (WIFSIGNALED(status))
            {
                printf("Terminated by signal: %d\n",
                       WTERMSIG(status));
            }

            continue;
        }

        /* Create child process */
        pid = fork();

        if (pid < 0)
        {
            perror("fork");
            continue;
        }

        if (pid == 0)
        {
            /* Child process */
            signal(SIGINT, SIG_DFL);

            execvp(args[0], args);

            perror("exec");
            exit(1);
        }
        else
        {
            /* Parent process */
            if (background)
            {
                printf("Background process started: %d\n", pid);
            }
            else
            {
                waitpid(pid, &status, 0);
            }
        }
    }

    return 0;
}