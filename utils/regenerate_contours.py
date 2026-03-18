#!/usr/bin/env python3
"""Regenerate contour and urban area binary files with lower simplification tolerance."""

import struct
import os
import numpy as np
import matplotlib
matplotlib.use('Agg')
import matplotlib.pyplot as plt


SRTM_CACHE = "/Users/Giacomo.Clemente/Developer/focacciablues-cardputer/utils/srtm_cache"
MAPS_DIR = "/Users/Giacomo.Clemente/Developer/focacciablues-cardputer/sdcard/cardputer-sos/maps"


def simplify_line(coords, tolerance):
    """Douglas-Peucker line simplification (iterative to avoid stack overflow)."""
    if len(coords) <= 2:
        return coords

    pts = np.array(coords, dtype=np.float64)
    n = len(pts)

    # Handle closed rings: if first ~= last, split at farthest point first
    if n > 3 and np.linalg.norm(pts[0] - pts[-1]) < 1e-12:
        dists = np.linalg.norm(pts[1:-1] - pts[0], axis=1)
        split = np.argmax(dists) + 1
        half1 = simplify_line(pts[:split + 1].tolist(), tolerance)
        half2 = simplify_line(pts[split:].tolist(), tolerance)
        return half1[:-1] + half2

    # Iterative Douglas-Peucker
    keep = np.zeros(n, dtype=bool)
    keep[0] = True
    keep[-1] = True

    stack = [(0, n - 1)]
    while stack:
        start_idx, end_idx = stack.pop()
        if end_idx - start_idx < 2:
            continue

        s = pts[start_idx]
        e = pts[end_idx]
        line_vec = e - s
        line_len = np.linalg.norm(line_vec)

        if line_len < 1e-12:
            # Degenerate segment - keep midpoint
            mid = (start_idx + end_idx) // 2
            keep[mid] = True
            continue

        line_unit = line_vec / line_len

        # Vectorized distance computation for all interior points
        interior = pts[start_idx + 1:end_idx]
        vecs = interior - s
        projs = np.dot(vecs, line_unit)
        projs = np.clip(projs, 0, line_len)
        closest = s + np.outer(projs, line_unit)
        dists = np.linalg.norm(interior - closest, axis=1)

        max_idx_rel = np.argmax(dists)
        max_dist = dists[max_idx_rel]

        if max_dist > tolerance:
            abs_idx = start_idx + 1 + max_idx_rel
            keep[abs_idx] = True
            stack.append((start_idx, abs_idx))
            stack.append((abs_idx, end_idx))

    return [coords[i] for i in range(n) if keep[i]]


def pack_val(v):
    """Pack a value as little-endian uint16."""
    return struct.pack('<H', int(v) & 0xFFFF)


def write_contour_bin(output_path, contour_segments, bbox):
    """Write contour data in the binary format."""
    with open(output_path, 'wb') as f:
        # Bbox header
        f.write(pack_val(0x7FFE))
        f.write(pack_val(int(bbox[0] * 100)))  # minLat*100
        f.write(pack_val(int(bbox[1] * 100)))  # maxLat*100
        f.write(pack_val(int(bbox[2] * 100)))  # minLon*100
        f.write(pack_val(int(bbox[3] * 100)))  # maxLon*100

        for seg in contour_segments:
            for lat, lon in seg:
                f.write(pack_val(int(round(lat * 100))))
                f.write(pack_val(int(round(lon * 100))))
            # Segment break
            f.write(pack_val(0x7FFF))

        # End marker
        f.write(pack_val(0x7FFF))
        f.write(pack_val(0x7FFF))


