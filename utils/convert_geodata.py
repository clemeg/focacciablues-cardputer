#!/usr/bin/env python3
"""
convert_geodata.py - Convert Natural Earth GeoJSON data to C++ PROGMEM arrays.

Reads Natural Earth GeoJSON files (coastlines, borders, states, rivers, lakes,
cities) and outputs a C++ header with int16_t PROGMEM arrays for ESP32 map
display.

Usage:
    python convert_geodata.py --input-dir ./natural_earth --output src/map_data.h
    python convert_geodata.py --generate-sample --output src/map_data.h

Dependencies:
    - json (stdlib)
    - shapely (optional, for faster simplification)
"""

import argparse
import json
import math
import os
import struct
import sys
from pathlib import Path

# ---------------------------------------------------------------------------
# Douglas-Peucker simplification (pure-Python fallback)
# ---------------------------------------------------------------------------

def _perpendicular_distance(point, line_start, line_end):
    """Return the perpendicular distance from *point* to the line
    defined by *line_start* -> *line_end*."""
    dx = line_end[0] - line_start[0]
    dy = line_end[1] - line_start[1]
    if dx == 0 and dy == 0:
        return math.hypot(point[0] - line_start[0], point[1] - line_start[1])
    t = ((point[0] - line_start[0]) * dx + (point[1] - line_start[1]) * dy) / (
        dx * dx + dy * dy
    )
    t = max(0.0, min(1.0, t))
    proj_x = line_start[0] + t * dx
    proj_y = line_start[1] + t * dy
    return math.hypot(point[0] - proj_x, point[1] - proj_y)


def douglas_peucker(coords, tolerance):
    """Simplify a polyline using the Douglas-Peucker algorithm.

    Parameters
    ----------
    coords : list of (lon, lat) tuples
    tolerance : float – maximum allowed deviation in degrees

    Returns
    -------
    list of (lon, lat) tuples
    """
    if len(coords) <= 2:
        return list(coords)

    max_dist = 0.0
    max_idx = 0
    for i in range(1, len(coords) - 1):
        d = _perpendicular_distance(coords[i], coords[0], coords[-1])
        if d > max_dist:
            max_dist = d
            max_idx = i

    if max_dist > tolerance:
        left = douglas_peucker(coords[: max_idx + 1], tolerance)
        right = douglas_peucker(coords[max_idx:], tolerance)
        return left[:-1] + right
    else:
        return [coords[0], coords[-1]]


# ---------------------------------------------------------------------------
# Try to use Shapely for simplification when available
# ---------------------------------------------------------------------------

_USE_SHAPELY = False
try:
    from shapely.geometry import LineString as _LineString

    _USE_SHAPELY = True
except ImportError:
    pass


def simplify_coords(coords, tolerance):
    """Simplify a coordinate list, using Shapely if available."""
    if len(coords) <= 2:
        return list(coords)

    if _USE_SHAPELY:
        ls = _LineString(coords)
        simplified = ls.simplify(tolerance, preserve_topology=False)
        return list(simplified.coords)

    return douglas_peucker(coords, tolerance)


# ---------------------------------------------------------------------------
# GeoJSON helpers
# ---------------------------------------------------------------------------

def extract_polylines(geojson, tolerance):
    """Extract and simplify polylines from a GeoJSON FeatureCollection or
    Geometry.  Returns a list of lists of (lon, lat) tuples."""
    lines = []

    def _collect(geometry):
        gtype = geometry.get("type", "")
        coords = geometry.get("coordinates", [])
        if gtype == "LineString":
            lines.append(coords)
        elif gtype == "MultiLineString":
            for part in coords:
                lines.append(part)
        elif gtype == "Polygon":
            for ring in coords:
                lines.append(ring)
        elif gtype == "MultiPolygon":
            for poly in coords:
                for ring in poly:
                    lines.append(ring)
        elif gtype == "GeometryCollection":
            for g in geometry.get("geometries", []):
                _collect(g)

    if "features" in geojson:
        for feature in geojson["features"]:
            geom = feature.get("geometry")
            if geom:
                _collect(geom)
    elif "type" in geojson:
        _collect(geojson)

    simplified = []
    for line in lines:
        pts = [(c[0], c[1]) for c in line]
        s = simplify_coords(pts, tolerance)
        if len(s) >= 2:
            simplified.append(s)
    return simplified


