#define _CRT_SECURE_NO_WARNINGS
#include "billing.h"
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

static int strcasecmp_ci(const char* a, const char* b) {
    while (*a && *b) {
        unsigned char ca = (unsigned char)tolower((unsigned char)*a);
        unsigned char cb = (unsigned char)tolower((unsigned char)*b);
        if (ca != cb) return (int)ca - (int)cb;
        a++;
        b++;
    }
    return (int)(unsigned char)tolower((unsigned char)*a) -
           (int)(unsigned char)tolower((unsigned char)*b);
}

static const MenuItem g_menu[] = {
    {
        "POP_BUTTER",
        "Golden Butter Popcorn (Large)",
        "Air-popped butterfly kernels drenched in cultured clarified French butter & sea salt.",
        "Bestseller",
        "520 kcal",
        CAT_POPCORN,
        260
    },
    {
        "POP_CARAMEL",
        "Salted Caramel Crunch Popcorn",
        "Hand-glazed dark amber caramel coating with roasted sea-salt crunch.",
        "Chef's Special",
        "580 kcal",
        CAT_POPCORN,
        310
    },
    {
        "POP_CHEESE",
        "White Cheddar & Jalapeno Popcorn",
        "Aged sharp white cheddar dust layered with zesty pickled jalapeno kick.",
        "Spicy Hit",
        "540 kcal",
        CAT_POPCORN,
        290
    },
    {
        "DRK_COLA",
        "Chilled Craft Cola (600ml)",
        "Extra-fizz artisanal cola served over crystal ice in an insulated cinema tumbler.",
        "Ice Cold",
        "210 kcal",
        CAT_BEVERAGE,
        140
    },
    {
        "DRK_ICETEA",
        "Peach & Mint Iced Tea",
        "Slow-brewed Assam iced tea infused with white peach nectar and garden mint.",
        "Refreshing",
        "140 kcal",
        CAT_BEVERAGE,
        160
    },
    {
        "DRK_COLDCOFFEE",
        "Belgian Dark Cold Coffee",
        "Velvety double-shot espresso shaken with Belgian dark chocolate and cream.",
        "Barista Pick",
        "260 kcal",
        CAT_BEVERAGE,
        210
    },
    {
        "BITE_NACHOS",
        "Loaded Tex-Mex Nachos & Queso",
        "Warm stone-ground tortilla chips with molten cheddar queso, salsa & sour cream.",
        "Crispy",
        "490 kcal",
        CAT_BITES,
        280
    },
    {
        "BITE_FRIES",
        "Truffle Parmesan Peri Fries",
        "Crisp golden shoestring fries tossed in white truffle oil, parmesan & peri-peri.",
        "Hot & Crisp",
        "410 kcal",
        CAT_BITES,
        220
    },
    {
        "BITE_SLIDERS",
        "Smoky Classic Sliders (2 pcs)",
        "Brioche duo layered with smoky char-grilled patty, caramelized onion & garlic aioli.",
        "Filling",
        "560 kcal",
        CAT_BITES,
        320
    },
    {
        "BITE_HOTDOG",
        "Gourmet Grilled Jalapeno Hot Dog",
        "Toasted butter brioche roll with smoked sausage, mustard relish & melted cheese.",
        "Savory",
        "440 kcal",
        CAT_BITES,
        250
    },
    {
        "SWT_BROWNIE",
        "Molten Choco Fudge Brownie",
        "Warm 70% dark couverture chocolate brownie with a molten ganache center.",
        "Warm Dessert",
        "390 kcal",
        CAT_SWEET,
        190
    },
    {
        "SWT_SUNDAE",
        "Velvet Caramel Popcorn Sundae",
        "Madagascar vanilla bean gelato topped with warm fudge & caramel popcorn.",
        "Indulgent",
        "450 kcal",
        CAT_SWEET,
        230
    }
};

static const int g_menu_count = (int)(sizeof(g_menu) / sizeof(g_menu[0]));

