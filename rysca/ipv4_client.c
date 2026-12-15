#include "ipv4.h"
#include <stdlib.h>
#include <stdio.h>
#include <unistd.h>
#include <string.h>
#include <libgen.h>

int main(int argc, char *argv[])
{
    ipv4_layer_t *layer_client;
    ipv4_addr_t dst_ip;
    unsigned char response[IPv4_MTU];
    unsigned char payload[10];
    int err;

    //Comprobación de argumentos
    // El cliente necesita saber a qué IP enviar el mensaje. 
    // Se debe ejecutar como: ./ipv4_client <IP_destino>
    if (argc < 2)
    {
        fprintf(stderr, "Uso: %s <IP_destino>\n", argv[0]);
        return -1;
    }

    //Preparación de los datos a enviar Payload.
    // Rellena un array de 10 bytes con los números del 0 al 9.
    // Esto es simplemente un mensaje de prueba para ver si llega al otro lado.
    for (int i = 0; i < 10; i++)
    {
        payload[i] = (unsigned char)i;
    }

    err = ipv4_str_addr(argv[1], dst_ip);
    if (err == -1)
    {
        fprintf(stderr, "ipv4_client: ERROR, introduzca una dirección IP válida\n");
        return -1;
    }

    // Abrir la capa IPv4 con los ficheros de configuración del cliente
    layer_client = ipv4_open("ipv4_config_client.txt", "ipv4_route_table_client.txt");
    if (layer_client == NULL)
    {
        fprintf(stderr, "ipv4_client: ERROR en ipv4_open()\n");
        return -1;
    }

    //Envio del paquete
    // Envía los 10 bytes del payload a la IP destino usando el protocolo 150.
    // Este protocolo 150 es un número inventado para esta práctica.
    int bytes_env = ipv4_send(layer_client, dst_ip, 150, payload, 10);
    if (bytes_env < 0)
    {
        fprintf(stderr, "ipv4_client: ERROR en ipv4_send()\n");
        ipv4_close(layer_client);
        return -1;
    }

    //Recepción de la respuesta
    // Se queda esperando la respuesta del servidor.
    // A diferencia del servidor, aquí SÍ hay un timeout configurado: 2000 ms (2 segundos).
    // Si en 2 segundos no llega un paquete del protocolo 150 desde esa IP, la función se desbloquea.
    int bytes_recv = ipv4_recv(layer_client, 150, response, dst_ip, IPv4_MTU, 2000);
    if (bytes_recv < 0)
    {
        fprintf(stderr, "ipv4_client: ERROR en ipv4_recv()\n");
        ipv4_close(layer_client);
        return -1;
    }
    else if (bytes_recv == 0)
    {   
        // Si devuelve 0, significa que el temporizador (timeout) ha expirado sin recibir nada.
        printf("ipv4_client: Timeout esperando respuesta del servidor.\n");
    }
    else
    {   
        // Si devuelve > 0, ha llegado la respuesta correctamente. La imprimimos por pantalla.
        printf("%d bytes recibidos del servidor:\n", bytes_recv);
        print_pkt(response, bytes_recv, 0);
    }

    // Cerrar la capa IPv4 liberando recursos
    ipv4_close(layer_client);

    return 0;
}