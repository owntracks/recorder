/*
 * Check that json_encode() emits doubles with the shortest representation
 * which reads back as the same value. Build and run with `make check`.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "json.h"

static int failures;

static void expect(double d, const char *want)
{
	JsonNode *n = json_mknumber(d);
	char *got = json_encode(n);

	if (strcmp(got, want) != 0) {
		printf("FAIL: %.17g encoded as %s, expected %s\n", d, got, want);
		failures++;
	}
	free(got);
	json_delete(n);
}

int main(void)
{
	expect(77032.6, "77032.6");
	expect(0.3, "0.3");
	expect(0.1, "0.1");
	expect(52.5200066, "52.5200066");
	expect(-13.4049540, "-13.404954");
	expect(1700000000, "1700000000");
	expect(0, "0");
	expect(0.1 + 0.2, "0.30000000000000004");
	expect(1.0 / 3.0, "0.3333333333333333");

	if (failures == 0)
		printf("ok\n");
	return failures != 0;
}
