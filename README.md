# Tema 3 - Protocoale De Comunicatie
### Realizata de: Dima Oana-Mihaela 321CB

## Structura fisierelor

Pentru implementarea acestei teme am pornit de la laboratorul 9.

- client.c – contine implementarea principalelor functionalitati cerute de tema.

- requests.c – se ocupa de construirea cererilor HTTP (GET, POST, PUT, DELETE) care vor fi trimise serverului. Am extins codul dat in laborator.

- helper.c si buffer.c – folosite pentru operatiuni ajutatoare legate de comunicarea pe socket si manipularea datelor. Sunt preluate si adaptate din laboratorul 9. (fiferenta o face functia `extract_json_from_response`)

- parson.c – biblioteca pentru parsarea si generarea datelor in format JSON.



## Rulare checker 
``` python3 checker.py --admin "oana_mihaela.dima:f1c8aa9dbb18" ./client ```


## Comenzi: (client.c)

1. login_admin
    - are rolul de a autentifica administratorul si de a salva cookie-urile de sesiune
    - solicita introducerea numelui si a parolei administratorului 
    - construieste corpul cererii in format JSON cu username-ul si parola
    - genereaza o cerere POST catre endpoint-ul de autentificare al administratorului `/api/v1/tema/admin/login`
    - trimite cererea catre server 
    - primeste raspunsul si apoi se extrage continutul JSON din corpul raspunsului HTTP
    - valideaza raspunsul si afiseaza mesajul aferent ERROR/SUCCES in functie de acesta
    - elibereaza memoria
    - erori tratate:
        - credentialele nu se potrivesc :
            ```shell
            login_admin
            username=oana_mihaela.dima
            password=lalala
            ERROR: {"error":"Invalid credentials"}
            ```
        - reautentificare cand admin deja autentificat
            ```shell
            login_admin
            username=oana_mihaela.dima
            password=f1c8aa9dbb18
            SUCCESS: Admin autentificat cu succes
            login_admin
            ERROR: Utilizator deja autentificat
            ```
2. add_user
    - are rolul de a adauga un utilizator
    - verifica daca adminul e autentificat prin prezenta cookie-ul de sesiune
    - primeste username-ul si password-ul pentru noul utilizator
    - construieste un obiect JSON cu aceste date
    - trimite o cerere POST catre endpoint-ul `/api/v1/tema/admin/users` 
        - in body - JSON-ul creat
        - in header - cookie-ul de sesiune
    - primeste raspunsul de la server si in functie de el extrage corpul JSON si trateaza eventualele erori
    - elibereaza memoria
    - erori tratate:
        - info incomplete/incorecte:
            ```shell
            Comanda: login_admin
            username=oana_mihaela.dima
            password=f1c8aa9dbb18
            SUCCESS: Admin autentificat cu succes
            Comanda: add_user
            username=lalal
            password=
            ERROR: Format password invalid
            ```
        - lipsa rol admin
            ```shell
                Comanda: add_user
                ERROR: Lipsa rol admin
                
            ```

3. get_users
    - are rolul de a cere toti utilizatorii de pe server 
    - verifica daca adminul e autentificat prin prezenta cookie-ul de sesiune
    - creeaza un header cu cookie-ul de sesiune al adminului
    - construieste o cerere GET catre endpoint-ul `/api/v1/tema/admin/users`
    - trimite cererea la server si primeste raspunsul
    - in functie de el, extrage JSON-ul, afiseaza eventualele erori
    - daca raspunsul e valid :
        - parseaza JSON-ul
        - itereaza prin useri si afiseaza info despre fiecare (username + parola )
    - elibereaza memoria
    - erori tratate:
        - lipsa permisiuni admin
        ```
        Comanda: get_users
        ERROR: Rol admin necesar
        ```
4. delete_user
    - are rolul de a sterge un utilizator
    - verifica daca adminul e autentificat prin prezenta cookie-ul de sesiune
    - primeste username-ul utilizatorului ce trebuie a fi sters
    - construieste URL-ul pentru endpoint-ul de DELETE :
        `/api/v1/tema/admin/users/<username>`
    - aduga cookie-ul de sesiune in header-ul cererii
    - creeaza cererea, o trimite catre server si primeste raspunsul
    - proceseaza raspunsul, verificand daca exista o eroare in acesta: 
        - daca da, afiseaza mesajul de eroare extras din JSON
        - daca nu afiseaza mesajul de SUCCESS
    - elibereaza memoria
    - erori tratate:
        - lipsa rol admin
        ```shell
        Comanda: delete_user
        ERROR: Rol admin necesar
        ```
        - info incomplete/invalide
        ```shell
            Comanda: login_admin
            username=oana_mihaela.dima
            password=f1c8aa9dbb18
            SUCCESS: Admin autentificat cu succes
            Comanda: delete_user
            username=user123
            ERROR: {"error":"User not found"}
        ```

