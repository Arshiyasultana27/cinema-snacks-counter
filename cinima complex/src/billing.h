#ifndef BILLING_H
#define BILLING_H

#include <stddef.h>

#define MAX_MENU_ITEMS 16
#define MAX_COMBOS 8
#define MAX_COUPONS 8
#define MAX_CART_ITEMS 32
#define MAX_SUGGESTIONS 6
#define MAX_ORDERS 64

typedef enum {
    CAT_POPCORN = 0,
    CAT_BEVERAGE,
    CAT_BITES,
    CAT_SWEET
} ItemCategory;

typedef struct {
    char id[24];
    char name[64];
    char description[160];
    char tag[24];
    char calories[20];
    ItemCategory category;
    int price; /* in INR */
} MenuItem;

typedef struct {
    char id[24];
    char name[64];
    char badge[24];
    char description[180];
    int discount;
    int req_popcorn;
    int req_beverage;
    int req_bites;
    int req_sweet;
    char req_specific_item[24]; /* optional specific item id */
    char default_items[3][24];  /* suggested items for 1-click quick add */
    int default_qtys[3];
    int default_count;
} ComboOffer;

typedef struct {
    char code[24];
    char title[64];
    char description[140];
    int min_order;
    int discount_percent; /* 0 if flat */
    int flat_discount;    /* 0 if percent */
    int max_discount;
    int requires_sweet;
} CouponOffer;

typedef struct {
    char item_id[24];
    int quantity;
} CartInputItem;

typedef struct {
    char item_id[24];
    char name[64];
    ItemCategory category;
    int quantity;
    int unit_price;
    int line_total;
} BillLineItem;

typedef struct {
    char type[24];        /* "combo_unlock", "combo_upgrade", "coupon", "pairing" */
    char title[80];
    char message[220];
    char action_label[40];
    char action_type[24]; /* "add_item", "select_combo", "apply_coupon", "none" */
    char action_target[24];
    int potential_saving;
} SmartSuggestion;

typedef struct {
    BillLineItem lines[MAX_CART_ITEMS];
    int line_count;
    int total_items_qty;

    int subtotal;

    char selected_combo_id[24];
    char selected_combo_name[64];
    int combo_eligible;
    int combo_discount;
    char combo_status_msg[180];

    char coupon_code[24];
    int coupon_valid;
    int coupon_discount;
    char coupon_status_msg[180];

    int taxable_amount;
    int cgst; /* 2.5% */
    int sgst; /* 2.5% */
    int grand_total;
    int total_savings;

    SmartSuggestion suggestions[MAX_SUGGESTIONS];
    int suggestion_count;
} BillCalculation;

typedef struct {
    char bill_no[32];
    char token_no[16];
    char timestamp[32];
    char customer_name[64];
    char screen_seat[32];
    char payment_method[32];
    char payment_ref[48];
    int amount_tendered;
    int change_returned;
    BillCalculation bill;
} OrderRecord;

/* Catalog access */
const MenuItem* billing_get_menu(int* count);
const ComboOffer* billing_get_combos(int* count);
const CouponOffer* billing_get_coupons(int* count);
const char* billing_category_str(ItemCategory cat);
const MenuItem* billing_find_item(const char* id);

/* Core calculation & suggestions */
void billing_calculate(
    const CartInputItem* items,
    int item_count,
    const char* selected_combo_id,
    const char* coupon_code,
    BillCalculation* out
);

/* Order checkout & history */
void billing_init_orders(void);
int billing_create_order(
    const CartInputItem* items,
    int item_count,
    const char* selected_combo_id,
    const char* coupon_code,
    const char* customer_name,
    const char* screen_seat,
    const char* payment_method,
    const char* payment_ref,
    int amount_tendered,
    OrderRecord* out_order
);
const OrderRecord* billing_get_orders(int* count);

/* Authentication & Registration */
void billing_init_users(void);
int billing_register_user(
    const char* user_id,
    const char* password,
    const char* display_name,
    const char* role,
    char* out_err,
    size_t err_sz
);
int billing_authenticate(
    const char* user_id,
    const char* password,
    char* out_display_name,
    size_t name_sz,
    char* out_role,
    size_t role_sz
);

#endif /* BILLING_H */
