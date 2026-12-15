#include "ipv4.h"
#include "ipv4_config.h"
#include "ipv4_route_table.h"
#include "arp.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <rawnet.h>
#include <timerms.h>
#include <netinet/in.h>

#define IPv4_HEADER_SIZE 20

//Estructura de la cabecera IPv4
struct ipv4_frame
{
    uint8_t version_length;
    uint8_t type_service;
    uint16_t tot_len;
    uint16_t id;
    uint16_t flags;
    uint8_t ttl;
    uint8_t protocol;
    uint16_t checksum;
    ipv4_addr_t src_addr;
    ipv4_addr_t dst_addr;
    unsigned char payload[IPv4_MTU]; 
};

/* Dirección IPv4 a cero: "0.0.0.0" */
ipv4_addr_t IPv4_ZERO_ADDR = { 0, 0, 0, 0 };


/* void ipv4_addr_str ( ipv4_addr_t addr, char* str );
 *
 * DESCRIPCIÓN:
 *   Esta función genera una cadena de texto que representa la dirección IPv4
 *   indicada.
 *
 * PARÁMETROS:
 *   'addr': La dirección IP que se quiere representar textualente.
 *    'str': Memoria donde se desea almacenar la cadena de texto generada.
 *           Deben reservarse al menos 'IPv4_STR_MAX_LENGTH' bytes.
 */
void ipv4_addr_str ( ipv4_addr_t addr, char* str )
{
  if (str != NULL) {
    sprintf(str, "%d.%d.%d.%d",
            addr[0], addr[1], addr[2], addr[3]);
  }
}


/* int ipv4_str_addr ( char* str, ipv4_addr_t addr );
 *
 * DESCRIPCIÓN:
 *   Esta función analiza una cadena de texto en busca de una dirección IPv4.
 *
 * PARÁMETROS:
 *    'str': La cadena de texto que se desea procesar.
 *   'addr': Memoria donde se almacena la dirección IPv4 encontrada.
 *
 * VALOR DEVUELTO:
 *   Se devuelve 0 si la cadena de texto representaba una dirección IPv4.
 *
 * ERRORES:
 *   La función devuelve -1 si la cadena de texto no representaba una
 *   dirección IPv4.
 */
int ipv4_str_addr ( char* str, ipv4_addr_t addr )
{
  int err = -1;

  if (str != NULL) {
    unsigned int addr_int[IPv4_ADDR_SIZE];
    int len = sscanf(str, "%d.%d.%d.%d", 
                     &addr_int[0], &addr_int[1], 
                     &addr_int[2], &addr_int[3]);

    if (len == IPv4_ADDR_SIZE) {
      int i;
      for (i=0; i<IPv4_ADDR_SIZE; i++) {
        addr[i] = (unsigned char) addr_int[i];
      }
      
      err = 0;
    }
  }
  
  return err;
}


/*
 * uint16_t ipv4_checksum ( unsigned char * data, int len )
 *
 * DESCRIPCIÓN:
 *   Esta función calcula el checksum IP de los datos especificados.
 *
 * PARÁMETROS:
 *   'data': Puntero a los datos sobre los que se calcula el checksum.
 *    'len': Longitud en bytes de los datos.
 *
 * VALOR DEVUELTO:
 *   El valor del checksum calculado.
 */
uint16_t ipv4_checksum ( unsigned char * data, int len )
{
  int i;
  uint16_t word16;
  unsigned int sum = 0;
    
  /* Make 16 bit words out of every two adjacent 8 bit words in the packet
   * and add them up */
  for (i=0; i<len; i=i+2) {
    word16 = ((data[i] << 8) & 0xFF00) + (data[i+1] & 0x00FF);
    sum = sum + (unsigned int) word16;	
  }

  /* Take only 16 bits out of the 32 bit sum and add up the carries */
  while (sum >> 16) {
    sum = (sum & 0xFFFF) + (sum >> 16);
  }

  /* One's complement the result */
  sum = ~sum;

  return (uint16_t) sum;
}
//Inicializa IPv4: lee configuración, abre interfaz de red y carga tabla de rutas
ipv4_layer_t * ipv4_open(char * file_conf, char * file_conf_route)
{
    ipv4_layer_t * layer = malloc(sizeof(ipv4_layer_t));
    if (layer == NULL)
    {
        fprintf(stderr, "ipv4_open(): Error de la memoria dinámica\n");
        return NULL;
    }

    char ifname[IFACE_NAME_MAX_LENGTH];
    //Lee IP y máscara del archivo de configuración
    int e_c_r = ipv4_config_read(file_conf, ifname, layer->addr, layer->netmask);
    if(e_c_r < 0)
    {
        fprintf(stderr, "ipv4_open(): Error de ipv4_config_read()\n");
        free(layer);
        return NULL;
    }
    //Abre la capa inferior ethernet
    layer->iface = eth_open(ifname);
    if(layer->iface == NULL)
    {
        fprintf(stderr, "ipv4_open(): Error de eth_open()\n");
        free(layer);
        return NULL;
    }
    //Crea y rellena la tabla de enrutamiento
    layer->routing_table = ipv4_route_table_create();
    if(layer->routing_table == NULL)
    {
        fprintf(stderr, "ipv4_open(): ERROR en ipv4_route_table_create()\n");
        eth_close(layer->iface);
        free(layer);
        return NULL;
    }

    int e_r_t_r = ipv4_route_table_read(file_conf_route, layer->routing_table);
    if(e_r_t_r < 0)
    {
        fprintf(stderr, "ipv4_open(): ERROR en ipv4_route_table_read()\n");
        ipv4_route_table_free(layer->routing_table);
        eth_close(layer->iface);
        free(layer);
        return NULL;
    }
    
    return layer;
}

