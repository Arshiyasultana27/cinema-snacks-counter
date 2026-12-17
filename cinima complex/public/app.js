/* Lumina Grand Multiplex — Interactive Snack Counter & C Backend Client */

const API_BASE = window.location.protocol === 'file:' ? 'http://localhost:8080' : '';

const state = {
  backendLive: false,
  user: null,
  menu: [],
  combos: [],
  coupons: [],
  cart: {}, // { itemId: qty }
  selectedComboId: '',
  couponCode: '',
  activeCategory: 'all',
  searchQuery: '',
  bill: null,
  paymentMethod: 'UPI',
  lastOrder: null,
  localOrders: [],
  localBillSeq: 1001,
  localTokenSeq: 101
};

const DEMO_ACCOUNTS = {
  admin:    { pass: 'lumina2026', display_name: 'Aarav Mehta', role: 'Theatre Manager' },
  counter1: { pass: 'snack123',   display_name: 'Riya Kapoor', role: 'Counter Cashier' },
  guest:    { pass: 'cinema123',  display_name: 'VIP Patron',  role: 'Gold Member' }
};

/* Mirror catalog used ONLY if C backend server is not yet running */
const FALLBACK_CATALOG = {
  items: [
    { id: 'POP_BUTTER', name: 'Golden Butter Popcorn (Large)', description: 'Air-popped butterfly kernels drenched in cultured clarified French butter & sea salt.', tag: 'Bestseller', calories: '520 kcal', category: 'popcorn', price: 260 },
    { id: 'POP_CARAMEL', name: 'Salted Caramel Crunch Popcorn', description: 'Hand-glazed dark amber caramel coating with roasted sea-salt crunch.', tag: "Chef's Special", calories: '580 kcal', category: 'popcorn', price: 310 },
    { id: 'POP_CHEESE', name: 'White Cheddar & Jalapeno Popcorn', description: 'Aged sharp white cheddar dust layered with zesty pickled jalapeno kick.', tag: 'Spicy Hit', calories: '540 kcal', category: 'popcorn', price: 290 },
    { id: 'DRK_COLA', name: 'Chilled Craft Cola (600ml)', description: 'Extra-fizz artisanal cola served over crystal ice in an insulated cinema tumbler.', tag: 'Ice Cold', calories: '210 kcal', category: 'beverage', price: 140 },
    { id: 'DRK_ICETEA', name: 'Peach & Mint Iced Tea', description: 'Slow-brewed Assam iced tea infused with white peach nectar and garden mint.', tag: 'Refreshing', calories: '140 kcal', category: 'beverage', price: 160 },
    { id: 'DRK_COLDCOFFEE', name: 'Belgian Dark Cold Coffee', description: 'Velvety double-shot espresso shaken with Belgian dark chocolate and cream.', tag: 'Barista Pick', calories: '260 kcal', category: 'beverage', price: 210 },
    { id: 'BITE_NACHOS', name: 'Loaded Tex-Mex Nachos & Queso', description: 'Warm stone-ground tortilla chips with molten cheddar queso, salsa & sour cream.', tag: 'Crispy', calories: '490 kcal', category: 'bites', price: 280 },
    { id: 'BITE_FRIES', name: 'Truffle Parmesan Peri Fries', description: 'Crisp golden shoestring fries tossed in white truffle oil, parmesan & peri-peri.', tag: 'Hot & Crisp', calories: '410 kcal', category: 'bites', price: 220 },
    { id: 'BITE_SLIDERS', name: 'Smoky Classic Sliders (2 pcs)', description: 'Brioche duo layered with smoky char-grilled patty, caramelized onion & garlic aioli.', tag: 'Filling', calories: '560 kcal', category: 'bites', price: 320 },
    { id: 'BITE_HOTDOG', name: 'Gourmet Grilled Jalapeno Hot Dog', description: 'Toasted butter brioche roll with smoked sausage, mustard relish & melted cheese.', tag: 'Savory', calories: '440 kcal', category: 'bites', price: 250 },
    { id: 'SWT_BROWNIE', name: 'Molten Choco Fudge Brownie', description: 'Warm 70% dark couverture chocolate brownie with a molten ganache center.', tag: 'Warm Dessert', calories: '390 kcal', category: 'sweet', price: 190 },
    { id: 'SWT_SUNDAE', name: 'Velvet Caramel Popcorn Sundae', description: 'Madagascar vanilla bean gelato topped with warm fudge & caramel popcorn.', tag: 'Indulgent', calories: '450 kcal', category: 'sweet', price: 230 }
  ],
  combos: [
    { id: 'COMBO_SOLO', name: 'Solo Star Combo', badge: 'Most Popular', description: 'Any 1 Popcorn + Any 1 Beverage. Classic theatre pairing for solo moviegoers.', discount: 60, req_popcorn: 1, req_beverage: 1, req_bites: 0, req_sweet: 0, req_specific_item: '', default_items: [{ id: 'POP_BUTTER', qty: 1 }, { id: 'DRK_COLA', qty: 1 }] },
    { id: 'COMBO_NACHO_CHILL', name: 'Crunch & Sip Duo', badge: 'Quick Bite', description: 'Any 1 Hot Bite + Any 1 Beverage. Crisp savory energy for action blockbusters.', discount: 80, req_popcorn: 0, req_beverage: 1, req_bites: 1, req_sweet: 0, req_specific_item: '', default_items: [{ id: 'BITE_NACHOS', qty: 1 }, { id: 'DRK_ICETEA', qty: 1 }] },
    { id: 'COMBO_SWEET_ESCAPE', name: 'Midnight Sweet Escape', badge: 'Sweet Tooth', description: 'Salted Caramel Popcorn + Any 1 Sweet Treat. Decadent late-night indulgence.', discount: 70, req_popcorn: 1, req_beverage: 0, req_bites: 0, req_sweet: 1, req_specific_item: 'POP_CARAMEL', default_items: [{ id: 'POP_CARAMEL', qty: 1 }, { id: 'SWT_BROWNIE', qty: 1 }] },
    { id: 'COMBO_DATENIGHT', name: 'Velvet Date Night Combo', badge: 'Couples Choice', description: 'Any 1 Popcorn + Any 2 Beverages + Any 1 Sweet Treat. Made for sharing.', discount: 130, req_popcorn: 1, req_beverage: 2, req_bites: 0, req_sweet: 1, req_specific_item: '', default_items: [{ id: 'POP_CARAMEL', qty: 1 }, { id: 'DRK_COLA', qty: 2 }, { id: 'SWT_BROWNIE', qty: 1 }] },
    { id: 'COMBO_BLOCKBUSTER', name: 'Blockbuster Family Feast', badge: 'Best Value', description: 'Any 2 Popcorns + Any 2 Beverages + Any 2 Hot Bites. Ultimate group feast.', discount: 220, req_popcorn: 2, req_beverage: 2, req_bites: 2, req_sweet: 0, req_specific_item: '', default_items: [{ id: 'POP_BUTTER', qty: 2 }, { id: 'DRK_COLA', qty: 2 }, { id: 'BITE_NACHOS', qty: 2 }] }
  ],
  coupons: [
    { code: 'FIRSTSHOW', title: 'First Show Treat', description: 'Flat Rs.75 OFF on snack orders of Rs.400 or more.', min_order: 400, discount_percent: 0, flat_discount: 75, max_discount: 75, requires_sweet: false },
    { code: 'SWEETTOOTH', title: 'Dessert Lover Deal', description: 'Flat Rs.50 OFF when your tray includes any Sweet Treat (min Rs.350).', min_order: 350, discount_percent: 0, flat_discount: 50, max_discount: 50, requires_sweet: true },
    { code: 'MATINEE20', title: 'Matinee 20% Saver', description: '20% OFF (up to Rs.180) on orders of Rs.650 or more.', min_order: 650, discount_percent: 20, flat_discount: 0, max_discount: 180, requires_sweet: false },
    { code: 'IMAXGOLD', title: 'IMAX Gold Privilege', description: '15% OFF (up to Rs.250) on grand orders of Rs.900 or more.', min_order: 900, discount_percent: 15, flat_discount: 0, max_discount: 250, requires_sweet: false }
  ]
};

