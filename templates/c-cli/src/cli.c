#include "cli.h"
#include "version.h"

#include <getopt.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum {
    OPT_HELP = 1000,
    OPT_VERSION
};

static const char *g_program_name = NULL;

/**
 * Print usage message to stream.
 *
 * @param program_name  Name of the program (argv[0])
 * @param stream        Output stream (stdout or stderr)
 */
void cli_usage(const char *program_name, FILE *stream)
{
    fprintf(stream, "Usage: %s [OPTIONS]\n", program_name);
    fprintf(stream, "A minimal C command-line application.\n\n");
    fprintf(stream, "Options:\n");
    fprintf(stream, "  -h, --help          Display this help and exit\n");
    fprintf(stream, "  -V, --version       Display version information and exit\n");
    fprintf(stream, "  -v, --verbose       Increase verbosity level (repeat for more)\n");
    fprintf(stream, "  -o, --output FILE   Write output to FILE\n");
    fprintf(stream, "\nExamples:\n");
    fprintf(stream, "  %s --help\n", program_name);
    fprintf(stream, "  %s -v -o output.txt\n", program_name);
}

/**
 * Print version information to stream.
 */
void cli_version(const char *program_name, FILE *stream)
{
    fprintf(stream, "%s %s\n", program_name, version_get_version());
    fprintf(stream, "Built with C17 standard.\n");
}

/**
 * Parse command-line arguments.
 *
 * @param argc        Argument count from main()
 * @param argv        Argument vector from main()
 * @param verbosity   Output: verbosity level (1-3)
 * @param output_file Output: allocated filename (caller must free), or NULL
 *
 * @return Exit code (CLI_EXIT_*)
 */
int cli_parse(int argc, char **argv, int *verbosity, char **output_file)
{
    static const struct option long_options[] = {
        {"help",    no_argument,       NULL, OPT_HELP},
        {"version", no_argument,       NULL, OPT_VERSION},
        {"verbose", optional_argument, NULL, 'v'},
        {"output",  required_argument, NULL, 'o'},
        {NULL,      0,                 NULL, 0}
    };

    g_program_name = argv[0];
    *verbosity = 0;
    *output_file = NULL;

    int opt;
    int long_index = 0;

    /* Using getopt_long to parse arguments */
    while ((opt = getopt_long(argc, argv, "hVvo:", long_options, &long_index)) != -1) {
        switch (opt) {
        case 'h':
        case OPT_HELP:
            cli_usage(g_program_name, stdout);
            return CLI_EXIT_USAGE;

        case 'V':
        case OPT_VERSION:
            cli_version(g_program_name, stdout);
            return CLI_EXIT_VERSION;

        case 'v':
            /* Verbosity: -v = 1, -vv = 2, -vvv = 3 */
            if (optarg != NULL) {
                /* Handle --verbose=LEVEL syntax */
                *verbosity = atoi(optarg);
                if (*verbosity < 0) *verbosity = 0;
                if (*verbosity > 3) *verbosity = 3;
            } else {
                /* Count occurrences of -v */
                int v_count = 0;
                for (int i = 0; argv[i] != NULL && argv[i][0] == '-'; i++) {
                    if (strcmp(argv[i], "-v") == 0) {
                        v_count++;
                    } else if (argv[i][0] == '-' && argv[i][1] == 'v') {
                        v_count++;
                    }
                }
                *verbosity = (v_count > 3) ? 3 : v_count;
            }
            break;

        case 'o':
            if (optarg != NULL && optarg[0] != '\0') {
                size_t len = strlen(optarg) + 1;
                *output_file = (char *)malloc(len);
                if (*output_file != NULL) {
                    /* Safe copy: use memcpy since we know the length */
                    memcpy(*output_file, optarg, len);
                }
            }
            break;

        case '?':
            /* getopt_long already printed an error */
            return CLI_EXIT_ERROR;

        default:
            return CLI_EXIT_ERROR;
        }
    }

    /* Handle positional arguments if any */
    if (optind < argc) {
        fprintf(stderr, "%s: unexpected positional argument: %s\n",
                g_program_name, argv[optind]);
        return CLI_EXIT_ERROR;
    }

    return CLI_EXIT_SUCCESS;
}