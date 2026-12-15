#include "udp.h"

#include <stdio.h>
#include <unistd.h>
#include <libgen.h>
#include <string.h>

int main(int argc, char *argv[])
{
    udp_layer_t *lay_udp_client;

    // El puerto local desde el que enviamos (y donde esperamos la respuesta)
    uint16_t my_port = 1800;
    // El puerto destino donde sabemos que el servidor está escuchando
    uint16_t dst_port = 1600;

    // Variables para guardar los datos de quien nos responde (el servidor)
    uint16_t src_port;
    ipv4_addr_t src_ipv4;

    // Variable para guardar la IP a la que queremos enviar
    ipv4_addr_t dst_ipv4;
    char src_ipv4_str[IPv4_STR_MAX_LENGTH];
    unsigned char send[10];
    unsigned char response[UDP_MTU];
    int a = 1;
    int err;

    //Control de argumentos
    if (argc < 2)
    {
        fprintf(stderr, "Uso: %s <IP_destino>\n", argv[0]);
        return -1;
    }

    //Preparación de los datos a enviar.
    // Rellenamos un array de 10 bytes con los números del 0 al 9.
    for (int i = 0; i < 10; i++)
    {
        send[i] = (unsigned char)i;
    }

    //Procesamiento de la ip destino.
    // Convertimos la IP que el usuario pasa por consola (argv[1]) a formato binario.
    // Nota: ¡Ojo! No estás comprobando si 'argc < 2' como hacías en ipv4_client. 
    // Si ejecutas el programa sin argumentos, argv[1] será nulo y podría dar un "Segmentation Fault".
    err = ipv4_str_addr(argv[a], dst_ipv4);
    if (err == -1)
    {
        fprintf(stderr, "udp_client: ERROR, introduzca una direccion ip\n");
        return -1;
    }
    
    //Inicializamos la capa de UDP del cliente
    lay_udp_client = udp_open(my_port, "ipv4_config_client.txt", "ipv4_route_table_client.txt");
    if (lay_udp_client == NULL)
    {
        fprintf(stderr, "udp_client: ERROR en udp_open()\n");
        return -1;
    }

    //Envio del datagrama de UDP
    int b_s = udp_send(lay_udp_client, dst_port, dst_ipv4, send, 10);
    if (b_s < 0)
    {
        fprintf(stderr, "udp_client: ERROR en udp_send()\n");
        udp_close(lay_udp_client);
        return -1;
    }

    //Recepción de la respuesta.
    // Nos quedamos esperando a que el servidor nos devuelva el mensaje.
    // Usamos un timeout de 2000 milisegundos (2 segundos).
    long int timeout = 2000;
    int b_r = udp_recv(lay_udp_client, src_ipv4, &src_port, response, UDP_MTU, timeout);
    if (b_r < 0)
    {
        fprintf(stderr, "udp_client: ERROR en udp_recv()\n");
        udp_close(lay_udp_client);
        return -1;
    }
    else if (b_r == 0) 
    {
        printf("udp_client: Timeout esperando respuesta del servidor.\n");
    }
    else 
    {
        ipv4_addr_str(src_ipv4, src_ipv4_str);
        printf("%d bytes recibidos del servidor UDP\n", b_r);
        print_pkt(response, b_r, 0);
    }
     
    udp_close(lay_udp_client);

    return 0;
}