const $ = (id) => document.getElementById(id);

function formatINR(val, decimals = 0) {
  const num = Number(val || 0);
  return '₹' + num.toLocaleString('en-IN', {
    minimumFractionDigits: decimals,
    maximumFractionDigits: decimals
  });
}

function showToast(msg) {
  const stack = $('toastStack');
  const el = document.createElement('div');
  el.className = 'toast';
  el.textContent = msg;
  stack.appendChild(el);
  setTimeout(() => {
    el.style.opacity = '0';
    el.style.transform = 'translateX(20px)';
    el.style.transition = 'all 0.25s ease';
    setTimeout(() => el.remove(), 260);
  }, 2800);
}

/* --- Custom SVG Artwork Generator for Every Snack --- */
function getSnackSVG(item) {
  const id = item.id;
  if (item.category === 'popcorn') {
    const kColor = id === 'POP_CARAMEL' ? '#d97706' : id === 'POP_CHEESE' ? '#facc15' : '#fde68a';
    const bColor = id === 'POP_CARAMEL' ? '#78350f' : id === 'POP_CHEESE' ? '#991b1b' : '#b91c1c';
    return `<svg viewBox="0 0 100 100" fill="none">
      <circle cx="34" cy="30" r="10" fill="${kColor}"/>
      <circle cx="50" cy="24" r="12" fill="#fffbeb"/>
      <circle cx="65" cy="31" r="10" fill="${kColor}"/>
      <circle cx="42" cy="36" r="10" fill="#fef3c7"/>
      <circle cx="58" cy="36" r="10" fill="${kColor}"/>
      <path d="M24 38H76L68 88H32L24 38Z" fill="${bColor}" stroke="#f5d778" stroke-width="2"/>
      <path d="M36 38L39 88M50 38V88M64 38L61 88" stroke="#fef3c7" stroke-width="4" opacity="0.85"/>
      <rect x="33" y="54" width="34" height="16" rx="4" fill="#14141f" stroke="#d4af37" stroke-width="1.5"/>
      <circle cx="50" cy="62" r="4" fill="#d4af37"/>
    </svg>`;
  }
  if (item.category === 'beverage') {
    const liquid = id === 'DRK_ICETEA' ? '#fb923c' : id === 'DRK_COLDCOFFEE' ? '#78350f' : '#7f1d1d';
    const topGlow = id === 'DRK_ICETEA' ? '#fed7aa' : id === 'DRK_COLDCOFFEE' ? '#d6d3d1' : '#fca5a5';
    return `<svg viewBox="0 0 100 100" fill="none">
      <path d="M58 14L50 34" stroke="#f5d778" stroke-width="4" stroke-linecap="round"/>
      <path d="M30 34H70L64 88H36L30 34Z" fill="${liquid}" stroke="#f5d778" stroke-width="2"/>
      <ellipse cx="50" cy="34" rx="20" ry="5" fill="${topGlow}" opacity="0.85"/>
      <rect x="38" y="45" width="10" height="10" rx="2" fill="#ffffff" opacity="0.45" transform="rotate(12 38 45)"/>
      <rect x="52" y="54" width="10" height="10" rx="2" fill="#ffffff" opacity="0.4" transform="rotate(-14 52 54)"/>
    </svg>`;
  }
  if (item.category === 'bites') {
    if (id === 'BITE_NACHOS') {
      return `<svg viewBox="0 0 100 100" fill="none">
        <polygon points="28,58 46,24 62,58" fill="#f59e0b" stroke="#fde68a" stroke-width="1.5"/>
        <polygon points="44,58 62,22 76,58" fill="#fbbf24" stroke="#fef3c7" stroke-width="1.5"/>
        <polygon points="20,58 34,34 48,58" fill="#d97706"/>
        <path d="M18 58H82C80 76 68 84 50 84C32 84 20 76 18 58Z" fill="#1e1e2c" stroke="#d4af37" stroke-width="2"/>
        <circle cx="50" cy="48" r="6" fill="#ef4444"/>
        <circle cx="62" cy="52" r="4" fill="#22c55e"/>
      </svg>`;
    }
    if (id === 'BITE_FRIES') {
      return `<svg viewBox="0 0 100 100" fill="none">
        <rect x="32" y="20" width="7" height="36" rx="3" fill="#fbbf24" transform="rotate(-8 32 20)"/>
        <rect x="44" y="16" width="7" height="40" rx="3" fill="#fde047"/>
        <rect x="56" y="18" width="7" height="38" rx="3" fill="#f59e0b" transform="rotate(7 56 18)"/>
        <rect x="65" y="24" width="7" height="32" rx="3" fill="#fbbf24" transform="rotate(14 65 24)"/>
        <path d="M26 46H74L67 86H33L26 46Z" fill="#991b1b" stroke="#f5d778" stroke-width="2"/>
        <circle cx="50" cy="66" r="7" fill="#d4af37"/>
      </svg>`;
    }
    if (id === 'BITE_SLIDERS') {
      return `<svg viewBox="0 0 100 100" fill="none">
        <path d="M22 44C22 28 35 22 50 22C65 22 78 28 78 44H22Z" fill="#d97706" stroke="#fde68a" stroke-width="1.5"/>
        <path d="M20 48H80" stroke="#22c55e" stroke-width="5" stroke-linecap="round"/>
        <rect x="20" y="53" width="60" height="12" rx="5" fill="#78350f"/>
        <polygon points="34,53 50,62 66,53" fill="#facc15"/>
        <rect x="22" y="67" width="56" height="12" rx="6" fill="#b45309"/>
      </svg>`;
    }
    return `<svg viewBox="0 0 100 100" fill="none">
      <rect x="16" y="42" width="68" height="24" rx="12" fill="#d97706" stroke="#fde68a" stroke-width="1.5"/>
      <rect x="12" y="48" width="76" height="12" rx="6" fill="#991b1b"/>
      <path d="M20 54Q28 48 36 54T52 54T68 54T80 54" stroke="#facc15" stroke-width="3" fill="none" stroke-linecap="round"/>
    </svg>`;
  }
  /* Sweet treats */
  if (id === 'SWT_BROWNIE') {
    return `<svg viewBox="0 0 100 100" fill="none">
      <polygon points="20,54 50,36 80,54 80,76 50,86 20,76" fill="#451a03" stroke="#d4af37" stroke-width="1.8"/>
      <polygon points="20,54 50,36 80,54 50,68" fill="#78350f"/>
      <path d="M36 48C42 54 54 44 64 52" stroke="#f5d778" stroke-width="3" stroke-linecap="round"/>
      <circle cx="50" cy="42" r="8" fill="#fef3c7"/>
    </svg>`;
  }
  return `<svg viewBox="0 0 100 100" fill="none">
    <circle cx="50" cy="36" r="16" fill="#fef3c7"/>
    <circle cx="50" cy="20" r="5" fill="#e11d48"/>
    <path d="M36 32Q50 44 64 32" stroke="#78350f" stroke-width="5" stroke-linecap="round"/>
    <path d="M28 48H72L62 86H38L28 48Z" fill="#1e1e2e" stroke="#f5d778" stroke-width="2"/>
  </svg>`;
}

