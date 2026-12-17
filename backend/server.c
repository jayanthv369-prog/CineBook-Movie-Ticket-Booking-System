#ifdef _WIN32
  #define _WIN32_WINNT 0x0600
  #include <winsock2.h>
  #include <ws2tcpip.h>
  typedef SOCKET sock_t;
  #define INVALID_SOCK INVALID_SOCKET
  #define CLOSE_SOCK closesocket
#else
  #include <arpa/inet.h>
  #include <netinet/in.h>
  #include <sys/socket.h>
  #include <unistd.h>
  typedef int sock_t;
  #define INVALID_SOCK (-1)
  #define CLOSE_SOCK close
#endif

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "cinebook.h"

#define DEFAULT_PORT 8080
#define REQ_BUF_SIZE 65536
#define RESP_BUF_SIZE 131072
#define STATE_FILE_PATH "database/cinebook_state.dat"
#define FRONTEND_DIR "frontend"

/* ================= STRING & URL HELPERS ================= */

static int strcasecmp_portable(const char *a, const char *b) {
    while (*a && *b) {
        int ca = tolower((unsigned char)*a);
        int cb = tolower((unsigned char)*b);
        if (ca != cb) return ca - cb;
        a++;
        b++;
    }
    return tolower((unsigned char)*a) - tolower((unsigned char)*b);
}

static const char* findHeaderCaseInsensitive(const char *headers, const char *name) {
    size_t nameLen = strlen(name);
    const char *p = headers;
    while (*p != '\0') {
        const char *lineEnd = strstr(p, "\r\n");
        size_t lineLen = lineEnd ? (size_t)(lineEnd - p) : strlen(p);
        if (lineLen > nameLen + 1) {
            int match = 1;
            for (size_t i = 0; i < nameLen; i++) {
                if (tolower((unsigned char)p[i]) != tolower((unsigned char)name[i])) {
                    match = 0;
                    break;
                }
            }
            if (match && p[nameLen] == ':') {
                const char *val = p + nameLen + 1;
                while (*val == ' ' || *val == '\t') val++;
                return val;
            }
        }
        if (!lineEnd) break;
        p = lineEnd + 2;
    }
    return NULL;
}

static void urlDecode(const char *src, char *dst, size_t dstSize) {
    size_t j = 0;
    for (size_t i = 0; src[i] != '\0' && j + 1 < dstSize; i++) {
        if (src[i] == '%' && isxdigit((unsigned char)src[i + 1]) && isxdigit((unsigned char)src[i + 2])) {
            char hex[3] = { src[i + 1], src[i + 2], '\0' };
            dst[j++] = (char)strtol(hex, NULL, 16);
            i += 2;
        } else if (src[i] == '+') {
            dst[j++] = ' ';
        } else {
            dst[j++] = src[i];
        }
    }
    dst[j] = '\0';
}

static void extractQueryParam(const char *query, const char *key, char *out, size_t outSize) {
    out[0] = '\0';
    if (query == NULL || query[0] == '\0') return;
    size_t keyLen = strlen(key);
    const char *p = query;
    while (*p != '\0') {
        const char *amp = strchr(p, '&');
        size_t len = amp ? (size_t)(amp - p) : strlen(p);
        if (len > keyLen && strncmp(p, key, keyLen) == 0 && p[keyLen] == '=') {
            char raw[512];
            size_t vLen = len - keyLen - 1;
            if (vLen >= sizeof(raw)) vLen = sizeof(raw) - 1;
            memcpy(raw, p + keyLen + 1, vLen);
            raw[vLen] = '\0';
            urlDecode(raw, out, outSize);
            return;
        }
        if (!amp) break;
        p = amp + 1;
    }
}

/* ================= MINIMAL SAFE JSON PARSER ================= */

