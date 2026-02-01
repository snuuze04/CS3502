#include <stdlib.h>
#include <stdio.h>
#include <unistd.h>
#include <signal.h>

volatile sig_atomic_t shutdown_flag = 0;
volatile sig_atomic_t print_stats = 0;

int lines = 0;
int chars = 0;

void handle_sigint(int sig) {
	shutdown_flag = 1;
}

void handle_sigusr1(int sig) {
	print_stats = 1;
}


int main(int argc, char *argv[]) {
	char line[4096];
	int verbose = 0;
	int max_lines = -1;
	int opt;

	signal(SIGINT, handle_sigint);
	signal(SIGUSR1, handle_sigusr1);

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

	while (!shutdown_flag && fgets(line, sizeof(line), stdin)) {
		lines++;

		for (int i = 0; line[i] != '\0'; i++) {
			chars++;
		}

		if (verbose) {
			printf("%s", line);
		}

		if (print_stats) {
			fprintf(stderr, "\n[USR1] Lines: %d Characters: %d\n", lines, chars);
			print_stats = 0;
		}

		if (max_lines > 0 && lines >= max_lines) {
			break;
		}
	}

	fprintf(stderr, "Lines: %d\nCharacters: %d\n", lines, chars);

	return 0;
}
 
