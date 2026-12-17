#ifndef JSON_UTIL_H
#define JSON_UTIL_H

#include "billing.h"
#include <stddef.h>

typedef struct {
    char* data;
    size_t len;
    size_t cap;
} JsonBuf;

void jbuf_init(JsonBuf* b, size_t initial_cap);
void jbuf_free(JsonBuf* b);
void jbuf_append(JsonBuf* b, const char* str);
void jbuf_appendf(JsonBuf* b, const char* fmt, ...);
void jbuf_append_str(JsonBuf* b, const char* raw);

/* JSON Serialization for API responses */
void json_serialize_menu(JsonBuf* b);
void json_serialize_bill(JsonBuf* b, const BillCalculation* bill);
void json_serialize_order(JsonBuf* b, const OrderRecord* order);
void json_serialize_orders_list(JsonBuf* b, const OrderRecord* orders, int count);

/* JSON Request Parsing */
int json_extract_string(const char* json, const char* key, char* out, size_t out_sz);
int json_extract_int(const char* json, const char* key, int default_val);
int json_extract_cart_items(const char* json, CartInputItem* out_items, int max_items);

#endif /* JSON_UTIL_H */
