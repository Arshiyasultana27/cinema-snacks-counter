#define _CRT_SECURE_NO_WARNINGS

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <winsock2.h>
#include <ws2tcpip.h>
#ifdef _MSC_VER
#pragma comment(lib, "ws2_32.lib")
#endif
typedef SOCKET socket_t;
#define CLOSESOCK closesocket
#define IS_BAD_SOCK(s) ((s) == INVALID_SOCKET)
#else
#include <arpa/inet.h>
#include <netinet/in.h>
#include <signal.h>
#include <sys/socket.h>
#include <unistd.h>
typedef int socket_t;
#define CLOSESOCK close
#define INVALID_SOCKET (-1)
#define IS_BAD_SOCK(s) ((s) < 0)
#endif

#include "billing.h"
#include "json_util.h"
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define DEFAULT_PORT 8080
#define REQ_BUF_SIZE 65536

static int ci_strncmp(const char* a, const char* b, size_t n) {
    size_t i;
    for (i = 0; i < n; i++) {
        unsigned char ca = (unsigned char)tolower((unsigned char)a[i]);
        unsigned char cb = (unsigned char)tolower((unsigned char)b[i]);
        if (ca != cb) return (int)ca - (int)cb;
        if (ca == '\0') return 0;
    }
    return 0;
}

static const char* get_mime_type(const char* path) {
    const char* dot = strrchr(path, '.');
    if (!dot) return "application/octet-stream";
    if (strcmp(dot, ".html") == 0) return "text/html; charset=utf-8";
    if (strcmp(dot, ".css") == 0)  return "text/css; charset=utf-8";
    if (strcmp(dot, ".js") == 0)   return "application/javascript; charset=utf-8";
    if (strcmp(dot, ".json") == 0) return "application/json; charset=utf-8";
    if (strcmp(dot, ".svg") == 0)  return "image/svg+xml";
    if (strcmp(dot, ".png") == 0)  return "image/png";
    if (strcmp(dot, ".ico") == 0)  return "image/x-icon";
    return "application/octet-stream";
}

static void send_all(socket_t sock, const char* buf, size_t len) {
    size_t sent = 0;
    while (sent < len) {
        int n = send(sock, buf + sent, (int)(len - sent), 0);
        if (n <= 0) break;
        sent += (size_t)n;
    }
}

static void send_http_response(
    socket_t sock,
    int status_code,
    const char* status_text,
    const char* content_type,
    const char* body,
    size_t body_len
) {
    char header[512];
    int hlen = snprintf(
        header, sizeof(header),
        "HTTP/1.1 %d %s\r\n"
        "Content-Type: %s\r\n"
        "Content-Length: %lu\r\n"
        "Access-Control-Allow-Origin: *\r\n"
        "Access-Control-Allow-Methods: GET, POST, OPTIONS\r\n"
        "Access-Control-Allow-Headers: Content-Type\r\n"
        "Cache-Control: no-store\r\n"
        "Connection: close\r\n\r\n",
        status_code, status_text, content_type, (unsigned long)body_len
    );
    send_all(sock, header, (size_t)hlen);
    if (body && body_len > 0) {
        send_all(sock, body, body_len);
    }
}

static void send_json(socket_t sock, int status_code, const char* status_text, const JsonBuf* jb) {
    send_http_response(sock, status_code, status_text, "application/json; charset=utf-8", jb->data, jb->len);
}

