/* Send the SDX55 PBL SBL image through the kernel's guarded MHI BHI device. */
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <unistd.h>

#define DEFAULT_IMAGE "/private/var/local/fw/sdx55m/sbl1.mbn"
#define MAX_IMAGE (2u * 1024u * 1024u)

int
main(int argc, char **argv)
{
	const char *image = argc > 1 ? argv[1] : DEFAULT_IMAGE;
	struct stat st;
	unsigned char *buf;
	size_t done = 0;
	int in, out;

	if (argc > 2) {
		fprintf(stderr, "usage: %s [sbl1.mbn]\n", argv[0]);
		return 2;
	}
	in = open(image, O_RDONLY);
	if (in < 0) {
		perror(image);
		return 1;
	}
	if (fstat(in, &st) != 0 || st.st_size <= 0 || (uint64_t)st.st_size > MAX_IMAGE) {
		fprintf(stderr, "invalid SBL image size\n");
		close(in);
		return 1;
	}
	buf = malloc((size_t)st.st_size);
	if (!buf) {
		perror("malloc");
		close(in);
		return 1;
	}
	while (done < (size_t)st.st_size) {
		ssize_t n = read(in, buf + done, (size_t)st.st_size - done);
		if (n < 0 && errno == EINTR) continue;
		if (n <= 0) {
			perror("read SBL image");
			free(buf);
			close(in);
			return 1;
		}
		done += (size_t)n;
	}
	close(in);

	out = open("/dev/sweetmhi", O_WRONLY);
	if (out < 0) {
		perror("/dev/sweetmhi");
		free(buf);
		return 1;
	}
	ssize_t n = write(out, buf, done);
	if (n < 0) {
		perror("write /dev/sweetmhi");
		close(out);
		free(buf);
		return 1;
	}
	close(out);
	free(buf);
	if ((size_t)n != done) {
		fprintf(stderr, "short BHI write: %zd of %zu bytes\n", n, done);
		return 1;
	}
	printf("submitted %zu-byte SBL image to MHI BHI\n", done);
	return 0;
}
