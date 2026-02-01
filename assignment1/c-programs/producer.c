#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <signal.h>

volatile sig_atomic_t shutdown_flag = 0;
volatile sig_atomic_t print_stats = 0;

void handle_sigint(int sig) {
	shutdown_flag = -1;
}

void handle_sigusr1(int sig) {
	print_stats = 1;
}

int main(int argc, char *argv[]) {
	FILE *input = stdin;
	char buffer[4096];
	int opt;
	int bufsize = 4096;

	signal(SIGINT, handle_sigint);
	signal(SIGUSR1, handle_sigusr1);

	while ((opt = getopt(argc, argv, "f:b:")) != -1) {
		switch(opt) {
			case 'f':
				input = fopen(optarg, "r");
				if (!input) {
					return 1;
				}
				break;
			case 'b':
				bufsize = atoi(optarg);
				break;
		}
	}

	while (!shutdown_flag && fgets(buffer, bufsize, input)) {
		printf("%s", buffer);

		if (print_stats) {
			fprintf(stderr, "[Producer received SIGUSR1]\n");
			print_stats = 0;
		}
	}

	if (input != stdin) {
		fclose(input);
	}

	return 0;
}
