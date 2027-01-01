/*
 * Check that geo_linestring() has all locations, ordered by tst.
 * Build and run with `make check`.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "json.h"
#include "storage.h"

static int failures;

/* Use tst as lat and the position in `tsts' as lon */

static void expect(const char *tsts, const char *want)
{
	JsonNode *locs = json_mkarray(), *tst, *list = json_decode(tsts);
	JsonNode *line;
	char *got, err[256];
	int n = 0;

	json_foreach(tst, list) {
		JsonNode *o = json_mkobject();

		json_append_member(o, "tst", json_mknumber(tst->number_));
		json_append_member(o, "lat", json_mknumber(tst->number_));
		json_append_member(o, "lon", json_mknumber(n++));
		json_append_element(locs, o);
	}

	line = geo_linestring(locs);
	got = json_encode(json_find_member(json_find_member(line, "geometry"), "coordinates"));

	if (strcmp(got, want) != 0) {
		printf("FAIL: tst %s gives %s, expected %s\n", tsts, got, want);
		failures++;
	}
	if (!json_check(locs, err)) {
		printf("FAIL: tst %s leaves a broken array: %s\n", tsts, err);
		failures++;
	}
	free(got);
	json_delete(line);
	json_delete(locs);
	json_delete(list);
}

int main(void)
{
	expect("[]", "[]");
	expect("[1]", "[[0,1]]");
	expect("[1,2,3]", "[[0,1],[1,2],[2,3]]");
	expect("[3,2,1]", "[[2,1],[1,2],[0,3]]");
	expect("[4,5,1,2]", "[[2,1],[3,2],[0,4],[1,5]]");
	expect("[1,4,2,5]", "[[0,1],[2,2],[1,4],[3,5]]");
	expect("[2,1,2,1]", "[[1,1],[3,1],[0,2],[2,2]]");

	if (failures == 0)
		printf("ok\n");
	return failures != 0;
}