5. logout_admin
    - are rolul de a efectua delogarea adminului
    - verifica daca un admin e autentificat 
    - creeaza o cerere GET catre endpoint-ul `/api/v1/tema/admin/logout`, cu cookie-ul de sesiune in header
    - trimite cererea catre server si primeste raspunsul
    - dupa primirea raspunsului:
        - elibereaza memoria si sterge cookie-ul de sesiune (delogare)
        - afiseaza un mesaj de eroare/succes in functie de raspuns 
    - erori tratate:
        ```shell
            Comanda: login_admin
            username=oana_mihaela.dima
            password=f1c8aa9dbb18
            SUCCESS: Admin autentificat cu succes
            Comanda: logout_admin
            SUCCESS: Admin delogat
            Comanda: logout_admin
            ERROR: Admin neautentificat
            Comanda: 
        ```

Functiile de mai sus pot fi executate doar de utilizatorul admin.

6. login 
    - are rolul de a efectua autentificarea pentru utilizatorul normal
    - verifica daca utilizatorul era deja autentificat prin userCookie
    - solicita de la utilizator:
        - admin_username-ul (trebuie sa stie ca acel admin a creat contul)
        username-ul si password-ul utilizatorului
    - construieste corpul cererii in format JSON cu cele trei date cerute
    - trimit cererea POST la endpoint-ul `/api/v1/tema/user/login` fara cookie-uri (momentan, inca nu e autentificat)
    - primeste si verifica raspunsul serverului
        - daca autentificarea a reusit, salveaza cookie-ul de sesiune in userCookie (utilizatorul s a autentificat)
        - altfel, afiseaza eroarea 
    - erori tratate
        - credentialele nu se potrivesc:
        ```shell
        Comanda: login
        admin_username=oana_mihaela.dima
        username=user123
        password=pass
        ERROR: {"error":"Invalid credentials"}

        Comanda: 
        ```
        - deja autentificat
        ```shell
        username=user7
        password=pass7
        SUCCESS: Autentificare reușită
        Comanda: login
        ERROR: Utilizator deja autentificat
        ```
7. get_access
    - are rolul de a cere acces pentru colectia de filme
    - verifica de asemnea daca utilizatorul (de data asta) e conectat
    - construieste cererea GET catre `/api/v1/tema/library/access` cu cookie-ul de sesiune in header
    - trimite cererea la server si primeste raspunsul
    - extrage corpul JSON din raspunsul HTTP
    - in functie de raspuns : 
        - afiseaza mesaj de eroare si returneaza
        - altfel, daca gaseste token-ul in raspuns - il salveaza in variabila globala jwtToken si afiseaza mesajul de SUCCES
    - elibereaza memoria alocata
    - eroare tratata: neautentificat
        ```shell
            Comanda: logout
            SUCCESS: Utilizator delogat
            Comanda: get_access
            ERROR: Utilizator neautentificat
        ```

Acest token returnat de functie este absolut necesar in cererile urmatoare ce vor accesa si modfica filmele si colectiile din library, deoarece el verifica daca utilizatorul are dreptul de a accesa libraria.

### FILME

8. get_movies
    - are rolul de a cere toate filmele de pe server
    - verifica daca utilizatorul este autentificat si are token JWT, fara acestea acesta nu primeste accesul de la server
    - construieste headerele HTTP
    ```C
    headers[0] = make_auth();   // Authorization: Bearer <JWT>
    headers[1] = make_cookie(); // Cookie: connect.sid=<session>
    ```
    - trimite o cerere GET catre endpoint-ul `/api/v1/tema/library/movies`
    - primeste raspunsul de la server si verifica daca exista erori 
        - daca sunt, le afiseaza si iese
        - daca nu, parseaza raspunsul JSON si extrage lista de filme
    - sorteaza filmele dupa ID cu functia qsort si le afiseaza
(sortarea nu mai este necesara acum, cu noul checker, insa in continuarea in implementarea mea m-am asigurat sa mentin totul mereu sortat )
    - eroare tratata:
        ```shell
        Comanda: logout
        SUCCESS: Utilizator delogat
        Comanda: get_movies
        ERROR: Fara acces la library
        ```

