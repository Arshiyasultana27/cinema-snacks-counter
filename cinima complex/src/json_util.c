#define _CRT_SECURE_NO_WARNINGS
#include "json_util.h"
#include <ctype.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void jbuf_ensure(JsonBuf* b, size_t extra) {
    size_t needed = b->len + extra + 1;
    if (needed <= b->cap) return;
    while (b->cap < needed) {
        b->cap = (b->cap == 0) ? 4096 : b->cap * 2;
    }
    b->data = (char*)realloc(b->data, b->cap);
}

void jbuf_init(JsonBuf* b, size_t initial_cap) {
    b->cap = initial_cap > 256 ? initial_cap : 4096;
    b->len = 0;
    b->data = (char*)malloc(b->cap);
    if (b->data) b->data[0] = '\0';
}

void jbuf_free(JsonBuf* b) {
    free(b->data);
    b->data = NULL;
    b->len = 0;
    b->cap = 0;
}

void jbuf_append(JsonBuf* b, const char* str) {
    size_t slen;
    if (!str) return;
    slen = strlen(str);
    jbuf_ensure(b, slen);
    if (!b->data) return;
    memcpy(b->data + b->len, str, slen);
    b->len += slen;
    b->data[b->len] = '\0';
}

void jbuf_appendf(JsonBuf* b, const char* fmt, ...) {
    char stack_buf[1024];
    va_list args;
    int needed;

    va_start(args, fmt);
    needed = vsnprintf(stack_buf, sizeof(stack_buf), fmt, args);
    va_end(args);

    if (needed < 0) return;
    if ((size_t)needed < sizeof(stack_buf)) {
        jbuf_append(b, stack_buf);
    } else {
        char* heap_buf = (char*)malloc((size_t)needed + 1);
        if (!heap_buf) return;
        va_start(args, fmt);
        vsnprintf(heap_buf, (size_t)needed + 1, fmt, args);
        va_end(args);
        jbuf_append(b, heap_buf);
        free(heap_buf);
    }
}

void jbuf_append_str(JsonBuf* b, const char* raw) {
    const unsigned char* p;
    jbuf_append(b, "\"");
    if (raw) {
        for (p = (const unsigned char*)raw; *p; p++) {
            switch (*p) {
                case '\"': jbuf_append(b, "\\\""); break;
                case '\\': jbuf_append(b, "\\\\"); break;
                case '\b': jbuf_append(b, "\\b"); break;
                case '\f': jbuf_append(b, "\\f"); break;
                case '\n': jbuf_append(b, "\\n"); break;
                case '\r': jbuf_append(b, "\\r"); break;
                case '\t': jbuf_append(b, "\\t"); break;
                default:
                    if (*p < 0x20) {
                        jbuf_appendf(b, "\\u%04x", *p);
                    } else {
                        char ch[2];
                        ch[0] = (char)*p;
                        ch[1] = '\0';
                        jbuf_append(b, ch);
                    }
                    break;
            }
        }
    }
    jbuf_append(b, "\"");
}