def extract_cities(geojson, max_cities=200):
    """Extract city points from a populated-places GeoJSON.

    Returns a list of dicts with keys: name, lat, lon.
    Cities are sorted by descending population (or rank) and capped at
    *max_cities*.
    """
    cities = []
    for feature in geojson.get("features", []):
        props = feature.get("properties", {})
        geom = feature.get("geometry", {})
        if geom.get("type") != "Point":
            continue
        coords = geom.get("coordinates", [0, 0])
        name = props.get("NAME", props.get("name", ""))
        pop = props.get("POP_MAX", props.get("pop_max", props.get("POP_EST", 0)))
        if not name:
            continue
        try:
            pop = int(pop)
        except (ValueError, TypeError):
            pop = 0
        cities.append({"name": name, "lon": coords[0], "lat": coords[1], "pop": pop})

    cities.sort(key=lambda c: c["pop"], reverse=True)
    return cities[:max_cities]


# ---------------------------------------------------------------------------
# Encode polylines to int16 PROGMEM format
# ---------------------------------------------------------------------------

def encode_polylines(polylines):
    """Encode a list of polylines into a flat int16_t array.

    Format per segment:
        count, minLon*100, minLat*100, maxLon*100, maxLat*100, lon0*100, lat0*100, ...

    The first entry of the whole array is total_entries (the count of remaining
    int16_t values).

    Returns (list_of_int16_values, total_point_count).
    """
    segments = []
    total_points = 0

    for line in polylines:
        lons = [p[0] for p in line]
        lats = [p[1] for p in line]
        min_lon = int(round(min(lons) * 100))
        min_lat = int(round(min(lats) * 100))
        max_lon = int(round(max(lons) * 100))
        max_lat = int(round(max(lats) * 100))

        seg = [len(line), min_lon, min_lat, max_lon, max_lat]
        for lon, lat in line:
            seg.append(int(round(lon * 100)))
            seg.append(int(round(lat * 100)))
        segments.append(seg)
        total_points += len(line)

    # Flatten
    body = []
    for seg in segments:
        body.extend(seg)

    # Prepend total_entries (count of remaining entries)
    result = [len(body)] + body
    return result, total_points


def clamp_int16(values):
    """Clamp values to int16_t range [-32768, 32767]."""
    return [max(-32768, min(32767, v)) for v in values]


# ---------------------------------------------------------------------------
# C++ code generation
# ---------------------------------------------------------------------------

def format_array(name, values, items_per_line=12):
    """Format a PROGMEM int16_t array as a C++ string."""
    values = clamp_int16(values)
    lines = []
    lines.append(
        f"static const int16_t {name}[] PROGMEM = {{"
    )
    for i in range(0, len(values), items_per_line):
        chunk = values[i : i + items_per_line]
        line = ", ".join(str(v) for v in chunk)
        if i + items_per_line < len(values):
            line += ","
        lines.append(f"    {line}")
    lines.append("};")
    lines.append(f"static const size_t {name}Size = sizeof({name}) / sizeof({name}[0]);")
    return "\n".join(lines)


def format_cities(cities):
    """Format the city list as a C++ struct array."""
    lines = []
    lines.append("struct CityEntry {")
    lines.append("    const char* name;")
    lines.append("    int16_t lat100;  // latitude * 100")
    lines.append("    int16_t lon100;  // longitude * 100")
    lines.append("};")
    lines.append("")
    lines.append(f"static const CityEntry cityList[] PROGMEM = {{")
    for city in cities:
        name = city["name"].replace('"', '\\"').replace("'", "\\'")
        lat100 = int(round(city["lat"] * 100))
        lon100 = int(round(city["lon"] * 100))
        lat100 = max(-32768, min(32767, lat100))
        lon100 = max(-32768, min(32767, lon100))
        lines.append(f'    {{"{name}", {lat100}, {lon100}}},')
    lines.append("};")
    lines.append(f"static const size_t cityListSize = {len(cities)};")
    return "\n".join(lines)


