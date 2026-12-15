#include "ipv4.h"
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <libgen.h>

int main(int argc, char *argv[])
{
    ipv4_layer_t * layer_server;
    unsigned char buf_rec[IPv4_MTU];
    ipv4_addr_t client_ip;
    char client_ip_str[IPv4_STR_MAX_LENGTH];
    
    //Inicialización de la capa IPv4 del servidor
    //Se le pasan los ficheros de configuración del IP/MAC y la tabla de rutas del servidor
    layer_server = ipv4_open("ipv4_config_server.txt", "ipv4_route_table_server.txt");
    if (layer_server == NULL)
    {
        fprintf(stderr, "ipv4_server: ERROR en ipv4_open()\n");
        return -1;
    }

    printf("ipv4_server: Servidor iniciado y a la escucha...\n");

    //Bucle infinito un servidor nunca termina siempre esta esperando peticiones
    while(1)
    {   
        //Recepción de datos
        //Pedimos a la capa Ip que nos entregue paquetes del protocolo de pruebas 150.
        // El timeout es -1, lo que significa que el programa se quedará bloqueado aquí 
        // para siempre hasta que llegue un paquete (no hay timeout).
        int bytes_recv_serv = ipv4_recv(layer_server, 150, buf_rec, client_ip, IPv4_MTU, -1);
        
        if (bytes_recv_serv < 0)
        {
            fprintf(stderr, "ipv4_server: ERROR en ipv4_recv()\n");
            continue; //Si hay error volvemos a escuchar
        }
        else if (bytes_recv_serv > 0)
        {   
            // Convertimos la IP de origen (la del cliente) a texto para poder imprimirla
            ipv4_addr_str(client_ip, client_ip_str);
            printf("%d bytes recibidos del cliente: %s\n", bytes_recv_serv, client_ip_str);
            // Imprime el contenido del payload en formato hexadecimal para depuración
            print_pkt(buf_rec, bytes_recv_serv, 0);

            //Respuesta al cliente (Eco).
            // Se envía exactamente el mismo payload (buf_rec) de vuelta al cliente (client_ip) 
            // usando el mismo protocolo 150.
            int bytes_send_serv = ipv4_send(layer_server, client_ip, 150, buf_rec, bytes_recv_serv);
            if (bytes_send_serv < 0)
            {
                fprintf(stderr, "ipv4_server: ERROR en ipv4_send()\n");
                ipv4_close(layer_server);
                return -1; //Si falla el envio, cerramos el servidor
            }
        } 
    } 

    ipv4_close(layer_server);

    return 0;
}