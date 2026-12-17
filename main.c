#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_MOVIES 50
#define MAX_SEATS 30
#define MAX_QUEUE 100
#define MAX_STACK 100

// ================= MOVIE STRUCTURE =================

struct Movie {
    int id;
    char name[50];
    float price;

    int seats[MAX_SEATS];

    struct Movie *next;
};

// ================= BOOKING STRUCTURE =================

struct Booking {
    int bookingID;
    char customer[50];
    int movieID;
    int seat;
    int status;
};

// ================= CIRCULAR QUEUE =================

struct Queue {
    struct Booking data[MAX_QUEUE];

    int front;
    int rear;
    int count;
};

// ================= STACK =================

struct Stack {
    struct Booking data[MAX_STACK];
    int top;
};

// ================= GLOBAL VARIABLES =================

struct Movie *head = NULL;

struct Queue q = {-1, -1, 0};

struct Stack s = {-1};

int nextBookingID = 1001;


// ================= INPUT FUNCTIONS =================

int readInt(const char *message, int min, int max) {
    char input[100];
    char *end;
    long value;

    while (1) {
        printf("%s", message);

        if (fgets(input, sizeof(input), stdin) == NULL)
            exit(0);

        value = strtol(input, &end, 10);

        while (*end == ' ' || *end == '\t')
            end++;

        if (end != input && (*end == '\n' || *end == '\0')
            && value >= min && value <= max) {
            return (int)value;
        }

        printf("Invalid input! Enter a value between %d and %d.\n",
               min, max);
    }
}

void readName(char name[], int size) {
    while (1) {
        printf("Enter Customer Name: ");

        if (fgets(name, size, stdin) == NULL)
            exit(0);

        name[strcspn(name, "\n")] = '\0';

        if (strlen(name) > 0)
            return;

        printf("Name cannot be empty!\n");
    }
}


// ================= MOVIE MANAGEMENT =================

// Search movie using Linked List

struct Movie* searchMovie(int id) {
    struct Movie *temp = head;

    while (temp != NULL) {
        if (temp->id == id)
            return temp;

        temp = temp->next;
    }

    return NULL;
}


// Add movie dynamically

void addMovie(int id, char name[], float price) {

    if (searchMovie(id) != NULL) {
        printf("Movie ID already exists!\n");
        return;
    }

    struct Movie *newNode =
        (struct Movie*)malloc(sizeof(struct Movie));

    if (newNode == NULL) {
        printf("Memory allocation failed!\n");
        return;
    }

    newNode->id = id;

    strcpy(newNode->name, name);

    newNode->price = price;

    for (int i = 0; i < MAX_SEATS; i++)
        newNode->seats[i] = 0;

    newNode->next = NULL;

    if (head == NULL) {
        head = newNode;
    } else {
        struct Movie *temp = head;

        while (temp->next != NULL)
            temp = temp->next;

        temp->next = newNode;
    }

    printf("Movie added successfully!\n");
}


// Add movie through menu

void addMovieMenu() {

    int id;
    char name[50];
    float price;

    id = readInt("Enter Movie ID: ", 1, 999999);

    if (searchMovie(id) != NULL) {
        printf("Movie ID already exists!\n");
        return;
    }

    printf("Enter Movie Name: ");

    if (fgets(name, sizeof(name), stdin) == NULL)
        return;

    name[strcspn(name, "\n")] = '\0';

    if (strlen(name) == 0) {
        printf("Movie name cannot be empty!\n");
        return;
    }

    printf("Enter Ticket Price: ");

    if (scanf("%f", &price) != 1 || price <= 0) {
        printf("Invalid price!\n");

        int ch;
        while ((ch = getchar()) != '\n' && ch != EOF);

        return;
    }

    int ch;
    while ((ch = getchar()) != '\n' && ch != EOF);

    addMovie(id, name, price);
}


// Display movies

void displayMovies() {

    struct Movie *temp = head;

    printf("\n========== AVAILABLE MOVIES ==========\n");

    if (temp == NULL) {
        printf("No movies available!\n");
        return;
    }

    while (temp != NULL) {

        printf("\nMovie ID: %d", temp->id);

        printf("\nMovie Name: %s", temp->name);

        printf("\nTicket Price: Rs. %.2f\n", temp->price);

        temp = temp->next;
    }
}


