#!/usr/bin/env python3
"""
Generate contour line binary files from SRTM elevation data for Cardputer SOS firmware.

Downloads SRTM HGT tiles, extracts contour lines at configurable intervals,
simplifies them with Douglas-Peucker, and outputs binary files in the same
format as the map data (little-endian int16_t):

    0x7FFE, minLat*100, maxLat*100, minLon*100, maxLon*100,  // bbox header
    lat*100, lon*100, lat*100, lon*100, ...,                  // coordinate pairs
    0x7FFF,                                                   // segment break
    ...
    0x7FFF, 0x7FFF                                            // end marker

Dependencies: numpy, matplotlib, requests

Usage:
    python generate_contours.py --region alps --interval 100 --output contours_alps.bin
    python generate_contours.py --region fansipan --interval 50 --output contours_fansipan.bin
    python generate_contours.py --lat-min 44 --lat-max 48 --lon-min 5 --lon-max 17 --output custom.bin
    python generate_contours.py --srtm-dir ./hgt_tiles --region alps --output contours.bin
"""

import argparse
import math
import os
import struct
import sys
import zipfile
from io import BytesIO

try:
    import numpy as np
except ImportError:
    print("ERROR: numpy is required. Install with: pip install numpy")
    sys.exit(1)

try:
    import matplotlib
    matplotlib.use('Agg')  # No display needed
    import matplotlib.pyplot as plt
except ImportError:
    print("ERROR: matplotlib is required. Install with: pip install matplotlib")
    sys.exit(1)

try:
    import requests
except ImportError:
    print("ERROR: requests is required. Install with: pip install requests")
    sys.exit(1)

# Coordinate scale (must match firmware's COORD_SCALE)
COORD_SCALE = 100

# Predefined regions
REGIONS = {
    "alps": {
        "name": "European Alps",
        "lat_min": 44.0, "lat_max": 48.0,
        "lon_min": 5.0,  "lon_max": 17.0,
    },
    "fansipan": {
        "name": "Fan Si Pan area, Vietnam",
        "lat_min": 21.5, "lat_max": 23.0,
        "lon_min": 103.0, "lon_max": 105.0,
    },
}

# SRTM tile dimensions (1 arc-second = 3601x3601 for SRTM1, 1201x1201 for SRTM3)
SRTM1_SIZE = 3601
SRTM3_SIZE = 1201


# ---------------------------------------------------------------------------
# SRTM tile handling
# ---------------------------------------------------------------------------

def tile_name(lat, lon):
    """Return the SRTM tile filename for a given integer lat/lon (SW corner)."""
    ns = "N" if lat >= 0 else "S"
    ew = "E" if lon >= 0 else "W"
    return f"{ns}{abs(lat):02d}{ew}{abs(lon):03d}.hgt"


def tiles_for_region(lat_min, lat_max, lon_min, lon_max):
    """List all tile names covering the region."""
    tiles = []
    for lat in range(int(math.floor(lat_min)), int(math.floor(lat_max)) + 1):
        for lon in range(int(math.floor(lon_min)), int(math.floor(lon_max)) + 1):
            tiles.append((lat, lon, tile_name(lat, lon)))
    return tiles


def load_hgt(filepath):
    """Load an HGT file and return the elevation array (north-up)."""
    file_size = os.path.getsize(filepath)
    if file_size == SRTM1_SIZE * SRTM1_SIZE * 2:
        dim = SRTM1_SIZE
    elif file_size == SRTM3_SIZE * SRTM3_SIZE * 2:
        dim = SRTM3_SIZE
    else:
        print(f"  WARNING: Unexpected HGT file size {file_size} for {filepath}, skipping")
        return None, 0
    data = np.fromfile(filepath, dtype=">i2")  # big-endian signed 16-bit
    data = data.reshape((dim, dim))
    # Replace void values (-32768) with 0
    data[data == -32768] = 0
    return data, dim


