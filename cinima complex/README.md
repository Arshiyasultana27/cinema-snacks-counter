# Lumina Grand Multiplex — Cinema Snack Counter & Billing System

A hackathon-ready full-stack web application powered by a **pure C11 HTTP/1.1 & Billing Backend** and an interactive **Obsidian & Champagne-Gold Art Deco Frontend** (HTML5, CSS3, Vanilla JS).

## Features
- **C11 Backend (`src/server.c`, `src/billing.c`, `src/json_util.c`)**:
  - Cross-platform socket HTTP server (WinSock2 on Windows, POSIX sockets on Linux/macOS) serving both static frontend assets and JSON REST APIs (`GET /api/menu`, `POST /api/calculate`, `POST /api/checkout`, `GET /api/orders`).
  - Also includes an interactive terminal mode (`cinema_server.exe --cli`) for pure C console verification.
  - Item-wise amount calculation, combo eligibility verification, promo coupon validation, 5% F&B GST (CGST 2.5% + SGST 2.5%), sequential invoice/token generation, and audit logging to `orders.log`.
- **Smart Combo & Coupon Suggestions Engine**:
  - Detects near-miss combos (e.g., *"Add Chilled Craft Cola to unlock Solo Star Combo & save ₹60"*), suggests higher-value combo upgrades, and recommends unlocked or nearby promo coupons (`FIRSTSHOW`, `MATINEE20`, `IMAXGOLD`, `SWEETTOOTH`).
- **Interactive Payment Page**:
  - Supports **UPI / Dynamic QR**, **Credit / Debit Card** (with live 3D virtual card preview), **Cash at Counter** (with note denomination & change calculator), **Lumina Gold Wallet**, and **Net Banking**.
- **Formal Printable Cinema Tax Invoice**:
  - Official receipt format with Pickup Token badge, GSTIN, Bill Number, itemized table (`Qty | Rate | Amount`), discounts, taxes, print CSS (`@media print`), and `.txt` receipt download.

## How to Build & Run
1. Ensure a C compiler (`gcc` via MinGW-w64/WinLibs, `clang`, or MSVC `cl`) is in your `PATH`.
2. Double-click **`run.bat`** (or run `build.bat` then `cinema_server.exe 8080`).
3. Open **http://localhost:8080** in your browser.
4. For C terminal counter mode: run `cinema_server.exe --cli`.
