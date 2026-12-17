#include "cinebook.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

/* ================= GLOBAL DSA VARIABLES ================= */

struct Movie *head = NULL;
struct Queue q = { .front = -1, .rear = -1, .count = 0 };
struct Stack s = { .top = -1 };
int nextBookingID = 1001;

/* Companion timestamp store indexed by bookingID offset so struct Booking stays exact */
#define MAX_BOOKING_META 1000
static char bookingTimestamps[MAX_BOOKING_META][32];
static char gStateFile[260] = "database/cinebook_state.dat";

/* ================= INTERNAL HELPERS ================= */

static void getCurrentTimestamp(char *buf, size_t size) {
    time_t now = time(NULL);
    struct tm *tmInfo = localtime(&now);
    if (tmInfo != NULL) {
        strftime(buf, size, "%Y-%m-%d %H:%M:%S", tmInfo);
    } else {
        snprintf(buf, size, "Unknown");
    }
}

static int strContainsInsensitive(const char *haystack, const char *needle) {
    if (needle == NULL || needle[0] == '\0') {
        return 1;
    }
    size_t hLen = strlen(haystack);
    size_t nLen = strlen(needle);
    if (nLen > hLen) {
        return 0;
    }
    for (size_t i = 0; i <= hLen - nLen; i++) {
        size_t j = 0;
        while (j < nLen &&
               tolower((unsigned char)haystack[i + j]) ==
               tolower((unsigned char)needle[j])) {
            j++;
        }
        if (j == nLen) {
            return 1;
        }
    }
    return 0;
}

void setBookingTimestamp(int bookingID, const char *timestamp) {
    int idx = bookingID - 1001;
    if (idx >= 0 && idx < MAX_BOOKING_META && timestamp != NULL) {
        snprintf(bookingTimestamps[idx], sizeof(bookingTimestamps[idx]), "%s", timestamp);
    }
}

const char* getBookingTimestamp(int bookingID) {
    int idx = bookingID - 1001;
    if (idx >= 0 && idx < MAX_BOOKING_META && bookingTimestamps[idx][0] != '\0') {
        return bookingTimestamps[idx];
    }
    return "N/A";
}

void jsonEscape(const char *src, char *dst, size_t dstSize) {
    size_t j = 0;
    if (dstSize == 0) {
        return;
    }
    if (src == NULL) {
        dst[0] = '\0';
        return;
    }
    for (size_t i = 0; src[i] != '\0' && j + 2 < dstSize; i++) {
        unsigned char c = (unsigned char)src[i];
        if (c == '"' || c == '\\') {
            if (j + 2 >= dstSize) break;
            dst[j++] = '\\';
            dst[j++] = (char)c;
        } else if (c == '\n') {
            if (j + 2 >= dstSize) break;
            dst[j++] = '\\';
            dst[j++] = 'n';
        } else if (c == '\r') {
            if (j + 2 >= dstSize) break;
            dst[j++] = '\\';
            dst[j++] = 'r';
        } else if (c == '\t') {
            if (j + 2 >= dstSize) break;
            dst[j++] = '\\';
            dst[j++] = 't';
        } else if (c >= 0x20) {
            dst[j++] = (char)c;
        }
    }
    dst[j] = '\0';
}

/* ================= MOVIE MANAGEMENT (Singly Linked List + malloc) ================= */

struct Movie* searchMovie(int id) {
    struct Movie *temp = head;

    while (temp != NULL) {
        if (temp->id == id) {
            return temp;
        }
        temp = temp->next;
    }

    return NULL;
}

int countMovies(void) {
    int count = 0;
    struct Movie *temp = head;
    while (temp != NULL) {
        count++;
        temp = temp->next;
    }
    return count;
}

int getNextMovieID(void) {
    int maxId = 0;
    struct Movie *temp = head;
    while (temp != NULL) {
        if (temp->id > maxId) {
            maxId = temp->id;
        }
        temp = temp->next;
    }
    return maxId + 1;
}