def find_hgt_file(srtm_dir, name):
    """Search for an HGT file in the SRTM directory, handling common packaging.

    Looks for:
      - name (e.g. N45E006.hgt)
      - name.zip containing the HGT
      - subdirectories
    """
    # Direct file
    direct = os.path.join(srtm_dir, name)
    if os.path.isfile(direct):
        return direct

    # Inside a zip
    zip_path = os.path.join(srtm_dir, name + ".zip")
    if os.path.isfile(zip_path):
        return _extract_from_zip(zip_path, name, srtm_dir)

    # Also check without extension in zip name
    zip_path2 = os.path.join(srtm_dir, name.replace(".hgt", "") + ".zip")
    if os.path.isfile(zip_path2):
        return _extract_from_zip(zip_path2, name, srtm_dir)

    # Subdirectory search (one level)
    for entry in os.listdir(srtm_dir):
        subdir = os.path.join(srtm_dir, entry)
        if os.path.isdir(subdir):
            candidate = os.path.join(subdir, name)
            if os.path.isfile(candidate):
                return candidate

    return None


def _extract_from_zip(zip_path, hgt_name, dest_dir):
    """Extract an HGT file from a zip archive."""
    try:
        with zipfile.ZipFile(zip_path, "r") as zf:
            # Find the HGT file inside
            for member in zf.namelist():
                if member.upper().endswith(".HGT"):
                    dest = os.path.join(dest_dir, os.path.basename(member))
                    if not os.path.isfile(dest):
                        print(f"    Extracting {member} from {os.path.basename(zip_path)}...")
                        zf.extract(member, dest_dir)
                        extracted = os.path.join(dest_dir, member)
                        if extracted != dest:
                            os.rename(extracted, dest)
                    return dest
    except (zipfile.BadZipFile, KeyError) as e:
        print(f"  WARNING: Failed to extract {zip_path}: {e}")
    return None


def download_tile_opentopography(lat, lon, srtm_dir):
    """Download a single SRTM tile from OpenTopography API (free, no login).

    Uses the Global SRTM 1-arc-second dataset.
    Note: OpenTopography has rate limits; be respectful.
    """
    name = tile_name(lat, lon)
    dest = os.path.join(srtm_dir, name)
    if os.path.isfile(dest):
        return dest

    # OpenTopography raster API for SRTM GL1
    south = lat
    north = lat + 1
    west = lon
    east = lon + 1

    url = (
        "https://portal.opentopography.org/API/globaldem"
        f"?demtype=SRTMGL1"
        f"&south={south}&north={north}&west={west}&east={east}"
        f"&outputFormat=HGT"
    )

    print(f"    Downloading {name} from OpenTopography...")
    try:
        resp = requests.get(url, timeout=120, stream=True)
        if resp.status_code == 200:
            content_type = resp.headers.get("Content-Type", "")
            # Check if we got actual data (not an error page)
            data = resp.content
            if len(data) > 1000:  # HGT files are ~25MB or ~2.8MB
                with open(dest, "wb") as f:
                    f.write(data)
                print(f"    Saved {name} ({len(data) / 1024 / 1024:.1f} MB)")
                return dest
            else:
                print(f"    WARNING: Response too small ({len(data)} bytes), tile may not exist")
        elif resp.status_code == 429:
            print(f"    WARNING: Rate limited by OpenTopography. Wait and retry, or download manually.")
        else:
            print(f"    WARNING: HTTP {resp.status_code} for {name}")
    except requests.exceptions.RequestException as e:
        print(f"    WARNING: Download failed for {name}: {e}")

    return None


def download_tile_viewfinder(lat, lon, srtm_dir):
    """Try to download from viewfinderpanoramas.org (free SRTM mirror, no login)."""
    name = tile_name(lat, lon)
    dest = os.path.join(srtm_dir, name)
    if os.path.isfile(dest):
        return dest

    # viewfinderpanoramas hosts tiles in zip files per 1-degree cell
    base_url = "http://viewfinderpanoramas.org/dem1"
    zip_name = name.replace(".hgt", ".zip")
    url = f"{base_url}/{zip_name}"

    print(f"    Downloading {name} from viewfinderpanoramas.org...")
    try:
        resp = requests.get(url, timeout=120)
        if resp.status_code == 200 and len(resp.content) > 1000:
            zip_dest = os.path.join(srtm_dir, zip_name)
            with open(zip_dest, "wb") as f:
                f.write(resp.content)
            result = _extract_from_zip(zip_dest, name, srtm_dir)
            if result:
                return result
    except requests.exceptions.RequestException as e:
        print(f"    WARNING: Download failed: {e}")

    return None


