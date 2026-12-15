#include "udp.h"
#include "ripv2.h"
#include "ripv2_route_table.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <netinet/in.h>
#include <timerms.h>

#define RIPV2_UPDATE_INTERVAL 30000

/* Rellena un mensaje RIPv2 Response con todas las rutas de la tabla.
 * Devuelve el tamaño total en bytes del mensaje construido.
 */
static int build_full_response(ripv2_route_table_t *table, ripv2_msg_t *msg)
{
    memset(msg, 0, sizeof(ripv2_msg_t));
    msg->tipo = RIPV2_RESPONSE;
    msg->version = RIPV2_VERSION;
    msg->dominio_encaminamiento = htons(0);

    int count = 0;
    for (int i = 0; i < RIPV2_ROUTE_TABLE_SIZE && count < RIPV2_MAX_ENTRIES; i++)
    {
        ripv2_route_t *route = ripv2_route_table_get(table, i);
        if (route != NULL)
        {
            msg->vectores_distancia[count].familia_direcciones = htons(RIPV2_AF_INET);
            msg->vectores_distancia[count].etiqueta_ruta = htons(0);
            memcpy(msg->vectores_distancia[count].subred, route->subnet_addr, IPv4_ADDR_SIZE);
            memcpy(msg->vectores_distancia[count].mascara, route->subnet_mask, IPv4_ADDR_SIZE);
            memcpy(msg->vectores_distancia[count].siguiente_salto, route->gateway_addr, IPv4_ADDR_SIZE);
            msg->vectores_distancia[count].metrica = htonl(route->metric);
            count++;
        }
    }

    return RIPV2_HEADER_SIZE + (count * RIPV2_RTE_SIZE);
}