static void serve_static_file(socket_t sock, const char* url_path) {
    char rel_path[256];
    char disk_path[320];
    FILE* fp;
    long fsize;
    char* file_buf;

    /* Strip query string if present */
    {
        char clean_url[256];
        char* q;
        snprintf(clean_url, sizeof(clean_url), "%s", url_path);
        q = strchr(clean_url, '?');
        if (q) *q = '\0';

        if (strcmp(clean_url, "/") == 0) {
            snprintf(rel_path, sizeof(rel_path), "index.html");
        } else {
            const char* p = clean_url;
            while (*p == '/') p++;
            if (strstr(p, "..") != NULL) {
                const char* err = "{\"error\":\"Forbidden\"}";
                send_http_response(sock, 403, "Forbidden", "application/json", err, strlen(err));
                return;
            }
            snprintf(rel_path, sizeof(rel_path), "%s", p[0] ? p : "index.html");
        }
    }

    snprintf(disk_path, sizeof(disk_path), "public/%s", rel_path);
    fp = fopen(disk_path, "rb");
    if (!fp) {
        /* Also try ../public in case binary is launched from build/ */
        snprintf(disk_path, sizeof(disk_path), "../public/%s", rel_path);
        fp = fopen(disk_path, "rb");
    }

    if (!fp) {
        const char* not_found = "<h1>404 Not Found</h1><p>Cinema Complex C Server</p>";
        send_http_response(sock, 404, "Not Found", "text/html; charset=utf-8", not_found, strlen(not_found));
        return;
    }

    fseek(fp, 0, SEEK_END);
    fsize = ftell(fp);
    fseek(fp, 0, SEEK_SET);
    if (fsize < 0) fsize = 0;

    file_buf = (char*)malloc((size_t)fsize + 1);
    if (!file_buf) {
        fclose(fp);
        return;
    }
    if (fsize > 0) {
        size_t read_bytes = fread(file_buf, 1, (size_t)fsize, fp);
        fsize = (long)read_bytes;
    }
    fclose(fp);

    send_http_response(sock, 200, "OK", get_mime_type(disk_path), file_buf, (size_t)fsize);
    free(file_buf);
}

static int parse_content_length(const char* headers, size_t header_len) {
    const char* p = headers;
    const char* end = headers + header_len;
    while (p < end) {
        if (ci_strncmp(p, "Content-Length:", 15) == 0) {
            p += 15;
            while (p < end && (*p == ' ' || *p == '\t')) p++;
            return atoi(p);
        }
        while (p < end && *p != '\n') p++;
        if (p < end && *p == '\n') p++;
    }
    return 0;
}