void json_serialize_menu(JsonBuf* b) {
    int menu_cnt = 0, combo_cnt = 0, coupon_cnt = 0;
    const MenuItem* menu = billing_get_menu(&menu_cnt);
    const ComboOffer* combos = billing_get_combos(&combo_cnt);
    const CouponOffer* coupons = billing_get_coupons(&coupon_cnt);
    int i, j;

    jbuf_append(b, "{\"items\":[");
    for (i = 0; i < menu_cnt; i++) {
        if (i > 0) jbuf_append(b, ",");
        jbuf_append(b, "{\"id\":"); jbuf_append_str(b, menu[i].id);
        jbuf_append(b, ",\"name\":"); jbuf_append_str(b, menu[i].name);
        jbuf_append(b, ",\"description\":"); jbuf_append_str(b, menu[i].description);
        jbuf_append(b, ",\"tag\":"); jbuf_append_str(b, menu[i].tag);
        jbuf_append(b, ",\"calories\":"); jbuf_append_str(b, menu[i].calories);
        jbuf_append(b, ",\"category\":"); jbuf_append_str(b, billing_category_str(menu[i].category));
        jbuf_appendf(b, ",\"price\":%d}", menu[i].price);
    }

    jbuf_append(b, "],\"combos\":[");
    for (i = 0; i < combo_cnt; i++) {
        if (i > 0) jbuf_append(b, ",");
        jbuf_append(b, "{\"id\":"); jbuf_append_str(b, combos[i].id);
        jbuf_append(b, ",\"name\":"); jbuf_append_str(b, combos[i].name);
        jbuf_append(b, ",\"badge\":"); jbuf_append_str(b, combos[i].badge);
        jbuf_append(b, ",\"description\":"); jbuf_append_str(b, combos[i].description);
        jbuf_appendf(b, ",\"discount\":%d", combos[i].discount);
        jbuf_appendf(b, ",\"req_popcorn\":%d,\"req_beverage\":%d,\"req_bites\":%d,\"req_sweet\":%d",
                     combos[i].req_popcorn, combos[i].req_beverage, combos[i].req_bites, combos[i].req_sweet);
        jbuf_append(b, ",\"req_specific_item\":"); jbuf_append_str(b, combos[i].req_specific_item);
        jbuf_append(b, ",\"default_items\":[");
        for (j = 0; j < combos[i].default_count; j++) {
            if (j > 0) jbuf_append(b, ",");
            jbuf_append(b, "{\"id\":"); jbuf_append_str(b, combos[i].default_items[j]);
            jbuf_appendf(b, ",\"qty\":%d}", combos[i].default_qtys[j]);
        }
        jbuf_append(b, "]}");
    }

    jbuf_append(b, "],\"coupons\":[");
    for (i = 0; i < coupon_cnt; i++) {
        if (i > 0) jbuf_append(b, ",");
        jbuf_append(b, "{\"code\":"); jbuf_append_str(b, coupons[i].code);
        jbuf_append(b, ",\"title\":"); jbuf_append_str(b, coupons[i].title);
        jbuf_append(b, ",\"description\":"); jbuf_append_str(b, coupons[i].description);
        jbuf_appendf(b, ",\"min_order\":%d,\"discount_percent\":%d,\"flat_discount\":%d,\"max_discount\":%d,\"requires_sweet\":%s}",
                     coupons[i].min_order, coupons[i].discount_percent, coupons[i].flat_discount,
                     coupons[i].max_discount, coupons[i].requires_sweet ? "true" : "false");
    }
    jbuf_append(b, "]}");
}