/* --- API Layer (C Backend with Graceful Offline Fallback) --- */
async function apiFetch(path, options = {}) {
  const res = await fetch(API_BASE + path, {
    headers: { 'Content-Type': 'application/json' },
    ...options
  });
  if (!res.ok) {
    throw new Error('HTTP ' + res.status);
  }
  return res.json();
}

function setBackendIndicator(isLive) {
  state.backendLive = isLive;
  const pairs = [
    [$('backendStatus'), $('backendStatusText')],
    [$('loginBackendStatus'), $('loginBackendText')]
  ];
  pairs.forEach(([pill, txt]) => {
    if (!pill || !txt) return;
    if (isLive) {
      pill.classList.add('live');
      txt.textContent = 'C11 Backend Live';
    } else {
      pill.classList.remove('live');
      txt.textContent = 'Offline Preview (Start cinema_server.exe)';
    }
  });
}

/* Local fallback calculation mirroring src/billing.c */
function localCalculateFallback(itemsInput, selectedComboId, couponCode) {
  const lines = [];
  let subtotal = 0, totalQty = 0;
  let pop = 0, bev = 0, bite = 0, sweet = 0;

  for (const ci of itemsInput) {
    const m = state.menu.find((x) => x.id === ci.id);
    if (!m || ci.qty <= 0) continue;
    const amt = m.price * ci.qty;
    lines.push({ id: m.id, name: m.name, category: m.category, qty: ci.qty, unit_price: m.price, line_total: amt });
    subtotal += amt;
    totalQty += ci.qty;
    if (m.category === 'popcorn') pop += ci.qty;
    else if (m.category === 'beverage') bev += ci.qty;
    else if (m.category === 'bites') bite += ci.qty;
    else if (m.category === 'sweet') sweet += ci.qty;
  }

  const checkCombo = (c) => {
    const hasSpec = !c.req_specific_item || lines.some((l) => l.id === c.req_specific_item && l.qty > 0);
    return pop >= c.req_popcorn && bev >= c.req_beverage && bite >= c.req_bites && sweet >= c.req_sweet && hasSpec;
  };

  let comboEligible = false, comboDisc = 0, comboName = '', comboMsg = 'No combo selected. Pick a combo offer to save more.';
  const selCombo = state.combos.find((c) => c.id === selectedComboId);
  if (selCombo) {
    comboName = selCombo.name;
    comboEligible = checkCombo(selCombo);
    if (comboEligible) {
      comboDisc = Math.min(selCombo.discount, subtotal);
      comboMsg = `Combo unlocked! Saving Rs.${comboDisc} on this order.`;
    } else {
      const missing = [];
      if (selCombo.req_specific_item && !lines.some((l) => l.id === selCombo.req_specific_item)) missing.push('Salted Caramel Popcorn');
      else if (selCombo.req_popcorn > pop) missing.push(`${selCombo.req_popcorn - pop} Popcorn`);
      if (selCombo.req_beverage > bev) missing.push(`${selCombo.req_beverage - bev} Beverage(s)`);
      if (selCombo.req_bites > bite) missing.push(`${selCombo.req_bites - bite} Hot Bite(s)`);
      if (selCombo.req_sweet > sweet) missing.push(`${selCombo.req_sweet - sweet} Sweet Treat(s)`);
      comboMsg = `Add ${missing.join(', ')} to unlock ${selCombo.name} (Save Rs.${selCombo.discount}).`;
    }
  }

  const afterCombo = Math.max(0, subtotal - comboDisc);
  const cleanCode = (couponCode || '').trim().toUpperCase();
  let couponValid = false, couponDisc = 0, couponMsg = 'Have a promo code? Apply one at checkout.';
  if (cleanCode) {
    const cp = state.coupons.find((c) => c.code === cleanCode);
    if (!cp) {
      couponMsg = `Coupon '${cleanCode}' is invalid. Try FIRSTSHOW, MATINEE20, or IMAXGOLD.`;
    } else if (subtotal < cp.min_order) {
      couponMsg = `Add Rs.${cp.min_order - subtotal} more in snacks to unlock ${cp.code}.`;
    } else if (cp.requires_sweet && sweet === 0) {
      couponMsg = `Coupon ${cp.code} requires at least 1 Sweet Treat in your tray.`;
    } else {
      couponValid = true;
      couponDisc = cp.discount_percent > 0 ? Math.round(afterCombo * cp.discount_percent / 100) : cp.flat_discount;
      if (cp.max_discount > 0) couponDisc = Math.min(couponDisc, cp.max_discount);
      couponDisc = Math.min(couponDisc, afterCombo);
      couponMsg = `Coupon ${cp.code} applied! Saved Rs.${couponDisc}.`;
    }
  }

  const taxable = Math.max(0, afterCombo - couponDisc);
  const cgst = Math.round(taxable * 0.025);
  const sgst = Math.round(taxable * 0.025);
  const grand = taxable + cgst + sgst;

  const suggestions = [];
  const bestCombo = state.combos.filter(checkCombo).sort((a, b) => b.discount - a.discount)[0];
  if (bestCombo) {
    if (!comboEligible) {
      suggestions.push({ type: 'combo_upgrade', title: 'Eligible Combo Ready!', message: `Your tray qualifies for ${bestCombo.name}! Apply for Rs.${bestCombo.discount} off.`, action_label: 'Apply Combo', action_type: 'select_combo', action_target: bestCombo.id, potential_saving: bestCombo.discount });
    } else if (bestCombo.discount > comboDisc) {
      suggestions.push({ type: 'combo_upgrade', title: 'Better Combo Available', message: `Switch to ${bestCombo.name} to save Rs.${bestCombo.discount - comboDisc} more!`, action_label: 'Switch Combo', action_type: 'select_combo', action_target: bestCombo.id, potential_saving: bestCombo.discount - comboDisc });
    }
  }
  if (totalQty > 0) {
    if (pop >= 1 && bev === 0) {
      suggestions.push({ type: 'combo_unlock', title: 'Pair with a Drink & Save Rs.60', message: 'Add Chilled Craft Cola (Rs.140) to unlock Solo Star Combo (Rs.60 off)!', action_label: '+ Add Cola', action_type: 'add_item', action_target: 'DRK_COLA', potential_saving: 60 });
    } else if (bev >= 1 && pop === 0 && bite === 0) {
      suggestions.push({ type: 'combo_unlock', title: 'Complete Your Solo Star Combo', message: 'Add Golden Butter Popcorn (Rs.260) to unlock Solo Star Combo and save Rs.60!', action_label: '+ Add Popcorn', action_type: 'add_item', action_target: 'POP_BUTTER', potential_saving: 60 });
    } else if (bite >= 1 && bev === 0) {
      suggestions.push({ type: 'combo_unlock', title: 'Unlock Crunch & Sip Duo (Save Rs.80)', message: 'Add Peach & Mint Iced Tea (Rs.160) to save Rs.80 instantly!', action_label: '+ Add Iced Tea', action_type: 'add_item', action_target: 'DRK_ICETEA', potential_saving: 80 });
    }
  } else {
    suggestions.push({ type: 'pairing', title: 'Start with Our #1 Theatre Pairing', message: 'Add Solo Star Combo items (Butter Popcorn + Craft Cola) to save Rs.60.', action_label: 'Try Solo Combo', action_type: 'select_combo', action_target: 'COMBO_SOLO', potential_saving: 60 });
  }
  if (!couponValid && subtotal > 0) {
    if (subtotal >= 650) {
      suggestions.push({ type: 'coupon', title: 'Apply MATINEE20 for 20% Off', message: 'Your tray crosses Rs.650 — apply MATINEE20 to get up to Rs.180 off!', action_label: 'Apply MATINEE20', action_type: 'apply_coupon', action_target: 'MATINEE20', potential_saving: 180 });
    } else if (subtotal >= 400) {
      suggestions.push({ type: 'coupon', title: 'Instant Rs.75 Off with FIRSTSHOW', message: 'Orders above Rs.400 unlock FIRSTSHOW for Rs.75 off.', action_label: 'Apply FIRSTSHOW', action_type: 'apply_coupon', action_target: 'FIRSTSHOW', potential_saving: 75 });
    } else {
      suggestions.push({ type: 'coupon', title: 'Almost at Rs.400 Coupon Threshold', message: `Add Rs.${400 - subtotal} more in snacks to unlock FIRSTSHOW (flat Rs.75 off)!`, action_label: 'Browse Bites', action_type: 'none', action_target: '', potential_saving: 75 });
    }
  }

  return {
    lines,
    total_items_qty: totalQty,
    subtotal,
    selected_combo_id: selCombo ? selCombo.id : '',
    selected_combo_name: comboName,
    combo_eligible: comboEligible,
    combo_discount: comboDisc,
    combo_status_msg: comboMsg,
    coupon_code: cleanCode,
    coupon_valid: couponValid,
    coupon_discount: couponDisc,
    coupon_status_msg: couponMsg,
    taxable_amount: taxable,
    cgst,
    sgst,
    grand_total: grand,
    total_savings: comboDisc + couponDisc,
    suggestions
  };
}