static void handle_client(socket_t client_sock) {
    char* req = (char*)malloc(REQ_BUF_SIZE);
    size_t total_read = 0;
    char* header_end = NULL;
    size_t header_len = 0;
    int content_len = 0;
    char method[16] = {0};
    char path[256] = {0};
    const char* body = "";

    if (!req) {
        CLOSESOCK(client_sock);
        return;
    }

    /* Read HTTP headers + full body */
    while (total_read < REQ_BUF_SIZE - 1) {
        int n = recv(client_sock, req + total_read, (int)(REQ_BUF_SIZE - 1 - total_read), 0);
        if (n <= 0) break;
        total_read += (size_t)n;
        req[total_read] = '\0';

        if (!header_end) {
            header_end = strstr(req, "\r\n\r\n");
            if (header_end) {
                header_len = (size_t)(header_end - req) + 4;
                content_len = parse_content_length(req, header_len);
            }
        }
        if (header_end && total_read >= header_len + (size_t)content_len) {
            break;
        }
    }

    if (total_read == 0) {
        free(req);
        CLOSESOCK(client_sock);
        return;
    }

    sscanf(req, "%15s %255s", method, path);
    if (header_end) {
        body = header_end + 4;
    }

    printf("[C-SERVER] %s %s\n", method, path);
    fflush(stdout);

    if (strcmp(method, "OPTIONS") == 0) {
        send_http_response(client_sock, 204, "No Content", "text/plain", "", 0);
    } else if (strcmp(method, "GET") == 0 && strcmp(path, "/api/health") == 0) {
        const char* ok = "{\"status\":\"ok\",\"backend\":\"C11 Cinema Engine\",\"port\":8080}";
        send_http_response(client_sock, 200, "OK", "application/json", ok, strlen(ok));
    } else if (strcmp(method, "POST") == 0 && strcmp(path, "/api/register") == 0) {
        char user_id[48], password[48], disp_name[64], role[32], err_msg[140];
        JsonBuf jb;

        json_extract_string(body, "user_id", user_id, sizeof(user_id));
        json_extract_string(body, "password", password, sizeof(password));
        json_extract_string(body, "display_name", disp_name, sizeof(disp_name));
        json_extract_string(body, "role", role, sizeof(role));
        jbuf_init(&jb, 1024);

        if (billing_register_user(user_id, password, disp_name, role, err_msg, sizeof(err_msg))) {
            jbuf_append(&jb, "{\"registered\":true,\"user_id\":");
            jbuf_append_str(&jb, user_id);
            jbuf_append(&jb, ",\"display_name\":");
            jbuf_append_str(&jb, disp_name[0] ? disp_name : user_id);
            jbuf_append(&jb, ",\"role\":");
            jbuf_append_str(&jb, role[0] ? role : "Gold Member");
            jbuf_append(&jb, "}");
            send_json(client_sock, 201, "Created", &jb);
        } else {
            jbuf_append(&jb, "{\"registered\":false,\"error\":");
            jbuf_append_str(&jb, err_msg);
            jbuf_append(&jb, "}");
            send_json(client_sock, 400, "Bad Request", &jb);
        }
        jbuf_free(&jb);
    } else if (strcmp(method, "POST") == 0 && strcmp(path, "/api/login") == 0) {
        char user_id[48], password[48], disp_name[64], role[32];
        JsonBuf jb;

        json_extract_string(body, "user_id", user_id, sizeof(user_id));
        json_extract_string(body, "password", password, sizeof(password));
        jbuf_init(&jb, 1024);

        if (billing_authenticate(user_id, password, disp_name, sizeof(disp_name), role, sizeof(role))) {
            jbuf_append(&jb, "{\"authenticated\":true,\"user_id\":");
            jbuf_append_str(&jb, user_id);
            jbuf_append(&jb, ",\"display_name\":");
            jbuf_append_str(&jb, disp_name);
            jbuf_append(&jb, ",\"role\":");
            jbuf_append_str(&jb, role);
            jbuf_append(&jb, "}");
            send_json(client_sock, 200, "OK", &jb);
        } else {
            jbuf_append(&jb, "{\"authenticated\":false,\"error\":\"Invalid ID or Password. Try admin / lumina2026 or guest / cinema123.\"}");
            send_json(client_sock, 401, "Unauthorized", &jb);
        }
        jbuf_free(&jb);
    } else if (strcmp(method, "GET") == 0 && strcmp(path, "/api/menu") == 0) {
        JsonBuf jb;
        jbuf_init(&jb, 8192);
        json_serialize_menu(&jb);
        send_json(client_sock, 200, "OK", &jb);
        jbuf_free(&jb);
    } else if (strcmp(method, "GET") == 0 && strcmp(path, "/api/orders") == 0) {
        int order_cnt = 0;
        const OrderRecord* orders = billing_get_orders(&order_cnt);
        JsonBuf jb;
        jbuf_init(&jb, 8192);
        json_serialize_orders_list(&jb, orders, order_cnt);
        send_json(client_sock, 200, "OK", &jb);
        jbuf_free(&jb);
    } else if (strcmp(method, "POST") == 0 && strcmp(path, "/api/calculate") == 0) {
        CartInputItem items[MAX_CART_ITEMS];
        int item_cnt = json_extract_cart_items(body, items, MAX_CART_ITEMS);
        char combo_id[24];
        char coupon_code[24];
        BillCalculation calc;
        JsonBuf jb;

        json_extract_string(body, "combo_id", combo_id, sizeof(combo_id));
        json_extract_string(body, "coupon_code", coupon_code, sizeof(coupon_code));
        billing_calculate(items, item_cnt, combo_id, coupon_code, &calc);

        jbuf_init(&jb, 8192);
        json_serialize_bill(&jb, &calc);
        send_json(client_sock, 200, "OK", &jb);
        jbuf_free(&jb);
    } else if (strcmp(method, "POST") == 0 && strcmp(path, "/api/checkout") == 0) {
        CartInputItem items[MAX_CART_ITEMS];
        int item_cnt = json_extract_cart_items(body, items, MAX_CART_ITEMS);
        char combo_id[24], coupon_code[24], cust_name[64], seat[32], pay_method[32], pay_ref[48];
        int tendered;
        OrderRecord order;

        json_extract_string(body, "combo_id", combo_id, sizeof(combo_id));
        json_extract_string(body, "coupon_code", coupon_code, sizeof(coupon_code));
        json_extract_string(body, "customer_name", cust_name, sizeof(cust_name));
        json_extract_string(body, "screen_seat", seat, sizeof(seat));
        json_extract_string(body, "payment_method", pay_method, sizeof(pay_method));
        json_extract_string(body, "payment_ref", pay_ref, sizeof(pay_ref));
        tendered = json_extract_int(body, "amount_tendered", 0);

        if (!billing_create_order(items, item_cnt, combo_id, coupon_code,
                                  cust_name, seat, pay_method, pay_ref, tendered, &order)) {
            const char* err = "{\"error\":\"Cart is empty or contains invalid items.\"}";
            send_http_response(client_sock, 400, "Bad Request", "application/json", err, strlen(err));
        } else {
            JsonBuf jb;
            jbuf_init(&jb, 8192);
            json_serialize_order(&jb, &order);
            send_json(client_sock, 200, "OK", &jb);
            jbuf_free(&jb);
        }
    } else if (strcmp(method, "GET") == 0) {
        serve_static_file(client_sock, path);
    } else {
        const char* err = "{\"error\":\"Method or route not supported\"}";
        send_http_response(client_sock, 404, "Not Found", "application/json", err, strlen(err));
    }

    free(req);
    CLOSESOCK(client_sock);
}

