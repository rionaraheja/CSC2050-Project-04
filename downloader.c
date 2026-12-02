#include <stdio.h>    
#include <stdlib.h>  
#include <string.h> 
#include <unistd.h>
#include <sys/types.h>  
#include <sys/wait.h>   

int main(int argc, char *argv[]) { 
    FILE *input; // points to the input file
    char line[2048]; // stores one line from the input file
    char *filename; // points to the output filename
    char *url; // points to the url
    char *seconds; // points to the optional time limit
    char *space; // points to a space in the line
    char *newline; // points to the newline character
    char *end; // points to any characters after the process limit
    long max_processes; // stores the maximum number of children
    int active = 0; // counts children that have not been waited for
    int line_number = 0; // tracks the current line number
    pid_t pid; // stores the value returned by fork

    if (argc != 3) { // checks for the required arguments
        printf("usage: %s input_file max_processes\n", argv[0]); // shows the correct format
        return 1; // ends the program with an error
    } 

    max_processes = strtol(argv[2], &end, 10); // converts the process limit to a number

    if (end == argv[2] || *end != '\0' || max_processes <= 0) { // checks whether the limit is valid
        printf("the maximum number of processes must be a positive integer\n"); // explains the error
        return 1; // ends the program with an error
    } 

    input = fopen(argv[1], "r"); // opens the input file for reading

    if (input == NULL) { // checks whether the file opened
        perror("fopen"); // prints the file error
        return 1; // ends the program with an error
    } 

    while (fgets(line, sizeof(line), input) != NULL) { // reads one line at a time
        line_number++; // moves to the next line number

        newline = strchr(line, '\n'); // looks for the newline at the end

        if (newline != NULL) { // checks whether a newline was found
            *newline = '\0'; // removes the newline
        } 

        filename = line; // points to the beginning of the filename
        space = strchr(line, ' '); // finds the space after the filename

        if (space == NULL) { // checks whether the first space was found
            printf("invalid request on line #%d\n", line_number); // reports the invalid line
            continue; // skips this line
        } 

        *space = '\0'; // ends the filename string
        url = space + 1; // points to the beginning of the url

        space = strchr(url, ' '); // looks for a space after the url
        seconds = NULL; // starts with no time limit

        if (space != NULL) { // checks whether a time limit was provided
            *space = '\0'; // ends the url string
            seconds = space + 1; // points to the time limit
        } 

        if (active >= max_processes) { // checks whether the process limit was reached
            if (wait(NULL) == -1) { // waits for one child to finish
                perror("wait"); // prints the wait error
                fclose(input); // closes the input file
                return 1; // ends the program with an error
            } 

            active--; // records that one child has been collected
        } 

        pid = fork(); // creates a child process

        if (pid < 0) { // checks whether fork failed
            perror("fork"); // prints the fork error
            fclose(input); // closes the input file

            while (active > 0) { // checks for remaining children
                wait(NULL); // waits for one child
                active--; // updates the child count
            }

            return 1; // ends the program with an error
        } 

        if (pid == 0) { // runs this code in the child
            if (seconds != NULL) { // checks whether a time limit was provided
                execlp("curl", "curl", "-m", seconds, "-o", filename, "-s", url, (char *)NULL); // runs curl with a time limit
            } else { // handles a request without a time limit
                execlp("curl", "curl", "-o", filename, "-s", url, (char *)NULL); // runs curl without a time limit
            } 

            perror("execlp"); // prints an error if curl could not start
            _exit(1); // ends the child process
        } 

        printf("process %ld processing line #%d\n", (long)pid, line_number); // reports the new download
        active++; // records the new child
    } 

    while (active > 0) { // checks for remaining children
        if (wait(NULL) == -1) { // waits for one child to finish
            perror("wait"); // prints the wait error
            fclose(input); // closes the input file
            return 1; // ends the program with an error
        } 

        active--; // records that one child has been collected
    } 

    fclose(input); // closes the input file
    return 0; // ends the program successfully
} 