def load_srtm_mosaic(lat_range, lon_range):
    """Load and mosaic SRTM tiles into a single array with lat/lon grids."""
    lat_min, lat_max = lat_range
    lon_min, lon_max = lon_range

    # SRTM tiles are 1201x1201 (1 arc-second, 1-degree tiles with overlap)
    n_lat = lat_max - lat_min
    n_lon = lon_max - lon_min

    # Each tile is 1201x1201 covering 1 degree, with 1-pixel overlap
    rows = n_lat * 1200 + 1
    cols = n_lon * 1200 + 1
    mosaic = np.zeros((rows, cols), dtype=np.float32)

    tiles_loaded = 0
    for lat in range(lat_min, lat_max):
        for lon in range(lon_min, lon_max):
            tile_name = f"N{lat:02d}E{lon:03d}.npy"
            tile_path = os.path.join(SRTM_CACHE, tile_name)
            if not os.path.exists(tile_path):
                print(f"  WARNING: Missing tile {tile_name}")
                continue

            tile = np.load(tile_path).astype(np.float32)
            # Handle void values
            tile[tile < -1000] = 0
            tile[tile > 9000] = 0

            # SRTM tiles: row 0 = north edge, row 1200 = south edge
            # We need to place them correctly
            r_start = (lat_max - lat - 1) * 1200
            c_start = (lon - lon_min) * 1200

            # Tile might be 1201x1201 or different sizes
            th, tw = tile.shape
            r_end = min(r_start + th, rows)
            c_end = min(c_start + tw, cols)
            actual_th = r_end - r_start
            actual_tw = c_end - c_start

            mosaic[r_start:r_end, c_start:c_end] = tile[:actual_th, :actual_tw]
            tiles_loaded += 1

    print(f"  Loaded {tiles_loaded} tiles, mosaic shape: {mosaic.shape}")

    # Create lat/lon grids
    lats = np.linspace(lat_max, lat_min, rows)
    lons = np.linspace(lon_min, lon_max, cols)

    return mosaic, lats, lons


def generate_contours(mosaic, lats, lons, interval, tolerance, min_segment_len):
    """Generate contour lines from elevation mosaic."""
    # Determine contour levels
    elev_min = mosaic[mosaic > 0].min() if np.any(mosaic > 0) else 0
    elev_max = mosaic.max()
    levels = np.arange(
        int(elev_min / interval) * interval,
        elev_max + interval,
        interval
    )
    levels = levels[levels > 0]  # Skip sea level

    print(f"  Elevation range: {elev_min:.0f} - {elev_max:.0f}m")
    print(f"  Generating {len(levels)} contour levels ({levels[0]:.0f} - {levels[-1]:.0f}m)")

    lon_grid, lat_grid = np.meshgrid(lons, lats)

    fig, ax = plt.subplots(1, 1)
    cs = ax.contour(lon_grid, lat_grid, mosaic, levels=levels)
    plt.close(fig)

    segments = []
    total_raw = 0
    total_simplified = 0

    # allsegs is a list (per level) of lists of Nx2 arrays
    for level_segs in cs.allsegs:
        for seg_verts in level_segs:
            if len(seg_verts) < 2:
                continue

            total_raw += len(seg_verts)

            # seg_verts is Nx2 array of (lon, lat)
            coords = [(v[1], v[0]) for v in seg_verts]  # lat, lon

            # Simplify with tolerance (in degrees * 100 space)
            # tolerance is in units of 0.01 degree
            simplified = simplify_line(coords, tolerance / 100.0)

            if len(simplified) >= min_segment_len:
                segments.append(simplified)
                total_simplified += len(simplified)

    print(f"  Raw points: {total_raw}, Simplified: {total_simplified}, Segments: {len(segments)}")
    return segments


def generate_contour_file(name, output_path, lat_range, lon_range, interval, tolerance, min_segment_len):
    """Full pipeline to generate a contour binary file."""
    print(f"\n=== Generating {name} contours ===")
    print(f"  Region: lat {lat_range}, lon {lon_range}")
    print(f"  Interval: {interval}m, Tolerance: {tolerance}, Min segment: {min_segment_len} pts")

    mosaic, lats, lons = load_srtm_mosaic(lat_range, lon_range)
    segments = generate_contours(mosaic, lats, lons, interval, tolerance, min_segment_len)

    bbox = (lat_range[0], lat_range[1], lon_range[0], lon_range[1])  # minLat, maxLat, minLon, maxLon
    write_contour_bin(output_path, segments, bbox)

    size = os.path.getsize(output_path)
    print(f"  Output: {output_path}")
    print(f"  File size: {size:,} bytes ({size/1024:.1f} KB)")