function getCartPayloadItems() {
  return Object.entries(state.cart)
    .filter(([, qty]) => qty > 0)
    .map(([id, qty]) => ({ id, qty }));
}

async function recalculateBill() {
  const payload = {
    items: getCartPayloadItems(),
    combo_id: state.selectedComboId,
    coupon_code: state.couponCode
  };

  if (state.backendLive) {
    try {
      state.bill = await apiFetch('/api/calculate', {
        method: 'POST',
        body: JSON.stringify(payload)
      });
    } catch {
      setBackendIndicator(false);
      state.bill = localCalculateFallback(payload.items, payload.combo_id, payload.coupon_code);
    }
  } else {
    state.bill = localCalculateFallback(payload.items, payload.combo_id, payload.coupon_code);
  }
  renderTrayAndTotals();
  renderCombos();
}

/* --- Render Functions --- */
function renderCombos() {
  const grid = $('combosGrid');
  grid.innerHTML = '';
  state.combos.forEach((combo) => {
    const isSelected = state.selectedComboId === combo.id;
    const isEligible = isSelected && state.bill && state.bill.combo_eligible;

    const card = document.createElement('div');
    card.className = `combo-card ${isSelected ? 'selected' : ''} ${isEligible ? 'eligible-glow' : ''}`;
    card.innerHTML = `
      <div>
        <div class="combo-top-row">
          <span class="combo-badge">${combo.badge}</span>
          <span class="combo-save-pill">Save ₹${combo.discount}</span>
        </div>
        <h3>${combo.name}</h3>
        <p>${combo.description}</p>
      </div>
      <div class="combo-actions">
        <button type="button" class="btn-combo-select">${isSelected ? (isEligible ? '✓ Applied' : 'Selected') : 'Select Combo'}</button>
        <button type="button" class="btn-combo-quick" title="Add combo items to tray">Quick Fill</button>
      </div>
    `;

    card.querySelector('.btn-combo-select').addEventListener('click', (e) => {
      e.stopPropagation();
      state.selectedComboId = isSelected ? '' : combo.id;
      showToast(state.selectedComboId ? `Selected ${combo.name}` : 'Combo cleared');
      recalculateBill();
    });

    card.querySelector('.btn-combo-quick').addEventListener('click', (e) => {
      e.stopPropagation();
      (combo.default_items || []).forEach((di) => {
        state.cart[di.id] = (state.cart[di.id] || 0) + di.qty;
      });
      state.selectedComboId = combo.id;
      showToast(`${combo.name} items added & combo applied!`);
      renderMenu();
      recalculateBill();
    });

    card.addEventListener('click', () => {
      state.selectedComboId = isSelected ? '' : combo.id;
      recalculateBill();
    });

    grid.appendChild(card);
  });
}

function renderMenu() {
  const grid = $('menuGrid');
  const q = state.searchQuery.trim().toLowerCase();
  const filtered = state.menu.filter((item) => {
    const matchCat = state.activeCategory === 'all' || item.category === state.activeCategory;
    const matchQuery = !q || item.name.toLowerCase().includes(q) || item.description.toLowerCase().includes(q);
    return matchCat && matchQuery;
  });

  grid.innerHTML = '';
  if (filtered.length === 0) {
    grid.innerHTML = `<div style="grid-column:1/-1;text-align:center;padding:40px;color:var(--text-muted);">No snacks match "${state.searchQuery}".</div>`;
    return;
  }

  filtered.forEach((item, idx) => {
    const qty = state.cart[item.id] || 0;
    const card = document.createElement('article');
    card.className = `snack-card ${qty > 0 ? 'in-cart' : ''}`;
    card.style.animationDelay = `${idx * 0.03}s`;

    card.innerHTML = `
      <div class="snack-art-wrap">
        <span class="snack-tag">${item.tag}</span>
        ${getSnackSVG(item)}
        <span class="snack-cal">${item.calories}</span>
      </div>
      <h3 class="snack-title">${item.name}</h3>
      <p class="snack-desc">${item.description}</p>
      <div class="snack-footer">
        <span class="snack-price">${formatINR(item.price)}</span>
        ${qty === 0
          ? `<button type="button" class="btn-add-snack">+ Add</button>`
          : `<div class="qty-stepper">
               <button type="button" class="qty-btn" data-op="-1">&minus;</button>
               <span class="qty-val">${qty}</span>
               <button type="button" class="qty-btn" data-op="1">+</button>
             </div>`
        }
      </div>
    `;

    const addBtn = card.querySelector('.btn-add-snack');
    if (addBtn) {
      addBtn.addEventListener('click', () => updateItemQty(item.id, 1));
    }
    card.querySelectorAll('.qty-btn').forEach((btn) => {
      btn.addEventListener('click', () => updateItemQty(item.id, Number(btn.dataset.op)));
    });

    grid.appendChild(card);
  });
}