def generate_header(arrays, cities, stats_text):
    """Generate the complete map_data.h content."""
    parts = []
    parts.append("// map_data.h - Auto-generated by convert_geodata.py")
    parts.append("// Do not edit manually.")
    parts.append(f"//")
    for line in stats_text.split("\n"):
        parts.append(f"// {line}")
    parts.append("")
    parts.append("#pragma once")
    parts.append("#include <Arduino.h>")
    parts.append("#include <stdint.h>")
    parts.append("#include <stddef.h>")
    parts.append("")

    for name, values in arrays:
        parts.append(format_array(name, values))
        parts.append("")

    if cities:
        parts.append(format_cities(cities))
        parts.append("")

    return "\n".join(parts) + "\n"


# ---------------------------------------------------------------------------
# Sample world data (simplified major continent outlines)
# ---------------------------------------------------------------------------

def generate_sample_data():
    """Generate simplified continent outlines and major cities without any
    input files.  Useful for initial testing of the map display."""

    # Very rough continent outlines (lon, lat) - just enough to be recognisable
    # These are heavily simplified approximations.

    africa = [
        (-17, 15), (-12, 5), (10, 0), (12, -5), (20, -10), (35, -35),
        (30, -34), (18, -35), (15, -25), (12, -18), (10, -10), (9, 0),
        (5, 5), (-5, 5), (-8, 4), (-17, 8), (-17, 15),
    ]

    europe = [
        (-10, 36), (-9, 38), (-9, 43), (-2, 43), (3, 43), (5, 44),
        (7, 44), (10, 46), (12, 46), (13, 45), (16, 46), (20, 45),
        (23, 45), (26, 45), (28, 41), (30, 42), (32, 46), (34, 47),
        (40, 47), (42, 42), (40, 37), (36, 36), (30, 36), (25, 35),
        (20, 38), (15, 38), (12, 37), (5, 36), (0, 36), (-5, 36),
        (-10, 36),
    ]

    asia = [
        (30, 36), (35, 33), (40, 28), (45, 25), (50, 25), (55, 25),
        (60, 25), (65, 25), (68, 24), (72, 20), (75, 15), (78, 8),
        (80, 10), (85, 15), (90, 22), (95, 20), (100, 15), (105, 10),
        (110, 5), (115, 5), (120, 22), (122, 30), (125, 35), (130, 35),
        (135, 35), (140, 40), (142, 45), (135, 50), (130, 55), (135, 60),
        (140, 55), (145, 50), (150, 60), (155, 60), (160, 65), (170, 65),
        (180, 68), (180, 72), (170, 72), (160, 70), (140, 70), (120, 72),
        (100, 72), (80, 70), (70, 72), (60, 70), (50, 55), (40, 47),
        (34, 47), (32, 46), (30, 42), (28, 41), (30, 36),
    ]

    north_america = [
        (-170, 65), (-165, 60), (-150, 60), (-140, 60), (-130, 55),
        (-125, 50), (-125, 45), (-120, 35), (-115, 30), (-110, 25),
        (-105, 20), (-100, 18), (-95, 18), (-90, 20), (-85, 22),
        (-82, 22), (-80, 25), (-82, 30), (-90, 30), (-95, 30),
        (-97, 28), (-97, 32), (-95, 35), (-90, 35), (-85, 35),
        (-82, 35), (-80, 32), (-78, 35), (-75, 38), (-72, 42),
        (-70, 42), (-68, 45), (-65, 48), (-60, 47), (-55, 50),
        (-60, 55), (-65, 60), (-70, 65), (-75, 68), (-80, 70),
        (-90, 72), (-100, 72), (-120, 72), (-140, 70), (-155, 70),
        (-165, 68), (-170, 65),
    ]

    south_america = [
        (-80, 10), (-77, 8), (-72, 10), (-68, 12), (-63, 10),
        (-60, 8), (-55, 5), (-50, 0), (-48, -2), (-45, -5),
        (-42, -10), (-38, -12), (-35, -15), (-38, -20), (-42, -23),
        (-48, -28), (-50, -30), (-55, -35), (-60, -40), (-65, -45),
        (-68, -50), (-70, -55), (-72, -50), (-75, -45), (-75, -35),
        (-72, -30), (-70, -20), (-72, -15), (-75, -10), (-78, -5),
        (-80, 0), (-80, 5), (-80, 10),
    ]

    australia = [
        (115, -20), (120, -15), (130, -12), (135, -12), (140, -15),
        (145, -15), (150, -22), (153, -28), (150, -35), (148, -38),
        (145, -38), (140, -35), (137, -34), (135, -35), (130, -32),
        (125, -30), (120, -30), (115, -32), (114, -25), (115, -20),
    ]

    antarctica_coast = [
        (-180, -70), (-150, -72), (-120, -68), (-90, -72), (-60, -68),
        (-30, -70), (0, -70), (30, -68), (60, -70), (90, -68),
        (120, -70), (150, -68), (180, -70),
    ]

    coastlines = [
        africa, europe, asia, north_america, south_america, australia,
        antarctica_coast,
    ]

    # A few borders (very rough)
    borders = [
        # US-Canada (simplified)
        [(-125, 49), (-100, 49), (-95, 49), (-85, 46), (-82, 43), (-75, 45), (-68, 47)],
        # US-Mexico (simplified)
        [(-118, 32), (-110, 31), (-105, 30), (-100, 26), (-97, 26)],
    ]

    # Some major rivers (very rough)
    rivers = [
        # Nile
        [(31, 31), (32, 25), (33, 18), (33, 10), (32, 5), (32, 0)],
        # Amazon
        [(-50, -2), (-55, -3), (-60, -4), (-65, -5), (-70, -5), (-75, -5)],
        # Mississippi
        [(-90, 30), (-91, 35), (-90, 40), (-89, 43), (-92, 46)],
    ]

    # Simple lake outlines
    lakes = [
        # Great Lakes (very rough combined outline)
        [(-88, 42), (-86, 44), (-84, 46), (-82, 46), (-79, 44),
         (-80, 42), (-82, 41), (-84, 42), (-87, 42), (-88, 42)],
        # Lake Victoria
        [(32, -1), (34, -1), (34, -3), (32, -3), (32, -1)],
    ]

    # Major world cities
    cities = [
        {"name": "New York", "lat": 40.71, "lon": -74.01, "pop": 8300000},
        {"name": "London", "lat": 51.51, "lon": -0.13, "pop": 8900000},
        {"name": "Tokyo", "lat": 35.68, "lon": 139.69, "pop": 13900000},
        {"name": "Paris", "lat": 48.86, "lon": 2.35, "pop": 2200000},
        {"name": "Beijing", "lat": 39.90, "lon": 116.40, "pop": 21500000},
        {"name": "Sydney", "lat": -33.87, "lon": 151.21, "pop": 5300000},
        {"name": "Cairo", "lat": 30.04, "lon": 31.24, "pop": 9100000},
        {"name": "Mumbai", "lat": 19.08, "lon": 72.88, "pop": 12500000},
        {"name": "Sao Paulo", "lat": -23.55, "lon": -46.63, "pop": 12300000},
        {"name": "Moscow", "lat": 55.76, "lon": 37.62, "pop": 12500000},
        {"name": "Lagos", "lat": 6.52, "lon": 3.38, "pop": 14400000},
        {"name": "Shanghai", "lat": 31.23, "lon": 121.47, "pop": 24900000},
        {"name": "Istanbul", "lat": 41.01, "lon": 28.98, "pop": 15500000},
        {"name": "Buenos Aires", "lat": -34.60, "lon": -58.38, "pop": 3100000},
        {"name": "Mexico City", "lat": 19.43, "lon": -99.13, "pop": 8900000},
        {"name": "Rome", "lat": 41.90, "lon": 12.50, "pop": 2800000},
        {"name": "Berlin", "lat": 52.52, "lon": 13.40, "pop": 3600000},
        {"name": "Bangkok", "lat": 13.76, "lon": 100.50, "pop": 10700000},
        {"name": "Singapore", "lat": 1.35, "lon": 103.82, "pop": 5700000},
        {"name": "Dubai", "lat": 25.20, "lon": 55.27, "pop": 3400000},
        {"name": "Nairobi", "lat": -1.29, "lon": 36.82, "pop": 4700000},
        {"name": "Lima", "lat": -12.05, "lon": -77.04, "pop": 10400000},
        {"name": "Seoul", "lat": 37.57, "lon": 126.98, "pop": 9700000},
        {"name": "Jakarta", "lat": -6.21, "lon": 106.85, "pop": 10600000},
        {"name": "Cape Town", "lat": -33.93, "lon": 18.42, "pop": 4600000},
    ]

    return coastlines, borders, rivers, lakes, cities


