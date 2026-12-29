// Lo que la ventana y sus procesos aparte tienen que saber por igual.
#define MAX_BAJADA 10000000   // bytes de un archivo de internet
#define MAX_COOKIES 60000     // bytes de cookies, menos de lo que le entra a una tubería
#define MAX_ANCHO 1600        // de la copia de una imagen que recibe la ventana
#define MAX_ALTO 4000
#define ES_PRIVADA 10         // --bajar terminó bien, y la página está en esta PC o en la red de la casa

int bajar(const char *clase);  // `r` en la clase: no se conecta a direcciones privadas; `i`: es una imagen; `d`: un archivo para guardar
int imagen(void);