function updateItemQty(itemId, delta) {
  const next = Math.max(0, (state.cart[itemId] || 0) + delta);
  if (next === 0) delete state.cart[itemId];
  else state.cart[itemId] = next;
  renderMenu();
  recalculateBill();
}

function renderCouponChips() {
  const wrap = $('couponChips');
  wrap.innerHTML = '';
  state.coupons.forEach((cp) => {
    const chip = document.createElement('button');
    chip.type = 'button';
    chip.className = `coupon-chip ${state.couponCode.toUpperCase() === cp.code ? 'active' : ''}`;
    chip.textContent = cp.code;
    chip.title = cp.description;
    chip.addEventListener('click', () => {
      const active = state.couponCode.toUpperCase() === cp.code;
      state.couponCode = active ? '' : cp.code;
      $('couponInput').value = state.couponCode;
      recalculateBill();
    });
    wrap.appendChild(chip);
  });
}

function renderTrayAndTotals() {
  const bill = state.bill;
  if (!bill) return;

  $('trayItemCount').textContent = `${bill.total_items_qty} item${bill.total_items_qty === 1 ? '' : 's'} selected`;

  const listEl = $('trayItemsList');
  if (bill.lines.length === 0) {
    listEl.innerHTML = `
      <div class="empty-tray">
        <div class="empty-icon">🍿</div>
        <p>Your tray is empty</p>
        <span>Add snacks or click Quick Fill on a Combo Offer to begin.</span>
      </div>`;
  } else {
    listEl.innerHTML = bill.lines.map((l) => `
      <div class="tray-line">
        <div class="tray-line-info">
          <div class="tray-line-name">${l.name}</div>
          <div class="tray-line-sub">${l.qty} &times; ${formatINR(l.unit_price)}</div>
        </div>
        <div class="tray-line-amt">${formatINR(l.line_total)}</div>
      </div>
    `).join('');
  }

  /* Combo status */
  const csBox = $('comboStatusBox');
  const csBadge = $('comboStatusBadge');
  csBox.classList.remove('unlocked', 'pending');
  csBadge.classList.remove('neutral', 'ok', 'warn');

  if (!bill.selected_combo_id) {
    csBadge.classList.add('neutral');
    csBadge.textContent = 'None';
  } else if (bill.combo_eligible) {
    csBox.classList.add('unlocked');
    csBadge.classList.add('ok');
    csBadge.textContent = `Applied (-₹${bill.combo_discount})`;
  } else {
    csBox.classList.add('pending');
    csBadge.classList.add('warn');
    csBadge.textContent = 'Not Eligible Yet';
  }
  $('comboStatusMsg').textContent = bill.combo_status_msg;

  /* Smart Suggestions */
  const sugList = $('suggestionsList');
  sugList.innerHTML = '';
  (bill.suggestions || []).forEach((s) => {
    const div = document.createElement('div');
    div.className = 'sug-item';
    div.innerHTML = `
      <div class="sug-item-title">${s.title}</div>
      <div class="sug-item-msg">${s.message}</div>
      ${s.action_type !== 'none'
        ? `<button type="button" class="btn-sug-action">${s.action_label}</button>`
        : ''}
    `;
    const btn = div.querySelector('.btn-sug-action');
    if (btn) {
      btn.addEventListener('click', () => handleSuggestionAction(s));
    }
    sugList.appendChild(div);
  });

  /* Coupon message & chips */
  const cMsg = $('couponMsg');
  cMsg.textContent = bill.coupon_code ? bill.coupon_status_msg : '';
  cMsg.className = `coupon-msg ${bill.coupon_code ? (bill.coupon_valid ? 'ok' : 'err') : ''}`;
  renderCouponChips();

  /* Totals */
  $('sumSubtotal').textContent = formatINR(bill.subtotal);
  $('sumComboDisc').textContent = `-${formatINR(bill.combo_discount)}`;
  $('sumCouponDisc').textContent = `-${formatINR(bill.coupon_discount)}`;
  $('sumTax').textContent = formatINR(bill.cgst + bill.sgst);
  $('sumGrandTotal').textContent = formatINR(bill.grand_total);

  if (bill.total_savings > 0) {
    $('savingsBanner').style.display = 'block';
    $('sumTotalSavings').textContent = formatINR(bill.total_savings);
  } else {
    $('savingsBanner').style.display = 'none';
  }

  $('btnProceedPayment').disabled = bill.lines.length === 0;
}

function handleSuggestionAction(s) {
  if (s.action_type === 'add_item') {
    updateItemQty(s.action_target, 1);
    if (s.type === 'combo_unlock') {
      if (s.action_target === 'DRK_COLA' || s.action_target === 'POP_BUTTER') state.selectedComboId = 'COMBO_SOLO';
      else if (s.action_target === 'DRK_ICETEA') state.selectedComboId = 'COMBO_NACHO_CHILL';
      else if (s.action_target === 'SWT_BROWNIE') state.selectedComboId = 'COMBO_DATENIGHT';
      recalculateBill();
    }
    showToast('Added suggested item to tray!');
  } else if (s.action_type === 'select_combo') {
    const combo = state.combos.find((c) => c.id === s.action_target);
    if (s.type === 'pairing' && combo) {
      (combo.default_items || []).forEach((di) => {
        state.cart[di.id] = (state.cart[di.id] || 0) + di.qty;
      });
    }
    state.selectedComboId = s.action_target;
    renderMenu();
    recalculateBill();
    showToast(`Applied ${combo ? combo.name : 'Combo'}!`);
  } else if (s.action_type === 'apply_coupon') {
    state.couponCode = s.action_target;
    $('couponInput').value = s.action_target;
    recalculateBill();
    showToast(`Coupon ${s.action_target} applied!`);
  }
}