/* Returns: 1 = added, 0 = duplicate ID, -1 = invalid/limit/oom */
int addMovie(int id, const char *name, float price) {
    if (id <= 0 || name == NULL || strlen(name) == 0 || price <= 0.0f) {
        return -1;
    }

    if (countMovies() >= MAX_MOVIES) {
        return -1;
    }

    if (searchMovie(id) != NULL) {
        return 0;
    }

    struct Movie *newNode = (struct Movie*)malloc(sizeof(struct Movie));
    if (newNode == NULL) {
        return -1;
    }

    newNode->id = id;
    snprintf(newNode->name, sizeof(newNode->name), "%s", name);
    newNode->price = price;

    for (int i = 0; i < MAX_SEATS; i++) {
        newNode->seats[i] = 0;
    }

    newNode->next = NULL;

    if (head == NULL) {
        head = newNode;
    } else {
        struct Movie *temp = head;
        while (temp->next != NULL) {
            temp = temp->next;
        }
        temp->next = newNode;
    }

    return 1;
}

void freeAllMovies(void) {
    while (head != NULL) {
        struct Movie *temp = head;
        head = head->next;
        free(temp);
    }
}

/* ================= QUEUE OPERATIONS (Circular Queue) ================= */

int isSeatPending(int movieID, int seat) {
    if (q.count == 0) {
        return 0;
    }

    int i = q.front;
    for (int j = 0; j < q.count; j++) {
        if (q.data[i].movieID == movieID && q.data[i].seat == seat) {
            return 1;
        }
        i = (i + 1) % MAX_QUEUE;
    }

    return 0;
}

int enqueue(struct Booking b) {
    if (q.count == MAX_QUEUE) {
        return 0;
    }

    if (q.count == 0) {
        q.front = 0;
    }

    q.rear = (q.rear + 1) % MAX_QUEUE;
    q.data[q.rear] = b;
    q.count++;

    char ts[32];
    getCurrentTimestamp(ts, sizeof(ts));
    setBookingTimestamp(b.bookingID, ts);

    return 1;
}

struct Booking dequeue(void) {
    struct Booking b = q.data[q.front];

    q.front = (q.front + 1) % MAX_QUEUE;
    q.count--;

    if (q.count == 0) {
        q.front = -1;
        q.rear = -1;
    }

    return b;
}

/* ================= BOOKING PROCESSING (Circular Queue -> Stack) ================= */

int processBooking(struct Booking *outBooking, char *errMsg, size_t errSize) {
    if (q.count == 0) {
        if (errMsg) snprintf(errMsg, errSize, "No pending bookings in the Circular Queue.");
        return 0;
    }

    if (s.top == MAX_STACK - 1) {
        if (errMsg) snprintf(errMsg, errSize, "Booking history Stack is full.");
        return 0;
    }

    struct Booking b = dequeue();
    struct Movie *m = searchMovie(b.movieID);

    if (m == NULL || b.seat < 1 || b.seat > MAX_SEATS || m->seats[b.seat - 1] == 1) {
        if (errMsg) snprintf(errMsg, errSize, "Booking #%d failed: Movie or seat unavailable.", b.bookingID);
        return 0;
    }

    m->seats[b.seat - 1] = 1;
    b.status = 1;

    /* Push into Stack */
    s.data[++s.top] = b;

    if (outBooking != NULL) {
        *outBooking = b;
    }

    return 1;
}

/* ================= STACK OPERATIONS (Cancel Booking) ================= */

int cancelBookingByID(int id, struct Booking *outBooking, char *errMsg, size_t errSize) {
    if (s.top == -1) {
        if (errMsg) snprintf(errMsg, errSize, "No confirmed bookings in Stack.");
        return 0;
    }

    for (int i = s.top; i >= 0; i--) {
        if (s.data[i].bookingID == id) {
            if (s.data[i].status == 0) {
                if (errMsg) snprintf(errMsg, errSize, "Booking #%d is already cancelled.", id);
                return 0;
            }

            struct Booking b = s.data[i];
            struct Movie *m = searchMovie(b.movieID);

            if (m != NULL && b.seat >= 1 && b.seat <= MAX_SEATS) {
                m->seats[b.seat - 1] = 0;
            }

            s.data[i].status = 0;

            if (outBooking != NULL) {
                *outBooking = s.data[i];
            }

            return 1;
        }
    }

    if (errMsg) snprintf(errMsg, errSize, "Booking ID #%d not found in Stack.", id);
    return 0;
}

/* ================= PERSISTENCE ================= */