static const char* findJsonKeyValue(const char *json, const char *key) {
    if (json == NULL || key == NULL) return NULL;
    size_t keyLen = strlen(key);
    const char *p = json;
    int inString = 0;

    while (*p != '\0') {
        if (*p == '\\' && inString) {
            if (*(p + 1) != '\0') p += 2;
            else break;
            continue;
        }
        if (*p == '"') {
            if (!inString) {
                /* Start of a quoted token */
                if (strncmp(p + 1, key, keyLen) == 0 && p[1 + keyLen] == '"') {
                    const char *after = p + 1 + keyLen + 1;
                    while (*after == ' ' || *after == '\t' || *after == '\r' || *after == '\n') {
                        after++;
                    }
                    if (*after == ':') {
                        after++;
                        while (*after == ' ' || *after == '\t' || *after == '\r' || *after == '\n') {
                            after++;
                        }
                        return after;
                    }
                }
            }
            inString = !inString;
        }
        p++;
    }
    return NULL;
}

static int jsonGetInt(const char *json, const char *key, int *out) {
    const char *v = findJsonKeyValue(json, key);
    if (v == NULL) return 0;
    char *end = NULL;
    long val = strtol(v, &end, 10);
    if (end == v) return 0;
    *out = (int)val;
    return 1;
}

static int jsonGetFloat(const char *json, const char *key, float *out) {
    const char *v = findJsonKeyValue(json, key);
    if (v == NULL) return 0;
    char *end = NULL;
    double val = strtod(v, &end);
    if (end == v) return 0;
    *out = (float)val;
    return 1;
}

static int jsonGetBool(const char *json, const char *key, int *out) {
    const char *v = findJsonKeyValue(json, key);
    if (v == NULL) return 0;
    if (strncmp(v, "true", 4) == 0) {
        *out = 1;
        return 1;
    }
    if (strncmp(v, "false", 5) == 0) {
        *out = 0;
        return 1;
    }
    return 0;
}

static int jsonGetString(const char *json, const char *key, char *out, size_t outSize) {
    const char *v = findJsonKeyValue(json, key);
    if (v == NULL || *v != '"') return 0;
    v++;
    size_t j = 0;
    while (*v != '\0' && *v != '"' && j + 1 < outSize) {
        if (*v == '\\' && *(v + 1) != '\0') {
            v++;
            if (*v == 'n') out[j++] = '\n';
            else if (*v == 'r') out[j++] = '\r';
            else if (*v == 't') out[j++] = '\t';
            else out[j++] = *v;
        } else {
            out[j++] = *v;
        }
        v++;
    }
    out[j] = '\0';
    return 1;
}

static int jsonGetIntArray(const char *json, const char *key, int *outArr, int maxCount, int *outCount) {
    const char *v = findJsonKeyValue(json, key);
    if (v == NULL || *v != '[') return 0;
    v++;
    int count = 0;
    while (*v != '\0' && *v != ']' && count < maxCount) {
        while (*v == ' ' || *v == '\t' || *v == '\r' || *v == '\n' || *v == ',') {
            v++;
        }
        if (*v == ']' || *v == '\0') break;
        char *end = NULL;
        long val = strtol(v, &end, 10);
        if (end == v) break;
        outArr[count++] = (int)val;
        v = end;
    }
    *outCount = count;
    return count > 0;
}

/* ================= HTTP RESPONSE HELPERS ================= */

static void sendAll(sock_t client, const char *data, size_t len) {
    size_t sent = 0;
    while (sent < len) {
        int n = send(client, data + sent, (int)(len - sent), 0);
        if (n <= 0) break;
        sent += (size_t)n;
    }
}

static void sendHttpResponse(sock_t client, int statusCode, const char *statusText,
                             const char *contentType, const char *body, size_t bodyLen) {
    char header[1024];
    int hLen = snprintf(
        header, sizeof(header),
        "HTTP/1.1 %d %s\r\n"
        "Content-Type: %s\r\n"
        "Content-Length: %lu\r\n"
        "Access-Control-Allow-Origin: *\r\n"
        "Access-Control-Allow-Methods: GET, POST, OPTIONS\r\n"
        "Access-Control-Allow-Headers: Content-Type\r\n"
        "Cache-Control: no-store\r\n"
        "Connection: close\r\n\r\n",
        statusCode, statusText, contentType, (unsigned long)bodyLen
    );
    sendAll(client, header, (size_t)hLen);
    if (body != NULL && bodyLen > 0) {
        sendAll(client, body, bodyLen);
    }
}