//Cierra la capa IPv4 liberando memoria y la capa ethernet
int ipv4_close(ipv4_layer_t * layer)
{
  if (layer == NULL)
  {
    return -1;
  }

  int e_e_c = eth_close(layer->iface);
  if(e_e_c < 0)
  {
    fprintf(stderr, "ipv4_close(): Error en eth_close()\n");
    ipv4_route_table_free(layer->routing_table);
    free(layer);
    return -1;
  }
  ipv4_route_table_free(layer->routing_table);

  free(layer);
  return 0;
}

// Envía un paquete IPv4 (soporta destinos Unicast y Multicast 224.0.0.0/4)
int ipv4_send(ipv4_layer_t * layer, ipv4_addr_t dst, uint8_t protocol, unsigned char * payload, int payload_len)
{
  if (layer == NULL || dst == NULL || (payload == NULL && payload_len > 0) || payload_len < 0 || payload_len > IPv4_MTU)
  {
      fprintf(stderr, "ipv4_send(): Error: parámetros o longitud de payload inválida (%d)\n", payload_len);
      return -1;
  }

  struct ipv4_frame my_ipv4_frame;
  mac_addr_t mac_ipv4_send;
  
  int tot_len = payload_len + IPv4_HEADER_SIZE;

  // Construcción de la cabecera IPv4
  my_ipv4_frame.version_length = 0x45;
  my_ipv4_frame.type_service = 0x00;
  my_ipv4_frame.tot_len = htons(tot_len);
  my_ipv4_frame.id = htons(12);
  my_ipv4_frame.flags = htons(0x0000);
  my_ipv4_frame.ttl = 64;
  my_ipv4_frame.protocol = protocol;
  my_ipv4_frame.checksum = htons(0x0000);

  memcpy(my_ipv4_frame.src_addr, layer->addr, IPv4_ADDR_SIZE);
  memcpy(my_ipv4_frame.dst_addr, dst, IPv4_ADDR_SIZE);

  my_ipv4_frame.checksum = htons(ipv4_checksum((unsigned char*)&my_ipv4_frame, IPv4_HEADER_SIZE));
  memcpy(my_ipv4_frame.payload, payload, payload_len);

  // Resolución de dirección MAC destino: Multicast vs Unicast
  if ((dst[0] & 0xF0) == 0xE0)
  {
      // Mapeo directo IPv4 Multicast (224.0.0.0/4) -> MAC Ethernet (01:00:5E + 23 bits bajos) sin ARP
      mac_ipv4_send[0] = 0x01;
      mac_ipv4_send[1] = 0x00;
      mac_ipv4_send[2] = 0x5E;
      mac_ipv4_send[3] = dst[1] & 0x7F;
      mac_ipv4_send[4] = dst[2];
      mac_ipv4_send[5] = dst[3];
  }
  else
  {
      // Búsqueda en tabla de rutas y ARP para destinos unicast
      ipv4_route_t * ruta = ipv4_route_table_lookup(layer->routing_table, dst);
      if (ruta == NULL)
      {
          fprintf(stderr, "ipv4_send(): Error: No se encontró una ruta hacia el destino\n");
          return -1;
      }

      ipv4_addr_t sig_salto;
      if (memcmp(ruta->gateway_addr, IPv4_ZERO_ADDR, IPv4_ADDR_SIZE) == 0)
      {
          memcpy(sig_salto, dst, IPv4_ADDR_SIZE);
      }
      else
      {
          memcpy(sig_salto, ruta->gateway_addr, IPv4_ADDR_SIZE);
      }

      int e_a_r = arp_resolve(layer->iface, layer->addr, sig_salto, mac_ipv4_send);
      if (e_a_r < 0)
      {
          fprintf(stderr, "ipv4_send(): Error en arp_resolve(): No se puede resolver la dirección MAC\n");
          return -1;
      }
  }

  // Enviar trama IPv4 a través de Ethernet
  int e_e_s = eth_send(layer->iface, mac_ipv4_send, 0x0800, (unsigned char*)&my_ipv4_frame, tot_len);
  if (e_e_s < tot_len)
  {
      fprintf(stderr, "ipv4_send(): Error en eth_send(): Número de bytes enviados incorrecto\n");
      return -1;
  }

  return (e_e_s - IPv4_HEADER_SIZE);
}