static const ComboOffer g_combos[] = {
    {
        "COMBO_SOLO",
        "Solo Star Combo",
        "Most Popular",
        "Any 1 Popcorn + Any 1 Beverage. Classic theatre pairing for solo moviegoers.",
        60,
        1, 1, 0, 0,
        "",
        {"POP_BUTTER", "DRK_COLA", ""},
        {1, 1, 0},
        2
    },
    {
        "COMBO_NACHO_CHILL",
        "Crunch & Sip Duo",
        "Quick Bite",
        "Any 1 Hot Bite + Any 1 Beverage. Crisp savory energy for action blockbusters.",
        80,
        0, 1, 1, 0,
        "",
        {"BITE_NACHOS", "DRK_ICETEA", ""},
        {1, 1, 0},
        2
    },
    {
        "COMBO_SWEET_ESCAPE",
        "Midnight Sweet Escape",
        "Sweet Tooth",
        "Salted Caramel Popcorn + Any 1 Sweet Treat. Decadent late-night indulgence.",
        70,
        1, 0, 0, 1,
        "POP_CARAMEL",
        {"POP_CARAMEL", "SWT_BROWNIE", ""},
        {1, 1, 0},
        2
    },
    {
        "COMBO_DATENIGHT",
        "Velvet Date Night Combo",
        "Couples Choice",
        "Any 1 Popcorn + Any 2 Beverages + Any 1 Sweet Treat. Made for sharing.",
        130,
        1, 2, 0, 1,
        "",
        {"POP_CARAMEL", "DRK_COLA", "SWT_BROWNIE"},
        {1, 2, 1},
        3
    },
    {
        "COMBO_BLOCKBUSTER",
        "Blockbuster Family Feast",
        "Best Value",
        "Any 2 Popcorns + Any 2 Beverages + Any 2 Hot Bites. Ultimate group feast.",
        220,
        2, 2, 2, 0,
        "",
        {"POP_BUTTER", "DRK_COLA", "BITE_NACHOS"},
        {2, 2, 2},
        3
    }
};

static const int g_combo_count = (int)(sizeof(g_combos) / sizeof(g_combos[0]));

static const CouponOffer g_coupons[] = {
    {
        "FIRSTSHOW",
        "First Show Treat",
        "Flat Rs.75 OFF on snack orders of Rs.400 or more.",
        400, 0, 75, 75, 0
    },
    {
        "SWEETTOOTH",
        "Dessert Lover Deal",
        "Flat Rs.50 OFF when your tray includes any Sweet Treat (min Rs.350).",
        350, 0, 50, 50, 1
    },
    {
        "MATINEE20",
        "Matinee 20% Saver",
        "20% OFF (up to Rs.180) on orders of Rs.650 or more.",
        650, 20, 0, 180, 0
    },
    {
        "IMAXGOLD",
        "IMAX Gold Privilege",
        "15% OFF (up to Rs.250) on grand orders of Rs.900 or more.",
        900, 15, 0, 250, 0
    }
};

static const int g_coupon_count = (int)(sizeof(g_coupons) / sizeof(g_coupons[0]));

static OrderRecord g_orders[MAX_ORDERS];
static int g_order_count = 0;
static int g_next_bill_seq = 1001;
static int g_next_token_seq = 101;

const MenuItem* billing_get_menu(int* count) {
    if (count) *count = g_menu_count;
    return g_menu;
}

const ComboOffer* billing_get_combos(int* count) {
    if (count) *count = g_combo_count;
    return g_combos;
}

const CouponOffer* billing_get_coupons(int* count) {
    if (count) *count = g_coupon_count;
    return g_coupons;
}

const char* billing_category_str(ItemCategory cat) {
    switch (cat) {
        case CAT_POPCORN:  return "popcorn";
        case CAT_BEVERAGE: return "beverage";
        case CAT_BITES:    return "bites";
        case CAT_SWEET:    return "sweet";
        default:           return "other";
    }
}

const MenuItem* billing_find_item(const char* id) {
    int i;
    if (!id) return NULL;
    for (i = 0; i < g_menu_count; i++) {
        if (strcmp(g_menu[i].id, id) == 0) {
            return &g_menu[i];
        }
    }
    return NULL;
}