def generate_urban_bin(shapefile_path, output_path, tolerance):
    """Generate urban areas binary file from shapefile."""
    print(f"\n=== Generating urban areas ===")
    print(f"  Shapefile: {shapefile_path}")
    print(f"  Tolerance: {tolerance}")

    try:
        import shapefile
    except ImportError:
        print("  pyshp not installed, trying to install...")
        import subprocess
        subprocess.check_call(["pip", "install", "pyshp"])
        import shapefile

    sf = shapefile.Reader(shapefile_path)
    print(f"  Records: {len(sf)}")

    segments = []
    total_raw = 0
    total_simplified = 0

    for shape in sf.iterShapes():
        if shape.shapeType not in (3, 5):  # Polyline or Polygon
            continue

        parts = list(shape.parts) + [len(shape.points)]
        for i in range(len(parts) - 1):
            pts = shape.points[parts[i]:parts[i + 1]]
            if len(pts) < 2:
                continue

            total_raw += len(pts)

            # Points are (lon, lat), convert to (lat, lon)
            coords = [(p[1], p[0]) for p in pts]

            simplified = simplify_line(coords, tolerance / 100.0)

            if len(simplified) >= 3:  # Polygons need at least 3 points
                segments.append(simplified)
                total_simplified += len(simplified)

    print(f"  Raw points: {total_raw}, Simplified: {total_simplified}, Segments: {len(segments)}")

    # Compute global bbox
    all_lats = [p[0] for seg in segments for p in seg]
    all_lons = [p[1] for seg in segments for p in seg]

    if not all_lats:
        print("  WARNING: No urban segments generated!")
        return

    bbox = (min(all_lats), max(all_lats), min(all_lons), max(all_lons))
    write_contour_bin(output_path, segments, bbox)

    size = os.path.getsize(output_path)
    print(f"  Output: {output_path}")
    print(f"  File size: {size:,} bytes ({size/1024:.1f} KB)")


if __name__ == "__main__":
    import sys
    sys.setrecursionlimit(50000)  # For Douglas-Peucker on large contours

    os.makedirs(MAPS_DIR, exist_ok=True)

    # 1. Alps contours: N44-N47, E005-E016
    generate_contour_file(
        name="Alps",
        output_path=os.path.join(MAPS_DIR, "contours_alps.bin"),
        lat_range=(44, 48),   # N44 through N47 means tiles from 44 to 47, covering up to 48
        lon_range=(5, 17),    # E005 through E016 means tiles from 5 to 16, covering up to 17
        interval=200,
        tolerance=0.3,
        min_segment_len=5,
    )

    # 2. Fan Si Pan contours: N21-N22, E103-E104
    generate_contour_file(
        name="Fan Si Pan",
        output_path=os.path.join(MAPS_DIR, "contours_fansipan.bin"),
        lat_range=(21, 23),   # N21 through N22
        lon_range=(103, 105), # E103 through E104
        interval=100,
        tolerance=0.3,
        min_segment_len=5,
    )

    # 3. Urban areas
    urban_shp = "/tmp/ne_urban/ne_10m_urban_areas.shp"
    if os.path.exists(urban_shp):
        generate_urban_bin(
            shapefile_path=urban_shp,
            output_path=os.path.join(MAPS_DIR, "urban.bin"),
            tolerance=0.5,
        )
    else:
        print(f"\n  WARNING: Urban shapefile not found at {urban_shp}")

    print("\n=== Done ===")
    # Print summary of all files
    print("\nFinal file sizes:")
    for fname in ["contours_alps.bin", "contours_fansipan.bin", "urban.bin"]:
        fpath = os.path.join(MAPS_DIR, fname)
        if os.path.exists(fpath):
            size = os.path.getsize(fpath)
            print(f"  {fname}: {size:,} bytes ({size/1024:.1f} KB)")
        else:
            print(f"  {fname}: NOT GENERATED")