# ---------------------------------------------------------------------------
# Layer loading from Natural Earth GeoJSON files
# ---------------------------------------------------------------------------

# Default tolerances (in degrees) per layer type
DEFAULT_TOLERANCES = {
    "coastlines": 0.1,
    "borders": 0.1,
    "states": 0.15,
    "rivers": 0.15,
    "lakes": 0.1,
}

# Filename patterns to search for in the input directory
FILE_PATTERNS = {
    "coastlines": ["ne_*_coastline*.geojson", "ne_*_coastline*.json",
                    "coastline*.geojson", "coastline*.json"],
    "borders": ["ne_*_admin_0_boundary*.geojson", "ne_*_admin_0_boundary*.json",
                "ne_*_admin-0*.geojson", "border*.geojson", "border*.json"],
    "states": ["ne_*_admin_1_states*.geojson", "ne_*_admin_1_states*.json",
               "ne_*_admin-1*.geojson", "state*.geojson", "state*.json"],
    "rivers": ["ne_*_rivers*.geojson", "ne_*_rivers*.json",
               "river*.geojson", "river*.json"],
    "lakes": ["ne_*_lakes*.geojson", "ne_*_lakes*.json",
              "lake*.geojson", "lake*.json"],
    "cities": ["ne_*_populated_places*.geojson", "ne_*_populated_places*.json",
               "cities*.geojson", "cities*.json", "places*.geojson"],
}