static const ComboOffer* find_combo(const char* id) {
    int i;
    if (!id || id[0] == '\0') return NULL;
    for (i = 0; i < g_combo_count; i++) {
        if (strcmp(g_combos[i].id, id) == 0) {
            return &g_combos[i];
        }
    }
    return NULL;
}

static const CouponOffer* find_coupon(const char* code) {
    int i;
    if (!code || code[0] == '\0') return NULL;
    for (i = 0; i < g_coupon_count; i++) {
        if (strcasecmp_ci(g_coupons[i].code, code) == 0) {
            return &g_coupons[i];
        }
    }
    return NULL;
}

static int round_nearest(double val) {
    return (int)(val + 0.5);
}

static int check_combo_eligibility(
    const ComboOffer* combo,
    int pop_qty,
    int bev_qty,
    int bite_qty,
    int sweet_qty,
    const BillLineItem* lines,
    int line_count,
    char* out_reason,
    size_t reason_sz
) {
    int missing_pop = combo->req_popcorn - pop_qty;
    int missing_bev = combo->req_beverage - bev_qty;
    int missing_bite = combo->req_bites - bite_qty;
    int missing_sweet = combo->req_sweet - sweet_qty;
    int has_specific = 1;

    if (combo->req_specific_item[0] != '\0') {
        int i;
        has_specific = 0;
        for (i = 0; i < line_count; i++) {
            if (strcmp(lines[i].item_id, combo->req_specific_item) == 0 && lines[i].quantity > 0) {
                has_specific = 1;
                break;
            }
        }
    }

    if (missing_pop <= 0 && missing_bev <= 0 && missing_bite <= 0 && missing_sweet <= 0 && has_specific) {
        if (out_reason && reason_sz > 0) {
            snprintf(out_reason, reason_sz, "Combo unlocked! Saving Rs.%d on this order.", combo->discount);
        }
        return 1;
    }

    if (out_reason && reason_sz > 0) {
        char parts[160];
        parts[0] = '\0';
        if (!has_specific) {
            const MenuItem* req_item = billing_find_item(combo->req_specific_item);
            snprintf(parts, sizeof(parts), "%s", req_item ? req_item->name : combo->req_specific_item);
        } else if (missing_pop > 0) {
            snprintf(parts, sizeof(parts), "%d Popcorn", missing_pop);
        }
        if (missing_bev > 0) {
            char tmp[48];
            snprintf(tmp, sizeof(tmp), "%s%d Beverage%s", parts[0] ? ", " : "", missing_bev, missing_bev > 1 ? "s" : "");
            strncat(parts, tmp, sizeof(parts) - strlen(parts) - 1);
        }
        if (missing_bite > 0) {
            char tmp[48];
            snprintf(tmp, sizeof(tmp), "%s%d Hot Bite%s", parts[0] ? ", " : "", missing_bite, missing_bite > 1 ? "s" : "");
            strncat(parts, tmp, sizeof(parts) - strlen(parts) - 1);
        }
        if (missing_sweet > 0) {
            char tmp[48];
            snprintf(tmp, sizeof(tmp), "%s%d Sweet Treat%s", parts[0] ? ", " : "", missing_sweet, missing_sweet > 1 ? "s" : "");
            strncat(parts, tmp, sizeof(parts) - strlen(parts) - 1);
        }
        snprintf(out_reason, reason_sz, "Add %s to unlock %s (Save Rs.%d).", parts, combo->name, combo->discount);
    }
    return 0;
}