static void sendJson(sock_t client, int statusCode, const char *statusText, const char *jsonBody) {
    sendHttpResponse(client, statusCode, statusText, "application/json; charset=utf-8",
                     jsonBody, strlen(jsonBody));
}

static void sendJsonError(sock_t client, int statusCode, const char *statusText, const char *message) {
    char esc[512];
    char body[640];
    jsonEscape(message, esc, sizeof(esc));
    snprintf(body, sizeof(body), "{\"ok\":false,\"error\":\"%s\"}", esc);
    sendJson(client, statusCode, statusText, body);
}

static const char* getMimeType(const char *path) {
    const char *ext = strrchr(path, '.');
    if (!ext) return "application/octet-stream";
    if (strcasecmp_portable(ext, ".html") == 0) return "text/html; charset=utf-8";
    if (strcasecmp_portable(ext, ".css") == 0)  return "text/css; charset=utf-8";
    if (strcasecmp_portable(ext, ".js") == 0)   return "application/javascript; charset=utf-8";
    if (strcasecmp_portable(ext, ".json") == 0) return "application/json; charset=utf-8";
    if (strcasecmp_portable(ext, ".svg") == 0)  return "image/svg+xml";
    if (strcasecmp_portable(ext, ".png") == 0)  return "image/png";
    if (strcasecmp_portable(ext, ".jpg") == 0 || strcasecmp_portable(ext, ".jpeg") == 0) return "image/jpeg";
    if (strcasecmp_portable(ext, ".ico") == 0)  return "image/x-icon";
    return "application/octet-stream";
}

static void serveStaticFile(sock_t client, const char *reqPath) {
    char cleanPath[512];
    if (strcmp(reqPath, "/") == 0) {
        snprintf(cleanPath, sizeof(cleanPath), "%s/index.html", FRONTEND_DIR);
    } else {
        if (strstr(reqPath, "..") != NULL || strchr(reqPath, '\\') != NULL) {
            sendJsonError(client, 403, "Forbidden", "Invalid path.");
            return;
        }
        snprintf(cleanPath, sizeof(cleanPath), "%s%s", FRONTEND_DIR, reqPath);
    }

    FILE *fp = fopen(cleanPath, "rb");
    if (fp == NULL) {
        /* Try appending .html for clean route URLs */
        char htmlFallback[520];
        if (strstr(reqPath, ".") == NULL && strcmp(reqPath, "/") != 0) {
            snprintf(htmlFallback, sizeof(htmlFallback), "%s%s.html", FRONTEND_DIR, reqPath);
            fp = fopen(htmlFallback, "rb");
            if (fp != NULL) {
                snprintf(cleanPath, sizeof(cleanPath), "%s", htmlFallback);
            }
        }
    }

    if (fp == NULL) {
        const char *notFound = "<!DOCTYPE html><html><body style='background:#0a0d14;color:#fff;font-family:sans-serif;padding:40px;'><h1>404 - Page Not Found</h1><p><a href='/' style='color:#e50914;'>Return to CineBook Home</a></p></body></html>";
        sendHttpResponse(client, 404, "Not Found", "text/html; charset=utf-8", notFound, strlen(notFound));
        return;
    }

    fseek(fp, 0, SEEK_END);
    long fileSize = ftell(fp);
    fseek(fp, 0, SEEK_SET);

    if (fileSize < 0 || fileSize > 4 * 1024 * 1024) {
        fclose(fp);
        sendJsonError(client, 500, "Internal Server Error", "Invalid file size.");
        return;
    }

    char *buf = (char*)malloc((size_t)fileSize + 1);
    if (buf == NULL) {
        fclose(fp);
        sendJsonError(client, 500, "Internal Server Error", "Memory allocation failed.");
        return;
    }

    size_t nRead = fread(buf, 1, (size_t)fileSize, fp);
    fclose(fp);

    sendHttpResponse(client, 200, "OK", getMimeType(cleanPath), buf, nRead);
    free(buf);
}