int main(int argc, char *argv[])
{
    udp_layer_t *lay_udp_server;
    uint16_t my_port = RIPV2_PORT;

    // Ficheros de configuración por defecto
    char *rip_table_file = "ripv2_routing_table.txt";
    char *file_conf = "ipv4_config_server.txt";
    char *file_conf_route = "ipv4_route_table_server.txt";

    if (argc >= 2)
    {
        rip_table_file = argv[1];
    }
    if (argc >= 4)
    {
        file_conf = argv[2];
        file_conf_route = argv[3];
    }

    // Creamos y cargamos la tabla de rutas RIPv2 inicial
    ripv2_route_table_t *rip_table = ripv2_route_table_create();
    if (rip_table == NULL)
    {
        fprintf(stderr, "ripv2_server: ERROR creando la tabla de rutas RIPv2\n");
        return -1;
    }

    int n_routes = ripv2_route_table_read(rip_table_file, rip_table);
    if (n_routes < 0)
    {
        fprintf(stderr, "ripv2_server: ERROR leyendo '%s'\n", rip_table_file);
        ripv2_route_table_free(rip_table);
        return -1;
    }

    printf("Tabla de rutas RIPv2 inicial (%d rutas cargadas):\n", n_routes);
    ripv2_route_table_print(rip_table);

    // Inicializamos la capa UDP en el puerto 520
    lay_udp_server = udp_open(my_port, file_conf, file_conf_route);
    if (lay_udp_server == NULL)
    {
        fprintf(stderr, "ripv2_server: ERROR en udp_open()\n");
        ripv2_route_table_free(rip_table);
        return -1;
    }

    ipv4_addr_t mcast_ip;
    ipv4_str_addr(RIPV2_MCAST_ADDR, mcast_ip);

    ipv4_addr_t zero_ip = {0, 0, 0, 0};

    // Temporizador para envío periódico de actualizaciones cada 30 segundos
    timerms_t update_timer;
    timerms_reset(&update_timer, RIPV2_UPDATE_INTERVAL);

    uint16_t src_port;
    ipv4_addr_t src_ipv4;
    char src_ipv4_str[IPv4_STR_MAX_LENGTH];
    unsigned char recv_buf[UDP_MTU];

    while (1)
    {
        int table_changed = 0;
        long int min_timeout = -1;

        // 1. Comprobar expiración de rutas y calcular el menor temporizador restante
        for (int i = 0; i < RIPV2_ROUTE_TABLE_SIZE; i++)
        {
            ripv2_route_t *route = ripv2_route_table_get(rip_table, i);
            if (route != NULL)
            {
                long int left = timerms_left(&(route->timer));
                if (left == 0)
                {
                    // La ruta ha expirado (180 s sin refresco): se elimina
                    ripv2_route_t *expired = ripv2_route_table_remove(rip_table, i);
                    ripv2_route_free(expired);
                    table_changed = 1;
                }
                else if (left > 0)
                {
                    if (min_timeout == -1 || left < min_timeout)
                    {
                        min_timeout = left;
                    }
                }
            }
        }

        if (table_changed)
        {
            printf("\nRuta expirada. Tabla de rutas RIPv2 actualizada:\n");
            ripv2_route_table_print(rip_table);
        }

        // 2. Comprobar si toca enviar anuncio periódico (cada 30 s) a 224.0.0.9
        long int update_left = timerms_left(&update_timer);
        if (update_left == 0)
        {
            ripv2_msg_t periodic_msg;
            int periodic_len = build_full_response(rip_table, &periodic_msg);
            udp_send(lay_udp_server, RIPV2_PORT, mcast_ip, (unsigned char *)&periodic_msg, periodic_len);

            timerms_reset(&update_timer, RIPV2_UPDATE_INTERVAL);
            update_left = RIPV2_UPDATE_INTERVAL;
        }

        if (min_timeout == -1 || update_left < min_timeout)
        {
            min_timeout = update_left;
        }

        // 3. Esperar mensajes RIPv2 hasta el próximo vencimiento de temporizador
        int u_r = udp_recv(lay_udp_server, src_ipv4, &src_port, recv_buf, UDP_MTU, min_timeout);
        if (u_r < 0)
        {
            fprintf(stderr, "ripv2_server: ERROR en udp_recv()\n");
            continue;
        }
        else if (u_r == 0)
        {
            // Timeout vencido: volvemos al inicio del bucle para revisar timers
            continue;
        }

        // Validamos longitud y versión RIPv2
        if (u_r < RIPV2_HEADER_SIZE || ((u_r - RIPV2_HEADER_SIZE) % RIPV2_RTE_SIZE) != 0)
        {
            fprintf(stderr, "ripv2_server: Datagrama RIPv2 con longitud inválida (%d bytes)\n", u_r);
            continue;
        }

        ripv2_msg_t *msg = (ripv2_msg_t *)recv_buf;
        if (msg->version != RIPV2_VERSION)
        {
            fprintf(stderr, "ripv2_server: Versión RIP no soportada (%u)\n", msg->version);
            continue;
        }

        int num_entries = (u_r - RIPV2_HEADER_SIZE) / RIPV2_RTE_SIZE;
        if (num_entries > RIPV2_MAX_ENTRIES)
        {
            num_entries = RIPV2_MAX_ENTRIES;
        }

        ipv4_addr_str(src_ipv4, src_ipv4_str);

        // 4. Procesamiento de RIPv2 REQUEST
        if (msg->tipo == RIPV2_REQUEST)
        {
            printf("\nRIPv2 Request recibido de %s:%u\n", src_ipv4_str, src_port);

            ripv2_msg_t resp_msg;
            int resp_len = 0;

            if (num_entries == 1 &&
                ntohs(msg->vectores_distancia[0].familia_direcciones) == RIPV2_AF_UNSPEC &&
                ntohl(msg->vectores_distancia[0].metrica) == RIPV2_METRIC_INF)
            {
                // Petición de toda la tabla de rutas
                resp_len = build_full_response(rip_table, &resp_msg);
            }
            else if (num_entries > 0)
            {
                // Petición de entradas concretas
                memset(&resp_msg, 0, sizeof(ripv2_msg_t));
                resp_msg.tipo = RIPV2_RESPONSE;
                resp_msg.version = RIPV2_VERSION;
                resp_msg.dominio_encaminamiento = htons(0);

                for (int i = 0; i < num_entries; i++)
                {
                    resp_msg.vectores_distancia[i] = msg->vectores_distancia[i];
                    int idx = ripv2_route_table_find(rip_table,
                                                     msg->vectores_distancia[i].subred,
                                                     msg->vectores_distancia[i].mascara);
                    if (idx >= 0)
                    {
                        ripv2_route_t *r = ripv2_route_table_get(rip_table, idx);
                        resp_msg.vectores_distancia[i].metrica = htonl(r->metric);
                    }
                    else
                    {
                        resp_msg.vectores_distancia[i].metrica = htonl(RIPV2_METRIC_INF);
                    }
                }
                resp_len = RIPV2_HEADER_SIZE + (num_entries * RIPV2_RTE_SIZE);
            }

            if (resp_len > 0)
            {
                int u_s = udp_send(lay_udp_server, src_port, src_ipv4, (unsigned char *)&resp_msg, resp_len);
                if (u_s < 0)
                {
                    fprintf(stderr, "ripv2_server: ERROR enviando Response a %s:%u\n", src_ipv4_str, src_port);
                }
            }
        }
        // 5. Procesamiento de RIPv2 RESPONSE
        else if (msg->tipo == RIPV2_RESPONSE)
        {
            table_changed = 0;

            for (int i = 0; i < num_entries; i++)
            {
                entrada_rip_t *entry = &(msg->vectores_distancia[i]);
                if (ntohs(entry->familia_direcciones) != RIPV2_AF_INET)
                {
                    continue;
                }

                // Coste nuevo = métrica anunciada + 1 (acotado a 16)
                uint32_t new_metric = ntohl(entry->metrica) + 1;
                if (new_metric > RIPV2_METRIC_INF)
                {
                    new_metric = RIPV2_METRIC_INF;
                }

                // Si siguiente_salto es 0.0.0.0, el siguiente salto es el emisor del paquete
                ipv4_addr_t next_hop;
                if (memcmp(entry->siguiente_salto, zero_ip, IPv4_ADDR_SIZE) == 0)
                {
                    memcpy(next_hop, src_ipv4, IPv4_ADDR_SIZE);
                }
                else
                {
                    memcpy(next_hop, entry->siguiente_salto, IPv4_ADDR_SIZE);
                }

                int idx = ripv2_route_table_find(rip_table, entry->subred, entry->mascara);
                if (idx < 0)
                {
                    // Ruta nueva: solo se añade si es alcanzable (métrica < 16)
                    if (new_metric < RIPV2_METRIC_INF)
                    {
                        ripv2_route_t *new_route = ripv2_route_create(
                            entry->subred, entry->mascara, next_hop, new_metric, RIPV2_TIMEOUT);
                        if (new_route != NULL)
                        {
                            ripv2_route_table_add(rip_table, new_route);
                            table_changed = 1;
                        }
                    }
                }
                else
                {
                    // Ruta ya existente en la tabla
                    ripv2_route_t *existing = ripv2_route_table_get(rip_table, idx);
                    int same_gw = (memcmp(existing->gateway_addr, next_hop, IPv4_ADDR_SIZE) == 0);

                    if (same_gw)
                    {
                        if (new_metric >= RIPV2_METRIC_INF)
                        {
                            if (existing->metric < RIPV2_METRIC_INF)
                            {
                                existing->metric = RIPV2_METRIC_INF;
                                table_changed = 1;
                            }
                        }
                        else
                        {
                            timerms_reset(&(existing->timer), RIPV2_TIMEOUT);
                            if (existing->metric != new_metric)
                            {
                                existing->metric = new_metric;
                                table_changed = 1;
                            }
                        }
                    }
                    else
                    {
                        // Si otro vecino ofrece un camino más corto, se adopta
                        if (new_metric < existing->metric)
                        {
                            memcpy(existing->gateway_addr, next_hop, IPv4_ADDR_SIZE);
                            existing->metric = new_metric;
                            timerms_reset(&(existing->timer), RIPV2_TIMEOUT);
                            table_changed = 1;
                        }
                    }
                }
            }

            if (table_changed)
            {
                printf("\nRIPv2 Response de %s provocó cambios. Nueva tabla de rutas:\n", src_ipv4_str);
                ripv2_route_table_print(rip_table);
            }
        }
    }

    udp_close(lay_udp_server);
    ripv2_route_table_free(rip_table);
    return 0;
}