def acquire_tiles(lat_min, lat_max, lon_min, lon_max, srtm_dir, no_download=False):
    """Acquire all SRTM tiles for the region.

    Returns dict of (lat, lon) -> elevation_array.
    """
    tiles = tiles_for_region(lat_min, lat_max, lon_min, lon_max)
    print(f"Need {len(tiles)} SRTM tiles for region "
          f"lat [{lat_min}, {lat_max}], lon [{lon_min}, {lon_max}]")

    os.makedirs(srtm_dir, exist_ok=True)

    loaded = {}
    missing = []

    for lat, lon, name in tiles:
        # Try to find locally first
        path = find_hgt_file(srtm_dir, name)

        if path is None and not no_download:
            # Try downloading
            path = download_tile_opentopography(lat, lon, srtm_dir)
            if path is None:
                path = download_tile_viewfinder(lat, lon, srtm_dir)

        if path is not None:
            data, dim = load_hgt(path)
            if data is not None:
                loaded[(lat, lon)] = (data, dim)
                print(f"  Loaded {name} ({dim}x{dim})")
            else:
                missing.append(name)
        else:
            missing.append(name)

    if missing:
        print(f"\n  WARNING: {len(missing)} tiles not available: {', '.join(missing[:10])}")
        if len(missing) > 10:
            print(f"    ... and {len(missing) - 10} more")
        if not loaded:
            print("\nERROR: No tiles loaded. To get SRTM data:")
            print("  1. Download HGT files from https://dwtkns.com/srtm30m/ (visual tile picker)")
            print("  2. Or from https://e4ftl01.cr.usgs.gov/MEASURES/SRTMGL1.003/2000.02.11/")
            print("     (requires free NASA Earthdata login: https://urs.earthdata.nasa.gov/)")
            print("  3. Or install the 'elevation' package: pip install elevation")
            print("     Then: eio clip -o region.tif --bounds west south east north")
            print(f"  4. Place .hgt files in: {srtm_dir}")
            print(f"\n  Tiles needed:")
            for name in missing:
                print(f"    {name}")
            sys.exit(1)
        print("  Continuing with available tiles (gaps will appear in output).\n")

    return loaded


# ---------------------------------------------------------------------------
# Merge tiles into a single elevation grid
# ---------------------------------------------------------------------------

def merge_tiles(tile_data, lat_min, lat_max, lon_min, lon_max):
    """Merge loaded SRTM tiles into a single elevation grid covering the region.

    Returns (elevation_2d_array, lat_array, lon_array).
    """
    if not tile_data:
        return None, None, None

    # Determine resolution from first tile
    first_data, first_dim = next(iter(tile_data.values()))
    arc_seconds = 1 if first_dim == SRTM1_SIZE else 3
    step = arc_seconds / 3600.0  # degrees per pixel

    # Grid covering the requested region
    lat_pixels = int(round((lat_max - lat_min) / step)) + 1
    lon_pixels = int(round((lon_max - lon_min) / step)) + 1

    print(f"Merging into {lat_pixels} x {lon_pixels} grid "
          f"(step={step:.6f} deg, {arc_seconds}-arcsec)")

    grid = np.zeros((lat_pixels, lon_pixels), dtype=np.int16)

    for (tile_lat, tile_lon), (data, dim) in tile_data.items():
        # Tile covers [tile_lat, tile_lat+1] x [tile_lon, tile_lon+1]
        # Data is north-up: row 0 = tile_lat+1, row[-1] = tile_lat

        # Pixel coordinates in the merged grid
        row_start_in_grid = int(round((lat_max - (tile_lat + 1)) / step))
        col_start_in_grid = int(round((tile_lon - lon_min) / step))

        for r in range(dim):
            gr = row_start_in_grid + r
            if gr < 0 or gr >= lat_pixels:
                continue
            for c in range(dim):
                gc = col_start_in_grid + c
                if gc < 0 or gc >= lon_pixels:
                    continue
                grid[gr, gc] = data[r, c]

    # Build coordinate arrays (north-up: row 0 = lat_max)
    lats = np.linspace(lat_max, lat_min, lat_pixels)
    lons = np.linspace(lon_min, lon_max, lon_pixels)

    return grid, lats, lons


