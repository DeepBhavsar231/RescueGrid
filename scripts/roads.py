#!/usr/bin/env python3
"""roads.py - download a real Bengaluru road network (OpenStreetMap via OSMnx) and write
data/nodes.csv and data/edges.csv. This is the ONLY Python in the project: it contains no algorithms,
it just fetches and flattens map data. The C engine builds its own graph from these two files.

Curved roads: OSM stores bends as edge geometry. We turn every bend point into an extra node, so routes
drawn from the CSV follow the real road shape. Roads are written as two-way (see README)."""
import argparse, csv, math, os, sys

CENTER = (12.9750, 77.6240)   # between MG Road (12.976, 77.607) and Indiranagar (12.978, 77.641)
RADIUS_M = 2500               # ~5 km wide box

def haversine(a, b):
    """metres between (lat, lon) points a and b"""
    R = 6371008.8
    p1, p2 = math.radians(a[0]), math.radians(b[0])
    dp, dl = p2 - p1, math.radians(b[1] - a[1])
    h = math.sin(dp / 2) ** 2 + math.cos(p1) * math.cos(p2) * math.sin(dl / 2) ** 2
    return 2 * R * math.asin(math.sqrt(h))

def expand_edge(u_pos, v_pos, geom_lonlat, total_time_s):
    """Split one OSM edge into per-bend segments.
    u_pos/v_pos = (lat, lon) of the end nodes; geom_lonlat = [(lon, lat), ...] or None.
    Returns (bends, segments): bends = [(lat, lon)] strictly between u and v;
    segments = [(dist_m, time_s)] one per consecutive pair (len(bends)+1 items)."""
    pts = [u_pos]
    if geom_lonlat:
        g = [(la, lo) for lo, la in geom_lonlat]
        if haversine(g[0], u_pos) > haversine(g[-1], u_pos):   # geometry stored in the opposite direction
            g.reverse()
        pts += g[1:-1]
    pts.append(v_pos)
    dists = [haversine(pts[i], pts[i + 1]) for i in range(len(pts) - 1)]
    total = sum(dists)
    if total <= 0:
        return [], [(0.0, total_time_s)]
    return pts[1:-1], [(d, total_time_s * d / total) for d in dists]

def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--lat", type=float, default=CENTER[0]); ap.add_argument("--lon", type=float, default=CENTER[1])
    ap.add_argument("--radius", type=int, default=RADIUS_M)
    ap.add_argument("--out", default=os.path.join(os.path.dirname(__file__), "..", "data"))
    a = ap.parse_args()
    try:
        import osmnx as ox
    except ImportError:
        sys.exit("ERROR: osmnx is not installed. Run scripts/setup.sh (it creates a venv and installs it).")
    print(f"Downloading drivable roads within {a.radius} m of ({a.lat}, {a.lon}) from OpenStreetMap ...")
    try:
        G = ox.graph_from_point((a.lat, a.lon), dist=a.radius, network_type="drive", simplify=True)
    except Exception as e:
        sys.exit(f"ERROR: could not download OpenStreetMap data: {e}\nCheck your internet connection and try again. "
                 "No synthetic data has been substituted.")
    routing = getattr(ox, "routing", ox)          # osmnx 2.x moved these helpers
    G = routing.add_edge_speeds(G); G = routing.add_edge_travel_times(G)

    pos = {n: (d["y"], d["x"]) for n, d in G.nodes(data=True)}
    nodes, edges, seen, next_id = dict(pos), [], set(), 10**12   # synthetic ids for bend points start at 1e12
    for u, v, d in G.edges(data=True):
        geom = list(d["geometry"].coords) if "geometry" in d else None
        bends, segs = expand_edge(pos[u], pos[v], geom, d.get("travel_time", 0.0))
        chain = [u]
        for b in bends:
            nodes[next_id] = b; chain.append(next_id); next_id += 1
        chain.append(v)
        for i, (dist, t) in enumerate(segs):
            p, q = chain[i], chain[i + 1]
            key = (min(p, q), max(p, q))
            if p == q or key in seen: continue       # two-way roads appear once
            seen.add(key); edges.append((p, q, round(dist, 2), round(max(t, 0.1), 2)))
    os.makedirs(a.out, exist_ok=True)
    with open(os.path.join(a.out, "nodes.csv"), "w", newline="") as f:
        w = csv.writer(f); w.writerow(["node_id", "lat", "lon"])
        for n, (la, lo) in nodes.items(): w.writerow([n, f"{la:.7f}", f"{lo:.7f}"])
    with open(os.path.join(a.out, "edges.csv"), "w", newline="") as f:
        w = csv.writer(f); w.writerow(["source", "destination", "distance_m", "travel_time_s"]); w.writerows(edges)
    print(f"Wrote {len(nodes)} nodes and {len(edges)} edges to {os.path.abspath(a.out)}")

if __name__ == "__main__":
    main()
