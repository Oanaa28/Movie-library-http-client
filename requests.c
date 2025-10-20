#include "requests.h"
#include "helper.h"
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <stdbool.h>
#include "client.h"

void emit_auth_and_cookies(char *message, char **headers, int count) {
    bool cookie_oki = false;
    char cookie_line[LINE_MAX_LEN] = {0};

    for (int i = 0; i < count; i++) {
        if (strncmp(headers[i], "Authorization: ", 15) == 0) {
            // adaugare header Authorization
            compute_message(message, headers[i]);
        } else {
            // concatenare cookie-uri intr-o linie 
            if (!cookie_oki) {
                snprintf(cookie_line, LINE_MAX_LEN, "Cookie: %s", headers[i]);
                cookie_oki = true;
            } else {
                strncat(cookie_line, "; ", LINE_MAX_LEN - strlen(cookie_line) - 1);
                strncat(cookie_line, headers[i], LINE_MAX_LEN - strlen(cookie_line) - 1);
            }
        }
    }
    // adaug linia finala (dc exista)
    if (cookie_oki) {
        compute_message(message, cookie_line);
    }
}
// functie pt. generarea unei cereri HTTP de tip GET
char *compute_get_request(char *host, char *url, char *query_params, char **cookies, int nrCookies){
    char *message = calloc(5000, sizeof(char));
    char line[LINE_MAX_LEN];

    if (query_params)
        snprintf(line, LINE_MAX_LEN, "GET %s?%s HTTP/1.1", url, query_params);
    else
        snprintf(line, LINE_MAX_LEN, "GET %s HTTP/1.1", url);
    compute_message(message, line);

    snprintf(line, LINE_MAX_LEN, "Host: %s", host);
    compute_message(message, line);

    if (cookies && nrCookies > 0) {
        emit_auth_and_cookies(message, cookies, nrCookies);
    }

    compute_message(message, "");
    return message;
}

// functie pt. generarea unei cereri HTTP de tip POST
char *compute_post_request(char *host, char *url, char *content_type, char **body_data, int body_data_fields_count,
                           char **cookies, int nrCookies){
    char *message = calloc(5000, sizeof(char));
    char line[LINE_MAX_LEN];
    int body_length = 0;


    snprintf(line, LINE_MAX_LEN, "POST %s HTTP/1.1", url);
    compute_message(message, line);

    snprintf(line, LINE_MAX_LEN, "Host: %s", host);
    compute_message(message, line);

    snprintf(line, LINE_MAX_LEN, "Content-Type: %s", content_type);
    compute_message(message, line);

    char *body_buffer = NULL;

    if (strcmp(content_type, "application/json") == 0) {
        body_buffer = strdup(body_data[0]);
    } else {
        body_buffer = calloc(5000, sizeof(char));
        for (int i = 0; i < body_data_fields_count; i++) {
            strncat(body_buffer, body_data[i], 5000 - strlen(body_buffer) - 1);
            if (i + 1 < body_data_fields_count) {
                strncat(body_buffer, "&", 5000 - strlen(body_buffer) - 1);
            }
        }
    }

    body_length = strlen(body_buffer);

    snprintf(line, LINE_MAX_LEN, "Content-Length: %d", body_length);
    compute_message(message, line);

    if (cookies && nrCookies > 0) {
        emit_auth_and_cookies(message, cookies, nrCookies);
    }

    compute_message(message, "");

    strncat(message, body_buffer, 5000 - strlen(message) - 1);

    return message;
}

// functie pt. generarea unei cereri HTTP de tip PUT
char *compute_put_request(char *host, char *url, char *content_type, char **body_data, int body_data_fields_count,
                          char **cookies, int nrCookies){
    char *message = calloc(5000, sizeof(char));
    char line[LINE_MAX_LEN];
    char body_buffer[5000] = {0};
    int body_length = 0;

    snprintf(line, LINE_MAX_LEN, "PUT %s HTTP/1.1", url);
    compute_message(message, line);

    snprintf(line, LINE_MAX_LEN, "Host: %s", host);
    compute_message(message, line);

    snprintf(line, LINE_MAX_LEN, "Content-Type: %s", content_type);
    compute_message(message, line);

    for (int i = 0; i < body_data_fields_count; i++) {
        strncat(body_buffer, body_data[i], 5000 - strlen(body_buffer) - 1);
        if (i + 1 < body_data_fields_count) {
            strncat(body_buffer, "&", 5000 - strlen(body_buffer) - 1);
        }
    }
    body_length = strlen(body_buffer);

    snprintf(line, LINE_MAX_LEN, "Content-Length: %d", body_length);
    compute_message(message, line);

    if (cookies && nrCookies > 0) {
        emit_auth_and_cookies(message, cookies, nrCookies);
    }

    compute_message(message, "");
    strncat(message, body_buffer, 5000 - strlen(message) - 1);
    return message;
}

// functie pt. generarea unei cereri HTTP de tip DELETE
char *compute_delete_request(char *host, char *url, char **cookies, int nrCookies) {
    char *message = calloc(5000, sizeof(char));
    char line[LINE_MAX_LEN];

    snprintf(line, LINE_MAX_LEN, "DELETE %s HTTP/1.1", url);
    compute_message(message, line);

    snprintf(line, LINE_MAX_LEN, "Host: %s", host);
    compute_message(message, line);

    if (cookies && nrCookies > 0) {
        emit_auth_and_cookies(message, cookies, nrCookies);
    }

    compute_message(message, "");
    return message;
}