int saveState(const char *stateFilePath) {
    const char *path = (stateFilePath != NULL && stateFilePath[0] != '\0')
                           ? stateFilePath
                           : gStateFile;
    FILE *fp = fopen(path, "w");
    if (fp == NULL) {
        return 0;
    }

    fprintf(fp, "CINEBOOK_STATE_V1\n");
    fprintf(fp, "NEXT_ID %d\n", nextBookingID);

    int mCount = countMovies();
    fprintf(fp, "MOVIES %d\n", mCount);

    struct Movie *temp = head;
    while (temp != NULL) {
        fprintf(fp, "MOVIE %d %.2f\n", temp->id, temp->price);
        fprintf(fp, "%s\n", temp->name);
        for (int i = 0; i < MAX_SEATS; i++) {
            fprintf(fp, "%d%s", temp->seats[i], (i == MAX_SEATS - 1) ? "\n" : " ");
        }
        temp = temp->next;
    }

    fprintf(fp, "QUEUE %d\n", q.count);
    int qi = q.front;
    for (int j = 0; j < q.count; j++) {
        struct Booking b = q.data[qi];
        fprintf(fp, "QITEM %d %d %d %d\n", b.bookingID, b.movieID, b.seat, b.status);
        fprintf(fp, "%s\n", b.customer);
        fprintf(fp, "%s\n", getBookingTimestamp(b.bookingID));
        qi = (qi + 1) % MAX_QUEUE;
    }

    int sCount = s.top + 1;
    fprintf(fp, "STACK %d\n", sCount);
    for (int i = 0; i <= s.top; i++) {
        struct Booking b = s.data[i];
        fprintf(fp, "SITEM %d %d %d %d\n", b.bookingID, b.movieID, b.seat, b.status);
        fprintf(fp, "%s\n", b.customer);
        fprintf(fp, "%s\n", getBookingTimestamp(b.bookingID));
    }

    fclose(fp);
    return 1;
}

static void stripNewline(char *str) {
    str[strcspn(str, "\r\n")] = '\0';
}

int loadState(const char *stateFilePath) {
    const char *path = (stateFilePath != NULL && stateFilePath[0] != '\0')
                           ? stateFilePath
                           : gStateFile;
    FILE *fp = fopen(path, "r");
    if (fp == NULL) {
        return 0;
    }

    char line[512];
    if (fgets(line, sizeof(line), fp) == NULL) {
        fclose(fp);
        return 0;
    }
    stripNewline(line);
    if (strcmp(line, "CINEBOOK_STATE_V1") != 0) {
        fclose(fp);
        return 0;
    }

    freeAllMovies();
    q.front = -1;
    q.rear = -1;
    q.count = 0;
    s.top = -1;

    if (fgets(line, sizeof(line), fp) == NULL ||
        sscanf(line, "NEXT_ID %d", &nextBookingID) != 1) {
        fclose(fp);
        return 0;
    }

    int mCount = 0;
    if (fgets(line, sizeof(line), fp) == NULL ||
        sscanf(line, "MOVIES %d", &mCount) != 1) {
        fclose(fp);
        return 0;
    }

    for (int k = 0; k < mCount; k++) {
        int id = 0;
        float price = 0.0f;
        char name[50];

        if (fgets(line, sizeof(line), fp) == NULL ||
            sscanf(line, "MOVIE %d %f", &id, &price) != 2) {
            fclose(fp);
            return 0;
        }
        if (fgets(name, sizeof(name), fp) == NULL) {
            fclose(fp);
            return 0;
        }
        stripNewline(name);

        addMovie(id, name, price);
        struct Movie *m = searchMovie(id);
        if (fgets(line, sizeof(line), fp) == NULL) {
            fclose(fp);
            return 0;
        }
        if (m != NULL) {
            char *tok = strtok(line, " \t\r\n");
            for (int i = 0; i < MAX_SEATS && tok != NULL; i++) {
                m->seats[i] = atoi(tok);
                tok = strtok(NULL, " \t\r\n");
            }
        }
    }

    int qCount = 0;
    if (fgets(line, sizeof(line), fp) != NULL &&
        sscanf(line, "QUEUE %d", &qCount) == 1) {
        for (int j = 0; j < qCount; j++) {
            struct Booking b;
            char cust[50], ts[32];
            if (fgets(line, sizeof(line), fp) == NULL ||
                sscanf(line, "QITEM %d %d %d %d",
                       &b.bookingID, &b.movieID, &b.seat, &b.status) != 4) {
                break;
            }
            if (fgets(cust, sizeof(cust), fp) == NULL) break;
            stripNewline(cust);
            snprintf(b.customer, sizeof(b.customer), "%s", cust);

            if (fgets(ts, sizeof(ts), fp) == NULL) break;
            stripNewline(ts);

            if (q.count < MAX_QUEUE) {
                if (q.count == 0) q.front = 0;
                q.rear = (q.rear + 1) % MAX_QUEUE;
                q.data[q.rear] = b;
                q.count++;
                setBookingTimestamp(b.bookingID, ts);
            }
        }
    }

    int sCount = 0;
    if (fgets(line, sizeof(line), fp) != NULL &&
        sscanf(line, "STACK %d", &sCount) == 1) {
        for (int i = 0; i < sCount; i++) {
            struct Booking b;
            char cust[50], ts[32];
            if (fgets(line, sizeof(line), fp) == NULL ||
                sscanf(line, "SITEM %d %d %d %d",
                       &b.bookingID, &b.movieID, &b.seat, &b.status) != 4) {
                break;
            }
            if (fgets(cust, sizeof(cust), fp) == NULL) break;
            stripNewline(cust);
            snprintf(b.customer, sizeof(b.customer), "%s", cust);

            if (fgets(ts, sizeof(ts), fp) == NULL) break;
            stripNewline(ts);

            if (s.top < MAX_STACK - 1) {
                s.data[++s.top] = b;
                setBookingTimestamp(b.bookingID, ts);
            }
        }
    }

    fclose(fp);
    return 1;
}

