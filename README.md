# CineBook — Movie Ticket Booking System

A full-stack cinematic movie ticket booking platform that pairs a modern **HTML5 / CSS3 / JavaScript** web interface with an **in-process C Data Structures & Algorithms (DSA) backend** and HTTP/1.1 REST API server.

## Project Structure

```text
dsa/
├── main.c                        # Original C console application (preserved intact)
├── backend/
│   ├── cinebook.h                # DSA structs and engine API declarations
│   ├── cinebook.c                # C DSA engine (Linked List, Circular Queue, Stack, Arrays, malloc)
│   ├── server.c                  # Pure C HTTP/1.1 REST API + static file server (Winsock2 / POSIX)
│   └── cinebook_server.exe       # Compiled server binary (Windows)
├── frontend/
│   ├── index.html                # Page 1: Homepage (Hero, Now Showing, Trending, Upcoming)
│   ├── movies.html               # Movie Catalog with live C Linked List search & filters
│   ├── movie-details.html        # Pages 2 & 3: Movie Details + Theatre & Showtime Selector
│   ├── seats.html                # Pages 4 & 5: 30-Seat Interactive Grid + Digital Ticket
│   ├── bookings.html             # Page 6: My Bookings (Pending Queue + Stack History + Cancel)
│   ├── admin.html                # Page 7: Admin Dashboard + Live DSA Memory Visualizer
│   ├── css/style.css             # Dark cinematic UI theme
│   └── js/
│       ├── app.js                # API client, SVG poster generator, auth modal, shared data
│       ├── movies.js             # Homepage & catalog integration
│       ├── movie-details.js      # Movie detail & theatre/showtime selection
│       ├── seats.js              # 30-seat layout, booking queue, processing & digital ticket
│       ├── bookings.js           # Pending queue, LIFO history & ticket cancellation
│       └── admin.js              # Admin stats, add movie, queue processing & visualizer
├── database/
│   └── cinebook_state.dat        # Auto-generated C DSA state persistence snapshot
└── README.md
```

## How the C DSA Operations Connect to the Website

| Data Structure | C Implementation (`backend/cinebook.c`) | REST Endpoint | Frontend Action |
|---|---|---|---|
| **Singly Linked List + `malloc()`** | `struct Movie *head`, `addMovie()`, `searchMovie()` | `GET /api/movies`, `GET /api/movies/:id`, `POST /api/movies` | Homepage, Catalog Search, Movie Details, Admin Add Movie, Linked List Visualizer |
| **Static Seat Array (`seats[30]`)** | `int seats[MAX_SEATS]` per `struct Movie` node | `GET /api/movies/:id/seats` | 3×10 interactive cinema seat layout (Green/Red/Blue/Yellow) |
| **Circular Queue** | `struct Queue q` (`front`, `rear`, `count`), `enqueue()`, `dequeue()`, `isSeatPending()` | `POST /api/bookings`, `GET /api/bookings/pending`, `POST /api/bookings/process` | Submit booking request (`PENDING`), view queue, FIFO dequeue processing |
| **Stack (LIFO)** | `struct Stack s` (`top`), `processBooking()`, `cancelBookingByID()` | `GET /api/bookings/history`, `POST /api/bookings/cancel` | My Bookings LIFO history, Digital Ticket confirmation, Ticket cancellation |

## Compilation & Run Instructions

### Windows (MinGW GCC)
```powershell
gcc -Wall -Wextra -O2 backend/server.c backend/cinebook.c -o backend/cinebook_server.exe -lws2_32
.\backend\cinebook_server.exe
```

### Linux / macOS (GCC)
```bash
gcc -Wall -Wextra -O2 backend/server.c backend/cinebook.c -o backend/cinebook_server
./backend/cinebook_server
```

Then open **http://localhost:8080** in your browser.

To run the original console version:
```powershell
gcc main.c -o cinebook_cli.exe
.\cinebook_cli.exe
```

## REST API Reference

- `GET /api/health` — Server health check
- `GET /api/stats` — Live Linked List, Queue, Stack, Seat & Revenue metrics
- `GET /api/movies?q=` — List or search movies in the Singly Linked List
- `GET /api/movies/:id` — Fetch single movie via `searchMovie(id)`
- `POST /api/movies` — Dynamically allocate and append a new movie (`{ id?, name, price }`)
- `GET /api/movies/:id/seats` — Fetch all 30 seats (`available`, `booked`, `pending`)
- `POST /api/bookings` — Enqueue booking request(s) into the Circular Queue (`{ movieId, customer, seats: [...] }`)
- `POST /api/bookings/process` — Dequeue from Circular Queue, mark seat booked, push onto Stack (`{ all?: true }`)
- `GET /api/bookings/pending` — List pending items in the Circular Queue
- `GET /api/bookings/history` — List bookings in the Stack from `top` to `0`
- `POST /api/bookings/cancel` — Cancel booking by ID in Stack and free the seat (`{ bookingId }`)