// ================= QUEUE OPERATIONS =================

// Check whether a seat is already requested

int isSeatPending(int movieID, int seat) {

    if (q.count == 0)
        return 0;

    int i = q.front;

    for (int j = 0; j < q.count; j++) {

        if (q.data[i].movieID == movieID &&
            q.data[i].seat == seat)
            return 1;

        i = (i + 1) % MAX_QUEUE;
    }

    return 0;
}


// Circular Queue Enqueue

void enqueue(struct Booking b) {

    if (q.count == MAX_QUEUE) {
        printf("Booking queue is full!\n");
        return;
    }

    if (q.count == 0)
        q.front = 0;

    q.rear = (q.rear + 1) % MAX_QUEUE;

    q.data[q.rear] = b;

    q.count++;

    printf("\nBooking request added successfully!\n");
    printf("Your Booking ID: %d\n", b.bookingID);
}


// Circular Queue Dequeue

struct Booking dequeue() {

    struct Booking b = q.data[q.front];

    q.front = (q.front + 1) % MAX_QUEUE;

    q.count--;

    if (q.count == 0) {
        q.front = -1;
        q.rear = -1;
    }

    return b;
}


// Display pending requests

void displayPendingBookings() {

    if (q.count == 0) {
        printf("\nNo pending booking requests!\n");
        return;
    }

    printf("\n========== PENDING BOOKINGS ==========\n");

    int i = q.front;

    for (int j = 0; j < q.count; j++) {

        printf("\nBooking ID: %d", q.data[i].bookingID);

        printf("\nCustomer: %s", q.data[i].customer);

        printf("\nMovie ID: %d", q.data[i].movieID);

        printf("\nSeat: %d\n", q.data[i].seat);

        i = (i + 1) % MAX_QUEUE;
    }
}


// ================= BOOKING PROCESSING =================

void processBooking() {

    if (q.count == 0) {
        printf("\nNo pending bookings!\n");
        return;
    }

    if (s.top == MAX_STACK - 1) {
        printf("Booking history stack is full!\n");
        return;
    }

    struct Booking b = dequeue();

    struct Movie *m = searchMovie(b.movieID);

    if (m == NULL || m->seats[b.seat - 1] == 1) {

        printf("Booking failed! Movie or seat unavailable.\n");
        return;
    }

    m->seats[b.seat - 1] = 1;

    // Push into Stack

    s.data[++s.top] = b;

    printf("\n========== BOOKING CONFIRMED ==========\n");

    printf("Booking ID: %d\n", b.bookingID);

    printf("Customer: %s\n", b.customer);

    printf("Movie: %s\n", m->name);

    printf("Seat Number: %d\n", b.seat);

    printf("Ticket Price: Rs. %.2f\n", m->price);

    printf("Status: CONFIRMED\n");
}


// ================= SEAT MANAGEMENT =================

void displaySeats() {

    int id = readInt("\nEnter Movie ID: ", 1, 999999);

    struct Movie *m = searchMovie(id);

    if (m == NULL) {
        printf("Movie not found!\n");
        return;
    }

    printf("\n========== SEAT ARRANGEMENT ==========\n");

    printf("Movie: %s\n\n", m->name);

    for (int i = 0; i < MAX_SEATS; i++) {

        if (m->seats[i] == 1) {

            printf("[XX] ");

        } else if (isSeatPending(m->id, i + 1)) {

            printf("[PP] ");

        } else {

            printf("[%02d] ", i + 1);
        }

        if ((i + 1) % 10 == 0)
            printf("\n");
    }

    printf("\nXX = Booked | PP = Pending | Number = Available\n");
}


// ================= STACK OPERATIONS =================

// Display booking history

void bookingHistory() {

    if (s.top == -1) {
        printf("\nNo booking history!\n");
        return;
    }

    printf("\n========== BOOKING HISTORY ==========\n");

    // Display Stack from TOP to BOTTOM

    for (int i = s.top; i >= 0; i--) {

        struct Booking b = s.data[i];

        struct Movie *m = searchMovie(b.movieID);

        printf("\nBooking ID: %d", b.bookingID);

        printf("\nCustomer: %s", b.customer);

        printf("\nMovie: %s",
               m != NULL ? m->name : "Unavailable");

        printf("\nSeat: %d", b.seat);

        if (b.status == 1)
            printf("\nStatus: CONFIRMED\n");
        else
            printf("\nStatus: CANCELLED\n");
    }
}