void json_serialize_bill(JsonBuf* b, const BillCalculation* bill) {
    int i;
    jbuf_append(b, "{\"lines\":[");
    for (i = 0; i < bill->line_count; i++) {
        const BillLineItem* l = &bill->lines[i];
        if (i > 0) jbuf_append(b, ",");
        jbuf_append(b, "{\"id\":"); jbuf_append_str(b, l->item_id);
        jbuf_append(b, ",\"name\":"); jbuf_append_str(b, l->name);
        jbuf_append(b, ",\"category\":"); jbuf_append_str(b, billing_category_str(l->category));
        jbuf_appendf(b, ",\"qty\":%d,\"unit_price\":%d,\"line_total\":%d}",
                     l->quantity, l->unit_price, l->line_total);
    }

    jbuf_appendf(b, "],\"total_items_qty\":%d,\"subtotal\":%d",
                 bill->total_items_qty, bill->subtotal);
    jbuf_append(b, ",\"selected_combo_id\":"); jbuf_append_str(b, bill->selected_combo_id);
    jbuf_append(b, ",\"selected_combo_name\":"); jbuf_append_str(b, bill->selected_combo_name);
    jbuf_appendf(b, ",\"combo_eligible\":%s,\"combo_discount\":%d",
                 bill->combo_eligible ? "true" : "false", bill->combo_discount);
    jbuf_append(b, ",\"combo_status_msg\":"); jbuf_append_str(b, bill->combo_status_msg);

    jbuf_append(b, ",\"coupon_code\":"); jbuf_append_str(b, bill->coupon_code);
    jbuf_appendf(b, ",\"coupon_valid\":%s,\"coupon_discount\":%d",
                 bill->coupon_valid ? "true" : "false", bill->coupon_discount);
    jbuf_append(b, ",\"coupon_status_msg\":"); jbuf_append_str(b, bill->coupon_status_msg);

    jbuf_appendf(b, ",\"taxable_amount\":%d,\"cgst\":%d,\"sgst\":%d,\"grand_total\":%d,\"total_savings\":%d",
                 bill->taxable_amount, bill->cgst, bill->sgst, bill->grand_total, bill->total_savings);

    jbuf_append(b, ",\"suggestions\":[");
    for (i = 0; i < bill->suggestion_count; i++) {
        const SmartSuggestion* s = &bill->suggestions[i];
        if (i > 0) jbuf_append(b, ",");
        jbuf_append(b, "{\"type\":"); jbuf_append_str(b, s->type);
        jbuf_append(b, ",\"title\":"); jbuf_append_str(b, s->title);
        jbuf_append(b, ",\"message\":"); jbuf_append_str(b, s->message);
        jbuf_append(b, ",\"action_label\":"); jbuf_append_str(b, s->action_label);
        jbuf_append(b, ",\"action_type\":"); jbuf_append_str(b, s->action_type);
        jbuf_append(b, ",\"action_target\":"); jbuf_append_str(b, s->action_target);
        jbuf_appendf(b, ",\"potential_saving\":%d}", s->potential_saving);
    }
    jbuf_append(b, "]}");
}

void json_serialize_order(JsonBuf* b, const OrderRecord* order) {
    jbuf_append(b, "{\"bill_no\":"); jbuf_append_str(b, order->bill_no);
    jbuf_append(b, ",\"token_no\":"); jbuf_append_str(b, order->token_no);
    jbuf_append(b, ",\"timestamp\":"); jbuf_append_str(b, order->timestamp);
    jbuf_append(b, ",\"customer_name\":"); jbuf_append_str(b, order->customer_name);
    jbuf_append(b, ",\"screen_seat\":"); jbuf_append_str(b, order->screen_seat);
    jbuf_append(b, ",\"payment_method\":"); jbuf_append_str(b, order->payment_method);
    jbuf_append(b, ",\"payment_ref\":"); jbuf_append_str(b, order->payment_ref);
    jbuf_appendf(b, ",\"amount_tendered\":%d,\"change_returned\":%d,\"bill\":",
                 order->amount_tendered, order->change_returned);
    json_serialize_bill(b, &order->bill);
    jbuf_append(b, "}");
}

void json_serialize_orders_list(JsonBuf* b, const OrderRecord* orders, int count) {
    int i;
    jbuf_append(b, "{\"orders\":[");
    for (i = count - 1; i >= 0; i--) {
        if (i < count - 1) jbuf_append(b, ",");
        json_serialize_order(b, &orders[i]);
    }
    jbuf_append(b, "]}");
}

/* --- Lightweight JSON Parser Helpers --- */

static const char* skip_ws(const char* p) {
    while (p && *p && (*p == ' ' || *p == '\t' || *p == '\n' || *p == '\r')) {
        p++;
    }
    return p;
}

static const char* parse_json_str_literal(const char* p, char* out, size_t out_sz) {
    size_t idx = 0;
    if (!p || *p != '\"') return NULL;
    p++;
    while (*p && *p != '\"') {
        char ch = *p++;
        if (ch == '\\' && *p) {
            char esc = *p++;
            switch (esc) {
                case '\"': ch = '\"'; break;
                case '\\': ch = '\\'; break;
                case '/':  ch = '/';  break;
                case 'b':  ch = '\b'; break;
                case 'f':  ch = '\f'; break;
                case 'n':  ch = '\n'; break;
                case 'r':  ch = '\r'; break;
                case 't':  ch = '\t'; break;
                default:   ch = esc;  break;
            }
        }
        if (out && idx + 1 < out_sz) {
            out[idx++] = ch;
        }
    }
    if (out && out_sz > 0) out[idx] = '\0';
    return (*p == '\"') ? (p + 1) : p;
}