# ---------------------------------------------------------------------------
# Contour extraction
# ---------------------------------------------------------------------------

def extract_contours(grid, lats, lons, interval, min_elevation=0, max_elevation=9000):
    """Extract contour lines from the elevation grid.

    Uses matplotlib's contour engine to generate contour polylines.
    Returns list of (elevation, list_of_polylines) where each polyline
    is a list of (lat, lon) tuples.
    """
    levels = list(range(
        int(math.ceil(min_elevation / interval)) * interval,
        int(math.floor(max_elevation / interval)) * interval + interval,
        interval
    ))
    # Filter to levels that actually appear in data
    grid_min = int(np.min(grid[grid > 0])) if np.any(grid > 0) else 0
    grid_max = int(np.max(grid))
    levels = [l for l in levels if grid_min <= l <= grid_max]

    if not levels:
        print("  No contour levels found in elevation range.")
        return []

    print(f"  Elevation range in data: {grid_min}m - {grid_max}m")
    print(f"  Contour levels: {levels[0]}m to {levels[-1]}m "
          f"(every {interval}m, {len(levels)} levels)")

    # Use matplotlib contour generator directly (no plotting needed)
    # lons = x-axis, lats = y-axis (grid is north-up so lats are descending)
    lon_grid, lat_grid = np.meshgrid(lons, lats)

    # matplotlib.contour.QuadContourGenerator for fast extraction
    contour_set = plt.contour(lon_grid, lat_grid, grid.astype(float), levels=levels)
    plt.close()  # Don't display

    all_contours = []
    total_segments = 0

    for level_idx, level in enumerate(levels):
        collection = contour_set.collections[level_idx] if level_idx < len(contour_set.collections) else None
        if collection is None:
            continue

        segments = []
        for path in collection.get_paths():
            vertices = path.vertices  # (N, 2) array of (lon, lat)
            if len(vertices) < 2:
                continue
            # Convert to list of (lat, lon) tuples
            polyline = [(float(v[1]), float(v[0])) for v in vertices]
            segments.append(polyline)
            total_segments += 1

        if segments:
            all_contours.append((int(level), segments))

    print(f"  Extracted {total_segments} contour segments across {len(all_contours)} elevation levels")
    return all_contours


def extract_contours_fast(grid, lats, lons, interval, min_elevation=0, max_elevation=9000):
    """Alternative contour extraction that avoids deprecated collections API.

    Falls back to extract_contours if needed.
    """
    try:
        # Try the newer matplotlib API first
        levels = list(range(
            int(math.ceil(min_elevation / interval)) * interval,
            int(math.floor(max_elevation / interval)) * interval + interval,
            interval
        ))
        grid_min = int(np.min(grid[grid > 0])) if np.any(grid > 0) else 0
        grid_max = int(np.max(grid))
        levels = [l for l in levels if grid_min <= l <= grid_max]

        if not levels:
            print("  No contour levels found in elevation range.")
            return []

        print(f"  Elevation range in data: {grid_min}m - {grid_max}m")
        print(f"  Contour levels: {levels[0]}m to {levels[-1]}m "
              f"(every {interval}m, {len(levels)} levels)")

        lon_grid, lat_grid = np.meshgrid(lons, lats)
        cs = plt.contour(lon_grid, lat_grid, grid.astype(float), levels=levels)
        plt.close()

        all_contours = []
        total_segments = 0

        # Try allsegs (available in many matplotlib versions)
        if hasattr(cs, 'allsegs'):
            for level_idx, level in enumerate(levels):
                if level_idx >= len(cs.allsegs):
                    continue
                segments = []
                for seg_array in cs.allsegs[level_idx]:
                    if len(seg_array) < 2:
                        continue
                    polyline = [(float(v[1]), float(v[0])) for v in seg_array]
                    segments.append(polyline)
                    total_segments += 1
                if segments:
                    all_contours.append((int(level), segments))
        else:
            # Fall back to collections API
            for level_idx, level in enumerate(levels):
                if level_idx >= len(cs.collections):
                    continue
                collection = cs.collections[level_idx]
                segments = []
                for path in collection.get_paths():
                    vertices = path.vertices
                    if len(vertices) < 2:
                        continue
                    polyline = [(float(v[1]), float(v[0])) for v in vertices]
                    segments.append(polyline)
                    total_segments += 1
                if segments:
                    all_contours.append((int(level), segments))

        print(f"  Extracted {total_segments} contour segments "
              f"across {len(all_contours)} elevation levels")
        return all_contours

    except Exception as e:
        print(f"  Contour extraction error: {e}")
        print("  Falling back to basic extraction...")
        return extract_contours(grid, lats, lons, interval, min_elevation, max_elevation)


