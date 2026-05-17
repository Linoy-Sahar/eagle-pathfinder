# Eagle Flight Path Simulator

A C simulation of an eagle navigating cross-country using thermal updrafts (rising columns of warm air). The eagle glides freely but loses altitude — it must locate and use thermals to stay airborne and reach its destination in the shortest time.

## Physics Model

| Parameter | Value |
|---|---|
| Horizontal glide speed | 36 m/s |
| Descent rate | 1 m per 10 m of horizontal flight |
| Climb rate inside a thermal | 5 m/s |
| Minimum safe altitude | 300 m |
| Minimum altitude to enter a thermal | 100 m above ground |

---

## Features

| Menu option | Description |
|---|---|
| **1. Analyze map** | Reads thermals from `data/therm.txt`, looks up each thermal's altitude from the colour-coded topographic map `data/XC.bmp`, writes results to `data/therm_res.txt` |
| **2. Sort by distance** | User enters a start point — lists all thermals sorted by distance from that point |
| **3. Find fastest path** | Finds the fastest route from a start coordinate to a destination using Bellman-Ford pathfinding; draws the route on `data/result.bmp` and writes step-by-step waypoints to `data/path.txt` |
| **4. Temperature simulation** | Simulates the eagle's body temperature along the path using a first-order ODE; alerts if the temperature exceeds a user-defined threshold |
| **5. 3-D visualization** | OpenGL window showing the flight path colour-coded by altitude — use ← → arrow keys to rotate |

---

## Project Structure

```
eagle-flight-simulator/
├── src/
│   ├── config.h        — physics constants, file paths, shared types
│   ├── list.h / list.c — linked-list data structure
│   ├── bmp.h  / bmp.c  — BMP file reading and path painting
│   ├── flight.h / flight.c  — Bellman-Ford pathfinding, input validation
│   ├── thermal.h / thermal.c — body-temperature ODE simulation
│   ├── render.h / render.c  — OpenGL 3-D visualization
│   └── main.c          — menu and top-level option handlers
├── data/
│   ├── therm.txt       — thermal (x,y) positions (input)
│   └── XC.bmp          — colour-coded topographic map (input)
├── Makefile
├── .gitignore
└── README.md
```

---

## Build & Run

### Requirements

- macOS with Xcode Command Line Tools

```bash
# Clone and build
git clone <repo-url>
cd eagle-flight-simulator
make

# Build and run immediately
make run

# Clean build artefacts and generated output files
make clean
```

The program is run from the project root, where it expects the `data/` folder.

---

## Typical Workflow

```
1  → generates data/therm_res.txt from data/therm.txt + data/XC.bmp
3  → enter start (e.g. 5000,5000,1000) and destination (e.g. 40000,40000)
     → generates data/path.txt and data/result.bmp
4  → simulate temperature (enter max temp threshold and time interval)
5  → open 3-D viewer (← → to rotate)
9  → exit
```

---

## Input Files

| File | Format | Description |
|---|---|---|
| `data/therm.txt` | `x,y` per line | Thermal positions (metres) |
| `data/XC.bmp` | 24-bit BMP | Colour-coded topographic map |

### Altitude Colour Map (`XC.bmp`)

| Colour (R, G, B) | Altitude |
|---|---|
| 119,  70, 113 | 300 m |
| 199,  98, 189 | 600 m |
| 165, 152, 189 | 900 m |
| 129, 213, 255 | 1200 m |
|  52, 134, 255 | 1500 m |
|  51,  93, 125 | 1800 m |
|  53, 138,  51 | 2100 m |
|  93, 215,  93 | 2400 m |
| 177, 255, 131 | 2700 m |

---

## Output Files

| File | Description |
|---|---|
| `data/therm_res.txt` | Thermals with resolved altitude (`x,y,z`) |
| `data/result.bmp` | Copy of `XC.bmp` with the flight path drawn in red and white |
| `data/path.txt` | Step-by-step waypoints including thermal climbs and glide segments |

---

## 3-D Viewer Colour Key

The flight path is colour-coded by altitude:

Blue → Cyan → Green → Yellow → Red  
(300 m → 2700 m)