9. get_movie
    - are rolul de a cere informatii despre un film
    - verifica daca utilizatorul este autentificat si are acces la biblioteca, iar daca nu are nu se continua executia si se afiseaza un mesaj de eroare
    - primeste de la utilizator un id 
    - face o cerere catre `/movies` pentru a obtine toate filmele 
    - le sorteaza dupa id
    - extrag id-ul real corespunzator index-ului din array ul de filme obtinut
    - construieste URL-ul de tip `/movies/{id}` si trimite o cerere GET
    - construieste raspunsul primit de la server 
    - verifica codul raspunsului si afiseaza eroare daca e cazul, daca nu extrage informatiile filmului din JSON si le afiseaza
10. add_movie
    -  are rolul de a adauga un film 
    - verifica daca utilizatorul e autentificat si are token JWT
    - primeste titlul, anul, descrierea si rating-ul filmului
    - valideaza datele
    - construieste corpul JSON pentru film 
    - creeaza headerele necesare JWT si cookie-ul de sesiune
    - trimite un request POST catre /api/v1/tema/library/movies cu body-ul filmului si headerele
    - afiseaza un mesaj de eroare/succes in fct. de raspuns
11. delete_movie
    - are rolul de a sterge un film 
    - verifica daca utilizatorul are cookie-ul si token-ul valide
    - solicita un id al filmului ce trebuie sters
    - procedeaza in continuare analog cu functia `get_movie`, diferenta fiind ca cererea trimisa acum e de tip DELETE
12. update_movie
    - are rolul de a actualiza datele unui film 
    - verifica daca utilizatorul are cookie-ul si token-ul valide
    - solicita un id de la tastatura, daca e > 0
        - trimite un GET catre `/movies` pentru a obtine lista filmelor
        sorteaza filmele dupa ID si extrage ID-ul real asociat indexului
    - olicita noile valori pentru: titlu, an, descriere si   rating
    - valideaza ca anul si ratingul sa fie numerice
    - construieste body-ul JSON cu noile date
    - creeaza headerele cu token JWT si cookie
    - rimite un request PUT catre `/movies/:id` cu noile informatii
    - afiseaza un mesaj de succes sau eroare in functie de raspunsul serverului


### COLECTII
13. get_collections
    - are rolul de a cere toate colectiile de filme de pe server
    - verifica daca utilizatorul are token-ul(daca are acces la library)
    - construieste un obiect JSON care contine titlul colectiei primit ca parametru
    - genereaza un request POST catre /collections cu body-ul JSON si headerele de autentificare
    - trimite request-ul catre server si primeste raspunsul
    - extrage din raspuns ID-ul colectiei nou create si il returneaza
14. get_collection
    - are rolul de a cere info despre o colectie de filme
    - verifica daca utilizatorul are acces la biblioteca (JWT valid)
    - solicita un id= de la tastatura (indexul colectiei)
    - trimite un GET catre /collections pentru a obtine lista tuturor colectiilor
    - sorteaza colectiile dupa ID si extrage ID-ul real asociat indexului introdus
    - construieste URL-ul corect /collections/:id si trimite un nou GET catre acel endpoint
    - daca raspunsul este valid, extrage titlul, owner-ul si lista filmelor
    - afiseaza detalii despre colectie si filmele continute, sortate dupa ID

create_collection
    - construieste un obiect JSON care contine titlul colectiei primit ca parametru
    - genereaza un request POST catre /collections cu body-ul JSON si headerele de autentificare
    - trimite request-ul catre server si primeste raspunsul
    - extrage din raspuns ID-ul colectiei nou create si il returneaza
15. add_collection
    - are rolul de a adauga o colectie de filme 
    - verifica daca utilizatorul are acces la biblioteca (JWT si cookie valide)
    - olicita un title de la tastatura pentru noua colectie
    - peleaza `create_collection` pentru a crea colectia pe server si retine ID-ul returnat
    - solicita de la tastatura un numar de filme pentru a sti cate filme va contine colectia
    - trimite un GET catre `/movies` pentru a obtine toate filmele disponibile
    - sorteaza lista filmelor dupa ID si afiseaza titlurile cu indexul lor
    - pentru fiecare film, solicita movie_id[i]= de la tastatura (index in lista afisata)
    - converteste indexul in ID real si construieste un JSON {"id": ...} pentru fiecare film
    - trimite cate un request POST catre /collections/:id/movies pentru a adauga fiecare film
    - afiseaza un mesaj de succes la finalul procesului
    
