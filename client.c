#include <stdio.h>
#include <string.h>
#include "client.h"
#include "helper.h"
#include "requests.h"
#include "parson.h"
#include <stdlib.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <ctype.h>
#include <unistd.h>


char *HOST;
int PORT;

char *sessionCookie = NULL;

char *userCookie = NULL;
char *jwtToken = NULL;

// initializare conexiune cu server-ul
void init_session(char *host, int port) {
    HOST = strdup(host); // adresa server-ului
    PORT = port; // portul pe care serverul asculta
}


// extrage cookie-ul de sesiune
void store_cookie(char **dest, char *response) {
    char *hdr = strstr(response, "Set-Cookie:");
    if (!hdr) {
        return;
    }
    hdr += strlen("Set-Cookie:");
    // dublura Cookie
    // while (*hdr == ' ') hdr++;
    // if (strncmp(hdr, "Cookie: ", 8) == 0)
    //     hdr =hdr + 8;

    // final val. cookie
    char *sf = strchr(hdr, ';');
    // inceput val. cookie
    char *start = hdr;
    // calculare lg. cookie
    size_t cookie_len = 0;
    if (sf != NULL) {
        cookie_len = (size_t)(sf - start);
    } else {
        cookie_len = strlen(start);
    }
    
    char *cookie_value = (char *)malloc(cookie_len + 1);
    strncpy(cookie_value, start, cookie_len);
    cookie_value[cookie_len] = '\0';
    free(*dest);
    *dest = cookie_value;
}

bool login_admin() {
    
    if (sessionCookie) {
        printf("ERROR: Utilizator deja autentificat\n");
        return false;
    }

    bool oki_return = false;
    char username[100];
    char password[100];

    char lineToRead[200];
    // cerere username
    printf("username=");
    fflush(stdout);

    if (!fgets(lineToRead, sizeof(lineToRead), stdin) || sscanf(lineToRead, "%63s", username) != 1)
        return oki_return;

    // cerere parola
    printf("password=");
    fflush(stdout);

    if (!fgets(lineToRead, sizeof(lineToRead), stdin) || sscanf(lineToRead, "%63s", password) != 1)
        return oki_return;

    // construire request body (in format JSON)
    char *body = malloc(strlen(username) + strlen(password) + 50);
    sprintf(body,
        "{\"username\":\"%s\",\"password\":\"%s\"}",
        username, password
    );
    // construire cerere POST catre endpoint-ul de login admin
    char *msg = compute_post_request( HOST, "/api/v1/tema/admin/login", "application/json", &body, 1,
        NULL, 0 // fara cookie-uri
    );

    // trimitere cerere catre server
    int sck = open_connection(HOST, PORT, AF_INET, SOCK_STREAM, 0);
    send_to_server(sck, msg);
    //primire raspuns
    char *resp = receive_from_server(sck);
    //printf("DEBUG: raw login response:\n%s\n", resp);
    close_connection(sck); // inchidere conexiune (dupa ce am primit raspunsul)

    // extrag corpul din rasp. HTTP
    char *json = extract_json_from_response(resp);

    // daca JSON-ul nu e valid / are eroare -> error
    // (credentialele nu se potrivesc, incerc reautentificare cand e deja logat)
    if (!json || strstr(json, "\"error\"")) {
        if (json == NULL) {
            printf("ERROR: Autentificare esuata\n");
        } else {
            printf("ERROR: %s\n", json);
        }
        free(json), free(body), free(msg), free(resp);
        return oki_return;

    } else {
        // altfel succes la autentificare
        oki_return = true;
        store_cookie(&sessionCookie, resp); // extrag cookie-ul de sesiune
        printf("SUCCESS: Admin autentificat cu succes\n");

        free(json), free(body), free(msg), free(resp);
        return oki_return;
    }
}

bool add_user() {
    bool oki_return = false;
    // verificare daca admin-ul e autentificat
    if (!sessionCookie) {
        printf("ERROR: Lipsa rol admin\n");
        return oki_return;
    }
    char lineToRead[200];

    char username[100];


    // cerere username
    printf("username=");
    fflush(stdout);

    if (!fgets(lineToRead, sizeof(lineToRead), stdin)||sscanf(lineToRead, "%63s", username) != 1) {
        printf("ERROR: Format username invalid\n");
        return oki_return;
    }

    char password[100];

    // cerere password
    printf("password=");
    fflush(stdout);
    if (!fgets(lineToRead, sizeof(lineToRead), stdin)||sscanf(lineToRead, "%63s", password) != 1) {
        printf("ERROR: Format password invalid\n");
        return oki_return;
    }

    // construire obiect JSON
    char *body = malloc(strlen(username) + strlen(password) + 80);
    sprintf(body,
        "{\"username\":\"%s\",\"password\":\"%s\"}",
        username, password
    );

    // header cookie
    char *hdr = strdup(sessionCookie);
    char *msg = compute_post_request( HOST, "/api/v1/tema/admin/users","application/json", &body, 1,&hdr, 1  );

    // trimitere cerere catre server
    int sck = open_connection(HOST, PORT, AF_INET, SOCK_STREAM, 0);
    send_to_server(sck, msg);
    // primire rasp.
    char *resp = receive_from_server(sck);
    close_connection(sck); // inchdere conexiune

    // extragere corp JSON
    char *json = extract_json_from_response(resp);
    JSON_Value *root = json_parse_string(json);
    const JSON_Object *obj = json_value_get_object(root);

    // tratare erori 
    const char *err = json_object_get_string(obj, "error");
    if (err) {
        if (strstr(err, "incomplete")) {
            printf("ERROR: Informatii incomplete\n");
        } else if (strstr(err, "invalid")) {
            printf("ERROR: Informatii incorecte\n");
            } else {
                printf("ERROR: %s\n", err); // fallback general
            }
    }


    // eliberare memorie
    json_value_free(root);
    free(json), free(body), free(hdr), free(msg), free(resp);

    return oki_return;
}

bool get_users() {
    // verificare a permisiunii de admin
    if (!sessionCookie) {
        printf("ERROR: Rol admin necesar\n");
        return false;
    }

    char *headers[1];
    headers[0] = strdup(sessionCookie);
    // char *debug_req = compute_get_request(HOST, "/api/v1/tema/admin/users", NULL, headers, 1);
    //printf("DEBUG - GET /api/v1/tema/admin/users request:\n%s\n", debug_req);
    // free(debug_req);
    char *req = compute_get_request(HOST, "/api/v1/tema/admin/users", NULL, headers, 1);
    //printf("DEBUG: get_users HTTP request:\n%s\n", req);


    // trimitere cerere catre server
    int sck = open_connection(HOST, PORT, AF_INET, SOCK_STREAM, 0);
    send_to_server(sck, req);
    // primire rasp.
    char *resp = receive_from_server(sck);
    //printf("DEBUG: get_users raw response:\n%s\n", resp);
    close_connection(sck); // inchidere conexiune



    char *json = extract_json_from_response(resp);
    if (strstr(json, "\"error\"")) {
        printf("ERROR: %s\n", json);
    } else {
        JSON_Value *root = json_parse_string(json);
        JSON_Array *usersArray = json_object_get_array(json_value_get_object(root), "users");

        printf("SUCCESS: Lista utilizatorilor\n");
        size_t nr_utilizatori = json_array_get_count(usersArray);
        for (size_t i = 1; i <= nr_utilizatori; i++) {
            JSON_Object *u = json_array_get_object(usersArray, i);
            printf("#%zu %s:%s\n", i, json_object_get_string(u, "username"), json_object_get_string(u, "password"));
        }
        json_value_free(root);
    }
    free(json), free(req), free(resp);
    return true;
}
bool delete_user() {
    // verif daca sesiunea este activa (admin)
    if (!sessionCookie) {
        printf("ERROR: Rol admin necesar\n");
        return false;
    }

    // linia citita si username
    char lineToRead[200];
    char username[100];

    // cerere username
    printf("username=");
    fflush(stdout);

    // citesc linia si extrag username-ul
    if (!fgets(lineToRead, sizeof(lineToRead), stdin) || sscanf(lineToRead, "%63s", username) != 1) {
        printf("ERROR: Format username invalid\n");
        return false;
    }

    // creez header-ul cu cookie-ul de sesiune
    // char *hdr = strdup(sessionCookie);
    char *headers[2];
    headers[0] = strdup(sessionCookie);

    // construiesc URL-ul pentru stergere
    char url[200];
    sprintf(url, "/api/v1/tema/admin/users/%s", username);

    // creez request-ul DELETE
    char *msg = compute_delete_request(HOST, url, headers, 1);

    // deschid conexiunea, trimit request-ul si primesc raspunsul
    int sck = open_connection(HOST, PORT, AF_INET, SOCK_STREAM, 0);
    send_to_server(sck, msg);
    char *resp = receive_from_server(sck);
    close_connection(sck);

    // procesez raspunsul
    if (strstr(resp, "error") || strstr(resp, "400")) {
        char *json = extract_json_from_response(resp);
        if (json) 
        {
            printf("ERROR: %s\n", json);
        } else {
            printf("ERROR: Stergere esuata\n");
        }

        free(json);


    } else {
        printf("SUCCESS: Utilizator șters\n");
    }

    // eliberez memoria
    // free(hdr);
    free(msg);
    free(resp);

    return true;
}


