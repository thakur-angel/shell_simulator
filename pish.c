#include <pwd.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>
// You may not include additional header files.

#include "pish_history.h"
#define MAX_COMMAND_LENGTH 256

/*
 * Script mode flag. If set to 0, the shell reads from stdin. If set to 1,
 * the shell reads from a file from argv[1].
 */
static int script_mode = 0;

/*
 * Stores the previous directory
 */
static char prev_dir[4096];

/*
 * Prints a prompt IF NOT in script mode (see script_mode global flag).
 */
void prompt(void) {
    if (!script_mode) {
        char *working_dir = getcwd(NULL, 0);
        struct passwd *user = getpwuid(getuid());
#ifdef PISH_AUTOGRADER
        printf("%s@pish %s$\n", user->pw_name, working_dir);
#else
        printf("\e[0;35m%s@pish \e[0;34m%s\e[0m$ ", user->pw_name, working_dir);
#endif
        fflush(stdout);
        free(working_dir);
    }
}

void usage_error(void) {
    fprintf(stderr, "pish: Usage error\n");
    fflush(stderr);
}

/*
 * Break down a line of input by whitespace, and put the results into
 * a struct pish_arg to be used by other functions.
 *
 * @param command   A char buffer containing the input command
 * @param arg       Broken down args will be stored here
 */
void parse_command(char *command, struct pish_arg *arg) {
    int i = 0;
    char *token = strtok(command, " ");
    while(token != NULL){
        arg->argv[i] = token;
        token = strtok(NULL, " ");
        i++;
    }
    arg->argv[i] = NULL;
    arg->argc = i;
}

/*
 * Run a command.
 *
 * Built-in commands are handled internally by the pish program.
 * Otherwise, use fork/exec to create child processes to run the program.
 *
 * If the command is empty, do nothing.
 * If NOT in script mode, add the command to history file.
 */
void run(struct pish_arg *arg) {
    if(arg == NULL || arg->argc == 0){
        return;
    }
    if(!script_mode){
        add_history(arg);
    }
    if(strcmp(arg->argv[0], "exit") == 0){
        //exit
        if(arg->argc != 1){
            usage_error();
        }
        else{
            exit(EXIT_SUCCESS);
        }
    }
    else if(strcmp(arg->argv[0], "history") == 0){
        if(arg->argc == 1){
            print_history();
        }
        else{
            if(strcmp(arg->argv[1], "-c") == 0 && arg->argc == 2){
                clear_history();
            }
            else{
                usage_error();
            }
        }
    }   
    else if(strcmp(arg->argv[0], "cd") == 0){
        //cd
        if(arg->argc != 2){
            usage_error();
        }
        else{
            //store current path
            char ch[MAX_COMMAND_LENGTH];
            char *current_dir = getcwd(ch, MAX_COMMAND_LENGTH);
            //print prev
            if(strcmp(arg->argv[1], "-") == 0){
                if(prev_dir == NULL){
                    printf("%s", current_dir);
                    printf("\n");
                }
                else{
                    printf("%s", prev_dir);
                    printf("\n");
                    int success = chdir(prev_dir);
                    if(success == -1){
                        perror("cd");
                    }
                    strcpy(prev_dir, current_dir);
                }
                return;
            }
            int success = chdir(arg->argv[1]);
            //error handling
            if(success == -1){
                perror("cd");
                return;
            }
            strcpy(prev_dir, current_dir);
        }
    }
    else{
        //creates child process
        pid_t pid = fork();

        if(pid == 0){
            execvp(arg->argv[0], arg->argv);
            perror(arg->argv[0]);
            exit(0);
        }
        else if(pid > 0){
            wait(NULL);
        }
        else{
            perror("fork");
            return;
        }
    }
}

/*
 * The main loop of pish. Repeat until the "exit" command or EOF:
 * 1. Print the prompt
 * 2. Read command from fp (which can be stdin or a script file)
 * 3. Execute the command
 *
 * Assume that each command never exceeds MAX_COMMAND_LENGTH-1 chars.
 */
int pish(FILE *fp) {
    char command[MAX_COMMAND_LENGTH];
    while(1){
        prompt();
        if(fgets(command, MAX_COMMAND_LENGTH, fp) == NULL){
            break;
        }
        strtok(command, "\n");
        struct pish_arg arg;
        parse_command(command, &arg);
        run(&arg);
    }
    return 0;
}

/*
 * The entry point of the pish program.
 *
 * - If the program is called with no additional arguments (like "./pish"),
 *   process commands from stdin.
 * - If the program is called with one additional argument
 *   (like "./pish script.sh"), process commands from the file specified by the
 *   additional argument under script mode.
 * - If there are more arguments, call usage_error() and exit with status 1.
 */
int main(int argc, char *argv[]) {
    if(argc == 1){
        script_mode = 0;
        pish(stdin);
    }
    else if(argc == 2){
        script_mode = 1;
        FILE *fp = fopen(argv[1], "r");
        if(fp == NULL){
            perror(argv[1]);
            return 1; 
        }
        pish(fp);
        fclose(fp);
    }
    else{
        printf("%s", "This one");
        usage_error();
        return 1;
    }
    return EXIT_SUCCESS;
}