/* ================= API ROUTE HANDLERS ================= */

static void handlePostMovie(sock_t client, const char *body) {
    char name[64] = {0};
    float price = 0.0f;
    int id = 0;

    if (!jsonGetString(body, "name", name, sizeof(name))) {
        sendJsonError(client, 400, "Bad Request", "Movie name is required.");
        return;
    }

    /* Trim leading/trailing spaces */
    size_t len = strlen(name);
    while (len > 0 && isspace((unsigned char)name[len - 1])) {
        name[--len] = '\0';
    }
    if (len == 0 || len >= 50) {
        sendJsonError(client, 400, "Bad Request", "Movie name must be 1 to 49 characters.");
        return;
    }

    if (!jsonGetFloat(body, "price", &price) || price <= 0.0f) {
        sendJsonError(client, 400, "Bad Request", "Ticket price must be greater than 0.");
        return;
    }

    if (!jsonGetInt(body, "id", &id) || id <= 0) {
        id = getNextMovieID();
    }

    if (id < 1 || id > 999999) {
        sendJsonError(client, 400, "Bad Request", "Movie ID must be between 1 and 999999.");
        return;
    }

    int res = addMovie(id, name, price);
    if (res == 0) {
        sendJsonError(client, 409, "Conflict", "Movie ID already exists in Linked List.");
        return;
    }
    if (res < 0) {
        sendJsonError(client, 400, "Bad Request", "Could not add movie (limit reached or invalid data).");
        return;
    }

    saveState(STATE_FILE_PATH);

    char resp[1024];
    char nameEsc[128];
    jsonEscape(name, nameEsc, sizeof(nameEsc));
    snprintf(
        resp, sizeof(resp),
        "{\"ok\":true,\"message\":\"Movie added dynamically to Singly Linked List.\","
        "\"dataStructure\":\"Singly Linked List (malloc)\","
        "\"movie\":{\"id\":%d,\"name\":\"%s\",\"price\":%.2f,"
        "\"totalSeats\":%d,\"availableSeats\":%d,\"bookedSeats\":0,\"pendingSeats\":0}}",
        id, nameEsc, price, MAX_SEATS, MAX_SEATS
    );
    sendJson(client, 201, "Created", resp);
}