/* Optional interactive C console mode (--cli) */
static void run_cli_counter(void) {
    int menu_cnt = 0, combo_cnt = 0, i;
    const MenuItem* menu = billing_get_menu(&menu_cnt);
    const ComboOffer* combos = billing_get_combos(&combo_cnt);
    CartInputItem cart[MAX_CART_ITEMS];
    int cart_cnt = 0;
    char combo_id[24] = "";
    char coupon[24] = "";
    BillCalculation calc;

    printf("\n============================================================\n");
    printf("   LUMINA CINEMA COMPLEX - SNACK COUNTER (C CLI MODE)\n");
    printf("============================================================\n");
    for (i = 0; i < menu_cnt; i++) {
        printf("  [%2d] %-34s  Rs.%d\n", i + 1, menu[i].name, menu[i].price);
    }
    printf("------------------------------------------------------------\n");
    while (cart_cnt < MAX_CART_ITEMS) {
        int choice = 0, qty = 0;
        printf("Enter item # (1-%d, or 0 to finish selection): ", menu_cnt);
        if (scanf("%d", &choice) != 1 || choice == 0) break;
        if (choice < 1 || choice > menu_cnt) {
            printf("Invalid item number.\n");
            continue;
        }
        printf("Enter quantity for %s: ", menu[choice - 1].name);
        if (scanf("%d", &qty) != 1 || qty <= 0) continue;
        snprintf(cart[cart_cnt].item_id, sizeof(cart[cart_cnt].item_id), "%s", menu[choice - 1].id);
        cart[cart_cnt].quantity = qty;
        cart_cnt++;
    }

    printf("\nAvailable Combo Offers:\n  [0] None\n");
    for (i = 0; i < combo_cnt; i++) {
        printf("  [%d] %s (Save Rs.%d) - %s\n", i + 1, combos[i].name, combos[i].discount, combos[i].description);
    }
    {
        int c_choice = 0;
        printf("Select combo # (0-%d): ", combo_cnt);
        if (scanf("%d", &c_choice) == 1 && c_choice >= 1 && c_choice <= combo_cnt) {
            snprintf(combo_id, sizeof(combo_id), "%s", combos[c_choice - 1].id);
        }
    }
    printf("Enter coupon code (or NONE): ");
    if (scanf("%23s", coupon) == 1) {
        if (strcmp(coupon, "NONE") == 0 || strcmp(coupon, "none") == 0) coupon[0] = '\0';
    }

    billing_calculate(cart, cart_cnt, combo_id, coupon, &calc);

    printf("\n==================== FINAL CINEMA BILL ====================\n");
    printf("%-34s %4s %7s %8s\n", "ITEM", "QTY", "RATE", "AMOUNT");
    printf("-----------------------------------------------------------\n");
    for (i = 0; i < calc.line_count; i++) {
        printf("%-34.34s %4d %7d %8d\n",
               calc.lines[i].name, calc.lines[i].quantity,
               calc.lines[i].unit_price, calc.lines[i].line_total);
    }
    printf("-----------------------------------------------------------\n");
    printf("Subtotal:                                         Rs.%d\n", calc.subtotal);
    printf("Combo (%s): %s  -Rs.%d\n",
           calc.selected_combo_name[0] ? calc.selected_combo_name : "None",
           calc.combo_eligible ? "APPLIED" : "NOT ELIGIBLE",
           calc.combo_discount);
    if (!calc.combo_eligible && calc.selected_combo_name[0]) {
        printf("  -> %s\n", calc.combo_status_msg);
    }
    printf("Coupon (%s):                                     -Rs.%d\n",
           calc.coupon_code[0] ? calc.coupon_code : "None", calc.coupon_discount);
    printf("CGST (2.5%%) + SGST (2.5%%):                        Rs.%d\n", calc.cgst + calc.sgst);
    printf("===========================================================\n");
    printf("GRAND TOTAL:                                      Rs.%d\n", calc.grand_total);
    printf("===========================================================\n");
}