static void add_suggestion(
    BillCalculation* out,
    const char* type,
    const char* title,
    const char* message,
    const char* action_label,
    const char* action_type,
    const char* action_target,
    int saving
) {
    SmartSuggestion* s;
    if (out->suggestion_count >= MAX_SUGGESTIONS) return;
    s = &out->suggestions[out->suggestion_count++];
    snprintf(s->type, sizeof(s->type), "%s", type);
    snprintf(s->title, sizeof(s->title), "%s", title);
    snprintf(s->message, sizeof(s->message), "%s", message);
    snprintf(s->action_label, sizeof(s->action_label), "%s", action_label);
    snprintf(s->action_type, sizeof(s->action_type), "%s", action_type);
    snprintf(s->action_target, sizeof(s->action_target), "%s", action_target);
    s->potential_saving = saving;
}

void billing_calculate(
    const CartInputItem* items,
    int item_count,
    const char* selected_combo_id,
    const char* coupon_code,
    BillCalculation* out
) {
    int i, j;
    int pop_qty = 0, bev_qty = 0, bite_qty = 0, sweet_qty = 0;
    const ComboOffer* selected_combo = NULL;
    const CouponOffer* coupon = NULL;
    int after_combo = 0;
    int best_eligible_idx = -1;
    int best_eligible_discount = 0;

    memset(out, 0, sizeof(*out));

    /* Merge duplicate item IDs and compute item-wise amounts */
    for (i = 0; i < item_count && i < MAX_CART_ITEMS; i++) {
        const MenuItem* m;
        int found_idx = -1;
        if (items[i].quantity <= 0) continue;
        m = billing_find_item(items[i].item_id);
        if (!m) continue;

        for (j = 0; j < out->line_count; j++) {
            if (strcmp(out->lines[j].item_id, m->id) == 0) {
                found_idx = j;
                break;
            }
        }

        if (found_idx >= 0) {
            out->lines[found_idx].quantity += items[i].quantity;
            out->lines[found_idx].line_total = out->lines[found_idx].quantity * out->lines[found_idx].unit_price;
        } else if (out->line_count < MAX_CART_ITEMS) {
            BillLineItem* line = &out->lines[out->line_count++];
            snprintf(line->item_id, sizeof(line->item_id), "%s", m->id);
            snprintf(line->name, sizeof(line->name), "%s", m->name);
            line->category = m->category;
            line->quantity = items[i].quantity;
            line->unit_price = m->price;
            line->line_total = m->price * items[i].quantity;
        }
    }

    for (i = 0; i < out->line_count; i++) {
        BillLineItem* l = &out->lines[i];
        out->subtotal += l->line_total;
        out->total_items_qty += l->quantity;
        switch (l->category) {
            case CAT_POPCORN:  pop_qty += l->quantity; break;
            case CAT_BEVERAGE: bev_qty += l->quantity; break;
            case CAT_BITES:    bite_qty += l->quantity; break;
            case CAT_SWEET:    sweet_qty += l->quantity; break;
        }
    }

    /* Evaluate selected combo */
    selected_combo = find_combo(selected_combo_id);
    if (selected_combo) {
        snprintf(out->selected_combo_id, sizeof(out->selected_combo_id), "%s", selected_combo->id);
        snprintf(out->selected_combo_name, sizeof(out->selected_combo_name), "%s", selected_combo->name);
        out->combo_eligible = check_combo_eligibility(
            selected_combo, pop_qty, bev_qty, bite_qty, sweet_qty,
            out->lines, out->line_count,
            out->combo_status_msg, sizeof(out->combo_status_msg)
        );
        if (out->combo_eligible) {
            out->combo_discount = selected_combo->discount;
            if (out->combo_discount > out->subtotal) {
                out->combo_discount = out->subtotal;
            }
        }
    } else {
        snprintf(out->combo_status_msg, sizeof(out->combo_status_msg), "No combo selected. Pick a combo offer to save more.");
    }

    after_combo = out->subtotal - out->combo_discount;
    if (after_combo < 0) after_combo = 0;

    /* Evaluate coupon code */
    if (coupon_code && coupon_code[0] != '\0') {
        size_t k;
        for (k = 0; k < sizeof(out->coupon_code) - 1 && coupon_code[k]; k++) {
            out->coupon_code[k] = (char)toupper((unsigned char)coupon_code[k]);
        }
        out->coupon_code[k] = '\0';

        coupon = find_coupon(out->coupon_code);
        if (!coupon) {
            snprintf(out->coupon_status_msg, sizeof(out->coupon_status_msg),
                     "Coupon '%s' is invalid. Try FIRSTSHOW, MATINEE20, or IMAXGOLD.", out->coupon_code);
        } else if (out->subtotal < coupon->min_order) {
            snprintf(out->coupon_status_msg, sizeof(out->coupon_status_msg),
                     "Add Rs.%d more in snacks to unlock %s.", coupon->min_order - out->subtotal, coupon->code);
        } else if (coupon->requires_sweet && sweet_qty == 0) {
            snprintf(out->coupon_status_msg, sizeof(out->coupon_status_msg),
                     "Coupon %s requires at least 1 Sweet Treat in your tray.", coupon->code);
        } else {
            int disc = 0;
            out->coupon_valid = 1;
            if (coupon->discount_percent > 0) {
                disc = round_nearest((double)after_combo * coupon->discount_percent / 100.0);
                if (coupon->max_discount > 0 && disc > coupon->max_discount) {
                    disc = coupon->max_discount;
                }
            } else {
                disc = coupon->flat_discount;
            }
            if (disc > after_combo) disc = after_combo;
            out->coupon_discount = disc;
            snprintf(out->coupon_status_msg, sizeof(out->coupon_status_msg),
                     "Coupon %s applied! Saved Rs.%d.", coupon->code, disc);
        }
    } else {
        snprintf(out->coupon_status_msg, sizeof(out->coupon_status_msg), "Have a promo code? Apply one at checkout.");
    }

    out->taxable_amount = after_combo - out->coupon_discount;
    if (out->taxable_amount < 0) out->taxable_amount = 0;

    out->cgst = round_nearest((double)out->taxable_amount * 0.025);
    out->sgst = round_nearest((double)out->taxable_amount * 0.025);
    out->grand_total = out->taxable_amount + out->cgst + out->sgst;
    out->total_savings = out->combo_discount + out->coupon_discount;

    /* --- Smart Suggestion Engine --- */
    /* 1. Find the highest-saving eligible combo right now */
    for (i = 0; i < g_combo_count; i++) {
        if (check_combo_eligibility(&g_combos[i], pop_qty, bev_qty, bite_qty, sweet_qty,
                                    out->lines, out->line_count, NULL, 0)) {
            if (g_combos[i].discount > best_eligible_discount) {
                best_eligible_discount = g_combos[i].discount;
                best_eligible_idx = i;
            }
        }
    }

    if (best_eligible_idx >= 0) {
        const ComboOffer* best = &g_combos[best_eligible_idx];
        if (!out->combo_eligible) {
            char msg[220];
            snprintf(msg, sizeof(msg),
                     "Your current tray already qualifies for %s! Apply it now for an instant Rs.%d off.",
                     best->name, best->discount);
            add_suggestion(out, "combo_upgrade", "Eligible Combo Ready!", msg,
                           "Apply Combo", "select_combo", best->id, best->discount);
        } else if (best->discount > out->combo_discount) {
            char msg[220];
            int extra = best->discount - out->combo_discount;
            snprintf(msg, sizeof(msg),
                     "Upgrade to %s to save Rs.%d more (total Rs.%d off instead of Rs.%d).",
                     best->name, extra, best->discount, out->combo_discount);
            add_suggestion(out, "combo_upgrade", "Better Combo Available", msg,
                           "Switch Combo", "select_combo", best->id, extra);
        }
    }

    /* 2. Near-miss combo unlocks (1 item away!) */
    if (out->total_items_qty > 0) {
        if (pop_qty >= 1 && bev_qty == 0) {
            add_suggestion(
                out, "combo_unlock",
                "Pair with a Drink & Save Rs.60",
                "Add Chilled Craft Cola (Rs.140) to unlock Solo Star Combo (Rs.60 off) — net cost only Rs.80!",
                "+ Add Cola", "add_item", "DRK_COLA", 60
            );
        } else if (bev_qty >= 1 && pop_qty == 0 && bite_qty == 0) {
            add_suggestion(
                out, "combo_unlock",
                "Complete Your Solo Star Combo",
                "Add Golden Butter Popcorn (Rs.260) to unlock Solo Star Combo and save Rs.60!",
                "+ Add Popcorn", "add_item", "POP_BUTTER", 60
            );
        } else if (bite_qty >= 1 && bev_qty == 0) {
            add_suggestion(
                out, "combo_unlock",
                "Unlock Crunch & Sip Duo (Save Rs.80)",
                "Add Peach & Mint Iced Tea (Rs.160) to unlock Crunch & Sip Duo — save Rs.80 instantly!",
                "+ Add Iced Tea", "add_item", "DRK_ICETEA", 80
            );
        }

        if (pop_qty >= 1 && bev_qty >= 2 && sweet_qty == 0) {
            add_suggestion(
                out, "combo_unlock",
                "1 Dessert Away from Date Night Combo!",
                "Add Molten Choco Fudge Brownie (Rs.190) to unlock Velvet Date Night Combo & save Rs.130!",
                "+ Add Brownie", "add_item", "SWT_BROWNIE", 130
            );
        }
    } else {
        add_suggestion(
            out, "pairing",
            "Start with Our #1 Theatre Pairing",
            "Add the Solo Star Combo items (Butter Popcorn + Craft Cola) to save Rs.60 right away.",
            "Try Solo Combo", "select_combo", "COMBO_SOLO", 60
        );
    }

    /* 3. Smart Coupon Suggestions */
    if (!out->coupon_valid && out->subtotal > 0) {
        if (out->subtotal >= 900) {
            add_suggestion(
                out, "coupon",
                "Unlock IMAXGOLD Privilege (15% Off)",
                "Your order qualifies for IMAXGOLD! Apply it for up to Rs.250 off.",
                "Apply IMAXGOLD", "apply_coupon", "IMAXGOLD",
                round_nearest((double)after_combo * 0.15) > 250 ? 250 : round_nearest((double)after_combo * 0.15)
            );
        } else if (out->subtotal >= 650) {
            add_suggestion(
                out, "coupon",
                "Apply MATINEE20 for 20% Off",
                "Your tray crosses Rs.650 — apply MATINEE20 to get 20% off (up to Rs.180)!",
                "Apply MATINEE20", "apply_coupon", "MATINEE20",
                round_nearest((double)after_combo * 0.20) > 180 ? 180 : round_nearest((double)after_combo * 0.20)
            );
        } else if (out->subtotal >= 400) {
            add_suggestion(
                out, "coupon",
                "Instant Rs.75 Off with FIRSTSHOW",
                "Orders above Rs.400 unlock FIRSTSHOW for an instant flat Rs.75 discount.",
                "Apply FIRSTSHOW", "apply_coupon", "FIRSTSHOW", 75
            );
        } else if (sweet_qty > 0 && out->subtotal >= 350) {
            add_suggestion(
                out, "coupon",
                "Sweet Tooth Discount Ready!",
                "Apply SWEETTOOTH for Rs.50 off because you picked a dessert.",
                "Apply SWEETTOOTH", "apply_coupon", "SWEETTOOTH", 50
            );
        } else {
            char msg[220];
            int gap = 400 - out->subtotal;
            snprintf(msg, sizeof(msg),
                     "Add Rs.%d more in snacks to unlock promo code FIRSTSHOW (flat Rs.75 off)!", gap);
            add_suggestion(
                out, "coupon",
                "Almost at Rs.400 Coupon Threshold",
                msg, "Browse Bites", "none", "", 75
            );
        }
    }
}