def find_file(input_dir, layer):
    """Search *input_dir* for a file matching one of the patterns for
    *layer*.  Returns the first match or None."""
    import fnmatch

    if not os.path.isdir(input_dir):
        return None

    entries = os.listdir(input_dir)
    for pattern in FILE_PATTERNS.get(layer, []):
        for entry in entries:
            if fnmatch.fnmatch(entry.lower(), pattern.lower()):
                return os.path.join(input_dir, entry)
    return None


def load_geojson(filepath):
    """Load and return a parsed GeoJSON file."""
    with open(filepath, "r", encoding="utf-8") as f:
        return json.load(f)


# ---------------------------------------------------------------------------
# Main
# ---------------------------------------------------------------------------

def main():
    parser = argparse.ArgumentParser(
        description="Convert Natural Earth GeoJSON data to C++ PROGMEM arrays."
    )
    parser.add_argument(
        "--input-dir", "-i",
        default="natural_earth",
        help="Directory containing Natural Earth GeoJSON files (default: natural_earth)",
    )
    parser.add_argument(
        "--output", "-o",
        default="src/map_data.h",
        help="Output C++ header file (default: src/map_data.h)",
    )
    parser.add_argument(
        "--generate-sample",
        action="store_true",
        help="Generate a basic world map from built-in sample data (no input files needed)",
    )
    parser.add_argument(
        "--tolerance-coastlines", type=float, default=None,
        help=f"Simplification tolerance for coastlines (default: {DEFAULT_TOLERANCES['coastlines']})",
    )
    parser.add_argument(
        "--tolerance-borders", type=float, default=None,
        help=f"Simplification tolerance for borders (default: {DEFAULT_TOLERANCES['borders']})",
    )
    parser.add_argument(
        "--tolerance-states", type=float, default=None,
        help=f"Simplification tolerance for states (default: {DEFAULT_TOLERANCES['states']})",
    )
    parser.add_argument(
        "--tolerance-rivers", type=float, default=None,
        help=f"Simplification tolerance for rivers (default: {DEFAULT_TOLERANCES['rivers']})",
    )
    parser.add_argument(
        "--tolerance-lakes", type=float, default=None,
        help=f"Simplification tolerance for lakes (default: {DEFAULT_TOLERANCES['lakes']})",
    )
    parser.add_argument(
        "--max-cities", type=int, default=200,
        help="Maximum number of cities to include (default: 200)",
    )

    args = parser.parse_args()

    tolerances = dict(DEFAULT_TOLERANCES)
    for layer in DEFAULT_TOLERANCES:
        override = getattr(args, f"tolerance_{layer}", None)
        if override is not None:
            tolerances[layer] = override

    print(f"Simplification engine: {'Shapely' if _USE_SHAPELY else 'built-in Douglas-Peucker'}")
    print()

    # Collect polylines per layer and cities
    layer_polylines = {
        "coastlines": [],
        "borders": [],
        "states": [],
        "rivers": [],
        "lakes": [],
    }
    cities = []

    if args.generate_sample:
        print("Generating sample world map data (built-in)...")
        coast, bord, riv, lak, cit = generate_sample_data()
        layer_polylines["coastlines"] = coast
        layer_polylines["borders"] = bord
        layer_polylines["rivers"] = riv
        layer_polylines["lakes"] = lak
        cities = cit
        print(f"  Coastline segments: {len(coast)}")
        print(f"  Border segments:    {len(bord)}")
        print(f"  River segments:     {len(riv)}")
        print(f"  Lake segments:      {len(lak)}")
        print(f"  Cities:             {len(cit)}")
        print()
    else:
        input_dir = args.input_dir
        print(f"Input directory: {input_dir}")
        print()

        for layer in ["coastlines", "borders", "states", "rivers", "lakes"]:
            filepath = find_file(input_dir, layer)
            if filepath:
                print(f"Loading {layer}: {filepath}")
                geojson = load_geojson(filepath)
                polylines = extract_polylines(geojson, tolerances[layer])
                layer_polylines[layer] = polylines
                total_pts = sum(len(p) for p in polylines)
                print(f"  {len(polylines)} segments, {total_pts} points (tolerance={tolerances[layer]})")
            else:
                print(f"Skipping {layer}: no matching file found in {input_dir}")

        # Cities
        filepath = find_file(input_dir, "cities")
        if filepath:
            print(f"Loading cities: {filepath}")
            geojson = load_geojson(filepath)
            cities = extract_cities(geojson, max_cities=args.max_cities)
            print(f"  {len(cities)} cities loaded")
        else:
            print(f"Skipping cities: no matching file found in {input_dir}")

        print()

    # Encode all layers
    array_names = {
        "coastlines": "coastData",
        "borders": "borderData",
        "states": "stateData",
        "rivers": "riverData",
        "lakes": "lakeData",
    }

    arrays = []
    stats_lines = []
    total_flash = 0

    for layer in ["coastlines", "borders", "states", "rivers", "lakes"]:
        polylines = layer_polylines[layer]
        if not polylines:
            # Write an empty array
            values = [0]
            point_count = 0
        else:
            values, point_count = encode_polylines(polylines)

        name = array_names[layer]
        arrays.append((name, values))
        flash_bytes = len(values) * 2  # int16_t = 2 bytes
        total_flash += flash_bytes
        stat = f"{name}: {len(polylines)} segments, {point_count} points, {flash_bytes} bytes"
        stats_lines.append(stat)
        print(f"  {stat}")

    # City flash estimate
    if cities:
        # Rough estimate: name pointer (4) + lat (2) + lon (2) = 8 bytes per entry
        # plus average name length ~10 bytes
        city_flash = len(cities) * 8 + sum(len(c["name"]) + 1 for c in cities)
        total_flash += city_flash
        stat = f"cityList: {len(cities)} cities, ~{city_flash} bytes"
        stats_lines.append(stat)
        print(f"  {stat}")

    stats_lines.append(f"Total estimated flash: {total_flash} bytes ({total_flash / 1024:.1f} KB)")
    print()
    print(f"Total estimated flash usage: {total_flash} bytes ({total_flash / 1024:.1f} KB)")

    stats_text = "\n".join(stats_lines)

    # Generate header
    header = generate_header(arrays, cities, stats_text)

    # Write output
    output_path = Path(args.output)
    output_path.parent.mkdir(parents=True, exist_ok=True)
    output_path.write_text(header, encoding="utf-8")

    print(f"\nWrote {output_path} ({len(header)} bytes)")
    print("Done.")


if __name__ == "__main__":
    main()