void initCineBook(const char *stateFilePath) {
    if (stateFilePath != NULL && stateFilePath[0] != '\0') {
        snprintf(gStateFile, sizeof(gStateFile), "%s", stateFilePath);
    }

    memset(bookingTimestamps, 0, sizeof(bookingTimestamps));
    q.front = -1;
    q.rear = -1;
    q.count = 0;
    s.top = -1;
    nextBookingID = 1001;

    if (!loadState(gStateFile)) {
        /* Seed initial movies matching main.c plus additional catalog titles */
        addMovie(1, "Leo", 200.0f);
        addMovie(2, "Interstellar", 250.0f);
        addMovie(3, "Vikram", 180.0f);
        addMovie(4, "Dune: Part Two", 280.0f);
        addMovie(5, "Oppenheimer", 260.0f);
        addMovie(6, "Spider-Man: Across the Spider-Verse", 220.0f);
        saveState(gStateFile);
    }
}

/* ================= JSON SERIALIZERS ================= */

static void computeMovieSeatCounts(struct Movie *m, int *avail, int *booked, int *pending) {
    int a = 0, b = 0, p = 0;
    for (int i = 0; i < MAX_SEATS; i++) {
        if (m->seats[i] == 1) {
            b++;
        } else if (isSeatPending(m->id, i + 1)) {
            p++;
        } else {
            a++;
        }
    }
    *avail = a;
    *booked = b;
    *pending = p;
}

void buildMoviesJson(char *buf, size_t bufSize, const char *searchQuery) {
    size_t pos = 0;
    pos += (size_t)snprintf(buf + pos, bufSize - pos, "{\"ok\":true,\"dataStructure\":\"Singly Linked List\",\"movies\":[");

    struct Movie *temp = head;
    int first = 1;
    int nodeIndex = 0;

    while (temp != NULL && pos + 512 < bufSize) {
        int matches = 1;
        if (searchQuery != NULL && searchQuery[0] != '\0') {
            char idStr[24];
            snprintf(idStr, sizeof(idStr), "%d", temp->id);
            matches = strContainsInsensitive(temp->name, searchQuery) ||
                      (strcmp(idStr, searchQuery) == 0);
        }

        if (matches) {
            char escapedName[128];
            jsonEscape(temp->name, escapedName, sizeof(escapedName));

            int avail = 0, booked = 0, pending = 0;
            computeMovieSeatCounts(temp, &avail, &booked, &pending);

            pos += (size_t)snprintf(
                buf + pos, bufSize - pos,
                "%s{\"id\":%d,\"name\":\"%s\",\"price\":%.2f,"
                "\"totalSeats\":%d,\"availableSeats\":%d,"
                "\"bookedSeats\":%d,\"pendingSeats\":%d,"
                "\"linkedListIndex\":%d,\"hasNext\":%s}",
                first ? "" : ",",
                temp->id, escapedName, temp->price,
                MAX_SEATS, avail, booked, pending,
                nodeIndex, temp->next != NULL ? "true" : "false"
            );
            first = 0;
        }
        nodeIndex++;
        temp = temp->next;
    }

    snprintf(buf + pos, bufSize - pos, "]}");
}

