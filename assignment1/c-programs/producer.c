#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

int main(int argc, char *argv[]) {
	FILE *input = stdin;
	char buffer[4096];
	int opt;
	int bufsize = 4096;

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

	while (fgets(buffer, bufsize, input)) {
		printf("%s", buffer);
	}

	if (input != stdin) {
		fclose(input);
	}

	return 0;
}