# ---------------------------------------------------------------------------
# Simplification
# ---------------------------------------------------------------------------

def point_line_distance(p, p1, p2):
    """Perpendicular distance from point p to line segment p1-p2."""
    dx = p2[0] - p1[0]
    dy = p2[1] - p1[1]
    denom = dx * dx + dy * dy
    if denom == 0:
        return math.sqrt((p[0] - p1[0]) ** 2 + (p[1] - p1[1]) ** 2)
    t = max(0.0, min(1.0, ((p[0] - p1[0]) * dx + (p[1] - p1[1]) * dy) / denom))
    proj_x = p1[0] + t * dx
    proj_y = p1[1] + t * dy
    return math.sqrt((p[0] - proj_x) ** 2 + (p[1] - proj_y) ** 2)


def douglas_peucker(points, tolerance):
    """Iterative Douglas-Peucker simplification (stack-based, no recursion limit)."""
    if len(points) <= 2:
        return points

    keep = [False] * len(points)
    keep[0] = True
    keep[-1] = True

    stack = [(0, len(points) - 1)]
    while stack:
        start, end = stack.pop()
        if end - start <= 1:
            continue

        dmax = 0.0
        idx = start
        p1 = points[start]
        p2 = points[end]

        for i in range(start + 1, end):
            d = point_line_distance(points[i], p1, p2)
            if d > dmax:
                dmax = d
                idx = i

        if dmax > tolerance:
            keep[idx] = True
            stack.append((start, idx))
            stack.append((idx, end))

    return [p for i, p in enumerate(points) if keep[i]]


# ---------------------------------------------------------------------------
# Binary encoding
# ---------------------------------------------------------------------------

