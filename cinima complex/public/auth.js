/* Shared Registration & Login Controller (C11 Backend + Offline Fallback) */

const API_BASE = window.location.protocol === 'file:' ? 'http://localhost:8080' : '';

const DEMO_ACCOUNTS = {
  admin:    { pass: 'lumina2026', display_name: 'Aarav Mehta', role: 'Theatre Manager' },
  counter1: { pass: 'snack123',   display_name: 'Riya Kapoor', role: 'Counter Cashier' },
  guest:    { pass: 'cinema123',  display_name: 'VIP Patron',  role: 'Gold Member' }
};

let backendLive = false;
const $ = (id) => document.getElementById(id);

function showToast(msg) {
  const stack = $('toastStack');
  if (!stack) return;
  const el = document.createElement('div');
  el.className = 'toast';
  el.textContent = msg;
  stack.appendChild(el);
  setTimeout(() => {
    el.style.opacity = '0';
    el.style.transform = 'translateX(20px)';
    el.style.transition = 'all 0.25s ease';
    setTimeout(() => el.remove(), 260);
  }, 2600);
}

function getLocalRegisteredUsers() {
  try {
    return JSON.parse(localStorage.getItem('lumina_registered_users') || '{}');
  } catch {
    return {};
  }
}

function saveLocalRegisteredUser(userId, rec) {
  const all = getLocalRegisteredUsers();
  all[userId.toLowerCase()] = rec;
  try {
    localStorage.setItem('lumina_registered_users', JSON.stringify(all));
  } catch { /* ignore */ }
}

function setBackendIndicator(isLive) {
  backendLive = isLive;
  const pill = $('authBackendStatus');
  const txt = $('authBackendText');
  if (!pill || !txt) return;
  if (isLive) {
    pill.classList.add('live');
    txt.textContent = 'C11 Backend Live';
  } else {
    pill.classList.remove('live');
    txt.textContent = 'Offline Preview (Start cinema_server.exe)';
  }
}

async function checkBackendHealth() {
  try {
    const res = await fetch(API_BASE + '/api/health');
    setBackendIndicator(res.ok);
  } catch {
    setBackendIndicator(false);
  }
}

function triggerCardShake() {
  const card = document.querySelector('.login-card');
  if (!card) return;
  card.classList.remove('shake');
  void card.offsetWidth;
  card.classList.add('shake');
}

/* --- REGISTER PAGE --- */
function initRegisterPage() {
  $('btnToggleRegPw').addEventListener('click', () => {
    const pw = $('regPassword');
    pw.type = pw.type === 'password' ? 'text' : 'password';
  });

  $('registerForm').addEventListener('submit', async (e) => {
    e.preventDefault();
    const displayName = $('regName').value.trim();
    const role = $('regRole').value;
    const userId = $('regUserId').value.trim();
    const password = $('regPassword').value;
    const confirmPw = $('regConfirmPassword').value;
    const errEl = $('registerErrorMsg');

    errEl.textContent = '';

    if (!displayName) {
      errEl.textContent = 'Please enter your full name.';
      triggerCardShake();
      return;
    }
    if (userId.length < 3) {
      errEl.textContent = 'User ID must be at least 3 characters.';
      triggerCardShake();
      return;
    }
    if (password.length < 4) {
      errEl.textContent = 'Password must be at least 4 characters.';
      triggerCardShake();
      return;
    }
    if (password !== confirmPw) {
      errEl.textContent = 'Passwords do not match.';
      triggerCardShake();
      return;
    }

    let result = null;
    if (backendLive) {
      try {
        const res = await fetch(API_BASE + '/api/register', {
          method: 'POST',
          headers: { 'Content-Type': 'application/json' },
          body: JSON.stringify({
            user_id: userId,
            password,
            display_name: displayName,
            role
          })
        });
        result = await res.json();
      } catch {
        setBackendIndicator(false);
      }
    }

    if (!result) {
      const key = userId.toLowerCase();
      const existing = DEMO_ACCOUNTS[key] || getLocalRegisteredUsers()[key];
      if (existing) {
        result = { registered: false, error: `User ID '${userId}' is already registered. Choose another.` };
      } else {
        saveLocalRegisteredUser(key, { pass: password, display_name: displayName, role });
        result = { registered: true, user_id: userId, display_name: displayName, role };
      }
    }

    if (result.registered) {
      try {
        sessionStorage.setItem('lumina_just_registered_id', userId);
      } catch { /* ignore */ }
      $('registerForm').style.display = 'none';
      $('registerSuccessBox').style.display = 'block';
      $('registerSuccessMsg').textContent = `Account '${userId}' (${role}) created for ${displayName}. Click below to sign in on the Login Page.`;
      showToast(`Credentials created for ${userId}!`);
    } else {
      errEl.textContent = result.error || 'Could not create account.';
      triggerCardShake();
    }
  });
}