void billing_init_orders(void) {
    g_order_count = 0;
}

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
) {
    OrderRecord rec;
    time_t now;
    struct tm* tm_info;
    FILE* fp;

    memset(&rec, 0, sizeof(rec));
    billing_calculate(items, item_count, selected_combo_id, coupon_code, &rec.bill);

    if (rec.bill.line_count == 0) {
        return 0;
    }

    now = time(NULL);
    tm_info = localtime(&now);
    if (tm_info) {
        strftime(rec.timestamp, sizeof(rec.timestamp), "%d %b %Y, %I:%M %p", tm_info);
    } else {
        snprintf(rec.timestamp, sizeof(rec.timestamp), "17 Dec 2026");
    }

    snprintf(rec.bill_no, sizeof(rec.bill_no), "CCX-2026-%04d", g_next_bill_seq++);
    snprintf(rec.token_no, sizeof(rec.token_no), "T-%03d", g_next_token_seq++);
    snprintf(rec.customer_name, sizeof(rec.customer_name), "%s",
             (customer_name && customer_name[0]) ? customer_name : "Walk-in Guest");
    snprintf(rec.screen_seat, sizeof(rec.screen_seat), "%s",
             (screen_seat && screen_seat[0]) ? screen_seat : "Audi 1 - Counter Pickup");
    snprintf(rec.payment_method, sizeof(rec.payment_method), "%s",
             (payment_method && payment_method[0]) ? payment_method : "UPI");

    if (payment_ref && payment_ref[0]) {
        snprintf(rec.payment_ref, sizeof(rec.payment_ref), "%s", payment_ref);
    } else {
        snprintf(rec.payment_ref, sizeof(rec.payment_ref), "TXN%d%04d", (int)(now % 10000), g_next_bill_seq);
    }

    if (strcasecmp_ci(rec.payment_method, "Cash") == 0) {
        rec.amount_tendered = (amount_tendered >= rec.bill.grand_total) ? amount_tendered : rec.bill.grand_total;
        rec.change_returned = rec.amount_tendered - rec.bill.grand_total;
    } else {
        rec.amount_tendered = rec.bill.grand_total;
        rec.change_returned = 0;
    }

    if (g_order_count < MAX_ORDERS) {
        g_orders[g_order_count++] = rec;
    } else {
        int i;
        for (i = 1; i < MAX_ORDERS; i++) {
            g_orders[i - 1] = g_orders[i];
        }
        g_orders[MAX_ORDERS - 1] = rec;
    }

    /* Persist summary audit log in orders.log */
    fp = fopen("orders.log", "a");
    if (fp) {
        fprintf(fp, "[%s] %s | Token %s | Guest: %s | Seat: %s | Subtotal: Rs.%d | Combo: -Rs.%d | Coupon: -Rs.%d | Tax: Rs.%d | Total: Rs.%d | Mode: %s (%s)\n",
                rec.timestamp, rec.bill_no, rec.token_no, rec.customer_name, rec.screen_seat,
                rec.bill.subtotal, rec.bill.combo_discount, rec.bill.coupon_discount,
                rec.bill.cgst + rec.bill.sgst, rec.bill.grand_total,
                rec.payment_method, rec.payment_ref);
        fclose(fp);
    }

    if (out_order) {
        *out_order = rec;
    }
    return 1;
}