static void handlePostBookings(sock_t client, const char *body) {
    int movieId = 0;
    char customer[64] = {0};
    int seats[MAX_SEATS];
    int seatCount = 0;

    if (!jsonGetInt(body, "movieId", &movieId) || movieId <= 0) {
        sendJsonError(client, 400, "Bad Request", "Valid movieId is required.");
        return;
    }

    struct Movie *m = searchMovie(movieId);
    if (m == NULL) {
        sendJsonError(client, 404, "Not Found", "Movie ID not found in Linked List.");
        return;
    }

    if (!jsonGetString(body, "customer", customer, sizeof(customer))) {
        sendJsonError(client, 400, "Bad Request", "Customer name is required.");
        return;
    }
    size_t cLen = strlen(customer);
    while (cLen > 0 && isspace((unsigned char)customer[cLen - 1])) {
        customer[--cLen] = '\0';
    }
    if (cLen == 0 || cLen >= 50) {
        sendJsonError(client, 400, "Bad Request", "Customer name must be 1 to 49 characters.");
        return;
    }

    if (!jsonGetIntArray(body, "seats", seats, MAX_SEATS, &seatCount)) {
        int singleSeat = 0;
        if (jsonGetInt(body, "seat", &singleSeat)) {
            seats[0] = singleSeat;
            seatCount = 1;
        }
    }

    if (seatCount <= 0) {
        sendJsonError(client, 400, "Bad Request", "At least one seat number (1-30) is required.");
        return;
    }

    if (q.count + seatCount > MAX_QUEUE) {
        sendJsonError(client, 409, "Conflict", "Circular Queue does not have enough capacity.");
        return;
    }

    /* Validate all requested seats before enqueueing any */
    for (int i = 0; i < seatCount; i++) {
        int sNum = seats[i];
        if (sNum < 1 || sNum > MAX_SEATS) {
            char msg[128];
            snprintf(msg, sizeof(msg), "Seat %d is invalid. Must be between 1 and %d.", sNum, MAX_SEATS);
            sendJsonError(client, 400, "Bad Request", msg);
            return;
        }
        for (int k = 0; k < i; k++) {
            if (seats[k] == sNum) {
                char msg[128];
                snprintf(msg, sizeof(msg), "Duplicate seat %d in booking request.", sNum);
                sendJsonError(client, 400, "Bad Request", msg);
                return;
            }
        }
        if (m->seats[sNum - 1] == 1) {
            char msg[128];
            snprintf(msg, sizeof(msg), "Seat %d is already booked.", sNum);
            sendJsonError(client, 409, "Conflict", msg);
            return;
        }
        if (isSeatPending(movieId, sNum)) {
            char msg[128];
            snprintf(msg, sizeof(msg), "Seat %d already has a pending request in the Circular Queue.", sNum);
            sendJsonError(client, 409, "Conflict", msg);
            return;
        }
    }

    char *resp = (char*)malloc(RESP_BUF_SIZE);
    if (!resp) {
        sendJsonError(client, 500, "Internal Server Error", "Memory allocation failed.");
        return;
    }

    char custEsc[128], movieEsc[128];
    jsonEscape(customer, custEsc, sizeof(custEsc));
    jsonEscape(m->name, movieEsc, sizeof(movieEsc));

    size_t pos = 0;
    pos += (size_t)snprintf(
        resp + pos, RESP_BUF_SIZE - pos,
        "{\"ok\":true,\"message\":\"Booking request(s) added to Circular Queue.\","
        "\"dataStructure\":\"Circular Queue (enqueue)\","
        "\"bookings\":["
    );

    for (int i = 0; i < seatCount; i++) {
        struct Booking b;
        b.bookingID = nextBookingID++;
        snprintf(b.customer, sizeof(b.customer), "%s", customer);
        b.movieID = movieId;
        b.seat = seats[i];
        b.status = 1;

        enqueue(b);

        pos += (size_t)snprintf(
            resp + pos, RESP_BUF_SIZE - pos,
            "%s{\"bookingId\":%d,\"customer\":\"%s\",\"movieId\":%d,"
            "\"movieName\":\"%s\",\"price\":%.2f,\"seat\":%d,"
            "\"status\":\"PENDING\",\"createdAt\":\"%s\"}",
            i == 0 ? "" : ",",
            b.bookingID, custEsc, b.movieID,
            movieEsc, m->price, b.seat,
            getBookingTimestamp(b.bookingID)
        );
    }

    snprintf(
        resp + pos, RESP_BUF_SIZE - pos,
        "],\"queueCount\":%d,\"queueFront\":%d,\"queueRear\":%d}",
        q.count, q.front, q.rear
    );

    saveState(STATE_FILE_PATH);
    sendJson(client, 201, "Created", resp);
    free(resp);
}

