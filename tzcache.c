/*
 * OwnTracks Recorder
 * Copyright (C) 2015-2025 Jan-Piet Mens <jpmens@gmail.com>
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License
 * as published by the Free Software Foundation; either version 2
 * of the License, or (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston, MA  02110-1301, USA.
 */

#include <stdlib.h>
#include <string.h>
#include "tzcache.h"

/*
 * Looking up a timezone means walking all polygons around a position, which
 * is far too slow to do for each of the thousands of locations in a typical
 * API response. ZoneDetect rounds positions to the resolution of its database
 * (about 300 x 600 m for timezone16.bin) though, and most locations are in a
 * cell we have already seen, so remember the results by cell. That is exact:
 * a cached result is always the same as that of a new lookup.
 */

#define TZCACHE_SIZE 8192		/* must be a power of two */

static struct tzcache_entry {
	int used;
	int32_t lat;
	int32_t lon;
	char *tzname;
} cache[TZCACHE_SIZE];

const char *tzcache_lookup(const ZoneDetect *zdb, double lat, double lon)
{
	struct tzcache_entry *e;
	int32_t clat, clon;
	uint32_t hash;

	ZDGetCell(zdb, lat, lon, &clat, &clon);

	hash = (uint32_t)clat * 73856093u ^ (uint32_t)clon * 19349663u;
	hash ^= hash >> 16;
	e = &cache[hash & (TZCACHE_SIZE - 1)];

	if (!e->used || e->lat != clat || e->lon != clon) {
		free(e->tzname);
		e->tzname = ZDHelperSimpleLookupString(zdb, lat, lon);
		e->lat = clat;
		e->lon = clon;
		/* NULL may also be a temporary failure, so try again next time */
		e->used = (e->tzname != NULL);
	}

	return (e->tzname);
}