16. delete_collection
    - are rolul de a sterge o colectie de filme
    - vwrifica daca utilizatorul are acces la biblioteca (JWT si cookie valide)
    - solicita un id de la tastatura (indexul colectiei).
    - trimite un GET catre /collections pentru a obtine lista tuturor colectiilor
    - sorteaza colectiile dupa ID si extrage ID-ul real asociat indexului introdus
    - construieste URL-ul corect `/collections/:id` si trimite un DELETE catre acel endpoint
    - afiseaza un mesaj de succes sau eroare in functie de codul de raspuns

17. add_movie_to_collection
    - are rolul de a adauga un film intr-o colectie 
    - solicita de la tastatura un collection_id si un movie_id
    - trimite un GET catre `/collections` pentru a obtine lista colectiilor disponibile
    - sorteaza colectiile dupa ID si extrage ID-ul real al celei alese
    - trimite un GET catre /movies pentru a obtine lista tuturor filmelor
    - sorteaza filmelee dupa ID si extrage ID-ul real al filmului dorit
    - construieste body-ul JSON pentru adaugarea filmului in colectie, de forma {"id": ID_REAL}
    - construieste URL-ul de forma `/collections/:collID/movies `
    - trimite o cerere POST catre acest URL, cu body-ul generat
    - afiseaza un mesaj de succes sau eroare in functie de codul de raspuns


18. delete_movie_from_collection
    - are rolul de a sterge un film dintr-o colectie
    verifica daca utilizatorul are acces la biblioteca (JWT si cookie valide)
    - verifica daca utilizatorul are acces la biblioteca (JWT si cookie valide)
    - solicita de la tastatura un collection_id si un movie_id
    - trimite un GET catre  `/collections` pentru a obtine lista tuturor colectiilor
    - sorteaza colectiile dupa ID si extrage ID-ul real asociat indexului introdus
    - trimite un GET catre `/collections/:id` pentru a obtine lista filmelor din colectia respectiva
    - sorteaza filmele din colectie dupa ID si extrage ID-ul real corespunzator indexului filmului
    - construieste URL-ul de forma /collections/:colID/movies/:moviesID.
    - trimite o cerere DELETE catre acel endpoint
    - verifica codul de raspuns si afiseaza eroare/succes in functie de el
19. logout
    - are rolul de a deloga utilizatorul
    - erifica daca utilizatorul este autentificat (exista userCookie) iar daca nu, afiseaza o eroare si opreste executia
    - creeaza header-ul de tip Cookie folosind valoarea userCookie
    - construieste o cerere GET catre `/user/logout`, incluzand cookie-ul in header
    - deschide conexiunea cu serverul si trimite cererea
    - primeste raspunsul de la server si inchide conexiunea
    - elibereaza si invalideaza userCookie
    - extrage corpul JSON din raspuns si verifica daca raspunsul contine o eroare
    - daca exista eroare, afiseaza mesajul de eroare extras. in caz contrar, afiseaza mesajul de succes pentru delogare.
    - erori tratate :
        ```shell
        Comanda: login_admin
        username=oana_mihaela.dima
        password=f1c8aa9dbb18
        SUCCESS: Admin autentificat cu succes
        Comanda: logout
        ERROR: Neautentificat
        Comanda: 
        ```
20. exit
    - efectueaza iesirea din program

### Functii ajutatoare :

in `client.c`

- make_auth - construieste un header de tip `Authorization: Bearer <token> ` folosind token-ul JWT (jwtToken).
- make_cookie - construieste un header de tip `connect.sid=<cookie>` pentru sesiunile de utilizator (userCookie).

Folosesc aceste functii pentru headerele din cererile HTTP catre server.

## requests.c

Am extins implementarea data in laborator pentru a putea trimite cereri HTTP complete, de tip:

    GET / POST / PUT / DELETE

    - functia emit_auth_and_cookies – se ocupa de adaugarea corectaa header-elor Authorization si Cookie (daca sunt necesare), calcul automat al lungimii – pentru cererile care trimit body.

    - toate mesajele sunt compuse cu ajutorul functiei compute_message, care adauga fiecare linie in bufferul final ce va fi trimis serverului.


## Utilizarea bibliotecii JSON - Parson

Am utilizat aceasta biblioteca pentru lucrul cu date JSON deoarece ofera functii
simple pentru parsarea si creearea obiectelor JSON.
In tema, am utilizat-o pentru
- a construi corpul cererilor 
- a extrage date din raspunsurile server-ului.
Am utilizat fisierele `parson.c` si `parson.h` din link-ul gasit in enunt.