bool logout_admin() {
    // verificare daca admin-ul era autentificat 
    if (!sessionCookie) {
        printf("ERROR: Admin neautentificat\n");
        return false;
    }

    char *hdr = strdup(sessionCookie);
    char *msg = compute_get_request(HOST,"/api/v1/tema/admin/logout",NULL, &hdr, 1);
    
    // deschid conexiunea, trimit request-ul si primesc raspunsul
    int sck = open_connection(HOST, PORT, AF_INET, SOCK_STREAM, 0);
    send_to_server(sck, msg);
    char *resp = receive_from_server(sck);
    close_connection(sck);

    free(sessionCookie); sessionCookie = NULL;

    if (strstr(resp, "ERROR") || strstr(resp, "400")) {
        char *json = extract_json_from_response(resp);
        printf("ERROR: %s\n", json ? json : "Logout esuuat");
    } else {
        printf("SUCCESS: Admin delogat\n");
    }

    free(hdr), free(msg), free(resp);
    return true;
}

char *make_auth() {
    if (!jwtToken || strlen(jwtToken) == 0) {
        // fprintf(stderr, "DEBUG: jwtToken este NULL sau gol!\n");
        return NULL;
    }
    size_t n = strlen("Authorization: Bearer ") + strlen(jwtToken) + 1;
    char *hdr = malloc(n);

    sprintf(hdr, "Authorization: Bearer %s", jwtToken);
    return hdr;
}

char *make_cookie() {
    if (!userCookie || strlen(userCookie) == 0) {
        return NULL;
    }

    size_t n = strlen("connect.sid=") + strlen(userCookie) + 1;
    char *hdr = malloc(n);
    
    sprintf(hdr, "connect.sid=%s", userCookie);
    return hdr;
}



bool login() {
    // printf("DEBUG: userCookie = %s\n", userCookie ? userCookie : "NULL");

    if (userCookie) {
        printf("ERROR: Utilizator deja autentificat\n");
        return false;
    }
    char line[200], adminUsername[64], userUsername[64], userPassword[64];

    // admin_username
    printf("admin_username=");
    fflush(stdout);
    if (!fgets(line, sizeof(line), stdin) || sscanf(line, "%63s", adminUsername) != 1)
        return false;

    // username
    printf("username=");
    fflush(stdout);
    if (!fgets(line, sizeof(line), stdin) || sscanf(line, "%63s", userUsername) != 1)
        return false;

    // password
    printf("password=");
    fflush(stdout);
    if (!fgets(line, sizeof(line), stdin) || sscanf(line, "%63s", userPassword) != 1)
        return false;

    // construire JSON-ul
    char *body = malloc(strlen(adminUsername) + strlen(userUsername) + strlen(userPassword) + 80);
    sprintf(body, "{\"admin_username\":\"%s\",\"username\":\"%s\",\"password\":\"%s\"}",
        adminUsername, userUsername, userPassword
    );
     // char *headers[1];
    // headers[0] = sessionCookie;

    // cerere HTTP pentru login user

    char *userLoginRequest = compute_post_request(HOST, "/api/v1/tema/user/login","application/json", &body, 1, 
    NULL, 0);

    // trimitere si primire raspuns
    int sck = open_connection(HOST, PORT, AF_INET, SOCK_STREAM, 0);
    send_to_server(sck, userLoginRequest);
    char *resp = receive_from_server(sck);
    // printf("DEBUG: Raspuns  server:\n%s\n", resp);

    close_connection(sck); // inchidere  conexiune

    free(body), free(userLoginRequest);

    //verificare raspuns
    int statusCode = 0;
    sscanf(resp, "HTTP/1.1 %d", &statusCode);
    if (statusCode != 200) {
        char *json = extract_json_from_response(resp);
        printf("ERROR: %s\n", json ? json : "Autentificare esuata");
        free(json), free(resp);
        return false;
    }

    // stocare cookie de sesiune pentru utilizator
    store_cookie(&userCookie, resp);
    printf("SUCCESS: Autentificare reușită\n");

    free(resp);
    return true;
}

bool get_access() {
    // verificare daca utilizatorul e conectat
    if (!userCookie) {
        printf("ERROR: Utilizator neautentificat\n");
        return false;
    }
    //char *hdr = strdup(userCookie);
    char *headers[1];
    headers[0] = strdup(userCookie);
    char *getAccessRequest = compute_get_request(HOST, "/api/v1/tema/library/access", NULL, headers, 1);
    //free(hdr);

    /// trimitere cerere catre server
    int sck = open_connection(HOST, PORT, AF_INET, SOCK_STREAM, 0);
    send_to_server(sck, getAccessRequest);
    // rasp primit
    char *getAccessResponse = receive_from_server(sck);
    close_connection(sck); // inchid conexiunea
    free(getAccessRequest);

    // extrag doar JSON-ul
    char *json = extract_json_from_response(getAccessResponse);
    free(getAccessResponse);

    if (!json || strstr(json, "error") || strstr(json, "403")) {
        printf("ERROR: Acces refuzat\n");
        free(json);
        return false;
    }

    JSON_Value *root = json_parse_string(json);
    JSON_Object *o = json_value_get_object(root);
    const char *t = json_object_get_string(o, "token");
    if (t) {
        free(jwtToken);
        jwtToken = strdup(t);
        //printf("DEBUG: jwtToken=%s\n", jwtToken); 
        printf("SUCCESS: Token JWT primit\n");
    } else {
        printf("ERROR: Token inexistent");
    }
    json_value_free(root);
    free(json);
    return true;
}


// sortare id-uri
int cmp_int(void *a, void *b) {
    return (*(int *)a - *(int *)b);
}


int cmp_movie_id(const void *a, const void *b) {
    const JSON_Object *film1 = *(JSON_Object **)a, *film2 = *(JSON_Object **)b;

    // id-urile filmelor
    int id1 = (int)json_object_get_number(film1, "id");

    int id2 = (int)json_object_get_number(film2, "id");

    return id1 - id2;
}


