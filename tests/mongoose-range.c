/*
 * Check that Range headers which don't fit the file are ignored or clamped.
 * Build and run with `make check`.
 */
#include <arpa/inet.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/wait.h>
#include <unistd.h>
#include "mongoose.h"

static int failures, port;

static int ev_handler(struct mg_connection *conn, enum mg_event ev)
{
	(void) conn;
	return ev == MG_AUTH ? MG_TRUE : MG_FALSE;
}

static void expect(const char *range, const char *want_range, const char *want_body)
{
	struct sockaddr_in sa = { .sin_family = AF_INET, .sin_port = htons(port) };
	char buf[2048], length[64], *body;
	size_t got = 0;
	ssize_t n;
	int s = socket(AF_INET, SOCK_STREAM, 0);

	sa.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
	if (connect(s, (struct sockaddr *) &sa, sizeof(sa)) != 0) {
		printf("FAIL: %s: cannot connect\n", range);
		failures++;
		close(s);
		return;
	}
	dprintf(s, "GET /data HTTP/1.0\r\nRange: %s\r\n\r\n", range);
	while (got < sizeof(buf) - 1 && (n = read(s, buf + got, sizeof(buf) - 1 - got)) > 0)
		got += n;
	buf[got] = 0;
	close(s);

	snprintf(length, sizeof(length), "Content-Length: %zu\r\n", strlen(want_body));
	body = strstr(buf, "\r\n\r\n");
	if (body == NULL || strcmp(body + 4, want_body) != 0 || strstr(buf, length) == NULL ||
	    strstr(buf, want_range ? want_range : " 200 OK\r\n") == NULL) {
		printf("FAIL: %s returned [%s]\n", range, buf);
		failures++;
	}
}

int main(void)
{
	char dir[] = "/tmp/mongoose-range-XXXXXX", file[64];
	struct mg_server *server = mg_create_server(NULL, ev_handler);
	const char *err;
	pid_t pid;
	FILE *fp;

	if (mkdtemp(dir) == NULL)
		return 1;
	snprintf(file, sizeof(file), "%s/data", dir);
	if ((fp = fopen(file, "w")) == NULL)
		return 1;
	fputs("0123456789", fp);
	fclose(fp);

	mg_set_option(server, "document_root", dir);
	for (port = 18083; port < 18183; port++) {
		char addr[32];

		snprintf(addr, sizeof(addr), "127.0.0.1:%d", port);
		if ((err = mg_set_option(server, "listening_port", addr)) == NULL)
			break;
	}
	if (err != NULL) {
		printf("FAIL: %s\n", err);
		failures++;
	} else if ((pid = fork()) == 0) {
		alarm(30);
		for (;;)
			mg_poll_server(server, 100);
	} else {
		mg_destroy_server(&server);
		expect("bytes=2-5", "Content-Range: bytes 2-5/10\r\n", "2345");
		expect("bytes=0-0", "Content-Range: bytes 0-0/10\r\n", "0");
		expect("bytes=7-", "Content-Range: bytes 7-9/10\r\n", "789");
		expect("bytes=8-10", "Content-Range: bytes 8-9/10\r\n", "89");
		expect("bytes=8-99", "Content-Range: bytes 8-9/10\r\n", "89");
		expect("bytes=7-2", NULL, "0123456789");
		expect("bytes=10-", NULL, "0123456789");
		expect("bytes=100-50", NULL, "0123456789");
		kill(pid, SIGTERM);
		waitpid(pid, NULL, 0);
	}
	unlink(file);
	rmdir(dir);

	if (failures == 0)
		printf("ok\n");
	return failures != 0;
}
