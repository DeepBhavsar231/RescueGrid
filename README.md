# RescueGrid — Intelligent Emergency Response & Rescue Allocation System

*Academic DSA project — native Windows edition. A simulation only — it never contacts real emergency services.*

## Abstract
RescueGrid simulates emergency dispatch on the **real Bengaluru road network** (OpenStreetMap, ~5 km around Indiranagar–MG Road).
Random incidents appear on road nodes, are ranked by a priority score in a **max-heap**, matched to the nearest compatible free team with
**hand-written Dijkstra**, and shown as vehicles driving along real roads on a Leaflet map. A second mode runs **FCFS vs priority** on an identical
seeded scenario. Every data structure and algorithm is written in **pure C11**; Node.js and the browser only display it.

## Problem statement & objectives
Emergency responders are limited. Which incident should be served first, and which team should go? Objectives: (1) model incidents and teams on a real road graph;
(2) prioritise with a heap; (3) route with Dijkstra; (4) demonstrate a bounded circular queue; (5) compare FCFS with priority fairly;
(6) compute every metric from simulation timestamps.

## Architecture
```
Python+OSMnx (run once) ──► data/nodes.csv, edges.csv
                                   │
                    ┌──────────────▼───────────────┐   stdin: start/pause/resume/speed/reset/compare
Browser (Leaflet, ◄── SSE/REST ── Node+Express ──spawn──►  C ENGINE  (all DSA)
tables, charts)        (thin)       backend/            │  stdout: one JSON object per line
                                                         └► data/results.csv
```
| Layer | Job | Language |
|---|---|---|
| `scripts/roads.py` | download OSM, write CSV (bends kept as extra nodes) | Python (only here) |
| `engine/` | graph, BFS, Dijkstra, heaps, queue, stack, hash map, list, merge sort, live event loop, simulation, metrics, JSON | C11 |
| `backend/` | spawn engine, forward JSON (SSE), REST controls | Node + Express |
| `web/` | rendering, controls, vehicle animation | HTML/CSS/JS |

## DSA concepts (all hand-written, all used)
| # | Concept | Where / role | Complexity |
|---|---|---|---|
| 1 | Graph (adjacency list) | `graph.c` – road network; weight = travel time, also stores metres | space O(V+E) |
| 2 | Dijkstra | `dijkstra.c` – from the incident, stops at the first free compatible team | O((V+E) log V) |
| 3 | Min-heap | `minheap.c` – Dijkstra's frontier **and** the event clock | insert/extract O(log n) |
| 4 | Max-heap | `maxheap.c` – pending incidents; ties: earlier time, then smaller ID | O(log n), peek O(1) |
| 5 | Circular queue | `circular_queue.c` – incoming incident buffer | O(1) |
| 6 | Stack | `stack.c` – reverses Dijkstra's parent chain | O(path) |
| 7 | Hash map | `hashmap.c` – incident/team lookup, chaining, doubling | O(1) average |
| 8 | Linked list | `linkedlist.c` – append-only event history, head+tail | append O(1) |
| 9 | Merge sort | `mergesort.c` – response-time ranking (stable) | O(n log n) |
| 10 | BFS | `bfs.c` – keeps the largest connected component | O(V+E) |

## Native Windows execution
The engine runs a single-threaded event loop. The circular queue still carries incoming incidents, but its enqueue and dequeue happen in sequence. Team selection and reservation happen in the same event-loop operation. No pthreads, semaphores or mutexes are required. Queue occupancy is typically zero between snapshots, with a recorded peak of one.

## Priority model (illustrative, not a triage standard)
`P = 0.5·S + 0.3·A + 0.2·T` — S: Critical 100 / High 75 / Medium 50 / Low 25; A = people affected scaled 0–100 (cap 50 people); T = time sensitivity 0–100.
Compatibility: Medical, Accident → Ambulance; Fire → Fire brigade; Police → Police unit; Disaster → Disaster rescue.

## Pseudocode
```
DIJKSTRA(source, is_goal):                 DISPATCH():
  dist[*]=∞; dist[source]=0; heap.push(0,source)    while pending not empty:
  while heap not empty:                                 inc = maxheap.extract()
    u = heap.extract_min()                              if no free team of type: defer(inc); continue
    if done[u]: continue; done[u]=true                  lock(team table)
    if is_goal(u): rebuild path via stack; return       team = DIJKSTRA(inc.node, free-compatible)
    for edge(u,v,w): relax; heap.push                   mark team Assigned
                                                        schedule arrival; log
                                                    re-insert deferred incidents   (no head-of-line blocking)
ARRIVAL: enqueue incident; dequeue incident; register; DISPATCH()
```

## Simulation
Discrete-event: a min-heap of events (incident arrives, team arrives, service done). The clock jumps event to event; events at the same minute are ordered by type then ID, and dispatch runs once per instant.
* **Compare mode** – one thread, virtual clock, deterministic; the scenario is generated *first* and never modified, so FCFS and priority see identical incidents, locations, severities, service times and team positions. FCFS is the same max-heap with every key = 0 (creation time then ID decides), so **only the order differs**.
* **Live mode** – single-threaded event loop, virtual minutes = real seconds × speed / 60 (`1x` = real time), pause/resume/speed, JSON snapshots approximately 10×/s. Same simulation core.