/* --- View Switching --- */
function switchView(viewName) {
  document.querySelectorAll('.view-section').forEach((v) => v.classList.remove('active'));
  document.querySelectorAll('.step-pill').forEach((p) => p.classList.remove('active', 'done'));

  if (viewName === 'counter') {
    $('viewCounter').classList.add('active');
    $('navStep1').classList.add('active');
  } else if (viewName === 'payment') {
    if (!state.bill || state.bill.lines.length === 0) {
      showToast('Please add at least 1 snack before checkout.');
      switchView('counter');
      return;
    }
    $('viewPayment').classList.add('active');
    $('navStep1').classList.add('done');
    $('navStep2').classList.add('active');
    populatePaymentView();
  } else if (viewName === 'bill') {
    if (!state.lastOrder) {
      switchView('counter');
      return;
    }
    $('viewBill').classList.add('active');
    $('navStep1').classList.add('done');
    $('navStep2').classList.add('done');
    $('navStep3').classList.add('active');
  }
  window.scrollTo({ top: 0, behavior: 'smooth' });
}

/* --- Payment Page Logic --- */
function generateUpiQrSvg(amount) {
  const seedStr = `UPI://PAY?PA=LUMINACINEMA@OKICICI&AM=${amount}`;
  let hash = 0;
  for (let i = 0; i < seedStr.length; i++) hash = ((hash << 5) - hash + seedStr.charCodeAt(i)) | 0;

  const cells = 15;
  const size = 150;
  const step = size / cells;
  let rects = '';

  const drawFinder = (x, y) => `
    <rect x="${x * step}" y="${y * step}" width="${3 * step}" height="${3 * step}" fill="#111"/>
    <rect x="${(x + 0.5) * step}" y="${(y + 0.5) * step}" width="${2 * step}" height="${2 * step}" fill="#fff"/>
    <rect x="${(x + 1) * step}" y="${(y + 1) * step}" width="${step}" height="${step}" fill="#111"/>
  `;

  rects += drawFinder(0, 0) + drawFinder(cells - 3, 0) + drawFinder(0, cells - 3);

  for (let r = 0; r < cells; r++) {
    for (let c = 0; c < cells; c++) {
      const inFinder = (r < 4 && c < 4) || (r < 4 && c >= cells - 4) || (r >= cells - 4 && c < 4);
      if (inFinder) continue;
      const bit = ((hash ^ (r * 31 + c * 17)) + r * c) & 3;
      if (bit === 0 || bit === 2) {
        rects += `<rect x="${c * step}" y="${r * step}" width="${step - 0.6}" height="${step - 0.6}" fill="#111" rx="1"/>`;
      }
    }
  }
  return `<svg viewBox="0 0 ${size} ${size}" width="100%" height="100%">${rects}</svg>`;
}

function populatePaymentView() {
  const b = state.bill;
  $('upiQrBox').innerHTML = generateUpiQrSvg(b.grand_total);
  $('upiQrAmount').textContent = formatINR(b.grand_total);
  $('btnConfirmPayAmt').textContent = formatINR(b.grand_total);

  $('cashTendered').value = b.grand_total;
  updateCashChange();

  const walletRem = 2500 - b.grand_total;
  $('walletAfterBal').textContent = walletRem >= 0 ? formatINR(walletRem, 2) : 'Insufficient Balance';
  $('walletAfterBal').style.color = walletRem >= 0 ? '#86efac' : '#fca5a5';

  $('paySummaryLines').innerHTML = b.lines.map((l) => `
    <div class="tray-line">
      <div class="tray-line-info">
        <div class="tray-line-name">${l.name}</div>
        <div class="tray-line-sub">${l.qty} &times; ${formatINR(l.unit_price)}</div>
      </div>
      <div class="tray-line-amt">${formatINR(l.line_total)}</div>
    </div>
  `).join('');

  $('paySummaryTotals').innerHTML = `
    <div class="tot-row"><span>Subtotal</span><span class="mono">${formatINR(b.subtotal)}</span></div>
    ${b.combo_discount > 0 ? `<div class="tot-row discount"><span>Combo (${b.selected_combo_name})</span><span class="mono">-${formatINR(b.combo_discount)}</span></div>` : ''}
    ${b.coupon_discount > 0 ? `<div class="tot-row discount"><span>Coupon (${b.coupon_code})</span><span class="mono">-${formatINR(b.coupon_discount)}</span></div>` : ''}
    <div class="tot-row"><span>CGST + SGST (5%)</span><span class="mono">${formatINR(b.cgst + b.sgst)}</span></div>
    <div class="tot-divider"></div>
    <div class="tot-row grand"><span>Total Due</span><span class="mono">${formatINR(b.grand_total)}</span></div>
  `;
}

function updateCashChange() {
  if (!state.bill) return;
  const tendered = Number($('cashTendered').value || 0);
  const diff = tendered - state.bill.grand_total;
  $('cashChangeVal').textContent = diff >= 0 ? formatINR(diff) : `Short by ${formatINR(Math.abs(diff))}`;
  $('cashChangeVal').style.color = diff >= 0 ? '#86efac' : '#fca5a5';
}

function buildPaymentRef() {
  if (state.paymentMethod === 'UPI') {
    return ($('upiIdInput').value.trim() || 'patron@okaxis') + ' • UPI' + Math.floor(1000 + Math.random() * 9000);
  }
  if (state.paymentMethod === 'Card') {
    const raw = $('cardNum').value.replace(/\s+/g, '');
    const last4 = raw.slice(-4) || '8891';
    return `${$('vcBrand').textContent} •••• ${last4}`;
  }
  if (state.paymentMethod === 'Cash') return 'CASH-COUNTER-01';
  if (state.paymentMethod === 'Cinema Wallet') return 'LUMINA-GOLD-WALLET';
  return $('bankSelect').value + ' NetBanking';
}

async function confirmAndPay() {
  if (!state.bill || state.bill.lines.length === 0) return;

  if (state.paymentMethod === 'Cinema Wallet' && state.bill.grand_total > 2500) {
    showToast('Wallet balance (₹2,500) is lower than total. Please choose UPI or Card.');
    return;
  }
  if (state.paymentMethod === 'Cash' && Number($('cashTendered').value || 0) < state.bill.grand_total) {
    showToast('Cash tendered cannot be less than the payable total.');
    return;
  }

  const overlay = $('processingOverlay');
  $('procTitle').textContent = `Authorizing ${state.paymentMethod}...`;
  $('procSub').textContent = 'Generating GST Tax Invoice & Pickup Token via C11 Backend';
  overlay.classList.add('active');

  const payload = {
    items: getCartPayloadItems(),
    combo_id: state.selectedComboId,
    coupon_code: state.couponCode,
    customer_name: $('custName').value.trim() || 'Guest Patron',
    screen_seat: `${$('custAudi').value} / ${$('custSeat').value.trim() || 'Counter'}`,
    payment_method: state.paymentMethod,
    payment_ref: buildPaymentRef(),
    amount_tendered: Number($('cashTendered').value || state.bill.grand_total)
  };

  await new Promise((r) => setTimeout(r, 950));

  let order;
  if (state.backendLive) {
    try {
      order = await apiFetch('/api/checkout', {
        method: 'POST',
        body: JSON.stringify(payload)
      });
    } catch {
      setBackendIndicator(false);
    }
  }

  if (!order) {
    const bill = localCalculateFallback(payload.items, payload.combo_id, payload.coupon_code);
    const tendered = payload.payment_method === 'Cash' ? payload.amount_tendered : bill.grand_total;
    order = {
      bill_no: `CCX-2026-${state.localBillSeq++}`,
      token_no: `T-${state.localTokenSeq++}`,
      timestamp: new Date().toLocaleString('en-IN', { dateStyle: 'medium', timeStyle: 'short' }),
      customer_name: payload.customer_name,
      screen_seat: payload.screen_seat,
      payment_method: payload.payment_method,
      payment_ref: payload.payment_ref,
      amount_tendered: tendered,
      change_returned: Math.max(0, tendered - bill.grand_total),
      bill
    };
    state.localOrders.unshift(order);
  }

  overlay.classList.remove('active');
  state.lastOrder = order;
  renderOfficialBill(order);
  refreshOrderCount();
  switchView('bill');
}