bool get_movies() {
    // verificare daca user-ul are acces la library
    // doar daca admin ul e autentificat
    if (!jwtToken || !userCookie) {
        printf("ERROR: Fara acces la library\n");
        return false;
    }

    char *headers[2];
    headers[0]  = make_auth();
    headers[1] = make_cookie();
    // construire cerere GET
    // includ cookie-urile
    char *moviesRequest = compute_get_request( HOST, "/api/v1/tema/library/movies", NULL, headers, 2 );

    // trimitere cerere
    int sck = open_connection(HOST, PORT, AF_INET, SOCK_STREAM, 0);
    send_to_server(sck, moviesRequest);
    // primire raspuns de la server
    char *moviesResponse = receive_from_server(sck);
    close_connection(sck); // inchidere conexiune

    // parsare JSON
    if (strstr(moviesResponse, "ERROR") || strstr(moviesResponse, "403")) {
        printf("ERROR: Fara acces la library\n");
        return false;
    }

    char *json = extract_json_from_response(moviesResponse);

    //printf("DEBUG: Raspuns JSON = %s\n", json);

    if (!json || strstr(json, "\"error\"")) {
        printf("ERROR: Raspuns invalid / nu exista filme\n");
        free(json);
        return false;
    }

    JSON_Value *jsonMovies = json_parse_string(json);

    
//     if (json_value_get_type(json_movies) == JSONArray) {
//     printf("DEBUG: JSON e array\n");
// } else if (json_value_get_type(json_movies) == JSONObject) {
//     //printf("DEBUG: JSON e obiect\n");
// }

    // free(json);
    JSON_Array *arrayMovies = json_object_get_array(json_value_get_object(jsonMovies), "movies");
    printf("SUCCESS: Lista filmelor\n");
    size_t nrMovies = json_array_get_count(arrayMovies);
    JSON_Object **movieList = malloc(nrMovies * sizeof(JSON_Object *));
    for (size_t i = 0; i < nrMovies; i++) movieList[i] = json_array_get_object(arrayMovies, i);
    // nu mai e necesar
    qsort(movieList, nrMovies, sizeof(JSON_Object *), cmp_movie_id);

    // afisare filme sortate
    for (size_t i = 0; i < nrMovies; i++) printf("#%zu %s\n", i+1, json_object_get_string(movieList[i], "title"));
    
    return true;
}

bool get_movie() {
    // daca utilizatorul nu e autentificat (nu are acces)
    if (!jwtToken || !userCookie) {
        printf("ERROR: Fara acces library\n");
        return false;
    }

    printf("id="); 
    fflush(stdout);

    char lineToRead[50];
    if (!fgets(lineToRead, sizeof(lineToRead), stdin)) {
        printf("ERROR: Format id invalid\n");
        return false;
    }
    lineToRead[strcspn(lineToRead, "\r\n")] = 0;


    int index = atoi(lineToRead);
    char stringID[16];
    if (index > 0) {
    
        // vector de headere
        char *headers2[2];
        headers2[0] = make_auth();
        headers2[1] = make_cookie();


        char *moviesRequest  = compute_get_request(HOST, "/api/v1/tema/library/movies", NULL, headers2, 2);
    
        // trimitere cerere si deschidere conexiune
        int sck = open_connection(HOST, PORT, AF_INET, SOCK_STREAM, 0);
        send_to_server(sck, moviesRequest);
        // primire raps de la server
        char *resp = receive_from_server(sck);
        close_connection(sck); // inchid conexiunea
        free(moviesRequest);

        // extract JSON array
        char *json = extract_json_from_response(resp);
        free(resp);

        JSON_Value *jsonMovies = json_parse_string(json);
        JSON_Array *arrayMovies  = json_object_get_array(json_value_get_object(jsonMovies), "movies");

        size_t nr_movies = json_array_get_count(arrayMovies);
        if (index < 1 || index > (int)nr_movies) {
            printf("ERROR: Index invalid (nu exista filmul #%d)\n", index);
            json_value_free(jsonMovies);
            free(json);
            return false;
        }

        // sortare dupa ID
        JSON_Object **movieList = malloc(nr_movies * sizeof(JSON_Object *));

        for (size_t i = 0; i < nr_movies; i++)
            movieList[i] = json_array_get_object(arrayMovies, i);

        qsort(movieList, nr_movies, sizeof(JSON_Object *), cmp_movie_id);

        int realID = (int)json_object_get_number(movieList[index - 1], "id");
        snprintf(stringID, sizeof stringID, "%d", realID);

        free(movieList);  free(json);

        json_value_free(jsonMovies);

    } // else {
    //     // // daca user-ul as scris "id=123" sau "123"
    //     // if (strncmp(lineToRead, "id=", 3) == 0) {
    //     //     strncpy(stringID, lineToRead + 3, sizeof stringID - 1);
    //     // } else {
    //         strncpy(stringID, lineToRead, sizeof stringID - 1);
    //     // }
    //     stringID[sizeof stringID - 1] = 0;
    // }

    char urlID[64];
    snprintf(urlID, sizeof urlID,"/api/v1/tema/library/movies/%s",stringID);


    char *headers2[1];
    headers2[0] = make_auth();

    // constr cerere
    char *getMovieRequest = compute_get_request( HOST, urlID, NULL, headers2, 1);

    // trimitere cerere la server
    int sck2 = open_connection(HOST, PORT, AF_INET, SOCK_STREAM, 0);
    send_to_server(sck2, getMovieRequest);
    // primire raspuns server
    char *resp2 = receive_from_server(sck2);
    close_connection(sck2);// inchidere conexiune
    free(getMovieRequest); 

    // verificare HTTP code
    int code = 0;
    sscanf(resp2, "HTTP/%*s %d", &code);
    if (code != 200) {
        printf("Error %d\n", code);
        free(resp2);
        return false;
    }

    // extract & parse JSON body
    char *body = extract_json_from_response(resp2);
    free(resp2);
    JSON_Value  *jv = json_parse_string(body);
    JSON_Object *o  = json_value_get_object(jv);

    const char *title = json_object_get_string(o, "title");
    const char *description = json_object_get_string(o, "description");

    int year = (int)json_object_get_number(o, "year");

    const char *stringRating = json_object_get_string(o, "rating");
    // determinare val double a rating ului primit
    double rating = 0.0;
    if (stringRating)
        rating = atof(stringRating);

    // afisare
    
    printf("SUCCESS: Detalii film\n");
    printf("title: %s\nyear: %d\ndescription: %s\nrating: %.1f\n", title, year, description, rating);

    fflush(stdout);

    json_value_free(jv);

    free(body);
    return true;
}

bool add_movie() {
    // verificare neautentificat -> fara acces la library
    if (!jwtToken || !userCookie) {
        printf("ERROR: Fara acces library\n");
        return false;
    }

    char title[200], year[50], description[1000], rating[50];

    printf("title="); 
    fflush(stdout);
    if (!fgets(title, sizeof(title), stdin)) return false;

    printf("year="); 
    fflush(stdout);
    if (!fgets(year, sizeof(year), stdin)) return false;

    printf("description="); 
    fflush(stdout);
    if (!fgets(description, sizeof(description), stdin)) return false;

    printf("rating=");
    fflush(stdout);
    if (!fgets(rating, sizeof(rating), stdin)) return false;


    title[strcspn(title, "\n")] = 0;
    year[strcspn(year, "\n")] = 0;
    description[strcspn(description, "\n")] = 0;
    rating[strcspn(rating, "\n")] = 0;

    // verificare daca year si rating sunt numere valide
    int yearInt = atoi(year);
    double ratingDouble = atof(rating);

    if (yearInt > 2025 || yearInt <= 1700 || ratingDouble < 0 || ratingDouble > 10) {
        printf("ERROR: Date invalide/incomplete\n");
        return false;
    }


    char *movie = malloc(strlen(title) + strlen(description) + strlen(year) + strlen(rating) + 100);
    sprintf(movie, "{\"title\":\"%s\",\"year\":%s,\"description\":\"%s\",\"rating\":%s}",
            title, year, description, rating);

    // // header JWT + Cookie
    // char auth_header[LINE_MAX_LEN];
    // snprintf(auth_header, sizeof(auth_header), "Authorization: Bearer %s", jwtToken);

    // char cookie_header[LINE_MAX_LEN];
    // snprintf(cookie_header, sizeof(cookie_header), "connect.sid=%s", userCookie);

    char *headers[2];
    headers[0] = make_auth();
    headers[1] = make_cookie();

    // obtinere filme
    char *moviesRequest = compute_post_request(HOST,"/api/v1/tema/library/movies","application/json",&movie, 1,
        headers, 2
    );

    int sck = open_connection(HOST, PORT, AF_INET, SOCK_STREAM, 0);
    send_to_server(sck, moviesRequest);
    char *resp = receive_from_server(sck);
    close_connection(sck);

    if (strstr(resp, "ERROR")) {
        printf("ERROR: Date invalide/incomplete\n");
    } else {
        printf("SUCCESS: Film adăugat\n");
    }

    free(movie), free(moviesRequest), free(resp);
    free(headers[0]), free(headers[1]);
    return true;
}

