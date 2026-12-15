#include "udp.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <rawnet.h>
#include <timerms.h>
#include <netinet/in.h>  

#define UDP_HEADER_SIZE 8

//Cabecera udp básica de 8 bytes
struct udp_frame 
{
    uint16_t src_port;
    uint16_t dst_port;
    uint16_t len;
    uint16_t checksum;
    unsigned char payload[UDP_MTU];
};
// Abre la capa udp asignandole un puerto e inicializando la capa IP inferior
udp_layer_t* udp_open(uint16_t src_port, char *file_conf, char *file_conf_route)
{  
    udp_layer_t * lay_udp = malloc(sizeof(udp_layer_t));
    if(lay_udp == NULL)
    {
        fprintf(stderr, "udp_open(): ERROR asignando memoria dinámica\n");
        return NULL;
    } 
    //Inicializamos la capa de red (IPv4)
    lay_udp->layer_ipv4 = ipv4_open(file_conf, file_conf_route);
    if(lay_udp->layer_ipv4 == NULL)
    {
        fprintf(stderr, "udp_open(): ERROR en ipv4_open()\n");
        free(lay_udp);
        return NULL;   
    } 
    //Guardamos el puerto origen que utilizará nuestra aplicación
    lay_udp->port = src_port;

    return lay_udp;
} 

// Cierra la capa udp y la ipv4 subyacente
int udp_close(udp_layer_t *layer_udp)
{
    if (layer_udp == NULL)
    {
        return -1; //Devolver error de parámetro inválido
    }


    int i_c = ipv4_close(layer_udp->layer_ipv4);
    if(i_c < 0)
    {
        fprintf(stderr, "udp_close(): ERROR en ipv4_close()\n");
        return -1; 
    } 

    free(layer_udp);

    return 0;
} 

// Envia datos encapsulados en un datagrama udp
int udp_send(udp_layer_t *layer_udp, uint16_t dst_port, ipv4_addr_t dst_ip, unsigned char *payload, int payload_len) 
{
    // Comprobar parámetros y límites de MTU antes de copiar
    if (layer_udp == NULL || payload_len < 0 || payload_len > UDP_MTU)
    {
        fprintf(stderr, "udp_send(): ERROR parámetros o longitud inválida (%d)\n", payload_len);
        return -1;
    }

    struct udp_frame udp_datagram;

    int tot_len = payload_len + UDP_HEADER_SIZE;

    //Rellenamos cabecera usando htons() para que los números esten en formato de red
    udp_datagram.src_port = htons(layer_udp->port);
    udp_datagram.dst_port = htons(dst_port);
    udp_datagram.len = htons(tot_len);

    udp_datagram.checksum = 0; // Checksum desactivado a 0

    memcpy(udp_datagram.payload, payload, payload_len);

    //Delegamos el envio a la capa IPv4. El protocolo udp es el 17
    int byt_send = ipv4_send(layer_udp->layer_ipv4, dst_ip, 17, (unsigned char *)&udp_datagram, tot_len);
    if(byt_send < tot_len)
    {
        fprintf(stderr, "udp_send(): ERROR en ipv4_send(): Número de bytes enviados incorrecto\n");
        return -1;
    }

    return (byt_send - UDP_HEADER_SIZE);
}

//Recibe un datagrama udp filtrando por el puerto destino
int udp_recv(udp_layer_t *layer_udp, ipv4_addr_t src_ip, uint16_t *src_port, unsigned char buffer[], int buf_len, long int timeout)
{
    //Validar que la capa, el buffer y su longitud sean válidos antes de operar
    if (layer_udp == NULL || buffer == NULL || buf_len < 0)
    {
        fprintf(stderr, "udp_recv(): ERROR parámetros inválidos\n");
        return -1;                                                   
    }

    struct udp_frame * udp_datagram_recv;
    unsigned char payl_ipv4_recv[IPv4_MTU]; 

    timerms_t timer;
    timerms_reset(&timer, timeout);

    int i_r;
    int is_my_port = 0;
    //Bucle para descartar datos que no van destinados a nuestro puerto
    do
    {
        is_my_port = 0; // Reiniciar bandera en cada iteración 
        long int time_left = timerms_left(&timer);
        //Pedimos a ipv4 que nos dé los paquetes con protocolo 17 (UDP).
        i_r = ipv4_recv(layer_udp->layer_ipv4, 17, payl_ipv4_recv, src_ip, IPv4_MTU, time_left);
        udp_datagram_recv = (struct udp_frame *)payl_ipv4_recv;

        if(i_r < 0)
        {
            fprintf(stderr, "udp_recv(): ERROR en ipv4_recv()\n");
            return -1;
        } 
        else if(i_r == 0)
        {
            fprintf(stderr, "udp_recv(): Timeout\n");
            return 0;
        } 
        else if(i_r < UDP_HEADER_SIZE)
        {
            fprintf(stderr, "udp_recv(): ERROR en ipv4_recv(): número de bytes recibido incorrecto\n");
            continue;
        } 
        //Convertimos los cmpos de la cabecera a orden de procesador local con ntohs().
        udp_datagram_recv->src_port = ntohs(udp_datagram_recv->src_port);
        udp_datagram_recv->dst_port = ntohs(udp_datagram_recv->dst_port);
        udp_datagram_recv->len = ntohs(udp_datagram_recv->len);

        //Validar coherencia de la longitud declarada en la cabecera UDP 
        if (udp_datagram_recv->len < UDP_HEADER_SIZE || udp_datagram_recv->len > i_r)
        {
            fprintf(stderr, "udp_recv(): ERROR longitud de cabecera UDP inválida (%u)\n", udp_datagram_recv->len);
            continue;
        }

        is_my_port = (layer_udp->port == udp_datagram_recv->dst_port);

    } while(!is_my_port); // Repite si el puerto destino no es le nuestro

    //Extraemos la carga util
    int payload_len = udp_datagram_recv->len - UDP_HEADER_SIZE;
    if(payload_len < buf_len)
    {
        buf_len = payload_len;
    } 
    //Copiamos los datos de usuario al buffer de salida
    memcpy(buffer, udp_datagram_recv->payload, buf_len);
    //Pasamos el puerto del remitente al buffer de salida para saber a quien responder
    if (src_port != NULL) //Comprobar que el puntero de salida no sea NULL antes de escribir
    {
        *src_port = udp_datagram_recv->src_port;
    }

    return buf_len;
}