static void handleProcessBooking(sock_t client, const char *body) {
    int processAll = 0;
    jsonGetBool(body, "all", &processAll);

    if (q.count == 0) {
        sendJsonError(client, 400, "Bad Request", "No pending bookings in the Circular Queue.");
        return;
    }

    int targetCount = processAll ? q.count : 1;
    char *resp = (char*)malloc(RESP_BUF_SIZE);
    if (!resp) {
        sendJsonError(client, 500, "Internal Server Error", "Memory allocation failed.");
        return;
    }

    size_t pos = 0;
    pos += (size_t)snprintf(
        resp + pos, RESP_BUF_SIZE - pos,
        "{\"ok\":true,\"dataStructure\":\"Circular Queue -> Stack (dequeue & push)\",\"processed\":["
    );

    int successCount = 0;
    char lastErr[256] = {0};

    for (int i = 0; i < targetCount; i++) {
        struct Booking b;
        char err[256] = {0};
        if (processBooking(&b, err, sizeof(err))) {
            struct Movie *m = searchMovie(b.movieID);
            char custEsc[128], movieEsc[128];
            jsonEscape(b.customer, custEsc, sizeof(custEsc));
            jsonEscape(m != NULL ? m->name : "Unavailable", movieEsc, sizeof(movieEsc));

            pos += (size_t)snprintf(
                resp + pos, RESP_BUF_SIZE - pos,
                "%s{\"bookingId\":%d,\"customer\":\"%s\",\"movieId\":%d,"
                "\"movieName\":\"%s\",\"price\":%.2f,\"seat\":%d,"
                "\"status\":\"CONFIRMED\",\"stackIndex\":%d,\"createdAt\":\"%s\"}",
                successCount == 0 ? "" : ",",
                b.bookingID, custEsc, b.movieID,
                movieEsc, m != NULL ? m->price : 0.0f, b.seat,
                s.top, getBookingTimestamp(b.bookingID)
            );
            successCount++;
        } else {
            snprintf(lastErr, sizeof(lastErr), "%s", err);
            if (!processAll) {
                saveState(STATE_FILE_PATH);
                free(resp);
                sendJsonError(client, 409, "Conflict", lastErr);
                return;
            }
        }
    }

    saveState(STATE_FILE_PATH);

    snprintf(
        resp + pos, RESP_BUF_SIZE - pos,
        "],\"processedCount\":%d,\"remainingQueueCount\":%d,\"stackTop\":%d}",
        successCount, q.count, s.top
    );

    sendJson(client, 200, "OK", resp);
    free(resp);
}

static void handleCancelBooking(sock_t client, const char *body) {
    int bookingId = 0;
    if (!jsonGetInt(body, "bookingId", &bookingId) || bookingId <= 0) {
        sendJsonError(client, 400, "Bad Request", "Valid bookingId is required.");
        return;
    }

    struct Booking b;
    char err[256] = {0};
    if (!cancelBookingByID(bookingId, &b, err, sizeof(err))) {
        int code = (strstr(err, "not found") != NULL) ? 404 : 400;
        const char *text = (code == 404) ? "Not Found" : "Bad Request";
        sendJsonError(client, code, text, err);
        return;
    }

    saveState(STATE_FILE_PATH);

    struct Movie *m = searchMovie(b.movieID);
    char custEsc[128], movieEsc[128], resp[1024];
    jsonEscape(b.customer, custEsc, sizeof(custEsc));
    jsonEscape(m != NULL ? m->name : "Unavailable", movieEsc, sizeof(movieEsc));

    snprintf(
        resp, sizeof(resp),
        "{\"ok\":true,\"message\":\"Booking cancelled in Stack and seat freed in Movie array.\","
        "\"dataStructure\":\"Stack Search + Seat Array Update\","
        "\"booking\":{\"bookingId\":%d,\"customer\":\"%s\",\"movieId\":%d,"
        "\"movieName\":\"%s\",\"price\":%.2f,\"seat\":%d,\"status\":\"CANCELLED\"}}",
        b.bookingID, custEsc, b.movieID,
        movieEsc, m != NULL ? m->price : 0.0f, b.seat
    );
    sendJson(client, 200, "OK", resp);
}

/* ================= REQUEST DISPATCHER ================= */