void buildMovieDetailJson(int id, char *buf, size_t bufSize) {
    struct Movie *m = searchMovie(id);
    if (m == NULL) {
        snprintf(buf, bufSize, "{\"ok\":false,\"error\":\"Movie not found in Linked List.\"}");
        return;
    }

    char escapedName[128];
    jsonEscape(m->name, escapedName, sizeof(escapedName));

    int avail = 0, booked = 0, pending = 0;
    computeMovieSeatCounts(m, &avail, &booked, &pending);

    snprintf(
        buf, bufSize,
        "{\"ok\":true,\"dataStructure\":\"Singly Linked List (searchMovie)\","
        "\"movie\":{\"id\":%d,\"name\":\"%s\",\"price\":%.2f,"
        "\"totalSeats\":%d,\"availableSeats\":%d,"
        "\"bookedSeats\":%d,\"pendingSeats\":%d}}",
        m->id, escapedName, m->price,
        MAX_SEATS, avail, booked, pending
    );
}

void buildSeatsJson(int id, char *buf, size_t bufSize) {
    struct Movie *m = searchMovie(id);
    if (m == NULL) {
        snprintf(buf, bufSize, "{\"ok\":false,\"error\":\"Movie not found.\"}");
        return;
    }

    char escapedName[128];
    jsonEscape(m->name, escapedName, sizeof(escapedName));

    int avail = 0, booked = 0, pending = 0;
    computeMovieSeatCounts(m, &avail, &booked, &pending);

    size_t pos = 0;
    pos += (size_t)snprintf(
        buf + pos, bufSize - pos,
        "{\"ok\":true,\"dataStructure\":\"Static Array[30] + Circular Queue Check\","
        "\"movieId\":%d,\"movieName\":\"%s\",\"price\":%.2f,"
        "\"totalSeats\":%d,\"availableSeats\":%d,\"bookedSeats\":%d,\"pendingSeats\":%d,"
        "\"seats\":[",
        m->id, escapedName, m->price,
        MAX_SEATS, avail, booked, pending
    );

    for (int i = 0; i < MAX_SEATS && pos + 128 < bufSize; i++) {
        int seatNum = i + 1;
        const char *state = "available";
        if (m->seats[i] == 1) {
            state = "booked";
        } else if (isSeatPending(m->id, seatNum)) {
            state = "pending";
        }
        int row = i / 10;
        int col = (i % 10) + 1;
        char rowLabel = (char)('A' + row);

        pos += (size_t)snprintf(
            buf + pos, bufSize - pos,
            "%s{\"seat\":%d,\"label\":\"%c%d\",\"row\":\"%c\",\"col\":%d,\"status\":\"%s\"}",
            i == 0 ? "" : ",",
            seatNum, rowLabel, col, rowLabel, col, state
        );
    }

    snprintf(buf + pos, bufSize - pos, "]}");
}

void buildPendingJson(char *buf, size_t bufSize) {
    size_t pos = 0;
    pos += (size_t)snprintf(
        buf + pos, bufSize - pos,
        "{\"ok\":true,\"dataStructure\":\"Circular Queue\","
        "\"front\":%d,\"rear\":%d,\"count\":%d,\"capacity\":%d,\"pending\":[",
        q.front, q.rear, q.count, MAX_QUEUE
    );

    if (q.count > 0) {
        int i = q.front;
        for (int j = 0; j < q.count && pos + 512 < bufSize; j++) {
            struct Booking b = q.data[i];
            struct Movie *m = searchMovie(b.movieID);

            char custEsc[128], movieEsc[128], tsEsc[64];
            jsonEscape(b.customer, custEsc, sizeof(custEsc));
            jsonEscape(m != NULL ? m->name : "Unavailable", movieEsc, sizeof(movieEsc));
            jsonEscape(getBookingTimestamp(b.bookingID), tsEsc, sizeof(tsEsc));

            pos += (size_t)snprintf(
                buf + pos, bufSize - pos,
                "%s{\"bookingId\":%d,\"customer\":\"%s\",\"movieId\":%d,"
                "\"movieName\":\"%s\",\"price\":%.2f,\"seat\":%d,"
                "\"status\":\"PENDING\",\"queuePosition\":%d,\"circularIndex\":%d,\"createdAt\":\"%s\"}",
                j == 0 ? "" : ",",
                b.bookingID, custEsc, b.movieID,
                movieEsc, m != NULL ? m->price : 0.0f, b.seat,
                j + 1, i, tsEsc
            );

            i = (i + 1) % MAX_QUEUE;
        }
    }

    snprintf(buf + pos, bufSize - pos, "]}");
}