// Cancel booking using Booking ID

void cancelBooking() {

    if (s.top == -1) {
        printf("\nNo bookings available!\n");
        return;
    }

    int id = readInt("Enter Booking ID to cancel: ",
                     1, 999999999);

    for (int i = s.top; i >= 0; i--) {

        if (s.data[i].bookingID == id) {

            if (s.data[i].status == 0) {
                printf("This booking is already cancelled!\n");
                return;
            }

            struct Booking b = s.data[i];

            struct Movie *m = searchMovie(b.movieID);

            if (m != NULL)
                m->seats[b.seat - 1] = 0;

            // Mark booking as cancelled

            s.data[i].status = 0;

            printf("\nBooking cancelled successfully!\n");

            printf("Booking ID: %d\n", b.bookingID);

            printf("Seat Number: %d\n", b.seat);

            return;
        }
    }

    printf("Booking ID not found!\n");
}


// ================= MAIN FUNCTION =================

int main() {

    int choice, id, seat;

    char name[50];

    // Initial Movies

    addMovie(1, "Leo", 200);

    addMovie(2, "Interstellar", 250);

    addMovie(3, "Vikram", 180);

    while (1) {

        printf("\n\n========================================\n");

        printf("       CINEBOOK - MOVIE BOOKING SYSTEM\n");

        printf("========================================\n");

        printf("1. Display Movies\n");

        printf("2. Search Movie\n");

        printf("3. Add Movie\n");

        printf("4. Book Ticket\n");

        printf("5. Process Booking\n");

        printf("6. Display Seats\n");

        printf("7. Booking History\n");

        printf("8. Cancel Booking\n");

        printf("9. Display Pending Bookings\n");

        printf("10. Exit\n");

        printf("========================================\n");

        choice = readInt("Enter your choice: ", 1, 10);

        switch (choice) {

            // Display Movies

            case 1:

                displayMovies();

                break;


            // Search Movie

            case 2: {

                id = readInt("Enter Movie ID: ", 1, 999999);

                struct Movie *m = searchMovie(id);

                if (m != NULL) {

                    printf("\nMovie Found!\n");

                    printf("Name: %s\n", m->name);

                    printf("Price: Rs. %.2f\n", m->price);

                } else {

                    printf("Movie not found!\n");
                }

                break;
            }


            // Add Movie

            case 3:

                addMovieMenu();

                break;


            // Book Ticket

            case 4: {

                displayMovies();

                id = readInt("\nEnter Movie ID: ", 1, 999999);

                struct Movie *m = searchMovie(id);

                if (m == NULL) {

                    printf("Invalid Movie ID!\n");

                    break;
                }

                readName(name, sizeof(name));

                seat = readInt("Enter Seat Number (1-30): ",
                               1, MAX_SEATS);

                if (m->seats[seat - 1] == 1) {

                    printf("Seat already booked!\n");

                    break;
                }

                if (isSeatPending(id, seat)) {

                    printf("Seat already has a pending request!\n");

                    break;
                }

                struct Booking b;

                b.bookingID = nextBookingID++;

                strcpy(b.customer, name);

                b.movieID = id;

                b.seat = seat;

                b.status = 1;

                enqueue(b);

                break;
            }


            // Process Booking

            case 5:

                processBooking();

                break;


            // Display Seats

            case 6:

                displaySeats();

                break;


            // Booking History

            case 7:

                bookingHistory();

                break;


            // Cancel Booking

            case 8:

                cancelBooking();

                break;


            // Pending Bookings

            case 9:

                displayPendingBookings();

                break;


            // Exit

            case 10:

                printf("\nThank you for using CineBook!\n");

                // Free Linked List memory

                while (head != NULL) {

                    struct Movie *temp = head;

                    head = head->next;

                    free(temp);
                }

                exit(0);


            default:

                printf("Invalid choice!\n");
        }
    }

    return 0;
}