bool delete_movie() {
    // verificare daca am acces la library
    if (!jwtToken || !userCookie) {
        printf("ERROR: Fara acces la library\n");
        return false;
    }

    // prompt
    printf("id="); 
    fflush(stdout);
    char lineToRead[50];

    if (!fgets(lineToRead, sizeof(lineToRead), stdin)) {
        printf("ERROR: Format id invalid\n");
        return false;
    }
    lineToRead[strcspn(lineToRead, "\r\n")] = 0;

    // interpretare: index sau id
    int index = atoi(lineToRead);
    char id_str[16];
    if (index > 0) {
        // user-ul a introdus un index => obtin lista de filme

        char *headers[2];
        headers[1] = make_cookie();
        headers[0] = make_auth();
        char *moviesRequest = compute_get_request(HOST, "/api/v1/tema/library/movies",NULL, headers, 2 );
        // trimitere cerere
        int sck = open_connection(HOST, PORT, AF_INET, SOCK_STREAM, 0);
        send_to_server(sck, moviesRequest);
        // obtinere raspuns
        char *resp = receive_from_server(sck);
        close_connection(sck); // inchidere conexiune
        free(moviesRequest);

        char *json = extract_json_from_response(resp);
        free(resp);

        JSON_Value *jsonMovies = json_parse_string(json);
        JSON_Array *arrayMovies = json_object_get_array(json_value_get_object(jsonMovies), "movies");

        if (index < 1 || index > (int)json_array_get_count(arrayMovies)) {
            printf("ERROR: Index invalid (nu exista filmul #%d)\n", index);
            json_value_free(jsonMovies);
            free(json);
            return false;
        }

        size_t nrMovies = json_array_get_count(arrayMovies);
        JSON_Object **listMovies = malloc(nrMovies * sizeof(JSON_Object *));
        for (size_t i = 0; i < nrMovies; i++) {
            listMovies[i] = json_array_get_object(arrayMovies, i);
        }
        qsort(listMovies, nrMovies, sizeof(JSON_Object *), cmp_movie_id);

        int real_id = (int)json_object_get_number(listMovies[index - 1], "id");
        free(listMovies);

        snprintf(id_str, sizeof id_str, "%d", real_id);

        json_value_free(jsonMovies);
        free(json);
    } else {
        // // utilizatorul a scris direct un ID sau "id=NN"
        // if (strncmp(lineToRead, "id=", 3) == 0) {
        //     strncpy(id_str, lineToRead + 3, sizeof id_str - 1);
        // // } else {
        //     strncpy(id_str, lineToRead, sizeof id_str - 1);
        // // }
        // id_str[sizeof id_str - 1] = 0;
    }

    // trimitere DELETE catre /movies/:id
    char url[100];
    snprintf(url, sizeof url, "/api/v1/tema/library/movies/%s", id_str);


    char *headers[1];
    headers[0] = make_auth();

    char *moviesRequest = compute_delete_request(HOST, url, headers, 1);

    int sck = open_connection(HOST, PORT, AF_INET, SOCK_STREAM, 0);
    send_to_server(sck, moviesRequest);
    char *resp = receive_from_server(sck);
    close_connection(sck);
    free(moviesRequest);

    int code = 0;
    sscanf(resp, "HTTP/%*s %d", &code);
    if (code < 200 || code >= 300)
    {
        printf("ERROR: Filmul cu id = %s nu exista\n", id_str);
    } else {
        printf("SUCCESS: Film șters cu succes\n");
    }  
    

    free(resp);
    return true;
}
// functie pentru debug 
bool delete_all_movies() {
    if (!jwtToken || !userCookie) {
        printf("ERROR: Fara acces library\n");
        return false;
    }

    char *headers[2];
    headers[0] = make_auth();
    headers[1] = make_cookie();
    char *moviesRequest = compute_get_request(HOST, "/api/v1/tema/library/movies",NULL,headers, 2);

    int sck = open_connection(HOST, PORT, AF_INET, SOCK_STREAM, 0);
    send_to_server(sck, moviesRequest);
    char *resp = receive_from_server(sck);
    close_connection(sck);
    free(moviesRequest);

    char *json = extract_json_from_response(resp);
    free(resp);

    JSON_Value *root = json_parse_string(json);
    free(json);
    JSON_Array *arrayMovies = json_object_get_array(json_value_get_object(root), "movies");
    json_value_free(root);
    size_t count = json_array_get_count(arrayMovies);
    if (count == 0) {
        printf("Nu exista filme de sters\n");
        return true;
    }

    // extrag si sortez filmele dupa ID
    JSON_Object **listMovies = malloc(count * sizeof(JSON_Object *));
    for (size_t i = 0; i < count; i++)
        listMovies[i] = json_array_get_object(arrayMovies, i);
     free(listMovies);
    qsort(listMovies, count, sizeof(JSON_Object *), cmp_movie_id);
    // stergere
    for (size_t i = 0; i < count; i++) {
        int id = (int)json_object_get_number(listMovies[i], "id");

        char url[100];
        snprintf(url, sizeof(url), "/api/v1/tema/library/movies/%d", id);

        char *headers2[1];
        headers2[0] = make_auth();

        char *deleteMoviesRequest  = compute_delete_request(HOST, url, headers2, 1);
        int s = open_connection(HOST, PORT, AF_INET, SOCK_STREAM, 0);
        send_to_server(s, deleteMoviesRequest);
        close_connection(s);

    }

    return true;
}

