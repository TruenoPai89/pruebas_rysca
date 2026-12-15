#include "udp.h"

#include <stdio.h>
#include <unistd.h>
#include <libgen.h>
#include <string.h>

int main (int argc, char *argv[])
{
    udp_layer_t * lay_udp_server;

    // El puerto en el que este servidor se quedará escuchando
    uint16_t my_port = 1600;

    // Variables para almacenar los datos del cliente que nos contacte
    uint16_t client_port;
    ipv4_addr_t client_ipv4;
    char client_ipv4_str[IPv4_STR_MAX_LENGTH];

    // Buffer para guardar el mensaje recibido (hasta el tamaño máximo permitido por UDP)
    unsigned char recieved[UDP_MTU];

    //Inicialización de la capa UDP del servidor
    // Abrimos la capa indicando nuestro puerto (1600) y los ficheros de configuración IPv4 subyacentes.
    lay_udp_server = udp_open(my_port, "ipv4_config_server.txt", "ipv4_route_table_server.txt");
    if(lay_udp_server == NULL)
    {
        fprintf(stderr, "udp_server: ERROR en udp_open()\n"); // Corregido el nombre del mensaje
        return -1;
    } 

    //Bucle infinito del servidor
    while(1)
    {   
        //Recepción de datos UDP.
        // Nos quedamos esperando (timeout = -1) a que llegue un datagrama a nuestro puerto 1600.
        // Cuando llegue, udp_recv rellenará 'client_ipv4' y 'client_port' con los datos del remitente.
        int u_r = udp_recv(lay_udp_server, client_ipv4, &client_port, recieved, UDP_MTU, -1);

        //Detectar e informar si ocurre un fallo en la recepción UDP
        if (u_r < 0)
        {
            fprintf(stderr, "udp_server: ERROR en udp_recv()\n"); 
            continue;                                              
        }
        else if(u_r > 0)
        {   
            //Procesamiento de los datos recibidos
            // Convertimos la IP del cliente a cadena de texto para imprimirla
            ipv4_addr_str(client_ipv4, client_ipv4_str);
            printf("%d bytes recibidos del cliente UDP (IP: %s)\n", u_r, client_ipv4_str); // Opcional: muestra la IP para depurar mejor

            // Imprimimos el contenido del mensaje recibido (payload)
            print_pkt(recieved, u_r, 0);

            //Respuesta al cliente.
            // Devolvemos el mismo mensaje ('recieved' con longitud 'u_r') 
            // a la misma IP y al mismo Puerto desde donde nos escribieron.
            int u_s = udp_send(lay_udp_server, client_port, client_ipv4, recieved, u_r);
            if(u_s < 0)
            {
                fprintf(stderr, "udp_server: ERROR en udp_send()\n");
                udp_close(lay_udp_server); //Cerrar interfaz y liberar memoria
                return -1; // En este caso, si falla el envío, aborta el servidor
            } 
        } 
    } 

    udp_close(lay_udp_server);

    return 0;
}