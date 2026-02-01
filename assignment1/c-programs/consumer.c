#include <stdlib.h>
#include <stdio.h>
#include <unistd.h>

int main(int argc, char *argv[]) {
	char line[4096];
	int lines = 0;
	int chars = 0;
	int verbose = 0;
	int max_lines = -1;
	int opt;

	while ((opt = getopt(argc, argv, "n:v")) != -1) {
		switch (opt) {
			case 'n':
				max_lines = atoi(optarg);
				break;
			case 'v':
				verbose = 1;
				break;
		}
	}

	while (fgets(line, sizeof(line), stdin)) {
		lines++;

		for (int i = 0; line[i] != '\0'; i++) {
			chars++;
		}

		if (verbose) {
			printf("%s", line);
		}

		if (max_lines > 0 && lines >= max_lines) {
			break;
		}
	}

	fprintf(stderr, "Lines: %d\nCharacters: %d\n", lines, chars);

	return 0;
}