bool update_movie() {
    // verificare daca am acces la library
    if (!jwtToken || !userCookie) {
        printf("ERROR: Fara acces la library\n");
        return false;
    }

    char lineToRead[LINE_MAX_LEN], id[20], title[200], year_s[20], description[1000], rating_s[20];

    // citire ID sau index
    printf("id="); 
    fflush(stdout);

    if (!fgets(lineToRead, sizeof(lineToRead), stdin)) return false;
    lineToRead[strcspn(lineToRead, "\n")] = 0;

    int index = atoi(lineToRead);
    // if (index <= 0) {
    //     strncpy(id, lineToRead, sizeof(id) - 1);
    //     id[sizeof(id) - 1] = 0;
    // }
    if (index > 0) {
        // convertire index intr-un ID real din lista de filme
        
        char *headers[2];
        headers[0] = make_auth();
        headers[1] = make_cookie();

        char *req = compute_get_request(HOST, "/api/v1/tema/library/movies", NULL, headers, 2);

        int sck = open_connection(HOST, PORT, AF_INET, SOCK_STREAM, 0);
        send_to_server(sck, req);
        char *resp = receive_from_server(sck);
        close_connection(sck);


        free(req);

        char *json = extract_json_from_response(resp);
        free(resp);

        JSON_Value *root = json_parse_string(json);
        JSON_Array *arr = json_object_get_array(json_value_get_object(root), "movies");

        if (index < 1 || index > (int)json_array_get_count(arr)) {
            printf("ERROR: Index invalid\n");
            json_value_free(root); free(json);
            return false;
        }

        size_t count = json_array_get_count(arr);
        JSON_Object **listMovies = malloc(count * sizeof(JSON_Object *));
        for (size_t i = 0; i < count; i++) {
            listMovies[i] = json_array_get_object(arr, i);
        }
        qsort(listMovies, count, sizeof(JSON_Object *), cmp_movie_id);

        int real_id = (int)json_object_get_number(listMovies[index - 1], "id");
        free(listMovies);

        snprintf(id, sizeof(id), "%d", real_id);

        json_value_free(root); free(json);
    }


    printf("title=");
    fflush(stdout);
    if (!fgets(title, sizeof(title), stdin)) return false;

    printf("year="); 
    fflush(stdout);
    if (!fgets(year_s, sizeof(year_s), stdin)) return false;

    printf("description="); 
    fflush(stdout);
    if (!fgets(description, sizeof(description), stdin)) return false;

    printf("rating="); 
    fflush(stdout);
    if (!fgets(rating_s, sizeof(rating_s), stdin)) return false;


    title[strcspn(title, "\n")] = 0;
    year_s[strcspn(year_s, "\n")] = 0;
    rating_s[strcspn(rating_s, "\n")] = 0;
    description[strcspn(description, "\n")] = 0;

    if (!isdigit(year_s[0]) || !isdigit(rating_s[0])) {
        printf("ERROR: Date invalide\n");
        return false;
    }

    char *body = malloc(strlen(title) + strlen(description) + strlen(year_s) + strlen(rating_s) + 100);
    sprintf(body, "{\"title\":\"%s\",\"year\":%s,\"description\":\"%s\",\"rating\":%s}",
            title, year_s, description, rating_s);

    char url[64];
    sprintf(url, "/api/v1/tema/library/movies/%s", id);

    char *headers[2];
    headers[0] = make_auth();
    headers[1] = make_cookie();

    // sprintf(headers[1], "connect.sid=%s", userCookie);

    char *updateMovieRequest = compute_put_request(HOST, url, "application/json", &body, 1, headers, 2);
// trimitere cerere
    int sck = open_connection(HOST, PORT, AF_INET, SOCK_STREAM, 0);
    send_to_server(sck, updateMovieRequest);
    // raspuns primit
    char *updateMovieResponse = receive_from_server(sck);
    close_connection(sck);

    if (strstr(updateMovieResponse, "ERROR")) printf("ERROR: Nu s-a putut actualiza id=%s\n", id);

    // success
    else {
        printf("SUCCESS: Film actualizat\n");
    }

    free(body); free(updateMovieRequest); free(updateMovieResponse);

    free(headers[0]); free(headers[1]);
    return true;
}

int cmp_collection_id(const void *a, const void *b) {

    const JSON_Object *obj1 = *(JSON_Object **)a, *obj2 = *(JSON_Object **)b;
    // preluare id-uri
    int id1 = (int)json_object_get_number(obj1, "id");
    int id2 = (int)json_object_get_number(obj2, "id");

    return id1 - id2;
}

// get_collections
bool get_collections() {
    // verificare daca am acces la library
    if (!jwtToken) {
        printf("ERROR: Fara acces la library");
        return false;
    }

    char *headers[1];
    headers[0] = make_auth();

    char *collectionsRequest = compute_get_request( HOST, "/api/v1/tema/library/collections", NULL, headers, 1 );
    //  cerere pentru a primi colectiile
    int sck = open_connection(HOST, PORT, AF_INET, SOCK_STREAM, 0);
    send_to_server(sck, collectionsRequest);
    // raspuns primit
    char *collectionResponse = receive_from_server(sck);
    close_connection(sck);

    if (strstr(collectionResponse, "ERROR")) {
        printf("ERROR: Fara acces la library");
        free(collectionsRequest); free(collectionResponse);
        return false;
    }

    char *json = extract_json_from_response(collectionResponse);
    free(collectionResponse);
    JSON_Object *collectionObj = json_value_get_object(json_parse_string(json));
    JSON_Array *collectionsArray = json_object_get_array(collectionObj, "collections");


    printf("SUCCESS: Lista colecțiilor\n");
    size_t nrCollections = json_array_get_count(collectionsArray);
    size_t i;
    for ( i = 0; i < nrCollections; i++) {
        JSON_Object *c = json_array_get_object(collectionsArray, i);
        printf("#%zu: %s\n", i + 1, json_object_get_string(c, "title"));
    }

    // eliberare memorie
    free(collectionsRequest); free(json);
    return true;
}


// functie de debug
int get_real_movie_id_by_index(int index) {
    if (!jwtToken || !userCookie) return -1;

    char *headers[2];
    headers[0] = make_auth();
    headers[1] = make_cookie();

    char *req = compute_get_request(HOST, "/api/v1/tema/library/movies", NULL, headers, 2);
    int sck = open_connection(HOST, PORT, AF_INET, SOCK_STREAM, 0);
    send_to_server(sck, req);
    char *resp = receive_from_server(sck);
    close_connection(sck);
    

    char *json = extract_json_from_response(resp);

    JSON_Value *root = json_parse_string(json);
    
    JSON_Array *arrayMovies = json_object_get_array(json_value_get_object(root), "movies");
    size_t nrMovies = json_array_get_count(arrayMovies);
    if (index < 1 || (size_t)index > nrMovies)
        return -1;

    JSON_Object **listMovies = malloc(nrMovies * sizeof(JSON_Object *));
    for (size_t i = 0; i < nrMovies; i++) listMovies[i] = json_array_get_object(arrayMovies, i);
    qsort(listMovies, nrMovies, sizeof(JSON_Object *), cmp_movie_id);

    return (int)json_object_get_number(listMovies[index - 1], "id");;
}

int create_collection(char *title) {
     // construire JSON body pt creeare colectie
    JSON_Value *val = json_value_init_object();
    JSON_Object *obj = json_value_get_object(val);
    json_object_set_string(obj, "title", title);
    char *body = json_serialize_to_string(val);

    char *headers[2];
    headers[0] = make_auth();
    headers[1] = make_cookie();

    // obtinere colectii
    char *req = compute_post_request(
        HOST, "/api/v1/tema/library/collections", "application/json", &body, 1, headers, 2
    );
    // deschidere conexiune si trimitere cerere
    int sck = open_connection(HOST, PORT, AF_INET, SOCK_STREAM, 0);
    send_to_server(sck, req);
    // preluare raspuns de la server
    char *resp = receive_from_server(sck);
    close_connection(sck);

    char *json = extract_json_from_response(resp);
    JSON_Value *rval = json_parse_string(json);
    JSON_Object *robj = json_value_get_object(rval);
    int collection_id = (int)json_object_get_number(robj, "id");

    json_value_free(val); json_value_free(rval);
    json_free_serialized_string(body);
    free(resp); free(json); free(req); free(headers[0]);

    return collection_id;
}


