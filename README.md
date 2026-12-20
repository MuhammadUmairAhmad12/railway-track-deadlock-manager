# Railway Track Deadlock & Priority Manager (Pakistan Railways)

An Operating Systems course project written in C++ for Ubuntu / Linux.
It shows how a **deadlock** happens when trains share single-line railway tracks, and how to **prevent** it with **Banker's algorithm** and **priority scheduling**.

> This is a learning simulation, not a live railway control system.

## The problem

On a shared single line, a train keeps its current track while it waits for the next one.
If two trains come from opposite directions, each can hold the track the other needs:

```
Green-Line : track 1 -> 2 -> 3
Karakoram  : track 3 -> 2 -> 1
```

Green-Line holds track 2 and wants 3. Karakoram holds track 3 and wants 2. Neither can move: **deadlock**.

## The solution

A **Resource Guard** decides which train gets which track, and when:

1. A train asks for its next track.
2. The guard pretends to give it and runs a **Banker's algorithm safety check**: can every train still finish its whole route in some order?
3. Safe: the track is given. Unsafe: the train is **held back**.

Waiting trains are served by **priority**: Express (1) > Mail (2) > Local (3). Same priority: first come, first served.

## Features

- Every train is a **real process** (`fork()`, `execlp()`, `waitpid()`, with its own PID)
- Every track section is a resource, used by one train at a time
- Banker's algorithm safety check (`isSafe()`)
- Priority scheduling (Express, Mail, Local)
- Timetable read from a text file (`trains.txt`)
- Every decision is saved to `railway_log.txt`
- Small shell prompt (`railshell>`), with a `noguard` mode to show the deadlock

## Operating system concepts used

| Concept | Where |
|---|---|
| Process management | `fork()`, `execlp()`, `waitpid()`, PID |
| Priority scheduling | trains sorted by type before tracks are given |
| Deadlock avoidance | Banker's algorithm in `isSafe()` |
| Resource allocation | `owner[track]` shows which train holds each track |

## Build and run

Requirements: Linux (tested on Ubuntu), `g++` with C++11 or newer.

```bash
g++ pak_railway_track.cpp -o railshell
./railshell
```

Commands:

| Command | What it does |
|---|---|
| `run` | Run the timetable with the Resource Guard **ON** |
| `run noguard` | Run with the guard **OFF** (shows the deadlock) |
| `run <file>` | Use another timetable file |
| `log` | Print the saved log (`railway_log.txt`) |
| `exit` | Quit |

## Timetable format (`trains.txt`)

```
# name  type(E/M/L)  route (track section numbers, in the order the train passes them)
Green-Line  E  1 2 3
Karakoram   E  3 2 1
Local-1     L  2 3
Mail-7      M  4 3
```

- `E` = Express, `M` = Mail, `L` = Local
- Each track takes 2 seconds to pass (a child process runs `sleep 2`)
- Lines starting with `#` are comments

## Example output

Guard ON (`run`): Karakoram is held back, and all trains pass safely. PIDs and exact times vary on every run.

```
[t=0s] === Started: Resource Guard ON ===
[t=0s] Green-Line [E] entered track 1 (PID 63438)
[t=0s] Karakoram HELD BACK: giving track 3 is unsafe (deadlock risk)
[t=0s] Mail-7 [M] entered track 4 (PID 63439)
[t=0s] Local-1 [L] entered track 2 (PID 63440)
[t=2s] Mail-7 [M] entered track 3 (PID 63461)
[t=4s] Mail-7 reached destination, track 3 is free
[t=4s] Local-1 [L] entered track 3 (PID 63470)
[t=5s] Green-Line [E] entered track 2 (PID 63501)
[t=7s] Local-1 reached destination, track 3 is free
[t=8s] Green-Line [E] entered track 3 (PID 63510)
[t=10s] Green-Line reached destination, track 3 is free
[t=10s] Karakoram [E] entered track 3 (PID 63567)
[t=12s] Karakoram [E] entered track 2 (PID 63625)
[t=14s] Karakoram [E] entered track 1 (PID 63631)
[t=16s] Karakoram reached destination, track 1 is free
[t=16s] All trains passed safely
```

Guard OFF (`run noguard`): the trains block each other.

```
[t=0s] === Started: Resource Guard OFF ===
[t=0s] Green-Line [E] entered track 1 (PID 64103)
[t=0s] Karakoram [E] entered track 3 (PID 64104)
[t=0s] Mail-7 [M] entered track 4 (PID 64105)
[t=0s] Local-1 [L] entered track 2 (PID 64106)
[t=4s] DEADLOCK! No train can move forward
```

## How the code is organised

| Part | Purpose |
|---|---|
| `struct Train` | Name, type, priority, route, position, PID, state |
| `owner[]` | Which train holds each track (-1 = free) |
| `isSafe()` | Banker's algorithm safety check |
| `loadTrains()` | Reads the timetable file |
| `simulate()` | Main loop: reap finished trains, sort by priority, give tracks, detect deadlock |
| `main()` | The `railshell>` command loop |

## Limitations

- A simulation: no real signals, sensors or timetables
- All tracks take the same time (2 s)
- Priority is fixed, with no aging, so a Local train could wait a long time if Express trains keep coming
- A low-priority train can take a free track before an Express needs it (priority inversion)
- Every track is a single-instance resource, so the Banker's check is the simple single-instance version

## Possible future work

- Aging to avoid starvation
- Platform numbers and real timetable times
- Different travel times per track section

## Author

Muhammad Umair Ahmad, BSCS, University of Lahore. Operating Systems course project.

## License

This project is licensed under the MIT License. See the [LICENSE](LICENSE) file for details.
