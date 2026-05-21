#ifndef CLI_H
#define CLI_H

#include <stdbool.h>
#include <stdio.h>

#define CLI_NAME "c_cli"
#define CLI_VERSION "1.0.0"

/**
 * CLI exit codes
 */
#define CLI_EXIT_SUCCESS 0
#define CLI_EXIT_USAGE   1
#define CLI_EXIT_VERSION 2
#define CLI_EXIT_ERROR   3

/**
 * Parse command-line arguments.
 *
 * Returns exit code:
 *   CLI_EXIT_SUCCESS   - Continue normal execution
 *   CLI_EXIT_USAGE     - Display usage and exit
 *   CLI_EXIT_VERSION   - Display version and exit
 *   CLI_EXIT_ERROR     - Error occurred, program should exit
 *
 * If returned value is CLI_EXIT_SUCCESS:
 *   - verbosity level stored in *verbosity
 *   - output file stored in *output_file (caller must free with free())
 *   - clean exit expected
 */
int cli_parse(int argc, char **argv, int *verbosity, char **output_file);

/**
 * Print usage message to stream.
 */
void cli_usage(const char *program_name, FILE *stream);

/**
 * Print version information to stream.
 */
void cli_version(const char *program_name, FILE *stream);

#endif /* CLI_H */