/* Find top-level key within the object bounded by [obj_start, obj_end) */
static const char* find_key_in_range(const char* obj_start, const char* obj_end, const char* target_key) {
    const char* p = obj_start;
    int depth = 0;

    while (p < obj_end && *p) {
        if (*p == '{' || *p == '[') {
            depth++;
            p++;
        } else if (*p == '}' || *p == ']') {
            depth--;
            p++;
        } else if (*p == '\"') {
            char key_buf[64];
            const char* after = parse_json_str_literal(p, key_buf, sizeof(key_buf));
            const char* colon = skip_ws(after);
            if (depth == 1 && colon < obj_end && *colon == ':') {
                if (strcmp(key_buf, target_key) == 0) {
                    return skip_ws(colon + 1);
                }
            }
            p = after ? after : (p + 1);
        } else {
            p++;
        }
    }
    return NULL;
}

int json_extract_string(const char* json, const char* key, char* out, size_t out_sz) {
    const char* val;
    if (!json || !key || !out || out_sz == 0) return 0;
    out[0] = '\0';
    val = find_key_in_range(json, json + strlen(json), key);
    if (!val || *val != '\"') return 0;
    parse_json_str_literal(val, out, out_sz);
    return 1;
}

int json_extract_int(const char* json, const char* key, int default_val) {
    const char* val;
    char* endptr = NULL;
    long num;
    if (!json || !key) return default_val;
    val = find_key_in_range(json, json + strlen(json), key);
    if (!val) return default_val;
    if (*val != '-' && !isdigit((unsigned char)*val)) return default_val;
    num = strtol(val, &endptr, 10);
    if (endptr == val) return default_val;
    return (int)num;
}

int json_extract_cart_items(const char* json, CartInputItem* out_items, int max_items) {
    const char* arr;
    const char* p;
    int count = 0;
    int depth = 0;

    if (!json || !out_items || max_items <= 0) return 0;
    arr = find_key_in_range(json, json + strlen(json), "items");
    if (!arr || *arr != '[') return 0;

    p = arr + 1;
    depth = 1;
    while (*p && depth > 0 && count < max_items) {
        if (*p == '\"') {
            p = parse_json_str_literal(p, NULL, 0);
            continue;
        }
        if (*p == '[') {
            depth++;
            p++;
        } else if (*p == ']') {
            depth--;
            p++;
        } else if (*p == '{') {
            const char* obj_start = p;
            const char* obj_end = p + 1;
            int obj_depth = 1;
            while (*obj_end && obj_depth > 0) {
                if (*obj_end == '\"') {
                    obj_end = parse_json_str_literal(obj_end, NULL, 0);
                    continue;
                }
                if (*obj_end == '{') obj_depth++;
                else if (*obj_end == '}') obj_depth--;
                obj_end++;
            }

            {
                const char* id_val = find_key_in_range(obj_start, obj_end, "id");
                const char* qty_val = find_key_in_range(obj_start, obj_end, "qty");
                if (!id_val) id_val = find_key_in_range(obj_start, obj_end, "item_id");
                if (!qty_val) qty_val = find_key_in_range(obj_start, obj_end, "quantity");

                if (id_val && *id_val == '\"' && qty_val) {
                    int qty = (int)strtol(qty_val, NULL, 10);
                    if (qty > 0) {
                        parse_json_str_literal(id_val, out_items[count].item_id, sizeof(out_items[count].item_id));
                        out_items[count].quantity = qty;
                        count++;
                    }
                }
            }
            p = obj_end;
        } else {
            p++;
        }
    }
    return count;
}