def encode_contours_to_binary(all_contours, simplification_tolerance, min_segment_points=3):
    """Encode contour lines into binary format matching the map data format.

    Format (little-endian int16_t values):
        0x7FFE, minLat*100, maxLat*100, minLon*100, maxLon*100,  // bbox header
        lat*100, lon*100, lat*100, lon*100, ...,                  // coordinate pairs
        0x7FFF,                                                   // segment break
        ...
        0x7FFF, 0x7FFF                                            // end marker

    Returns bytes object.
    """
    values = []
    total_input_points = 0
    total_output_points = 0
    segments_written = 0
    segments_skipped = 0

    for elevation, segments in all_contours:
        for polyline in segments:
            total_input_points += len(polyline)

            if len(polyline) < 2:
                segments_skipped += 1
                continue

            # Convert to scaled integer coordinates
            scaled = []
            for lat, lon in polyline:
                lat_s = int(round(lat * COORD_SCALE))
                lon_s = int(round(lon * COORD_SCALE))
                # Clamp to int16 range, avoiding sentinel values
                lat_s = max(-32766, min(32766, lat_s))
                lon_s = max(-32766, min(32766, lon_s))
                scaled.append((lat_s, lon_s))

            # Remove consecutive duplicates
            deduped = [scaled[0]]
            for i in range(1, len(scaled)):
                if scaled[i] != scaled[i - 1]:
                    deduped.append(scaled[i])

            if len(deduped) < 2:
                segments_skipped += 1
                continue

            # Simplify
            if simplification_tolerance > 0 and len(deduped) > 2:
                simplified = douglas_peucker(deduped, simplification_tolerance)
            else:
                simplified = deduped

            if len(simplified) < min_segment_points:
                segments_skipped += 1
                continue

            # Calculate bounding box
            s_lats = [p[0] for p in simplified]
            s_lons = [p[1] for p in simplified]
            bbox = [min(s_lats), max(s_lats), min(s_lons), max(s_lons)]

            # Write bbox header
            values.append(0x7FFE)
            values.extend(bbox)

            # Write coordinate pairs
            for lat_s, lon_s in simplified:
                values.append(lat_s)
                values.append(lon_s)

            # Segment break
            values.append(0x7FFF)

            total_output_points += len(simplified)
            segments_written += 1

    # End marker
    values.append(0x7FFF)

    # Encode as little-endian int16_t
    binary_data = bytearray()
    for v in values:
        # Handle unsigned sentinel values
        if v > 32767:
            v_signed = v - 65536
        elif v < -32768:
            v_signed = -32768
        else:
            v_signed = v
        binary_data.extend(struct.pack("<h", v_signed))

    return (bytes(binary_data), total_input_points, total_output_points,
            segments_written, segments_skipped, len(values))


# ---------------------------------------------------------------------------
# Main
# ---------------------------------------------------------------------------