void buildHistoryJson(char *buf, size_t bufSize) {
    size_t pos = 0;
    pos += (size_t)snprintf(
        buf + pos, bufSize - pos,
        "{\"ok\":true,\"dataStructure\":\"Stack (LIFO Top-to-Bottom)\","
        "\"top\":%d,\"count\":%d,\"capacity\":%d,\"bookings\":[",
        s.top, s.top + 1, MAX_STACK
    );

    int first = 1;
    for (int i = s.top; i >= 0 && pos + 512 < bufSize; i--) {
        struct Booking b = s.data[i];
        struct Movie *m = searchMovie(b.movieID);

        char custEsc[128], movieEsc[128], tsEsc[64];
        jsonEscape(b.customer, custEsc, sizeof(custEsc));
        jsonEscape(m != NULL ? m->name : "Unavailable", movieEsc, sizeof(movieEsc));
        jsonEscape(getBookingTimestamp(b.bookingID), tsEsc, sizeof(tsEsc));

        pos += (size_t)snprintf(
            buf + pos, bufSize - pos,
            "%s{\"bookingId\":%d,\"customer\":\"%s\",\"movieId\":%d,"
            "\"movieName\":\"%s\",\"price\":%.2f,\"seat\":%d,"
            "\"status\":\"%s\",\"statusCode\":%d,\"stackIndex\":%d,\"createdAt\":\"%s\"}",
            first ? "" : ",",
            b.bookingID, custEsc, b.movieID,
            movieEsc, m != NULL ? m->price : 0.0f, b.seat,
            b.status == 1 ? "CONFIRMED" : "CANCELLED", b.status, i, tsEsc
        );
        first = 0;
    }

    snprintf(buf + pos, bufSize - pos, "]}");
}

void buildStatsJson(char *buf, size_t bufSize) {
    int totalMovies = 0;
    int totalSeats = 0;
    int availableSeats = 0;
    int bookedSeats = 0;
    int pendingSeats = 0;

    struct Movie *temp = head;
    while (temp != NULL) {
        totalMovies++;
        totalSeats += MAX_SEATS;
        int a = 0, b = 0, p = 0;
        computeMovieSeatCounts(temp, &a, &b, &p);
        availableSeats += a;
        bookedSeats += b;
        pendingSeats += p;
        temp = temp->next;
    }

    int confirmedCount = 0;
    int cancelledCount = 0;
    double totalRevenue = 0.0;

    for (int i = s.top; i >= 0; i--) {
        if (s.data[i].status == 1) {
            confirmedCount++;
            struct Movie *m = searchMovie(s.data[i].movieID);
            if (m != NULL) {
                totalRevenue += m->price;
            }
        } else {
            cancelledCount++;
        }
    }

    snprintf(
        buf, bufSize,
        "{\"ok\":true,"
        "\"totalMovies\":%d,\"maxMovies\":%d,"
        "\"totalSeats\":%d,\"availableSeats\":%d,"
        "\"bookedSeats\":%d,\"pendingSeats\":%d,"
        "\"pendingQueueCount\":%d,\"queueFront\":%d,\"queueRear\":%d,\"queueCapacity\":%d,"
        "\"stackTop\":%d,\"historyCount\":%d,\"stackCapacity\":%d,"
        "\"confirmedBookings\":%d,\"cancelledBookings\":%d,"
        "\"totalRevenue\":%.2f,\"nextBookingId\":%d}",
        totalMovies, MAX_MOVIES,
        totalSeats, availableSeats,
        bookedSeats, pendingSeats,
        q.count, q.front, q.rear, MAX_QUEUE,
        s.top, s.top + 1, MAX_STACK,
        confirmedCount, cancelledCount,
        totalRevenue, nextBookingID
    );
}
