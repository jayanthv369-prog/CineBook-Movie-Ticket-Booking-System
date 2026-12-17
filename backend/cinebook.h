#ifndef CINEBOOK_H
#define CINEBOOK_H

#include <stddef.h>

#define MAX_MOVIES 50
#define MAX_SEATS 30
#define MAX_QUEUE 100
#define MAX_STACK 100

/* ================= MOVIE STRUCTURE (Singly Linked List Node) ================= */

struct Movie {
    int id;
    char name[50];
    float price;

    int seats[MAX_SEATS];

    struct Movie *next;
};

/* ================= BOOKING STRUCTURE ================= */

struct Booking {
    int bookingID;
    char customer[50];
    int movieID;
    int seat;
    int status; /* 1 = Confirmed (or active request), 0 = Cancelled */
};

/* ================= CIRCULAR QUEUE ================= */

struct Queue {
    struct Booking data[MAX_QUEUE];

    int front;
    int rear;
    int count;
};

/* ================= STACK ================= */

struct Stack {
    struct Booking data[MAX_STACK];
    int top;
};

/* ================= GLOBAL DSA STATE ================= */

extern struct Movie *head;
extern struct Queue q;
extern struct Stack s;
extern int nextBookingID;

/* ================= CORE DSA OPERATIONS ================= */

void initCineBook(const char *stateFilePath);
void freeAllMovies(void);

struct Movie* searchMovie(int id);
int addMovie(int id, const char *name, float price);
int countMovies(void);
int getNextMovieID(void);

int isSeatPending(int movieID, int seat);
int enqueue(struct Booking b);
struct Booking dequeue(void);

int processBooking(struct Booking *outBooking, char *errMsg, size_t errSize);
int cancelBookingByID(int id, struct Booking *outBooking, char *errMsg, size_t errSize);

/* ================= PERSISTENCE & JSON SERIALIZATION ================= */

int saveState(const char *stateFilePath);
int loadState(const char *stateFilePath);

void setBookingTimestamp(int bookingID, const char *timestamp);
const char* getBookingTimestamp(int bookingID);

void jsonEscape(const char *src, char *dst, size_t dstSize);
void buildMoviesJson(char *buf, size_t bufSize, const char *searchQuery);
void buildMovieDetailJson(int id, char *buf, size_t bufSize);
void buildSeatsJson(int id, char *buf, size_t bufSize);
void buildPendingJson(char *buf, size_t bufSize);
void buildHistoryJson(char *buf, size_t bufSize);
void buildStatsJson(char *buf, size_t bufSize);

#endif /* CINEBOOK_H */