const OrderRecord* billing_get_orders(int* count) {
    if (count) *count = g_order_count;
    return g_orders;
}

#define MAX_USERS 64

typedef struct {
    char id[48];
    char pass[48];
    char display_name[64];
    char role[32];
} AuthUser;

static AuthUser g_auth_users[MAX_USERS];
static int g_auth_user_count = 0;
static int g_users_initialized = 0;

static void sanitize_field(const char* src, char* dst, size_t dst_sz) {
    size_t i = 0;
    if (!dst || dst_sz == 0) return;
    if (!src) { dst[0] = '\0'; return; }
    while (src[i] && i + 1 < dst_sz) {
        char ch = src[i];
        dst[i] = (ch == '\t' || ch == '\r' || ch == '\n') ? ' ' : ch;
        i++;
    }
    dst[i] = '\0';
}

static void add_user_mem(const char* id, const char* pass, const char* name, const char* role) {
    AuthUser* u;
    if (g_auth_user_count >= MAX_USERS) return;
    u = &g_auth_users[g_auth_user_count++];
    sanitize_field(id, u->id, sizeof(u->id));
    sanitize_field(pass, u->pass, sizeof(u->pass));
    sanitize_field(name, u->display_name, sizeof(u->display_name));
    sanitize_field(role, u->role, sizeof(u->role));
}