bool add_collection() {
    if (!jwtToken || !userCookie) {
        printf("ERROR: Fara acces la library\n");
        return false;
    }

    // primire titlu
    char collectionTitle[200];
    printf("title="); 
    fflush(stdout);

    if (!fgets(collectionTitle, sizeof(collectionTitle), stdin)) return false;

    collectionTitle[strcspn(collectionTitle, "\r\n")] = 0;

    // creare colectie
    int collectionID = create_collection(collectionTitle);

    // validare colectie id (creearea colectiei)
    if (collectionID <= 0) {
        printf("ERROR: Crearea colectiei a esuat - id invalid\n");
        return false;
    }
    // nr de filme
    int nr;
    char nrMoviesString[16];
    printf("num_movies="); 
    fflush(stdout);

    if (!fgets(nrMoviesString, sizeof(nrMoviesString), stdin)) return false;
    
    nr = atoi(nrMoviesString);
    if (nr <= 0 || nr > 100) {
        printf("ERROR: nrMovies invalid\n");
        return false;
    }

    //lista filme sortata dupa id
    char *headers[2];
    headers[0] = make_auth();
    headers[1] = make_cookie();


    // determinare filme disponibile

    char *moviesRequest = compute_get_request(HOST, "/api/v1/tema/library/movies", NULL, headers, 2);
    // deschidere conexiune si trimitere cerere
    int s = open_connection(HOST, PORT, AF_INET, SOCK_STREAM, 0);
    send_to_server(s, moviesRequest); free(moviesRequest);

    // preluare raspuns
    char *moviesResponse = receive_from_server(s);
    close_connection(s);


    char *moviesJson = extract_json_from_response(moviesResponse);
    free(moviesResponse);

    JSON_Value *root = json_parse_string(moviesJson);
    JSON_Array *moviesArray = json_object_get_array(json_value_get_object(root), "movies");

    size_t nrMovies = json_array_get_count(moviesArray);

    JSON_Object **listMovies = malloc(nrMovies * sizeof(JSON_Object *));

    for (size_t i = 0; i < nrMovies; i++) listMovies[i] = json_array_get_object(moviesArray, i);

    qsort(listMovies, nrMovies, sizeof(JSON_Object *), cmp_movie_id);

    // printf("DEBUG: filme disponibile inainte de selectare:\n");
    for (size_t i = 0; i < nrMovies; i++)
        printf("#%zu %s\n", i + 1, json_object_get_string(listMovies[i], "title"));

    // citire index-uri si extragere ID-uri reale din lista sortata
    int movie_ids[100];
    for (int i = 0; i < nr; i++) {
        printf("movie_id[%d]=", i); 
        fflush(stdout);

        char lineToRead[50];
        if (!fgets(lineToRead, sizeof(lineToRead), stdin)) return false;
        lineToRead[strcspn(lineToRead, "\r\n")] = 0;


        if (atoi(lineToRead) <= 0 || (size_t)atoi(lineToRead) > nrMovies) {
            printf("ERROR: index invalid\n");
            return false;
        }

        movie_ids[i] = (int)json_object_get_number(listMovies[atoi(lineToRead) - 1], "id");
        // movie_ids[i] = realID;

        // printf("DEBUG: index=%d => real_id=%d\n", index, real_id);
    }

    free(listMovies); json_value_free(root);  free(moviesJson);

    // sortare ID-urii
    // qsort(movie_ids, num, sizeof(int), cmp_int);
    // for (int i = 0; i < num; i++) {
    //     printf("DEBUG: Final movie_ids[%d] = %d\n", i, movie_ids[i]);
    // }


    // adaugare filme in colectie

    for (int i = 0; i < nr; i++) {
        char movieStructure[100];
        snprintf(movieStructure, sizeof(movieStructure), "{\"id\":%d}", movie_ids[i]);
       
        // size_t ms_len = strlen(movieStructure);
        char url[200];
        snprintf(url, sizeof(url), "/api/v1/tema/library/collections/%d/movies", collectionID);

        char *moviePointer = movieStructure;
        char *headers[2];
        headers[0] = make_auth();
        headers[1] = make_cookie();


        // generare cerere HTTP la server

        char *movieRequest = compute_post_request(HOST,url,"application/json",  &moviePointer, 1,headers, 2 );

        // cerere la server
        int sck = open_connection(HOST, PORT, AF_INET, SOCK_STREAM, 0);
        send_to_server(sck, movieRequest);
        // raspuns
        char *movieResponse = receive_from_server(sck);
        close_connection(sck);

        if (strstr(movieResponse, "error")) {
            printf("ERROR: Nu s-a putut adauga filmul #%d\n", movie_ids[i]);
            return false;
        }

        free(movieResponse);
    }

    printf("SUCCESS: Colecție adăugată\n");
    return true;
}



bool get_collection() {
    if (!jwtToken) {
        printf("ERROR: Fara acces la library\n");
        fflush(stdout);
        return false;
    }
    // cerere index colectie
    printf("id="); 
    fflush(stdout);


    char input[50];
    if (!fgets(input, sizeof(input), stdin)) return false;
    input[strcspn(input, "\r\n")] = 0;

    int index = atoi(input);
    if (index <= 0) {
        printf("ERROR: Index invalid\n");
        fflush(stdout);
        return false;
    }

    // headers

    char *headers[2];
    headers[0] = make_auth();
    headers[1] = make_cookie();

    char *collectionRequest = compute_get_request(HOST, "/api/v1/tema/library/collections", NULL, headers, 2);
    // trimitere cerere pt a obtine toate colectiile
    int sck = open_connection(HOST, PORT, AF_INET, SOCK_STREAM, 0);
    send_to_server(sck, collectionRequest);
    // preluare raspuns
    char *collectionResponse = receive_from_server(sck);
    close_connection(sck);
     free(collectionRequest);

    // DEBUG colectii
    //printf("DEBUG: raspuns colectii:\n%s\n", resp);

    char *json = extract_json_from_response(collectionResponse);
    //free(resp);
    JSON_Value *root = json_parse_string(json);
    //free(json);
    JSON_Array *arr = json_object_get_array(json_value_get_object(root), "collections");

    size_t n = json_array_get_count(arr);
    if (index > (int)n) {
        printf("ERROR: Index prea mare\n");
        json_value_free(root);
        return false;
    }
    // sortare colectii dupa ID
    JSON_Object **listCollections = malloc(n * sizeof(JSON_Object *));
    for (size_t i = 0; i < n; i++)
        listCollections[i] = json_array_get_object(arr, i);
    // (sortarea nu era necesara)
    qsort(listCollections, n, sizeof(JSON_Object *), cmp_collection_id);
    // determinare ID real
    int realID = (int)json_object_get_number(listCollections[index - 1], "id");



    char url[64];
    snprintf(url, sizeof(url), "/api/v1/tema/library/collections/%d", realID);

    // creare cerere cu id ul corect al colectiei
    collectionRequest = compute_get_request(HOST, url, NULL, headers, 2); 
    // trimitere cererel la server
    sck = open_connection(HOST, PORT, AF_INET, SOCK_STREAM, 0);
    send_to_server(sck, collectionRequest);
    // raspuns primit de la server
    collectionResponse = receive_from_server(sck); close_connection(sck);
    free(collectionRequest);

    // DEBUG detalii colectie
    // printf("DEBUG: raspuns detalii colectie:\n%s\n", resp);

    int code = 0;
    sscanf(collectionResponse, "HTTP/%*s %d", &code);
    if (code != 200) {
        printf("ERROR: Cod raspuns %d\n", code);
        free(collectionResponse);
        return false;
    }

    // char *body = extract_json_from_response(resp);

    JSON_Value *val = json_parse_string(extract_json_from_response(collectionResponse));
    // free(body);
    JSON_Object *c = json_value_get_object(val);

    printf("SUCCESS: Detalii colecție\n");
    printf("title: %s\n", json_object_get_string(c, "title"));
    printf("owner: %s\n", json_object_get_string(c, "owner"));


    JSON_Array *movies = json_object_get_array(c, "movies");

    if (movies && json_array_get_count(movies) > 0) {
        size_t nrMovies = json_array_get_count(movies);
        JSON_Object **listMovies = malloc(nrMovies * sizeof(JSON_Object *));

        for (size_t i = 0; i < nrMovies; i++) listMovies[i] = json_array_get_object(movies, i);
        qsort(listMovies, nrMovies, sizeof(JSON_Object *), cmp_movie_id);

        for (size_t i = 0; i < nrMovies; i++) {

            int id = (int)json_object_get_number(listMovies[i], "id");

            const char *title = json_object_get_string(listMovies[i], "title");
            printf("#%d: %s\n", id, title);
        }
        free(listMovies);
    }
    return true;
}