//Recibe un paquete IPv4
int ipv4_recv(ipv4_layer_t *layer, uint8_t protocol, unsigned char buffer[], ipv4_addr_t sender, int buf_len, long int timeout) 
{

    //Validar que los punteros de entrada/salida y el tamaño del buffer sean válidos
    if (layer == NULL || buffer == NULL || sender == NULL || buf_len < 0)
    {
        fprintf(stderr, "ipv4_recv(): ERROR parámetros inválidos\n");
        return -1;                                                 
    }

    struct ipv4_frame *ipv4_recv_frame;
    unsigned char buf_recv[1500];
    mac_addr_t src_mac; 

    timerms_t timer;
    timerms_reset(&timer, timeout);

    int bytes_recibidos;
    int is_my_ip=0;
    int is_protocol=0;
    uint16_t tot_len = 0;
    //Bucle de recepción filtramos paquetes hasta que llegue uno para nosotros y del protocolo que buscamos
    do {

        //Reiniciar bandera en cada iteración si llega a continue
        is_my_ip=0;
        is_protocol=0;
        long int time_left = timerms_left(&timer);

        //recibimos de ethernet los paquetes de tipo 0x0800
        bytes_recibidos = eth_recv(layer->iface, src_mac, 0x0800, buf_recv, 1500, time_left);
        ipv4_recv_frame = (struct ipv4_frame *)buf_recv;
        
        if(bytes_recibidos == -1)
        {
            fprintf(stderr, "ipv4_recv(): ERROR en eth_recv()\n");
            return -1;
        } 
        else if(bytes_recibidos == 0)
        {
            fprintf(stderr, "ipv4_recv(): Timeout\n");
            return 0;
        } 
        else if(bytes_recibidos < IPv4_HEADER_SIZE)
        {
            fprintf(stderr, "ipv4_recv(): Número de bytes recibidos erróneo\n");
            continue;
        }

        // Comprobar que sea IPv4 (4) y cabecera estándar sin opciones de 20 bytes (5 -> 0x45)
        if (ipv4_recv_frame->version_length != 0x45)
        {
            continue;            //Descartar paquetes con opciones o versión distinta de IPv4
        }

        //Recalcular el checksum sobre los 20 bytes de cabecera; si es correcto debe dar 0
        if (ipv4_checksum((unsigned char *)ipv4_recv_frame, IPv4_HEADER_SIZE) != 0)
        {
            fprintf(stderr, "ipv4_recv(): Checksum IPv4 inválido, paquete descartado\n"); // AÑADIDO: Aviso de corrupción
            continue;            //Ignorar paquete corrupto y volver a escuchar
        }

        //Convertir el campo tot_len de red a host y verificar que sea coherente
        tot_len = ntohs(ipv4_recv_frame->tot_len);
        if (tot_len < IPv4_HEADER_SIZE || tot_len > bytes_recibidos) //Evitar payload negativo o lectura fuera de buffer
        {
            fprintf(stderr, "ipv4_recv(): Longitud total IPv4 inválida (%u)\n", tot_len); // AÑADIDO: Log de error
            continue;            //Descartar paquete malformado y seguir escuchando
        }

        //Comprobamos si la IP es la nuestra y si el protocolo es el deseado
        int is_unicast = (memcmp(ipv4_recv_frame->dst_addr, layer->addr, sizeof(ipv4_addr_t)) == 0); //Comprobar si la IP destino coincide con nuestra IP unicast local
        int is_multicast = ((ipv4_recv_frame->dst_addr[0] & 0xF0) == 0xE0); //Comprobar si los 4 bits altos del primer octeto son 1110 (rango 224.0.0.0/4)
        is_my_ip = (is_unicast || is_multicast); //Aceptar el paquete IPv4 tanto si es unicast para nosotros como si es multicast
        is_protocol = (ipv4_recv_frame->protocol == protocol);

    } while(!(is_my_ip && is_protocol));

    //Guardamos la ip del remitente
    memcpy(sender, ipv4_recv_frame->src_addr, sizeof(ipv4_addr_t));

    //Calculamos la carga util restando el tamaño de la cabecera a la carga total
    int payload_len = tot_len - IPv4_HEADER_SIZE;
    if(payload_len < buf_len)
    {
        buf_len = payload_len; //Evitamos desbordamiento del buffer
    }
    //Devolvemos la carga util(datagrama UDP)
    memcpy(buffer, ipv4_recv_frame->payload, buf_len);

    return buf_len;
}


