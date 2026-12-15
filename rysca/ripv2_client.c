#include "udp.h"
#include "ripv2.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <netinet/in.h>

int main(int argc, char *argv[])
{
    udp_layer_t *lay_udp_client;

    // Puerto local del cliente y puerto estándar RIPv2 (520)
    uint16_t my_port = 1800;
    uint16_t dst_port = RIPV2_PORT;

    // Ficheros de configuración IPv4 por defecto
    char *file_conf = "ipv4_config_client.txt";
    char *file_conf_route = "ipv4_route_table_client.txt";

    // Dirección destino (por defecto multicast RIPv2 224.0.0.9)
    char *dst_ip_str = RIPV2_MCAST_ADDR;
    ipv4_addr_t dst_ipv4;

    if (argc >= 2)
    {
        dst_ip_str = argv[1];
    }
    if (argc >= 4)
    {
        file_conf = argv[2];
        file_conf_route = argv[3];
    }

    int err = ipv4_str_addr(dst_ip_str, dst_ipv4);
    if (err == -1)
    {
        fprintf(stderr, "Uso: %s [<IP_destino>] [<ipv4_config.txt> <ipv4_route_table.txt>]\n", argv[0]);
        return -1;
    }

    // Inicializamos la capa UDP del cliente
    lay_udp_client = udp_open(my_port, file_conf, file_conf_route);
    if (lay_udp_client == NULL)
    {
        fprintf(stderr, "ripv2_client: ERROR en udp_open()\n");
        return -1;
    }

    // Construimos el mensaje RIPv2 Request pidiendo toda la tabla de rutas
    ripv2_msg_t req_msg;
    memset(&req_msg, 0, sizeof(ripv2_msg_t));

    req_msg.tipo = RIPV2_REQUEST;
    req_msg.version = RIPV2_VERSION;
    req_msg.dominio_encaminamiento = htons(0);

    // Una única entrada con familia 0 y métrica 16 solicita la tabla completa
    req_msg.vectores_distancia[0].familia_direcciones = htons(RIPV2_AF_UNSPEC);
    req_msg.vectores_distancia[0].etiqueta_ruta = htons(0);
    req_msg.vectores_distancia[0].metrica = htonl(RIPV2_METRIC_INF);

    int req_len = RIPV2_HEADER_SIZE + RIPV2_RTE_SIZE;

    // Enviamos la petición RIPv2 al puerto 520
    int b_s = udp_send(lay_udp_client, dst_port, dst_ipv4, (unsigned char *)&req_msg, req_len);
    if (b_s < 0)
    {
        fprintf(stderr, "ripv2_client: ERROR en udp_send()\n");
        udp_close(lay_udp_client);
        return -1;
    }

    printf("Petición RIPv2 enviada a %s:%d\n", dst_ip_str, dst_port);

    // Esperamos la respuesta del servidor RIPv2 (timeout de 3 segundos)
    ipv4_addr_t src_ipv4;
    uint16_t src_port;
    unsigned char recv_buf[UDP_MTU];
    long int timeout = 3000;

    int b_r = udp_recv(lay_udp_client, src_ipv4, &src_port, recv_buf, UDP_MTU, timeout);
    if (b_r < 0)
    {
        fprintf(stderr, "ripv2_client: ERROR en udp_recv()\n");
        udp_close(lay_udp_client);
        return -1;
    }
    else if (b_r == 0)
    {
        printf("ripv2_client: Timeout esperando respuesta RIPv2.\n");
        udp_close(lay_udp_client);
        return 0;
    }

    // Comprobamos longitud mínima y formato del mensaje recibido
    if (b_r < RIPV2_HEADER_SIZE || ((b_r - RIPV2_HEADER_SIZE) % RIPV2_RTE_SIZE) != 0)
    {
        fprintf(stderr, "ripv2_client: Mensaje RIPv2 con longitud inválida (%d bytes)\n", b_r);
        udp_close(lay_udp_client);
        return -1;
    }

    ripv2_msg_t *resp_msg = (ripv2_msg_t *)recv_buf;
    if (resp_msg->tipo != RIPV2_RESPONSE || resp_msg->version != RIPV2_VERSION)
    {
        fprintf(stderr, "ripv2_client: Mensaje inesperado (tipo=%u, version=%u)\n",
                resp_msg->tipo, resp_msg->version);
        udp_close(lay_udp_client);
        return -1;
    }

    char src_ipv4_str[IPv4_STR_MAX_LENGTH];
    ipv4_addr_str(src_ipv4, src_ipv4_str);

    int num_entries = (b_r - RIPV2_HEADER_SIZE) / RIPV2_RTE_SIZE;
    if (num_entries > RIPV2_MAX_ENTRIES)
    {
        num_entries = RIPV2_MAX_ENTRIES;
    }

    printf("Respuesta RIPv2 recibida de %s:%u (%d rutas):\n", src_ipv4_str, src_port, num_entries);
    printf("# SubnetAddr  \tSubnetMask    \tNextHop       \tMetric\n");

    for (int i = 0; i < num_entries; i++)
    {
        entrada_rip_t *entry = &(resp_msg->vectores_distancia[i]);
        if (ntohs(entry->familia_direcciones) != RIPV2_AF_INET)
        {
            continue;
        }

        char subnet_str[IPv4_STR_MAX_LENGTH];
        char mask_str[IPv4_STR_MAX_LENGTH];
        char nh_str[IPv4_STR_MAX_LENGTH];

        ipv4_addr_str(entry->subred, subnet_str);
        ipv4_addr_str(entry->mascara, mask_str);
        ipv4_addr_str(entry->siguiente_salto, nh_str);

        printf("%-15s\t%-15s\t%-15s\t%u\n",
               subnet_str, mask_str, nh_str, ntohl(entry->metrica));
    }

    udp_close(lay_udp_client);
    return 0;
}