bool delete_collection() {
// verificare daca am acces la library (dc adminul e autentificat)
    if (!jwtToken || !userCookie) {
        printf("ERROR: Fara acces la library\n");
        return false;
    }

    printf("id="); 
    fflush(stdout);
    char input[50];
    if (!fgets(input, sizeof(input), stdin)) return false;
    input[strcspn(input, "\r\n")] = 0;

    int index = atoi(input);
    if (index <= 0) {
        printf("ERROR: Index invalid\n");
        return false;
    }
    // accesare colectii 
    char *headers[2];
    headers[0] = make_auth();
    headers[1] = make_cookie();
    // accesare colectii
    char *collectionsRequest = compute_get_request(HOST, "/api/v1/tema/library/collections", NULL, headers, 2);
    // deschidere conexiune
    int sck = open_connection(HOST, PORT, AF_INET, SOCK_STREAM, 0);
    // trimitere cerere
    send_to_server(sck, collectionsRequest);
    // preluare raspuns
    char *resp = receive_from_server(sck); close_connection(sck); 
    free(collectionsRequest);

    char *json = extract_json_from_response(resp);  free(resp);

    JSON_Value *root = json_parse_string(json); free(json);

    JSON_Array *arr = json_object_get_array(json_value_get_object(root), "collections");
    size_t n = json_array_get_count(arr);
    if (index > (int)n) {
        printf("ERROR: Index prea mare\n");
        json_value_free(root);
        return false;
    }

    // sortare colectii dupa ID
    JSON_Object **list = malloc(n * sizeof(JSON_Object *));
    for (size_t i = 0; i < n; i++) list[i] = json_array_get_object(arr, i);

    qsort(list, n, sizeof(JSON_Object *), cmp_collection_id);

    // obtinere id real 
    int real_id = (int)json_object_get_number(list[index - 1], "id");
    free(list);
    json_value_free(root);

    // delete cu id real
    char url[64];
    snprintf(url, sizeof(url), "/api/v1/tema/library/collections/%d", real_id);
    collectionsRequest = compute_delete_request(HOST, url, headers, 2);

    sck = open_connection(HOST, PORT, AF_INET, SOCK_STREAM, 0);
    send_to_server(sck, collectionsRequest);  free(collectionsRequest);

    resp = receive_from_server(sck);
    close_connection(sck);


    int code = 0;
    sscanf(resp, "HTTP/%*s %d", &code);
    free(resp);

    if (code >= 200 && code < 300) {
        printf("SUCCESS: Colecție ștearsă\n");
        return true;
    } else {
        printf("ERROR %d\n", code);
        return false;
    }
}
bool delete_movie_from_collection() {
// verificare daca am acces la library ( daca sunt conectat ca admin)
    if (!jwtToken || !userCookie) {
        printf("ERROR: Fara acces la library\n");
        return false;
    }

    char collectionInput[20];
    char movieInput[20];

    printf("collection_id="); 
    fflush(stdout);

    if (!fgets(collectionInput, sizeof(collectionInput), stdin)) return false;

    collectionInput[strcspn(collectionInput, "\r\n")] = 0;

    int collectionIndex = atoi(collectionInput);
    if (collectionIndex <= 0) {
        printf("ERROR: Index colectie invalid\n");
        return false;
    }

    printf("movie_id="); 
    fflush(stdout);

    if (!fgets(movieInput, sizeof(movieInput), stdin)) return false;

    movieInput[strcspn(movieInput, "\r\n")] = 0;

    int movieIndex = atoi(movieInput);
    if (movieIndex <= 0) {
        printf("ERROR: Index film invalid\n");
        return false;
    }


    char *headers[2];
    headers[0] = make_auth();
    headers[1] = make_cookie();


    char *collectionsRequest = compute_get_request(HOST, "/api/v1/tema/library/collections", NULL, headers, 2);

    int sck1 = open_connection(HOST, PORT, AF_INET, SOCK_STREAM, 0);

    send_to_server(sck1, collectionsRequest);free(collectionsRequest);
    char *collectionsResponse = receive_from_server(sck1);
    close_connection(sck1);
    

    char *json1 = extract_json_from_response(collectionsResponse); free(collectionsResponse);
    if (!json1) return false;

    JSON_Value *root1 = json_parse_string(json1);
    JSON_Array *collectionArray = json_object_get_array(json_value_get_object(root1), "collections");

    size_t nrCollections = json_array_get_count(collectionArray);
    if ((size_t)collectionIndex > nrCollections) {
        printf("ERROR: Index colecție prea mare\n");
        json_value_free(root1); free(json1);
        return false;
    }

    JSON_Object **collectionList = malloc(nrCollections * sizeof(JSON_Object *));
    for (size_t i = 0; i < nrCollections; i++)
        collectionList[i] = json_array_get_object(collectionArray, i);
    qsort(collectionList, nrCollections, sizeof(JSON_Object *), cmp_collection_id);

    int real_coll_id = (int)json_object_get_number(collectionList[collectionIndex - 1], "id");

    free(collectionList);
    json_value_free(root1);
    free(json1);

    // obtin colectiile
    char collectionsURL[200];
    snprintf(collectionsURL, sizeof collectionsURL, "/api/v1/tema/library/collections/%d", real_coll_id);

    collectionsRequest = compute_get_request(HOST, collectionsURL, NULL, headers, 2);

    int sck2 = open_connection(HOST, PORT, AF_INET, SOCK_STREAM, 0);
    send_to_server(sck2, collectionsRequest);

    char *resp2 = receive_from_server(sck2);
    close_connection(sck2);

    free(collectionsRequest);

    char *json2 = extract_json_from_response(resp2);
    free(resp2);
    if (!json2) return false;

    JSON_Value *root2 = json_parse_string(json2);
    JSON_Array *arrayMovies = json_object_get_array(json_value_get_object(root2), "movies");

    size_t nrMovies = json_array_get_count(arrayMovies);

    // validare index film
    if ((size_t)movieIndex > nrMovies) {
        printf("ERROR: Index film prea mare\n");
        json_value_free(root2); free(json2);
        return false;
    }

    JSON_Object **listMovies = malloc(nrMovies * sizeof(JSON_Object *));

    for (size_t i = 0; i < nrMovies; i++) listMovies[i] = json_array_get_object(arrayMovies, i);
    qsort(listMovies, nrMovies, sizeof(JSON_Object *), cmp_movie_id);

    int real_movie_id = (int)json_object_get_number(listMovies[movieIndex - 1], "id");

    free(listMovies);
    json_value_free(root2);
    free(json2);

    // obtin filmele din colectii
    char del_url[200];
    snprintf(del_url, sizeof del_url,  "/api/v1/tema/library/collections/%d/movies/%d", real_coll_id, real_movie_id);

    char *del_req = compute_delete_request(HOST, del_url, headers, 2);

    int sck3 = open_connection(HOST, PORT, AF_INET, SOCK_STREAM, 0);
    send_to_server(sck3, del_req);
    char *del_resp = receive_from_server(sck3);
    close_connection(sck3);
    free(del_req);

    bool oki_return = false;
    int code = 0;
    sscanf(del_resp, "HTTP/%*s %d", &code);

    if (code >= 200 && code < 300) {
        printf("SUCCESS: Film șters din colecție\n");
        oki_return = true;
    }

    else
        printf("ERROR: Cod raspuns %d\n", code);

    free(del_resp);
    return oki_return;
}


