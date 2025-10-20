#include <stdbool.h>

#define HOST_DEFAULT "63.32.125.183"
#define PORT_DEFAULT 8081
#define LINE_MAX_LEN 2000
#define MAX_INPUT 200


// initializarea starii sesiunii
void init_session(char *host, int port);


// functii ajutatoare 
char *make_auth();
char *make_cookie();
int get_real_movie_id_by_index(int index);
int create_collection(char *title);

// extrage cookie-ul de sesiune
void store_cookie(char **dest, char *response);

// functii pentru fiecare comanda
bool login_admin();
bool add_user();
bool get_users();
bool delete_user();
bool logout_admin();
bool login();
bool get_access();
//filme
bool get_movies();
bool get_movie();
bool add_movie();
bool delete_movie();
bool update_movie();
bool delete_all_movies();  // functie ajutatoare pentru debug

// colectii
bool get_collections();
bool get_collection();
bool add_collection();
bool delete_collection();
bool add_movie_to_collection();
bool delete_movie_from_collection();
bool logout();