function renderOfficialBill(order) {
  const b = order.bill;
  $('billTokenNo').textContent = order.token_no;
  $('billNo').textContent = order.bill_no;
  $('billTimestamp').textContent = order.timestamp;
  $('billGuest').textContent = order.customer_name;
  $('billSeat').textContent = order.screen_seat;
  $('billPayMethod').textContent = order.payment_method;
  $('billPayRef').textContent = order.payment_ref;

  $('billTableBody').innerHTML = b.lines.map((l, i) => `
    <tr>
      <td class="mono">${String(i + 1).padStart(2, '0')}</td>
      <td><strong>${l.name}</strong></td>
      <td class="num">${l.qty}</td>
      <td class="num">${l.unit_price.toFixed(2)}</td>
      <td class="num"><strong>${l.line_total.toFixed(2)}</strong></td>
    </tr>
  `).join('');

  $('billSubtotal').textContent = formatINR(b.subtotal, 2);

  if (b.combo_discount > 0) {
    $('billComboRow').style.display = 'flex';
    $('billComboLabel').textContent = `Combo Offer (${b.selected_combo_name})`;
    $('billComboDisc').textContent = `-${formatINR(b.combo_discount, 2)}`;
  } else {
    $('billComboRow').style.display = 'none';
  }

  if (b.coupon_discount > 0) {
    $('billCouponRow').style.display = 'flex';
    $('billCouponLabel').textContent = `Promo Coupon (${b.coupon_code})`;
    $('billCouponDisc').textContent = `-${formatINR(b.coupon_discount, 2)}`;
  } else {
    $('billCouponRow').style.display = 'none';
  }

  $('billTaxable').textContent = formatINR(b.taxable_amount, 2);
  $('billCgst').textContent = formatINR(b.cgst, 2);
  $('billSgst').textContent = formatINR(b.sgst, 2);
  $('billGrandTotal').textContent = formatINR(b.grand_total, 2);

  if (order.payment_method === 'Cash') {
    $('billCashExtra').style.display = 'flex';
    $('billTendered').textContent = formatINR(order.amount_tendered);
    $('billChange').textContent = formatINR(order.change_returned);
  } else {
    $('billCashExtra').style.display = 'none';
  }

  if (b.total_savings > 0) {
    $('billSavingsStamp').style.display = 'block';
    $('billTotalSavings').textContent = formatINR(b.total_savings);
  } else {
    $('billSavingsStamp').style.display = 'none';
  }
}

function downloadTxtReceipt() {
  const o = state.lastOrder;
  if (!o) return;
  const b = o.bill;
  const pad = (s, w) => String(s).slice(0, w).padEnd(w, ' ');
  const rpad = (s, w) => String(s).slice(0, w).padStart(w, ' ');

  const lines = [
    '==========================================================',
    '          LUMINA GRAND MULTIPLEX - TAX INVOICE            ',
    '       Gold Class Concessions | GSTIN: 27AABCL9082K1Z5    ',
    '==========================================================',
    `Bill No   : ${o.bill_no}          Token: ${o.token_no}`,
    `Date/Time : ${o.timestamp}`,
    `Guest     : ${o.customer_name}`,
    `Audi/Seat : ${o.screen_seat}`,
    `Pay Mode  : ${o.payment_method} (${o.payment_ref})`,
    '----------------------------------------------------------',
    'ITEM                             QTY     RATE      AMOUNT ',
    '----------------------------------------------------------'
  ];
  b.lines.forEach((l) => {
    lines.push(`${pad(l.name, 32)} ${rpad(l.qty, 3)} ${rpad(l.unit_price, 8)} ${rpad(l.line_total, 11)}`);
  });
  lines.push('----------------------------------------------------------');
  lines.push(`Item Subtotal:                               ${rpad('Rs.' + b.subtotal, 12)}`);
  if (b.combo_discount > 0) lines.push(`Combo (${pad(b.selected_combo_name, 22)}):            ${rpad('-Rs.' + b.combo_discount, 12)}`);
  if (b.coupon_discount > 0) lines.push(`Coupon (${pad(b.coupon_code, 12)}):                       ${rpad('-Rs.' + b.coupon_discount, 12)}`);
  lines.push(`CGST (2.5%) + SGST (2.5%):                   ${rpad('Rs.' + (b.cgst + b.sgst), 12)}`);
  lines.push('==========================================================');
  lines.push(`GRAND TOTAL PAID:                            ${rpad('Rs.' + b.grand_total, 12)}`);
  lines.push('==========================================================');
  lines.push('         THANK YOU! ENJOY THE SHOW AT LUMINA!             ');

  const blob = new Blob([lines.join('\n')], { type: 'text/plain;charset=utf-8' });
  const a = document.createElement('a');
  a.href = URL.createObjectURL(blob);
  a.download = `${o.bill_no}_${o.token_no}.txt`;
  a.click();
  URL.revokeObjectURL(a.href);
}

async function refreshOrderCount() {
  let orders = state.localOrders;
  if (state.backendLive) {
    try {
      const data = await apiFetch('/api/orders');
      orders = data.orders || [];
    } catch { /* fallback to localOrders */ }
  }
  $('orderCountBadge').textContent = orders.length;
  return orders;
}

async function openOrdersModal() {
  const orders = await refreshOrderCount();
  const body = $('ordersListBody');
  if (orders.length === 0) {
    body.innerHTML = `<p style="text-align:center;color:var(--text-muted);padding:24px;">No completed orders yet in this session.</p>`;
  } else {
    body.innerHTML = '';
    orders.forEach((o) => {
      const row = document.createElement('div');
      row.className = 'order-hist-item';
      row.innerHTML = `
        <div>
          <div style="font-weight:700;color:var(--gold-300);">${o.token_no} &bull; ${o.bill_no}</div>
          <div style="font-size:0.8rem;color:var(--text-muted);">${o.customer_name} &bull; ${o.screen_seat} &bull; ${o.payment_method}</div>
        </div>
        <div style="text-align:right;">
          <div class="mono" style="font-weight:700;">${formatINR(o.bill.grand_total)}</div>
          <button type="button" class="btn-sug-action" style="margin-top:4px;">View Bill</button>
        </div>
      `;
      row.querySelector('button').addEventListener('click', () => {
        state.lastOrder = o;
        renderOfficialBill(o);
        $('ordersModal').classList.remove('active');
        switchView('bill');
      });
      body.appendChild(row);
    });
  }
  $('ordersModal').classList.add('active');
}