static void handleClient(sock_t client) {
    char *reqBuf = (char*)malloc(REQ_BUF_SIZE);
    if (!reqBuf) {
        CLOSE_SOCK(client);
        return;
    }

    size_t totalRead = 0;
    char *headerEnd = NULL;

    while (totalRead < REQ_BUF_SIZE - 1) {
        int n = recv(client, reqBuf + totalRead, (int)(REQ_BUF_SIZE - 1 - totalRead), 0);
        if (n <= 0) break;
        totalRead += (size_t)n;
        reqBuf[totalRead] = '\0';
        headerEnd = strstr(reqBuf, "\r\n\r\n");
        if (headerEnd != NULL) break;
    }

    if (headerEnd == NULL) {
        free(reqBuf);
        CLOSE_SOCK(client);
        return;
    }

    size_t headerBytes = (size_t)(headerEnd - reqBuf) + 4;
    int contentLength = 0;
    const char *clHeader = findHeaderCaseInsensitive(reqBuf, "Content-Length");
    if (clHeader != NULL) {
        contentLength = atoi(clHeader);
        if (contentLength < 0) contentLength = 0;
        if (headerBytes + (size_t)contentLength >= REQ_BUF_SIZE) {
            sendJsonError(client, 413, "Payload Too Large", "Request body too large.");
            free(reqBuf);
            CLOSE_SOCK(client);
            return;
        }
    }

    while (totalRead < headerBytes + (size_t)contentLength) {
        int n = recv(client, reqBuf + totalRead,
                     (int)(headerBytes + (size_t)contentLength - totalRead), 0);
        if (n <= 0) break;
        totalRead += (size_t)n;
    }
    reqBuf[totalRead] = '\0';

    char method[16] = {0};
    char fullTarget[512] = {0};
    if (sscanf(reqBuf, "%15s %511s", method, fullTarget) != 2) {
        sendJsonError(client, 400, "Bad Request", "Malformed HTTP request line.");
        free(reqBuf);
        CLOSE_SOCK(client);
        return;
    }

    if (strcmp(method, "OPTIONS") == 0) {
        sendHttpResponse(client, 204, "No Content", "text/plain", "", 0);
        free(reqBuf);
        CLOSE_SOCK(client);
        return;
    }

    char path[512] = {0};
    char query[512] = {0};
    char *qMark = strchr(fullTarget, '?');
    if (qMark != NULL) {
        size_t pLen = (size_t)(qMark - fullTarget);
        if (pLen >= sizeof(path)) pLen = sizeof(path) - 1;
        memcpy(path, fullTarget, pLen);
        path[pLen] = '\0';
        snprintf(query, sizeof(query), "%s", qMark + 1);
    } else {
        snprintf(path, sizeof(path), "%s", fullTarget);
    }

    const char *body = reqBuf + headerBytes;

    /* ---- API ROUTING ---- */
    if (strncmp(path, "/api/", 5) == 0) {
        char *respBuf = (char*)malloc(RESP_BUF_SIZE);
        if (!respBuf) {
            sendJsonError(client, 500, "Internal Server Error", "Memory allocation failed.");
            free(reqBuf);
            CLOSE_SOCK(client);
            return;
        }

        if (strcmp(method, "GET") == 0 && strcmp(path, "/api/health") == 0) {
            snprintf(respBuf, RESP_BUF_SIZE,
                     "{\"ok\":true,\"service\":\"CineBook C DSA Server\",\"port\":%d}", DEFAULT_PORT);
            sendJson(client, 200, "OK", respBuf);
        } else if (strcmp(method, "GET") == 0 && strcmp(path, "/api/stats") == 0) {
            buildStatsJson(respBuf, RESP_BUF_SIZE);
            sendJson(client, 200, "OK", respBuf);
        } else if (strcmp(method, "GET") == 0 && strcmp(path, "/api/movies") == 0) {
            char searchQ[128];
            extractQueryParam(query, "q", searchQ, sizeof(searchQ));
            buildMoviesJson(respBuf, RESP_BUF_SIZE, searchQ);
            sendJson(client, 200, "OK", respBuf);
        } else if (strcmp(method, "POST") == 0 && strcmp(path, "/api/movies") == 0) {
            handlePostMovie(client, body);
        } else if (strcmp(method, "GET") == 0 && strncmp(path, "/api/movies/", 12) == 0) {
            const char *rest = path + 12;
            char *endPtr = NULL;
            long id = strtol(rest, &endPtr, 10);
            if (endPtr == rest || id <= 0) {
                sendJsonError(client, 400, "Bad Request", "Invalid movie ID.");
            } else if (*endPtr == '\0') {
                buildMovieDetailJson((int)id, respBuf, RESP_BUF_SIZE);
                int status = (searchMovie((int)id) != NULL) ? 200 : 404;
                sendJson(client, status, status == 200 ? "OK" : "Not Found", respBuf);
            } else if (strcmp(endPtr, "/seats") == 0) {
                buildSeatsJson((int)id, respBuf, RESP_BUF_SIZE);
                int status = (searchMovie((int)id) != NULL) ? 200 : 404;
                sendJson(client, status, status == 200 ? "OK" : "Not Found", respBuf);
            } else {
                sendJsonError(client, 404, "Not Found", "API endpoint not found.");
            }
        } else if (strcmp(method, "POST") == 0 && strcmp(path, "/api/bookings") == 0) {
            handlePostBookings(client, body);
        } else if (strcmp(method, "POST") == 0 && strcmp(path, "/api/bookings/process") == 0) {
            handleProcessBooking(client, body);
        } else if (strcmp(method, "GET") == 0 && strcmp(path, "/api/bookings/pending") == 0) {
            buildPendingJson(respBuf, RESP_BUF_SIZE);
            sendJson(client, 200, "OK", respBuf);
        } else if (strcmp(method, "GET") == 0 && strcmp(path, "/api/bookings/history") == 0) {
            buildHistoryJson(respBuf, RESP_BUF_SIZE);
            sendJson(client, 200, "OK", respBuf);
        } else if (strcmp(method, "POST") == 0 && strcmp(path, "/api/bookings/cancel") == 0) {
            handleCancelBooking(client, body);
        } else {
            sendJsonError(client, 404, "Not Found", "API endpoint not found.");
        }

        free(respBuf);
    } else if (strcmp(method, "GET") == 0) {
        serveStaticFile(client, path);
    } else {
        sendJsonError(client, 405, "Method Not Allowed", "Unsupported HTTP method.");
    }

    free(reqBuf);
    CLOSE_SOCK(client);
}

