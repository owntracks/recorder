/*
 * Check that cached timezone lookups return the same as uncached ones. Build
 * and run with `make check`; the optional argument is the path to the database.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "zonedetect.h"

static ZoneDetect *zdb;
static int failures;
static int fail_lookups;

/* Lets the cache's lookups fail, which is why it's included and not linked */
static char *lookup(const ZoneDetect *library, double lat, double lon)
{
	return fail_lookups ? NULL : ZDHelperSimpleLookupString(library, lat, lon);
}

#define ZDHelperSimpleLookupString lookup
#include "../tzcache.c"
#undef ZDHelperSimpleLookupString

static double rnd(double lo, double hi)
{
	return lo + (hi - lo) * rand() / RAND_MAX;
}

static void check(double lat, double lon)
{
	char *want = ZDHelperSimpleLookupString(zdb, lat, lon);
	const char *got = tzcache_lookup(zdb, lat, lon);

	if (strcmp(want ? want : "-", got ? got : "-") != 0) {
		printf("FAIL: %f,%f is %s, expected %s\n", lat, lon,
			got ? got : "-", want ? want : "-");
		failures++;
	}
	ZDHelperSimpleLookupStringFree(want);
}

/* Cross a border in steps smaller than a cell, so that neighbours are cached */
static void check_border(double lat, double lon)
{
	int y, x;

	for (y = 0; y < 8; y++)
		for (x = 0; x < 40; x++)
			check(lat + y * 0.002, lon + (x - 20) * 0.002);
}

/* Cells which only differ in one coordinate have to share slots at some point */
static void check_collisions(void)
{
	int i;

	for (i = 0; i < 700; i++)
		check(48.0, -179.0 + i * 0.51);
	for (i = 0; i < 700; i++)
		check(-60.0 + i * 0.19, 15.0);
}

/* A failed lookup must not be remembered */
static void check_failure(double lat, double lon)
{
	fail_lookups = 1;
	if (tzcache_lookup(zdb, lat, lon) != NULL) {
		printf("FAIL: %f,%f was cached before\n", lat, lon);
		failures++;
	}
	fail_lookups = 0;
	check(lat, lon);
}

/* 1000 lookups of the same position have to be faster than 100 uncached ones */
static void check_hits(void)
{
	clock_t start, uncached, cached;
	int i;

	start = clock();
	for (i = 0; i < 100; i++)
		ZDHelperSimpleLookupStringFree(ZDHelperSimpleLookupString(zdb, 52.5, 13.4));
	uncached = clock() - start;

	start = clock();
	for (i = 0; i < 1000; i++)
		tzcache_lookup(zdb, 52.5, 13.4);
	cached = clock() - start;

	if (cached >= uncached) {
		printf("FAIL: repeated lookups are not cached\n");
		failures++;
	}
}

int main(int argc, char **argv)
{
	const char *path = argc > 1 ? argv[1] : "contrib/tzdatadb/timezone16.bin";
	int i;

	if ((zdb = ZDOpenDatabase(path)) == NULL) {
		printf("FAIL: cannot open %s\n", path);
		return 1;
	}

	check_failure(52.5, 13.4);
	check_border(52.340, 14.555);	/* Berlin - Warsaw */
	check_border(47.560, 7.590);	/* Paris - Berlin - Zurich */
	check_border(32.540, -114.75);	/* US - Mexico */
	check_collisions();
	for (i = 0; i < 100; i++) {
		double lat = rnd(-90, 90), lon = rnd(-180, 180);

		check(lat, lon);
		check(-lat, lon);
		check(lat, -lon);
	}
	check_hits();

	ZDCloseDatabase(zdb);

	if (failures == 0)
		printf("ok\n");
	return failures != 0;
}