void billing_init_users(void) {
    FILE* fp;
    char line[256];
    if (g_users_initialized) return;
    g_users_initialized = 1;
    g_auth_user_count = 0;

    add_user_mem("admin",    "lumina2026", "Aarav Mehta",  "Theatre Manager");
    add_user_mem("counter1", "snack123",   "Riya Kapoor",  "Counter Cashier");
    add_user_mem("guest",    "cinema123",  "VIP Patron",   "Gold Member");

    fp = fopen("users.db", "r");
    if (fp) {
        while (fgets(line, sizeof(line), fp) && g_auth_user_count < MAX_USERS) {
            char* p1 = strchr(line, '\t');
            char* p2 = p1 ? strchr(p1 + 1, '\t') : NULL;
            char* p3 = p2 ? strchr(p2 + 1, '\t') : NULL;
            if (p1 && p2 && p3) {
                char* nl = strpbrk(p3 + 1, "\r\n");
                if (nl) *nl = '\0';
                *p1 = '\0';
                *p2 = '\0';
                *p3 = '\0';
                add_user_mem(line, p1 + 1, p2 + 1, p3 + 1);
            }
        }
        fclose(fp);
    }
}

int billing_register_user(
    const char* user_id,
    const char* password,
    const char* display_name,
    const char* role,
    char* out_err,
    size_t err_sz
) {
    int i;
    FILE* fp;
    char clean_id[48], clean_pw[48], clean_name[64], clean_role[32];

    billing_init_users();

    if (!user_id || strlen(user_id) < 3) {
        if (out_err) snprintf(out_err, err_sz, "User ID must be at least 3 characters.");
        return 0;
    }
    if (!password || strlen(password) < 4) {
        if (out_err) snprintf(out_err, err_sz, "Password must be at least 4 characters.");
        return 0;
    }
    if (g_auth_user_count >= MAX_USERS) {
        if (out_err) snprintf(out_err, err_sz, "User registry is full.");
        return 0;
    }

    sanitize_field(user_id, clean_id, sizeof(clean_id));
    sanitize_field(password, clean_pw, sizeof(clean_pw));
    sanitize_field((display_name && display_name[0]) ? display_name : clean_id, clean_name, sizeof(clean_name));
    sanitize_field((role && role[0]) ? role : "Gold Member", clean_role, sizeof(clean_role));

    for (i = 0; i < g_auth_user_count; i++) {
        if (strcasecmp_ci(g_auth_users[i].id, clean_id) == 0) {
            if (out_err) snprintf(out_err, err_sz, "User ID '%s' is already registered. Choose another.", clean_id);
            return 0;
        }
    }

    add_user_mem(clean_id, clean_pw, clean_name, clean_role);

    fp = fopen("users.db", "a");
    if (fp) {
        fprintf(fp, "%s\t%s\t%s\t%s\n", clean_id, clean_pw, clean_name, clean_role);
        fclose(fp);
    }
    return 1;
}

int billing_authenticate(
    const char* user_id,
    const char* password,
    char* out_display_name,
    size_t name_sz,
    char* out_role,
    size_t role_sz
) {
    int i;
    billing_init_users();
    if (!user_id || !password || user_id[0] == '\0' || password[0] == '\0') {
        return 0;
    }
    for (i = 0; i < g_auth_user_count; i++) {
        if (strcasecmp_ci(g_auth_users[i].id, user_id) == 0 &&
            strcmp(g_auth_users[i].pass, password) == 0) {
            if (out_display_name && name_sz > 0) {
                snprintf(out_display_name, name_sz, "%s", g_auth_users[i].display_name);
            }
            if (out_role && role_sz > 0) {
                snprintf(out_role, role_sz, "%s", g_auth_users[i].role);
            }
            return 1;
        }
    }
    return 0;
}