int main(int argc, char* argv[]) {
    int port = DEFAULT_PORT;
    socket_t server_sock;
    struct sockaddr_in addr;
    int opt = 1;

    billing_init_orders();
    billing_init_users();

    if (argc > 1 && strcmp(argv[1], "--cli") == 0) {
        run_cli_counter();
        return 0;
    }
    {
        const char* env_port = getenv("PORT");
        if (env_port && env_port[0] != '\0') {
            int p = atoi(env_port);
            if (p > 0 && p < 65535) port = p;
        }
    }
    if (argc > 1) {
        int p = atoi(argv[1]);
        if (p > 0 && p < 65535) port = p;
    }

#ifdef _WIN32
    {
        WSADATA wsa;
        if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
            fprintf(stderr, "WSAStartup failed.\n");
            return 1;
        }
    }
#else
    signal(SIGPIPE, SIG_IGN);
#endif

    server_sock = socket(AF_INET, SOCK_STREAM, 0);
    if (IS_BAD_SOCK(server_sock)) {
        fprintf(stderr, "Failed to create socket.\n");
        return 1;
    }

    setsockopt(server_sock, SOL_SOCKET, SO_REUSEADDR, (const char*)&opt, sizeof(opt));

    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_ANY);
    addr.sin_port = htons((unsigned short)port);

    if (bind(server_sock, (struct sockaddr*)&addr, sizeof(addr)) < 0) {
        fprintf(stderr, "Bind failed on port %d. Is another server already running?\n", port);
        CLOSESOCK(server_sock);
        return 1;
    }

    if (listen(server_sock, 16) < 0) {
        fprintf(stderr, "Listen failed.\n");
        CLOSESOCK(server_sock);
        return 1;
    }

    printf("============================================================\n");
    printf("  LUMINA CINEMA COMPLEX - C11 BACKEND SERVER RUNNING\n");
    printf("  Open in browser: http://localhost:%d\n", port);
    printf("  Tip: Run with --cli for terminal counter mode\n");
    printf("============================================================\n");
    fflush(stdout);

    for (;;) {
        struct sockaddr_in client_addr;
        socklen_t client_len = sizeof(client_addr);
        socket_t client_sock = accept(server_sock, (struct sockaddr*)&client_addr, &client_len);
        if (IS_BAD_SOCK(client_sock)) continue;
        handle_client(client_sock);
    }

    CLOSESOCK(server_sock);
#ifdef _WIN32
    WSACleanup();
#endif
    return 0;
}
