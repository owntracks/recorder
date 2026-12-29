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

#ifndef TZCACHE_H_INCLUDED
# define TZCACHE_H_INCLUDED

#include "zonedetect.h"

/*
 * Return the name of the timezone at lat, lon or NULL if there is none. The
 * string is valid until the next call and must not be freed. The cache does not
 * know which database a result is from, so always use the same one.
 */
const char *tzcache_lookup(const ZoneDetect *zdb, double lat, double lon);

#endif