def main():
    parser = argparse.ArgumentParser(
        description="Generate contour line binary files from SRTM elevation data "
                    "for the Cardputer SOS firmware.",
        formatter_class=argparse.RawDescriptionHelpFormatter,
        epilog="""
Examples:
  %(prog)s --region alps --interval 100 --output ../sdcard/cardputer-sos/maps/contours_alps.bin
  %(prog)s --region fansipan --interval 50 --output ../sdcard/cardputer-sos/maps/contours_fansipan.bin
  %(prog)s --lat-min 44 --lat-max 48 --lon-min 5 --lon-max 17 --output contours.bin
  %(prog)s --srtm-dir ./hgt_tiles --region alps --output contours.bin

SRTM data sources (if tiles are not available locally):
  - Download from https://dwtkns.com/srtm30m/ (visual tile picker, Earthdata login)
  - Or from https://e4ftl01.cr.usgs.gov/MEASURES/SRTMGL1.003/2000.02.11/
  - Or use the 'elevation' package: pip install elevation
  - Script will auto-download from OpenTopography (no login, rate-limited)
""",
    )

    parser.add_argument("--region", choices=list(REGIONS.keys()),
                        help="Predefined region name")
    parser.add_argument("--lat-min", type=float, help="Minimum latitude")
    parser.add_argument("--lat-max", type=float, help="Maximum latitude")
    parser.add_argument("--lon-min", type=float, help="Minimum longitude")
    parser.add_argument("--lon-max", type=float, help="Maximum longitude")
    parser.add_argument("--interval", type=int, default=100,
                        help="Contour interval in meters (default: 100)")
    parser.add_argument("--simplification", type=float, default=1.0,
                        help="Douglas-Peucker simplification tolerance in scaled coords "
                             "(default: 1.0, i.e. 0.01 degrees). Use 0 for no simplification.")
    parser.add_argument("--min-points", type=int, default=3,
                        help="Minimum points per contour segment to keep (default: 3)")
    parser.add_argument("--srtm-dir", type=str, default=None,
                        help="Directory containing pre-downloaded HGT files")
    parser.add_argument("--no-download", action="store_true",
                        help="Do not attempt to download missing tiles")
    parser.add_argument("--output", "-o", type=str, required=True,
                        help="Output binary file path")

    args = parser.parse_args()

    # Resolve region bounds
    if args.region:
        region = REGIONS[args.region]
        lat_min = region["lat_min"]
        lat_max = region["lat_max"]
        lon_min = region["lon_min"]
        lon_max = region["lon_max"]
        region_name = region["name"]
        # Allow overrides
        if args.lat_min is not None:
            lat_min = args.lat_min
        if args.lat_max is not None:
            lat_max = args.lat_max
        if args.lon_min is not None:
            lon_min = args.lon_min
        if args.lon_max is not None:
            lon_max = args.lon_max
    elif all(v is not None for v in [args.lat_min, args.lat_max, args.lon_min, args.lon_max]):
        lat_min = args.lat_min
        lat_max = args.lat_max
        lon_min = args.lon_min
        lon_max = args.lon_max
        region_name = f"Custom ({lat_min}-{lat_max}N, {lon_min}-{lon_max}E)"
    else:
        parser.error("Specify --region or all of --lat-min, --lat-max, --lon-min, --lon-max")

    # Default SRTM directory
    if args.srtm_dir is None:
        script_dir = os.path.dirname(os.path.abspath(__file__))
        args.srtm_dir = os.path.join(script_dir, "srtm_cache")

    print("=" * 60)
    print("SRTM Contour Generator for Cardputer SOS Firmware")
    print("=" * 60)
    print(f"Region:          {region_name}")
    print(f"Bounds:          lat [{lat_min}, {lat_max}], lon [{lon_min}, {lon_max}]")
    print(f"Contour interval: {args.interval}m")
    print(f"Simplification:  {args.simplification} (scaled coords)")
    print(f"Min points:      {args.min_points}")
    print(f"SRTM directory:  {args.srtm_dir}")
    print(f"Output:          {args.output}")
    print()

    # Step 1: Acquire SRTM tiles
    print("--- Step 1: Acquiring SRTM tiles ---")
    tile_data = acquire_tiles(lat_min, lat_max, lon_min, lon_max,
                              args.srtm_dir, args.no_download)
    print(f"  Loaded {len(tile_data)} tiles\n")

    # Step 2: Merge tiles
    print("--- Step 2: Merging elevation data ---")
    grid, lats, lons = merge_tiles(tile_data, lat_min, lat_max, lon_min, lon_max)
    if grid is None:
        print("ERROR: No elevation data to process.")
        sys.exit(1)
    print(f"  Grid size: {grid.shape[0]} x {grid.shape[1]}")
    print(f"  Elevation range: {np.min(grid)}m - {np.max(grid)}m\n")

    # Step 3: Extract contours
    print("--- Step 3: Extracting contour lines ---")
    all_contours = extract_contours_fast(grid, lats, lons, args.interval)
    if not all_contours:
        print("ERROR: No contour lines generated.")
        sys.exit(1)
    print()

    # Step 4: Simplify and encode
    print("--- Step 4: Encoding to binary ---")
    (binary_data, in_pts, out_pts,
     segs_written, segs_skipped, total_values) = encode_contours_to_binary(
        all_contours, args.simplification, args.min_points
    )

    # Step 5: Write output
    print("--- Step 5: Writing output ---")
    os.makedirs(os.path.dirname(os.path.abspath(args.output)), exist_ok=True)
    with open(args.output, "wb") as f:
        f.write(binary_data)

    # Statistics
    file_size = len(binary_data)
    print()
    print("=" * 60)
    print("SUMMARY")
    print("=" * 60)
    print(f"  Region:            {region_name}")
    print(f"  Contour interval:  {args.interval}m")
    print(f"  Elevation levels:  {len(all_contours)}")
    print(f"  Input points:      {in_pts:,}")
    print(f"  Output points:     {out_pts:,}")
    print(f"  Segments written:  {segs_written:,}")
    print(f"  Segments skipped:  {segs_skipped:,} (too short)")
    print(f"  Total int16 values: {total_values:,}")
    print(f"  File size:         {file_size:,} bytes ({file_size / 1024:.1f} KB)")
    print(f"  Output file:       {os.path.abspath(args.output)}")
    print()
    print("Load this file on the Cardputer SD card and parse it")
    print("using the same format as borders.bin / states.bin.")
    print("Done!")


if __name__ == "__main__":
    main()
