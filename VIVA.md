# RescueGrid — Viva questions & answers (answers refer to this project's code)

## Graph, Dijkstra, BFS
**1. Why an adjacency list, not a matrix?** A road map is sparse (each junction has ~3 roads). A matrix needs V² cells (millions for thousands of nodes); the list in `graph.c` needs O(V+E). Iterating a node's neighbours is O(degree), not O(V).

**2. Dijkstra's idea?** Keep the best known distance to every node; repeatedly take the closest unfinalised node (min-heap) and relax its edges. Once popped, its distance is final.

**3. Complexity with a heap?** O((V+E) log V): each edge may push one heap entry (log) and each node is finalised once. We use *lazy deletion* (stale entries skipped via `done[]`), so the heap holds up to E entries; still O(E log E)=O(E log V).

**4. Why no negative weights?** Dijkstra assumes a finalised node can't be improved later; a negative edge could make a longer-looking path shorter afterwards. `graph_add_edge_directed` rejects negative weights.

**5. How does it find the nearest *free compatible team* with one search?** The search starts at the incident and stops at the first popped node that hosts a free team of the right type (`is_goal`). Because nodes pop in increasing time, that team is the nearest.

**6. Why start from the incident, not each team?** One search covers all teams instead of one per team. Roads are two-way so distance is symmetric.

**7. Why does the stack reverse the path?** Parent pointers give target→source. Pushing the chain and popping yields source→target. Our search starts at the incident, so pops give incident→team and `path_reverse` flips it so the vehicle drives team→incident.

**8. Why keep only the largest connected component (BFS)?** If an incident or team landed on a disconnected piece, Dijkstra could never reach it. BFS labels components in O(V+E); we keep the biggest, so every node reaches every other.

**9. SCC vs BFS?** In a directed graph (one-way streets) "reachable both ways" needs strongly connected components (Tarjan/Kosaraju). We treat roads as two-way, so ordinary components suffice. SCC is future work.

## Heaps, queue, stack, hash, list, sort
**10. Min-heap vs max-heap?** Same array tree (children of i: 2i+1, 2i+2); the comparison is reversed. Min-heap: Dijkstra and the event clock. Max-heap: pending incidents.

**11. Why a heap, not sorting the list each time?** Insert/extract are O(log n); re-sorting is O(n log n) per change. Pending incidents change constantly.

**12. Equal priorities?** `maxheap.c` `better()`: higher priority, then earlier creation time, then smaller ID — fully deterministic.

**13. How is a blocked incident handled (no head-of-line blocking)?** `sim_dispatch` extracts incidents in order; if no team of that type is free the incident is set aside and re-inserted afterwards, so an ambulance can still serve the next medical incident.

**14. Why a heap for the simulation clock?** The next event is always the earliest time; extract-min gives it in O(log n) and we skip idle time entirely.

**15. Circular queue: full vs empty?** `front == rear` in both cases, so we keep a separate `count`. Wraparound: `rear = (rear+1) % cap`.

**16. Hash map collisions?** Separate chaining: each bucket is a linked list; the table doubles when load > 2. Used for incident/team lookup by ID (`sim->inc_map`, `team_map`). The lab shows buckets and collisions.

**17. Linked list complexity?** Append O(1) thanks to the tail pointer; traversal O(n); no random access. Perfect for an append-only history.

**18. Why merge sort?** Guaranteed O(n log n), stable (equal response times keep order), simple to explain. It ranks incidents by response time.

## Single-threaded event loop (Windows edition)
**19. How do incoming incidents enter the system?** Scheduled arrival events enqueue an incident into the circular queue, then dequeue it for registration into the pending heap.

**20. Why no mutexes or semaphores?** Only one C execution thread processes events and commands; no shared-state workers exist.

**23. How is double assignment prevented?** The allocator considers only available teams and immediately marks the selected team Assigned before handling another incident.

**25. Safe shutdown?** Reset or EOF releases the simulation and its allocated structures.

**26. Why does pausing work?** The virtual clock freezes and no due events are processed until resume.

**28. Why are snapshots consistent?** JSON serialization and event updates run sequentially in the same event loop.

## Simulation, comparison, system
**29. Discrete-event simulation?** State changes only at events; the clock jumps to the next event time, so nothing is computed in between.

**30. How is the A/B comparison fair and deterministic?** The scenario (seeded RNG) is generated once and is immutable: same incidents, locations, severities, service times, team positions. Only the heap key differs (priority vs constant 0). Same seed ⇒ identical results (tested).

**31. Does priority always beat FCFS?** No — and we don't force it. Our own results: seed 7 FCFS had a better critical response. Under light load there's little queueing; priority helps most under congestion.

**32. Why also report "waiting incl. still pending"?** A strategy that leaves low-priority incidents unserved would look good on "average waiting of assigned incidents". Counting pending ones up to the end time removes that bias.

**33. How do Node and C communicate?** Node spawns the engine; commands go to its stdin (`start 42 30 priority`), the engine prints one JSON object per line on stdout, Node forwards lines to the browser via Server-Sent Events. Node calculates nothing.

**34. Why SSE, not WebSockets?** Data flows one way (engine→browser); SSE is simpler, auto-reconnects, and commands use ordinary REST calls.

**35. How do vehicles move along roads?** The engine sends the ordered route coordinates, per-segment metres, start time and duration; the browser interpolates the marker along the polyline at the current virtual time.

**36. How are curved roads handled?** `roads.py` turns each OSM geometry bend into an extra node so the C graph (and routes) follow real road shape.

**37. How do you know the numbers aren't hardcoded?** Metrics derive from incident timestamps in `metrics.c`; JSON is built from live structures; tests compare hand-calculated values.

**38. What if there is no internet or a map failure?** The importer prints a clear error and no synthetic data is substituted; the page shows a message if tiles/libraries fail but controls and tables keep working.
