#include "cli.h"
#include "version.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/**
 * Main entry point for the c_cli application.
 *
 * @param argc  Argument count
 * @param argv  Argument vector
 *
 * @return Exit code
 */
int main(int argc, char **argv)
{
    int verbosity = 0;
    char *output_file = NULL;
    FILE *out = NULL;

    /* Parse command-line arguments */
    int exit_code = cli_parse(argc, argv, &verbosity, &output_file);

    switch (exit_code) {
    case CLI_EXIT_SUCCESS:
        /* Continue execution */
        break;
    case CLI_EXIT_USAGE:
    case CLI_EXIT_VERSION:
        /* These are considered successful exits */
        return EXIT_SUCCESS;
    case CLI_EXIT_ERROR:
    default:
        return EXIT_FAILURE;
    }

    /* Set output stream */
    if (output_file != NULL) {
        if (verbosity > 0) {
            fprintf(stderr, "Opening output file: %s\n", output_file);
        }
        out = fopen(output_file, "w");
        if (out == NULL) {
            fprintf(stderr, "Error: Cannot open output file '%s'\n", output_file);
            free(output_file);
            return EXIT_FAILURE;
        }
    } else {
        out = stdout;
    }

    /* Print verbosity level */
    if (verbosity > 0) {
        fprintf(out, "[VERBOSE] Verbosity level: %d\n", verbosity);
    }

    /* Main application output */
    fprintf(out, "%s v%s\n", argv[0], version_get_version());
    fprintf(out, "Application is running.\n");
    fprintf(out, "  - Verbosity: %d\n", verbosity);
    if (output_file != NULL) {
        fprintf(out, "  - Output file: %s\n", output_file);
    }

    /* Demonstrate version API */
    fprintf(out, "\nVersion components:\n");
    fprintf(out, "  Major: %d\n", version_get_major());
    fprintf(out, "  Minor: %d\n", version_get_minor());
    fprintf(out, "  Patch: %d\n", version_get_patch());

    /* Clean up */
    if (out != stdout && out != NULL) {
        fclose(out);
    }
    free(output_file);

    if (verbosity > 0) {
        fprintf(stderr, "[VERBOSE] Application completed successfully.\n");
    }

    return EXIT_SUCCESS;
}