int main(int argc, char *argv[]) {
    int port = DEFAULT_PORT;
    if (argc >= 2) {
        int p = atoi(argv[1]);
        if (p > 0 && p <= 65535) port = p;
    } else {
        const char *envPort = getenv("PORT");
        if (envPort != NULL) {
            int p = atoi(envPort);
            if (p > 0 && p <= 65535) port = p;
        }
    }

#ifdef _WIN32
    WSADATA wsa;
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        fprintf(stderr, "WSAStartup failed.\n");
        return 1;
    }
#endif

    initCineBook(STATE_FILE_PATH);

    sock_t serverSock = socket(AF_INET, SOCK_STREAM, 0);
    if (serverSock == INVALID_SOCK) {
        fprintf(stderr, "Failed to create socket.\n");
        return 1;
    }

    int opt = 1;
    setsockopt(serverSock, SOL_SOCKET, SO_REUSEADDR, (const char*)&opt, sizeof(opt));

    struct sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_ANY);
    addr.sin_port = htons((unsigned short)port);

    if (bind(serverSock, (struct sockaddr*)&addr, sizeof(addr)) < 0) {
        fprintf(stderr, "Failed to bind on port %d.\n", port);
        CLOSE_SOCK(serverSock);
        return 1;
    }

    if (listen(serverSock, 32) < 0) {
        fprintf(stderr, "Failed to listen on socket.\n");
        CLOSE_SOCK(serverSock);
        return 1;
    }

    printf("==================================================\n");
    printf("  CineBook C DSA Engine + HTTP REST Server\n");
    printf("  Listening on: http://localhost:%d\n", port);
    printf("  Movies in Linked List: %d\n", countMovies());
    printf("  Pending in Circular Queue: %d\n", q.count);
    printf("  History in Stack: %d\n", s.top + 1);
    printf("==================================================\n");
    fflush(stdout);

    while (1) {
        struct sockaddr_in clientAddr;
#ifdef _WIN32
        int clientLen = sizeof(clientAddr);
#else
        socklen_t clientLen = sizeof(clientAddr);
#endif
        sock_t client = accept(serverSock, (struct sockaddr*)&clientAddr, &clientLen);
        if (client == INVALID_SOCK) {
            continue;
        }
        handleClient(client);
    }

    freeAllMovies();
    CLOSE_SOCK(serverSock);
#ifdef _WIN32
    WSACleanup();
#endif
    return 0;
}