/* --- Event Bindings & Boot --- */
function bindEvents() {
  $('categoryTabs').addEventListener('click', (e) => {
    const btn = e.target.closest('.cat-tab');
    if (!btn) return;
    document.querySelectorAll('.cat-tab').forEach((b) => b.classList.remove('active'));
    btn.classList.add('active');
    state.activeCategory = btn.dataset.cat;
    renderMenu();
  });

  $('snackSearch').addEventListener('input', (e) => {
    state.searchQuery = e.target.value;
    renderMenu();
  });

  $('btnClearCombo').addEventListener('click', () => {
    state.selectedComboId = '';
    recalculateBill();
    showToast('Combo selection cleared');
  });

  $('btnClearCart').addEventListener('click', () => {
    state.cart = {};
    state.selectedComboId = '';
    state.couponCode = '';
    $('couponInput').value = '';
    renderMenu();
    recalculateBill();
    showToast('Tray reset');
  });

  $('btnApplyCoupon').addEventListener('click', () => {
    state.couponCode = $('couponInput').value.trim().toUpperCase();
    recalculateBill();
  });

  $('couponInput').addEventListener('keydown', (e) => {
    if (e.key === 'Enter') {
      state.couponCode = $('couponInput').value.trim().toUpperCase();
      recalculateBill();
    }
  });

  $('btnProceedPayment').addEventListener('click', () => switchView('payment'));
  $('btnBackToMenu').addEventListener('click', () => switchView('counter'));

  $('navStep1').addEventListener('click', () => switchView('counter'));
  $('navStep2').addEventListener('click', () => switchView('payment'));
  $('navStep3').addEventListener('click', () => switchView('bill'));

  /* Payment tabs */
  $('payMethodTabs').addEventListener('click', (e) => {
    const tab = e.target.closest('.pay-tab');
    if (!tab) return;
    document.querySelectorAll('.pay-tab').forEach((t) => t.classList.remove('active'));
    tab.classList.add('active');
    state.paymentMethod = tab.dataset.method;

    document.querySelectorAll('.pay-panel').forEach((p) => p.classList.remove('active'));
    const map = {
      'UPI': 'panelUPI',
      'Card': 'panelCard',
      'Cash': 'panelCash',
      'Cinema Wallet': 'panelWallet',
      'Net Banking': 'panelNetBanking'
    };
    $(map[state.paymentMethod]).classList.add('active');
  });

  /* UPI quick chips */
  document.querySelectorAll('.upi-app-chip').forEach((chip) => {
    chip.addEventListener('click', () => {
      document.querySelectorAll('.upi-app-chip').forEach((c) => c.classList.remove('active'));
      chip.classList.add('active');
      const handle = ($('upiIdInput').value.split('@')[0] || 'patron').trim();
      $('upiIdInput').value = handle + chip.dataset.upi;
    });
  });

  /* Live 3D Card preview */
  $('cardNum').addEventListener('input', (e) => {
    const digits = e.target.value.replace(/\D/g, '').slice(0, 16);
    e.target.value = digits.replace(/(.{4})/g, '$1 ').trim();
    const masked = digits.length >= 4
      ? `${digits.slice(0, 4)} •••• •••• ${digits.slice(12).padEnd(4, '•')}`
      : '•••• •••• •••• ••••';
    $('vcNumberPreview').textContent = masked;
    $('vcBrand').textContent = digits.startsWith('5') ? 'MASTERCARD' : digits.startsWith('6') || digits.startsWith('8') ? 'RUPAY' : 'VISA';
  });

  $('cardHolder').addEventListener('input', (e) => {
    $('vcHolderPreview').textContent = (e.target.value || 'GUEST PATRON').toUpperCase();
  });

  $('cardExpiry').addEventListener('input', (e) => {
    let v = e.target.value.replace(/\D/g, '').slice(0, 4);
    if (v.length >= 3) v = v.slice(0, 2) + '/' + v.slice(2);
    e.target.value = v;
    $('vcExpiryPreview').textContent = v || 'MM/YY';
  });

  /* Cash quick buttons */
  document.querySelectorAll('.denom-chip').forEach((btn) => {
    btn.addEventListener('click', () => {
      if (!state.bill) return;
      $('cashTendered').value = btn.dataset.denom === 'exact' ? state.bill.grand_total : Number(btn.dataset.denom);
      updateCashChange();
    });
  });
  $('cashTendered').addEventListener('input', updateCashChange);

  $('btnConfirmPay').addEventListener('click', confirmAndPay);
  $('btnPrintBill').addEventListener('click', () => window.print());
  $('btnDownloadTxt').addEventListener('click', downloadTxtReceipt);

  $('btnNewOrder').addEventListener('click', () => {
    state.cart = {};
    state.selectedComboId = '';
    state.couponCode = '';
    $('couponInput').value = '';
    renderMenu();
    recalculateBill();
    switchView('counter');
  });

  $('btnOrderHistory').addEventListener('click', openOrdersModal);
  $('btnCloseOrders').addEventListener('click', () => $('ordersModal').classList.remove('active'));
  $('ordersModal').addEventListener('click', (e) => {
    if (e.target === $('ordersModal')) $('ordersModal').classList.remove('active');
  });

  $('btnLogout').addEventListener('click', logoutUser);
}

function applyAuthenticatedSession(user) {
  state.user = user;
  $('headerUserName').textContent = user.display_name || user.user_id || 'VIP Patron';
  $('headerUserRole').textContent = user.role || 'Gold Member';
  $('userAvatarInitial').textContent = (user.display_name || user.user_id || 'G').charAt(0).toUpperCase();
  $('custName').value = user.display_name || 'Guest Patron';

  try {
    if (sessionStorage.getItem('lumina_just_logged_in')) {
      sessionStorage.removeItem('lumina_just_logged_in');
      showToast(`Welcome to the Home Page, ${state.user.display_name}!`);
    }
  } catch { /* ignore */ }
}

function logoutUser() {
  state.user = null;
  try {
    sessionStorage.removeItem('lumina_user');
  } catch { /* ignore */ }
  window.location.href = 'login.html';
}

async function initApp() {
  let savedUser = null;
  try {
    const raw = sessionStorage.getItem('lumina_user');
    if (raw) savedUser = JSON.parse(raw);
  } catch { /* ignore */ }

  if (!savedUser) {
    window.location.replace('register.html');
    return;
  }

  bindEvents();
  applyAuthenticatedSession(savedUser);

  try {
    const data = await apiFetch('/api/menu');
    state.menu = data.items || [];
    state.combos = data.combos || [];
    state.coupons = data.coupons || [];
    setBackendIndicator(true);
  } catch {
    state.menu = FALLBACK_CATALOG.items;
    state.combos = FALLBACK_CATALOG.combos;
    state.coupons = FALLBACK_CATALOG.coupons;
    setBackendIndicator(false);
  }

  renderMenu();
  renderCombos();
  renderCouponChips();
  await recalculateBill();
  refreshOrderCount();
}

initApp();