/* --- LOGIN PAGE --- */
function initLoginPage() {
  const hr = new Date().getHours();
  const part = hr < 12 ? 'Good Morning' : hr < 17 ? 'Good Afternoon' : 'Good Evening';
  const titleEl = $('loginWelcomeTitle');
  if (titleEl) titleEl.textContent = `${part}! Welcome to Lumina Gold Class`;

  try {
    const justReg = sessionStorage.getItem('lumina_just_registered_id');
    if (justReg) {
      $('loginUserId').value = justReg;
      sessionStorage.removeItem('lumina_just_registered_id');
      showToast(`Enter password for '${justReg}' to sign in!`);
    }
  } catch { /* ignore */ }

  $('btnTogglePassword').addEventListener('click', () => {
    const pw = $('loginPassword');
    pw.type = pw.type === 'password' ? 'text' : 'password';
  });

  document.querySelectorAll('.demo-cred-chip').forEach((chip) => {
    chip.addEventListener('click', () => {
      $('loginUserId').value = chip.dataset.id;
      $('loginPassword').value = chip.dataset.pw;
      $('loginErrorMsg').textContent = '';
      showToast(`Filled ${chip.dataset.id} credentials — click Sign In!`);
    });
  });

  $('loginForm').addEventListener('submit', async (e) => {
    e.preventDefault();
    const userId = $('loginUserId').value.trim();
    const password = $('loginPassword').value;
    const errEl = $('loginErrorMsg');

    errEl.textContent = '';
    if (!userId || !password) {
      errEl.textContent = 'Please enter both your ID and Password.';
      triggerCardShake();
      return;
    }

    let authResult = null;
    if (backendLive) {
      try {
        const res = await fetch(API_BASE + '/api/login', {
          method: 'POST',
          headers: { 'Content-Type': 'application/json' },
          body: JSON.stringify({ user_id: userId, password })
        });
        authResult = await res.json();
      } catch {
        setBackendIndicator(false);
      }
    }

    if (!authResult) {
      const key = userId.toLowerCase();
      const rec = DEMO_ACCOUNTS[key] || getLocalRegisteredUsers()[key];
      if (rec && rec.pass === password) {
        authResult = {
          authenticated: true,
          user_id: userId,
          display_name: rec.display_name,
          role: rec.role
        };
      } else {
        authResult = {
          authenticated: false,
          error: 'Invalid ID or Password. Register a new account or try demo credentials.'
        };
      }
    }

    if (authResult.authenticated) {
      try {
        sessionStorage.setItem('lumina_user', JSON.stringify(authResult));
        sessionStorage.setItem('lumina_just_logged_in', '1');
      } catch { /* ignore */ }

      const splash = $('welcomeSplash');
      $('splashGreetingTitle').textContent = `Welcome, ${authResult.display_name}!`;
      $('splashGreetingSub').textContent = `Signed in as ${authResult.role} • Entering Lumina Grand Multiplex Home Page...`;
      splash.classList.add('active');

      setTimeout(() => {
        window.location.href = 'index.html';
      }, 1150);
    } else {
      errEl.textContent = authResult.error || 'Invalid credentials.';
      triggerCardShake();
    }
  });
}

/* Boot */
checkBackendHealth();
const pageType = document.body.dataset.authPage;
if (pageType === 'register') initRegisterPage();
if (pageType === 'login') initLoginPage();