bool add_movie_to_collection() {

    if (!jwtToken || !userCookie) {
        printf("ERROR: Fara acces library\n");
        return false;
    }

    char collectionInput[16], movieInput[16];
    // cerere cid colectie
    printf("collection_id="); 
    fflush(stdout);

    if (!fgets(collectionInput, sizeof(collectionInput), stdin)) return false;

    collectionInput[strcspn(collectionInput, "\r\n")] = 0;

    int collectionIndex = atoi(collectionInput);
    if (collectionIndex <= 0) {
        printf("ERROR: Index colectie invalid\n");
        return false;
    }
    // cerere id film
    printf("movie_id="); 
    fflush(stdout);

    if (!fgets(movieInput, sizeof(movieInput), stdin)) return false;
    movieInput[strcspn(movieInput, "\r\n")] = 0;

    int movieIndex = atoi(movieInput);
    if (movieIndex <= 0) {
        printf("ERROR: Index film invalid\n");
        return false;
    }

    char *headers[2];
    headers[0] = make_auth();
    headers[1] = make_cookie();

    // determinare ID real al colectiei
    char *collectionRequest = compute_get_request(HOST, "/api/v1/tema/library/collections", NULL, headers, 2);
    int sck1 = open_connection(HOST, PORT, AF_INET, SOCK_STREAM, 0);
    send_to_server(sck1, collectionRequest);
    char *collectionResponse = receive_from_server(sck1);
    close_connection(sck1);
    

    char *collectionJson = extract_json_from_response(collectionResponse);
    
    if (!collectionJson) {
        printf("ERROR: Nu s-au putut obține colecțiile\n");
        return false;
    }

    JSON_Value *collectionRoot = json_parse_string(collectionJson);
    JSON_Array *collectionsArray = json_object_get_array(json_value_get_object(collectionRoot), "collections");
    size_t nrCollections = json_array_get_count(collectionsArray);

    // verif index valid
    if ((size_t)collectionIndex > nrCollections) {
        printf("ERROR: Index colectie prea mare\n");
        
        return false;
    }

    JSON_Object **collectionsList = malloc(nrCollections * sizeof(JSON_Object *));
    for (size_t i = 0; i < nrCollections; i++)
        collectionsList[i] = json_array_get_object(collectionsArray, i);
    qsort(collectionsList, nrCollections, sizeof(JSON_Object *), cmp_collection_id);

    int realCollectionID = (int)json_object_get_number(collectionsList[collectionIndex - 1], "id");

    // obtinere ID real (al filmului)
    char *mov_req = compute_get_request(HOST, "/api/v1/tema/library/movies", NULL, headers, 2);
    // deschid conexiunea si fac cerere la server
    int sck2 = open_connection(HOST, PORT, AF_INET, SOCK_STREAM, 0);
    send_to_server(sck2, mov_req);
    // primire raspuns
    char *mov_resp = receive_from_server(sck2);
    close_connection(sck2); // inchid conexiunea
    
    char *movieJson = extract_json_from_response(mov_resp);
   
    if (!movieJson) {
        printf("ERROR: Nu s-a putut obtine lista de filme\n");
        return false;
    }

    JSON_Value *moovieObj = json_parse_string(movieJson);
    JSON_Array *moviesArray = json_object_get_array(json_value_get_object(moovieObj), "movies");
   
    size_t nrMovies = json_array_get_count(moviesArray);
    // validare index movie
    if ((size_t)movieIndex > nrMovies) {
        printf("ERROR: Index film prea mare\n");
        return false;
    }

    JSON_Object **movieList = malloc(nrMovies * sizeof(JSON_Object *));

    for (size_t i = 0; i < nrMovies; i++) movieList[i] = json_array_get_object(moviesArray, i);
    // sortare dupa id
    qsort(movieList, nrMovies, sizeof(JSON_Object *), cmp_movie_id);

    // determinare id real
    int realMovieID = (int)json_object_get_number(movieList[movieIndex - 1], "id");


    char body[100];
    snprintf(body, sizeof(body), "{\"id\":%d}", realMovieID);
    char *body_ = body;

    // construire url
    char url[200];
    snprintf(url, sizeof(url), "/api/v1/tema/library/collections/%d/movies", realCollectionID);

    // trimitere cerere
    char *postRequest = compute_post_request(HOST, url, "application/json", &body_, 1, headers, 2);
    // deschid conexiunea si trimit cerere la server
    int sck = open_connection(HOST, PORT, AF_INET, SOCK_STREAM, 0);
    send_to_server(sck, postRequest);
    // raspuns primit de la server
    char *postResponse = receive_from_server(sck);
    close_connection(sck); // inchid conexiunea


    int code = 0;
    sscanf(postResponse, "HTTP/%*s %d", &code);
    bool oki_return = false;
    if (code >= 200 && code < 300) {
        printf("SUCCESS: Film adăugat în colecție\n");
        oki_return = true; }

    else
        printf("ERROR: Cod raspuns %d\n", code);

    return oki_return;
}


bool logout() {
    // verificare daca user-ul era autentificat
    if (!userCookie) {
        printf("ERROR: Neautentificat\n");
        fflush(stdout);
        return false;
    }

    char *hdr = strdup(userCookie);

    char *headers[1];
    headers[0] = hdr;    

    char *logoutUserRequest = compute_get_request(HOST, "/api/v1/tema/user/logout", NULL, headers, 1);
    // deschidere conexiune 
    int sck = open_connection(HOST, PORT, AF_INET, SOCK_STREAM, 0);
    // trimitere cerere la server
    send_to_server(sck, logoutUserRequest); free(logoutUserRequest);
    // preluare raspuns de la server
    char *logoutUserResponse = receive_from_server(sck);
    close_connection(sck); // inchidere conexiune

    free(userCookie); userCookie = NULL;

    char *json = extract_json_from_response(logoutUserResponse);
    if (strstr(logoutUserResponse, "403") || strstr(logoutUserResponse, "400") || strstr(json, "\"error\"")) {
        if (json) printf("ERROR: %s\n", json);
        else
            printf("ERROR: Logout-ul utilizatorului a esuat\n");
    } else {
        printf("SUCCESS: Utilizator delogat\n");
    }

    fflush(stdout);
    free(logoutUserResponse); free(json);
    return true;

}


int main(int argc, char *argv[]) {
    if (argc == 3) {
        init_session(argv[1], atoi(argv[2]));
    } else if (argc == 1) {
        init_session(HOST_DEFAULT, PORT_DEFAULT);
    } else {
        fprintf(stderr, "Usage: %s <host> <port>\n", argv[0]);
        return 1;
    }
    
    char cmd[100];
    while (1) {
        printf ("Comanda: ");
        fflush(stdout);
        if (!fgets(cmd, sizeof(cmd), stdin)) 
            break;
        cmd[strcspn(cmd, "\n")] = 0;

        if (strcmp(cmd, "login_admin") == 0) login_admin();
        else if (strcmp(cmd, "add_user") == 0) add_user();
        else if (strcmp(cmd, "get_users") == 0) get_users();
        else if (strcmp(cmd, "delete_user") == 0) delete_user();
        else if (strcmp(cmd, "logout_admin") == 0) logout_admin();
        else if (strcmp(cmd, "login") == 0) login();
        else if (strcmp(cmd, "get_access") == 0) get_access();//, delete_all_movies();
        else if (strcmp(cmd, "get_movies") == 0) get_movies();
        else if (strcmp(cmd, "get_movie") == 0) get_movie();
        else if (strcmp(cmd, "add_movie") == 0) add_movie();
        else if (strcmp(cmd, "delete_movie") == 0) delete_movie();
        else if (strcmp(cmd, "update_movie") == 0) update_movie();
        else if (strcmp(cmd, "get_collections") == 0) get_collections();
        else if (strcmp(cmd, "get_collection") == 0) get_collection();
        else if (strcmp(cmd, "add_collection") == 0) add_collection();
        else if (strcmp(cmd, "delete_collection") == 0) delete_collection();
        else if (strcmp(cmd, "add_movie_to_collection") == 0) add_movie_to_collection();
        else if (strcmp(cmd, "delete_movie_from_collection") == 0) delete_movie_from_collection();
        else if (strcmp(cmd, "logout") == 0) logout();
        else if (strcmp(cmd, "exit") == 0) break;
        else printf("Comanda necunoscuta: %s\n", cmd);
    }
    return 0;
}
