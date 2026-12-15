#ifndef _RIPV2_ROUTE_TABLE_H
#define _RIPV2_ROUTE_TABLE_H

#include "ipv4.h"

#include <stdio.h>
#include <stdint.h>
#include <timerms.h>

/* Número máximo de entradas que puede almacenar la tabla de rutas RIPv2 */
#define RIPV2_ROUTE_TABLE_SIZE 256

/* Estructura que representa una entrada de la tabla de rutas RIPv2 */
typedef struct ripv2_route {
  ipv4_addr_t subnet_addr;   /* Dirección IPv4 de la subred destino */
  ipv4_addr_t subnet_mask;   /* Máscara de la subred destino */
  ipv4_addr_t gateway_addr;  /* Dirección IPv4 del siguiente salto */
  uint32_t metric;           /* Métrica RIPv2 en saltos (1..15, 16 = infinito) */
  timerms_t timer;           /* Temporizador de expiración de la ruta (180 s) */
} ripv2_route_t;


/* ripv2_route_t * ripv2_route_create
 * ( ipv4_addr_t subnet, ipv4_addr_t mask, ipv4_addr_t gw,
 *   uint32_t metric, long int timeout );
 *
 * DESCRIPCIÓN:
 *   Reserva memoria y crea una nueva entrada de ruta RIPv2 inicializando su
 *   subred, máscara, siguiente salto, métrica y temporizador (en ms).
 *
 * VALOR DEVUELTO:
 *   Puntero a la ruta creada, o NULL si hubo error al reservar memoria.
 */
ripv2_route_t * ripv2_route_create
( ipv4_addr_t subnet, ipv4_addr_t mask, ipv4_addr_t gw,
  uint32_t metric, long int timeout );


/* void ripv2_route_free ( ripv2_route_t * route );
 *
 * DESCRIPCIÓN:
 *   Libera la memoria dinámica asociada a una entrada de ruta RIPv2.
 */
void ripv2_route_free ( ripv2_route_t * route );


/* ripv2_route_t * ripv2_route_read ( char * filename, int linenum, char * line );
 *
 * DESCRIPCIÓN:
 *   Analiza una línea de texto con formato "<subred> <máscara> <gw> <métrica> <timeout_ms>"
 *   y crea la estructura ripv2_route_t correspondiente.
 *
 * VALOR DEVUELTO:
 *   Puntero a la ruta leída, o NULL si el formato de la línea es incorrecto.
 */
ripv2_route_t * ripv2_route_read ( char * filename, int linenum, char * line );


/* int ripv2_route_output ( ripv2_route_t * route, int header, FILE * out );
 *
 * DESCRIPCIÓN:
 *   Escribe una ruta RIPv2 formateada en el flujo de salida 'out'.
 *   Si 'header' es 0, imprime antes la línea de cabecera de columnas.
 *
 * VALOR DEVUELTO:
 *   0 si se imprimió correctamente, o -1 en caso de error de escritura.
 */
int ripv2_route_output ( ripv2_route_t * route, int header, FILE * out );


/* Estructura opaca que almacena el array de rutas de la tabla RIPv2 */
typedef struct ripv2_route_table ripv2_route_table_t;


/* ripv2_route_table_t * ripv2_route_table_create();
 *
 * DESCRIPCIÓN:
 *   Reserva memoria y crea una tabla de rutas RIPv2 vacía.
 *
 * VALOR DEVUELTO:
 *   Puntero a la tabla creada, o NULL si falla la reserva de memoria.
 */
ripv2_route_table_t * ripv2_route_table_create();


/* int ripv2_route_table_add ( ripv2_route_table_t * table,
 *                             ripv2_route_t * route );
 *
 * DESCRIPCIÓN:
 *   Inserta una ruta en la primera posición libre de la tabla RIPv2.
 *
 * VALOR DEVUELTO:
 *   Índice [0, RIPV2_ROUTE_TABLE_SIZE-1] donde se guardó, o -1 si está llena.
 */
int ripv2_route_table_add ( ripv2_route_table_t * table, ripv2_route_t * route );


/* ripv2_route_t * ripv2_route_table_remove ( ripv2_route_table_t * table,
 *                                            int index );
 *
 * DESCRIPCIÓN:
 *   Elimina de la tabla la referencia a la ruta situada en 'index' (sin
 *   liberar su memoria; debe llamarse después a ripv2_route_free()).
 *
 * VALOR DEVUELTO:
 *   Puntero a la ruta extraída, o NULL si la posición estaba vacía.
 */
ripv2_route_t * ripv2_route_table_remove ( ripv2_route_table_t * table, int index );


/* ripv2_route_t * ripv2_route_table_get ( ripv2_route_table_t * table, int index );
 *
 * DESCRIPCIÓN:
 *   Obtiene el puntero a la ruta almacenada en la posición 'index' de la tabla.
 *
 * VALOR DEVUELTO:
 *   Puntero a la ruta en esa posición, o NULL si está libre o fuera de rango.
 */
ripv2_route_t * ripv2_route_table_get ( ripv2_route_table_t * table, int index );


/* int ripv2_route_table_find ( ripv2_route_table_t * table,
 *                              ipv4_addr_t subnet, ipv4_addr_t mask );
 *
 * DESCRIPCIÓN:
 *   Busca en la tabla una entrada que coincida exactamente con 'subnet' y 'mask'.
 *
 * VALOR DEVUELTO:
 *   Índice de la ruta encontrada, -1 si no existe en la tabla, o -2 si hay error.
 */
int ripv2_route_table_find
( ripv2_route_table_t * table, ipv4_addr_t subnet, ipv4_addr_t mask );


/* void ripv2_route_table_free ( ripv2_route_table_t * table );
 *
 * DESCRIPCIÓN:
 *   Libera todas las rutas almacenadas en la tabla y después la propia tabla.
 */
void ripv2_route_table_free ( ripv2_route_table_t * table );


/* int ripv2_route_table_read ( char * filename, ripv2_route_table_t * table );
 *
 * DESCRIPCIÓN:
 *   Lee las entradas RIPv2 desde el fichero 'filename' y las añade a 'table'.
 *
 * VALOR DEVUELTO:
 *   Número de rutas cargadas correctamente, o -1 si hubo error al leer.
 */
int ripv2_route_table_read ( char * filename, ripv2_route_table_t * table );


/* int ripv2_route_table_output ( ripv2_route_table_t * table, FILE * out );
 *
 * DESCRIPCIÓN:
 *   Volca todas las rutas activas de la tabla en el flujo 'out'.
 *
 * VALOR DEVUELTO:
 *   0 si finalizó correctamente, o -1 si se produjo algún error.
 */
int ripv2_route_table_output ( ripv2_route_table_t * table, FILE * out );


/* void ripv2_route_table_print ( ripv2_route_table_t * table );
 *
 * DESCRIPCIÓN:
 *   Imprime por salida estándar (stdout) el contenido completo de la tabla RIPv2.
 */
void ripv2_route_table_print ( ripv2_route_table_t * table );


#endif /* _RIPV2_ROUTE_TABLE_H */