Metrics (all from timestamps; NaN/“n/a” when there are no observations): waiting = assigned − created; response = arrived − created; completion rate = completed / generated(arrived by end); utilisation = busy time / (teams × end time). Runs stop at the 120-minute horizon, so some incidents are still pending/active — **averages only count incidents that reached that stage**, so we also report *waiting incl. still pending* (unserved ones counted up to the end).

## Setup (native Windows PowerShell; no WSL)
Install Node.js 18+ and Python 3.11 or 3.12 from their official installers and enable PATH. Install a native Windows GCC toolchain (MinGW-w64 GCC), e.g. MSYS2 UCRT64 GCC or WinLibs. Add the compiler's bin directory to PATH. No Unix shell or Make is required.

Open PowerShell in the extracted folder containing `package.json` and run:
```powershell
node --version
python --version
gcc --version
npm install
npm run setup
npm start
```
Open http://127.0.0.1:3000. Setup compiles the engine, installs OSMnx in a virtual environment, downloads real roads and runs C tests. It requires internet access. To refresh road data: `npm run data -- --refresh`. Subsequent launches only require `npm start`. The Windows engine executable is `build/rescuegrid.exe`.

## Demonstration walkthrough
1. Open http://127.0.0.1:3000 → click **Run demo** (seed 2025, 30×, priority). It first runs the FCFS-vs-priority comparison, then starts the live run.
2. **Command Centre:** map with incidents (red/orange/yellow/green), team markers driving along roads, queue sorted by priority, live log.
3. Click an incident → full priority calculation + *why this team*. **Pause/Resume**, change speed, **Reset**.
4. **DSA Laboratory:** watch the max-heap, Dijkstra exploration, circular-queue front/rear, stack, hash buckets, linked list, event heap, BFS summary, merge-sort ranking.
5. **Performance Analytics** → A/B table (better value highlighted) and charts. **Simulation Results** → `results.csv` download.

## Tests (executed on Linux after portability changes)
`npm run build`, `npm test` (10 C test programs) and `npm run test:serve` passed. These cover the DSA structures, simulation invariants, deterministic comparison, queue wraparound, CSV/JSON, pause/resume/reset/shutdown and native engine command streaming. Tests use synthetic grids only (never shipped as app data). Native Windows compilation/execution and real-road/browser integration have not been verified in this Linux environment. Removed obsolete concurrency and ThreadSanitizer tests because the engine no longer has workers.

## Experimental results
Real Bengaluru results come from running the app on your machine (`data/results.csv`). Sanity results on the **synthetic test grid** (25×25, 10 teams) from `./build/rescuegrid compare`:

| Seed | Avg response FCFS → Priority | Critical response FCFS → Priority | Completed |
|---|---|---|---|
| 42 | 6.08 → 6.08 min (tie) | 6.81 → 6.81 min (tie) | 26 / 26 |
| 7 | 9.30 → 8.51 min | **6.67 → 8.06 min (FCFS better)** | 28 / 28 |
| 2025 | 12.57 → 10.81 min | 10.43 → 9.24 min | 29 → 28 |

Over 30 seeds on a 20×20 test grid, priority had the lower critical-response average in 17, FCFS in 6, tied in 6. **Priority is not guaranteed to win** — with light load there is little queueing, and a heap-ordered queue can also delay lower-priority incidents.

## Assumptions & limitations
* Roads are **two-way** (so BFS, not SCC); travel time from OSM speeds; no traffic, no return trips; one team per incident.
* Incident count is Poisson (≈40, varies by seed); service time 5–20 min fixed per incident in the scenario.
* Dijkstra and team reservation run sequentially in the event loop.
* Live mode is paced by the wall clock; comparison mode uses deterministic virtual time.
* Priority is an illustrative score, not medical triage. Map tiles/Leaflet/Chart.js load from CDNs (internet needed for them).

## Future work
SCC (Tarjan/Kosaraju) for one-way streets · A* · k-d tree for nearest team · aging to prevent starvation · stations & return trips · multi-team incidents · traffic model.

### Native Windows startup troubleshooting
Run `gcc --version` from PowerShell. Install a native MinGW-w64 GCC toolchain and add its bin folder to PATH if missing. Run `npm install`, `npm run build`, `npm run data`, and `npm start` from the project directory. Startup now attempts to build the C executable automatically if absent and stops with an actionable error if compilation fails. No WSL required.

### Interactive Fleet Management
Start or pause a simulation, then select **Fleet Management** in the sidebar. Add a unit or edit an available/off-duty unit's type, road node and availability. The random-node button selects a valid index in the retained road graph. Up to 32 units are supported. Units with active assignments cannot be edited. The C engine validates and applies each change and immediately retries pending incidents; the REST endpoint waits for engine confirmation. Added units have stable IDs and their utilization denominator starts when they join; off-duty time counts as unoccupied fleet capacity. Changes affect the current run only; reset restores the original seeded fleet. The independent FCFS/priority comparison continues using its original identical seeded inputs. The live CSV records the final fleet count, not a replay of fleet edits. Windows timing now uses QueryPerformanceCounter and builds request MinGW ANSI stdio compatibility; GCC 6.3 on Windows has not been independently tested.
