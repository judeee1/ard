// M5StickS3: меню игр + Doodle Jump, Slots, Flappy Bird, Space Wars
// Библиотеки: M5Unified, M5GFX
// Меню: A - следующая игра, B - запустить. Выход из игры: зажать A+B на ~0.7 сек

#include <M5Unified.h>
#include <Preferences.h>

M5Canvas canvas(&M5.Display);
Preferences prefs;

const int W = 135, H = 240;
const int FRAME_MS = 33;

// ======================= Doodle Jump =======================
const int   PLAT_N = 8;
const int   PLAT_W = 32, PLAT_H = 6;
const int   PL_W = 14, PL_H = 14;
const float GRAV = 0.42f;
const float JUMP_V = -9.8f;


const float TILT_SIGN = -1.0f;
const float TILT_GAIN = 9.0f;
const float MAX_VX = 6.0f;

struct Plat {
  float x, y, vx;
  int8_t type;
  bool broken;
};

Plat plats[PLAT_N];
float px, py, pvy;
float djScore;
int   djBest = 0;
bool  djDead = false;

void spawnPlat(Plat &p, float y, bool safe) {
  p.x = random(0, W - PLAT_W);
  p.y = y;
  p.broken = false;
  p.vx = 0;
  p.type = 0;
  if (safe) return;

  int sc = (int)(djScore / 10);
  int movingChance  = min(30, sc / 8);
  int fragileChance = min(20, sc / 12);

  float topY = 1e9; int8_t topType = 0;
  for (int i = 0; i < PLAT_N; i++)
    if (&plats[i] != &p && plats[i].y < topY) { topY = plats[i].y; topType = plats[i].type; }

  int r = random(100);
  if (r < movingChance) {
    p.type = 1;
    p.vx = (random(2) ? 1 : -1) * (1.0f + random(0, 8) / 10.0f);
  } else if (r < movingChance + fragileChance && topType != 2) {
    p.type = 2;
  }
}

void djStart() {
  djScore = 0;
  djDead = false;
  for (int i = 0; i < PLAT_N; i++) spawnPlat(plats[i], H - 10 - i * 32, true);
  plats[0].x = W / 2 - PLAT_W / 2;
  px = W / 2;
  py = plats[0].y;
  pvy = JUMP_V;
}

void djDraw() {
  canvas.fillSprite(canvas.color565(235, 245, 255));

  for (int i = 0; i < PLAT_N; i++) {
    Plat &p = plats[i];
    if (p.broken) continue;
    uint16_t c = (p.type == 0) ? canvas.color565(60, 180, 75)
               : (p.type == 1) ? canvas.color565(70, 130, 220)
                               : canvas.color565(160, 110, 60);
    canvas.fillRoundRect((int)p.x, (int)p.y, PLAT_W, PLAT_H, 3, c);
  }

  int x0 = (int)px - PL_W / 2, y0 = (int)py - PL_H;
  canvas.fillRoundRect(x0, y0, PL_W, PL_H, 4, canvas.color565(250, 200, 30));
  canvas.fillCircle(x0 + 4,  y0 + 5, 2, WHITE);
  canvas.fillCircle(x0 + 10, y0 + 5, 2, WHITE);
  canvas.fillCircle(x0 + 4,  y0 + 5, 1, BLACK);
  canvas.fillCircle(x0 + 10, y0 + 5, 1, BLACK);

  int sc = (int)(djScore / 10);
  canvas.setTextColor(BLACK);
  canvas.setTextSize(1);
  canvas.setCursor(3, 3);
  canvas.printf("%d  best %d", sc, djBest);

  if (djDead) {
    canvas.fillRoundRect(8, 85, 119, 72, 6, NAVY);
    canvas.setTextColor(WHITE);
    canvas.setTextSize(2);
    canvas.setCursor(14, 93);
    canvas.print("GAME OVER");
    canvas.setTextSize(1);
    canvas.setCursor(14, 118);
    canvas.printf("Score: %d", sc);
    canvas.setCursor(14, 134);
    canvas.print("A: again   B: menu");
  }
}

bool djUpdate() {
  if (djDead) {
    djDraw();
    if (M5.BtnA.wasPressed()) djStart();
    if (M5.BtnB.wasPressed()) return false;
    return true;
  }

  float ax, ay, az;
  M5.Imu.getAccel(&ax, &ay, &az);
  float tilt = TILT_SIGN * ax;
  float vx = 0;
  if (fabsf(tilt) > 0.05f) vx = constrain(tilt * TILT_GAIN, -MAX_VX, MAX_VX);

  px += vx;
  if (px < 0) px += W;
  if (px >= W) px -= W;

  float prevPy = py;
  pvy += GRAV;
  py += pvy;

  for (int i = 0; i < PLAT_N; i++) {
    Plat &p = plats[i];
    if (p.type == 1) {
      p.x += p.vx;
      if (p.x < 0 || p.x > W - PLAT_W) p.vx = -p.vx;
    }
  }

  if (pvy > 0) {
    for (int i = 0; i < PLAT_N; i++) {
      Plat &p = plats[i];
      if (p.broken) continue;
      bool crossed = (prevPy <= p.y && py >= p.y);
      bool overlapX = (px + PL_W / 2 > p.x) && (px - PL_W / 2 < p.x + PLAT_W);
      if (crossed && overlapX) {
        pvy = JUMP_V;
        if (p.type == 2) {
          p.broken = true;
          M5.Speaker.tone(300, 60);
        } else {
          M5.Speaker.tone(900, 40);
        }
        break;
      }
    }
  }

  if (py < 110) {
    float d = 110 - py;
    py = 110;
    for (int i = 0; i < PLAT_N; i++) plats[i].y += d;
    djScore += d;
  }

  for (int i = 0; i < PLAT_N; i++) {
    if (plats[i].y > H) {
      float topY = 1e9;
      for (int j = 0; j < PLAT_N; j++) if (plats[j].y < topY) topY = plats[j].y;
      int maxGap = min(85, 55 + (int)(djScore / 10) / 8);
      spawnPlat(plats[i], topY - random(35, maxGap), false);
    }
  }

  if (py > H + 10) {
    djDead = true;
    int sc = (int)(djScore / 10);
    if (sc > djBest) {
      djBest = sc;
      prefs.putInt("dj_best", djBest);
    }
    M5.Speaker.tone(200, 400);
  }

  djDraw();
  return true;
}

// ======================= Slots =======================
// A - крутить, B - сменить ставку (1 / 5 / 10)

const int SL_SYM_N = 6;
const int SL_WEIGHT[SL_SYM_N] = {1, 2, 3, 4, 5, 4};
const int SL_MULT3[SL_SYM_N]  = {100, 40, 20, 10, 6, 5};
const char* SL_NAME[SL_SYM_N] = {"SEVENS", "DIAMONDS", "BARS", "BELLS", "LEMONS", "CHERRIES"};
const int SL_BETS[3] = {1, 5, 10};
const uint32_t SL_STOP_AT[3] = {700, 1200, 1700};

enum SlState { SL_IDLE, SL_SPIN, SL_RESULT, SL_BROKE };
SlState slState = SL_IDLE;
int  slCredits = 100, slBetIdx = 0, slCurBet = 1, slWin = 0;
int  slReel[3] = {0, 1, 2};
bool slStopped[3] = {true, true, true};
uint32_t slT0 = 0;
char slMsg[24] = "";

int slPick() {
  int total = 0;
  for (int i = 0; i < SL_SYM_N; i++) total += SL_WEIGHT[i];
  int r = random(total), acc = 0;
  for (int i = 0; i < SL_SYM_N; i++) {
    acc += SL_WEIGHT[i];
    if (r < acc) return i;
  }
  return 5;
}

void slDrawSym(int id, int cx, int cy) {
  uint16_t gold = canvas.color565(255, 200, 0);
  switch (id) {
    case 0:
      canvas.setTextDatum(middle_center);
      canvas.setTextSize(4);
      canvas.setTextColor(canvas.color565(120, 0, 0));
      canvas.drawString("7", cx + 2, cy + 2);
      canvas.setTextColor(RED);
      canvas.drawString("7", cx, cy);
      break;
    case 1:
      canvas.fillTriangle(cx - 12, cy - 3, cx + 12, cy - 3, cx, cy + 14, CYAN);
      canvas.fillTriangle(cx - 12, cy - 3, cx - 6, cy - 11, cx + 6, cy - 11, canvas.color565(120, 230, 255));
      canvas.fillTriangle(cx - 12, cy - 3, cx + 6, cy - 11, cx + 12, cy - 3, canvas.color565(120, 230, 255));
      canvas.drawLine(cx - 12, cy - 3, cx + 12, cy - 3, WHITE);
      break;
    case 2:
      canvas.fillRoundRect(cx - 16, cy - 10, 33, 20, 3, BLACK);
      canvas.drawRoundRect(cx - 16, cy - 10, 33, 20, 3, gold);
      canvas.setTextDatum(middle_center);
      canvas.setTextSize(1.5);
      canvas.setTextColor(gold);
      canvas.drawString("BAR", cx, cy);
      break;
    case 3:
      canvas.fillCircle(cx, cy - 3, 10, gold);
      canvas.fillRect(cx - 10, cy - 3, 21, 10, gold);
      canvas.fillRect(cx - 13, cy + 7, 27, 4, gold);
      canvas.fillCircle(cx, cy + 14, 3, canvas.color565(200, 140, 0));
      canvas.fillCircle(cx - 4, cy - 6, 3, canvas.color565(255, 240, 150));
      break;
    case 4:
      canvas.fillEllipse(cx, cy, 15, 10, canvas.color565(255, 235, 40));
      canvas.fillCircle(cx - 15, cy, 2, canvas.color565(255, 235, 40));
      canvas.fillCircle(cx + 15, cy, 2, canvas.color565(255, 235, 40));
      canvas.fillEllipse(cx - 4, cy - 4, 5, 2, canvas.color565(255, 250, 170));
      break;
    case 5:
      canvas.drawLine(cx - 7, cy + 2, cx + 3, cy - 12, canvas.color565(60, 140, 40));
      canvas.drawLine(cx + 7, cy + 3, cx + 3, cy - 12, canvas.color565(60, 140, 40));
      canvas.fillTriangle(cx + 3, cy - 12, cx + 13, cy - 15, cx + 9, cy - 8, GREEN);
      canvas.fillCircle(cx - 7, cy + 7, 7, RED);
      canvas.fillCircle(cx + 7, cy + 9, 7, RED);
      canvas.fillCircle(cx - 9, cy + 5, 2, WHITE);
      canvas.fillCircle(cx + 5, cy + 7, 2, WHITE);
      break;
  }
  canvas.setTextDatum(top_left);
}

void slotStart() {
  slCredits = prefs.getInt("slot_cr", 100);
  if (slCredits < 1) slCredits = 100;
  slBetIdx = 0;
  slWin = 0;
  slMsg[0] = 0;
  slState = SL_IDLE;
  for (int i = 0; i < 3; i++) { slReel[i] = slPick(); slStopped[i] = true; }
}

int slEvaluate(const char** name) {
  int a = slReel[0], b = slReel[1], c = slReel[2];
  if (a == b && b == c) {
    *name = (a == 0) ? "JACKPOT 777!" : SL_NAME[a];
    return SL_MULT3[a];
  }
  int cherries = (a == 5) + (b == 5) + (c == 5);
  if (cherries == 2) { *name = "2 CHERRIES"; return 2; }
  if (cherries == 1) { *name = "1 CHERRY";   return 1; }
  *name = "";
  return 0;
}

void slDraw() {
  uint32_t now = millis();
  canvas.fillSprite(canvas.color565(20, 10, 40));
  canvas.setTextDatum(middle_center);

  canvas.setTextSize(2);
  canvas.setTextColor(YELLOW);
  canvas.drawString("SLOTS", W / 2, 16);

  char buf[32];
  canvas.setTextSize(1);
  canvas.setTextColor(WHITE);
  snprintf(buf, sizeof(buf), "Credits: %d", slCredits);
  canvas.drawString(buf, W / 2, 38);
  int bet = min(SL_BETS[slBetIdx], max(slCredits, 1));
  snprintf(buf, sizeof(buf), "Bet: %d", (slState == SL_SPIN) ? slCurBet : bet);
  canvas.drawString(buf, W / 2, 52);

  uint16_t frame = RED;
  if (slState == SL_RESULT && slWin > 0) frame = ((now / 150) % 2) ? YELLOW : RED;
  canvas.fillRoundRect(0, 72, W, 72, 8, frame);
  canvas.fillRoundRect(3, 75, W - 6, 66, 6, canvas.color565(30, 30, 50));

  for (int i = 0; i < 3; i++) {
    int x = 6 + i * 42;
    canvas.fillRoundRect(x, 83, 37, 50, 4, canvas.color565(245, 245, 230));
    int cy = 108;
    if (!slStopped[i]) cy += random(-5, 6);
    slDrawSym(slReel[i], x + 18, cy);
  }

  canvas.setTextDatum(middle_center);
  if (slState == SL_RESULT) {
    if (slWin > 0) {
      canvas.setTextSize(2);
      canvas.setTextColor(GREEN);
      snprintf(buf, sizeof(buf), "WIN +%d", slWin);
      canvas.drawString(buf, W / 2, 168);
      canvas.setTextSize(1);
      canvas.setTextColor(YELLOW);
      canvas.drawString(slMsg, W / 2, 190);
    } else {
      canvas.setTextSize(2);
      canvas.setTextColor(canvas.color565(150, 150, 150));
      canvas.drawString("No luck", W / 2, 168);
    }
  } else if (slState == SL_BROKE) {
    canvas.setTextSize(2);
    canvas.setTextColor(RED);
    canvas.drawString("BROKE!", W / 2, 168);
    canvas.setTextSize(1);
    canvas.setTextColor(WHITE);
    canvas.drawString("A: new 100 credits", W / 2, 190);
  }

  canvas.setTextSize(1);
  canvas.setTextColor(canvas.color565(140, 140, 140));
  canvas.drawString("A: spin    B: bet", W / 2, 214);
  canvas.drawString("hold A+B: menu", W / 2, 228);
  canvas.setTextDatum(top_left);
}

bool slotUpdate() {
  uint32_t now = millis();

  if (slState == SL_IDLE || slState == SL_RESULT) {
    if (M5.BtnB.wasClicked()) {
      slBetIdx = (slBetIdx + 1) % 3;
      M5.Speaker.tone(1200, 30);
    }
    if (M5.BtnA.wasClicked()) {
      slCurBet = min(SL_BETS[slBetIdx], slCredits);
      slCredits -= slCurBet;
      slWin = 0;
      slMsg[0] = 0;
      slT0 = now;
      for (int i = 0; i < 3; i++) slStopped[i] = false;
      slState = SL_SPIN;
    }
  }
  else if (slState == SL_SPIN) {
    for (int i = 0; i < 3; i++) {
      if (slStopped[i]) continue;
      if (now - slT0 >= SL_STOP_AT[i]) {
        slStopped[i] = true;
        slReel[i] = slPick();
        M5.Speaker.tone(700 + i * 250, 60);
      } else {
        slReel[i] = slPick();
      }
    }
    if (slStopped[0] && slStopped[1] && slStopped[2]) {
      const char* name = "";
      int mult = slEvaluate(&name);
      slWin = mult * slCurBet;
      slCredits += slWin;
      strncpy(slMsg, name, sizeof(slMsg) - 1);
      slMsg[sizeof(slMsg) - 1] = 0;
      prefs.putInt("slot_cr", slCredits);

      if (mult >= 10) {
        for (int k = 0; k < 4; k++) { M5.Speaker.tone(800 + k * 300, 120); delay(130); }
      } else if (mult > 0) {
        M5.Speaker.tone(1600, 150);
      }
      slState = (slCredits < 1) ? SL_BROKE : SL_RESULT;
    }
  }
  else if (slState == SL_BROKE) {
    if (M5.BtnA.wasClicked()) {
      slCredits = 100;
      prefs.putInt("slot_cr", slCredits);
      slWin = 0;
      slState = SL_IDLE;
    }
  }

  slDraw();
  return true;
}

// ======================= Flappy Bird =======================
// A или B - взмах крыльями

const int   FB_PIPES   = 3;
const int   FB_PIPE_W  = 26;
const int   FB_GAP     = 64;
const int   FB_SPACING = 85;
const int   FB_GROUND  = 224;
const float FB_GRAV    = 0.45f;
const float FB_FLAP    = -5.0f;
const float FB_SPEED   = 2.0f;
const int   FB_BX      = 34;
const int   FB_R       = 6;

struct Pipe { float x; int gapY; bool passed; };
Pipe pipes[FB_PIPES];
float fbY, fbVy;
int   fbScore = 0, fbBest = 0;
enum FbState { FB_READY, FB_PLAY, FB_DEAD };
FbState fbState = FB_READY;
uint32_t fbDeadAt = 0;

void fbStart() {
  fbBest = prefs.getInt("fb_best", 0);
  fbY = 110; fbVy = 0; fbScore = 0;
  for (int i = 0; i < FB_PIPES; i++) {
    pipes[i].x = W + 40 + i * FB_SPACING;
    pipes[i].gapY = random(40, FB_GROUND - FB_GAP - 30);
    pipes[i].passed = false;
  }
  fbState = FB_READY;
}

void fbDie() {
  fbState = FB_DEAD;
  fbDeadAt = millis();
  if (fbScore > fbBest) { fbBest = fbScore; prefs.putInt("fb_best", fbBest); }
  M5.Speaker.tone(200, 350);
}

void fbDraw() {
  canvas.fillSprite(canvas.color565(110, 200, 240));
  uint16_t pg = canvas.color565(70, 180, 60), pd = canvas.color565(40, 120, 40);

  for (int i = 0; i < FB_PIPES; i++) {
    int x = (int)pipes[i].x, g = pipes[i].gapY;
    canvas.fillRect(x, 0, FB_PIPE_W, g, pg);
    canvas.fillRect(x - 2, g - 8, FB_PIPE_W + 4, 8, pd);
    canvas.fillRect(x, g + FB_GAP, FB_PIPE_W, FB_GROUND - g - FB_GAP, pg);
    canvas.fillRect(x - 2, g + FB_GAP, FB_PIPE_W + 4, 8, pd);
  }

  canvas.fillRect(0, FB_GROUND, W, H - FB_GROUND, canvas.color565(210, 180, 110));
  canvas.fillRect(0, FB_GROUND, W, 3, canvas.color565(90, 170, 50));

  int by = (int)fbY;
  canvas.fillCircle(FB_BX, by, FB_R + 1, YELLOW);
  canvas.fillEllipse(FB_BX - 3, by + 2, 4, 3, canvas.color565(230, 170, 20));
  canvas.fillCircle(FB_BX + 3, by - 2, 3, WHITE);
  canvas.fillCircle(FB_BX + 4, by - 2, 1, BLACK);
  canvas.fillTriangle(FB_BX + 6, by - 1, FB_BX + 13, by + 1, FB_BX + 6, by + 4, ORANGE);

  char buf[16];
  snprintf(buf, sizeof(buf), "%d", fbScore);
  canvas.setTextDatum(top_center);
  canvas.setTextSize(3);
  canvas.setTextColor(BLACK);
  canvas.drawString(buf, W / 2 + 1, 15);
  canvas.setTextColor(WHITE);
  canvas.drawString(buf, W / 2, 14);

  if (fbState == FB_READY) {
    canvas.setTextDatum(middle_center);
    canvas.setTextSize(2);
    canvas.setTextColor(WHITE);
    canvas.drawString("TAP A / B", W / 2, 160);
  }
  if (fbState == FB_DEAD) {
    canvas.fillRoundRect(8, 80, 119, 80, 6, NAVY);
    canvas.setTextDatum(middle_center);
    canvas.setTextColor(WHITE);
    canvas.setTextSize(2);
    canvas.drawString("GAME OVER", W / 2, 98);
    canvas.setTextSize(1);
    snprintf(buf, sizeof(buf), "Score: %d", fbScore);
    canvas.drawString(buf, W / 2, 120);
    snprintf(buf, sizeof(buf), "Best: %d", fbBest);
    canvas.drawString(buf, W / 2, 134);
    canvas.drawString("A: again   B: menu", W / 2, 150);
  }
  canvas.setTextDatum(top_left);
}

bool fbUpdate() {
  uint32_t now = millis();
  bool tap = M5.BtnA.wasPressed() || M5.BtnB.wasPressed();

  if (fbState == FB_DEAD) {
    if (now - fbDeadAt > 500) {
      if (M5.BtnA.wasPressed()) fbStart();
      else if (M5.BtnB.wasPressed()) return false;
    }
    fbDraw();
    return true;
  }

  if (fbState == FB_READY) {
    fbY = 110 + sinf(now / 200.0f) * 5;
    if (tap) { fbState = FB_PLAY; fbVy = FB_FLAP; M5.Speaker.tone(1000, 30); }
    fbDraw();
    return true;
  }

  if (tap) { fbVy = FB_FLAP; M5.Speaker.tone(1000, 30); }
  fbVy += FB_GRAV;
  fbY += fbVy;

  if (fbY < FB_R) { fbY = FB_R; fbVy = 0; }
  if (fbY + FB_R >= FB_GROUND) { fbDie(); fbDraw(); return true; }

  for (int i = 0; i < FB_PIPES; i++) {
    Pipe &p = pipes[i];
    p.x -= FB_SPEED;

    if (p.x < -FB_PIPE_W - 4) {
      float maxX = 0;
      for (int j = 0; j < FB_PIPES; j++) if (pipes[j].x > maxX) maxX = pipes[j].x;
      p.x = maxX + FB_SPACING;
      p.gapY = random(40, FB_GROUND - FB_GAP - 30);
      p.passed = false;
    }

    if (!p.passed && p.x + FB_PIPE_W < FB_BX - FB_R) {
      p.passed = true;
      fbScore++;
      M5.Speaker.tone(1800, 40);
    }

    if (FB_BX + FB_R > p.x && FB_BX - FB_R < p.x + FB_PIPE_W) {
      if (fbY - FB_R < p.gapY || fbY + FB_R > p.gapY + FB_GAP) {
        fbDie();
        break;
      }
    }
  }

  fbDraw();
  return true;
}

// ======================= Space Wars =======================
// Наклон - двигать корабль, удерживать A - стрелять

const int SW_BUL_N = 8, SW_EN_N = 8, SW_STAR_N = 18;
const int SW_SHIP_Y = 212;

struct Bul   { float x, y; bool on; };
struct Enemy { float x, y, vx; int8_t type, hp; bool on; };
struct Star  { float x, y, s; };

Bul   sbul[SW_BUL_N];
Enemy sen[SW_EN_N];
Star  stars[SW_STAR_N];
float swX;
int   swLives, swScore, swBest = 0;
uint32_t swLastShot, swLastSpawn, swInvUntil, swDeadAt;
bool  swDead;

void swStart() {
  swBest = prefs.getInt("sw_best", 0);
  swX = W / 2;
  swLives = 3;
  swScore = 0;
  swDead = false;
  swLastShot = swLastSpawn = millis();
  swInvUntil = 0;
  for (int i = 0; i < SW_BUL_N; i++) sbul[i].on = false;
  for (int i = 0; i < SW_EN_N; i++)  sen[i].on = false;
  for (int i = 0; i < SW_STAR_N; i++) {
    stars[i].x = random(W);
    stars[i].y = random(H);
    stars[i].s = 0.5f + random(0, 15) / 10.0f;
  }
}

void swLoseLife() {
  uint32_t now = millis();
  swLives--;
  swInvUntil = now + 1500;
  if (swLives <= 0) {
    swDead = true;
    swDeadAt = now;
    if (swScore > swBest) { swBest = swScore; prefs.putInt("sw_best", swBest); }
    M5.Speaker.tone(150, 500);
  } else {
    M5.Speaker.tone(250, 200);
  }
}

void swDraw() {
  uint32_t now = millis();
  canvas.fillSprite(canvas.color565(5, 5, 25));

  for (int i = 0; i < SW_STAR_N; i++) {
    uint8_t c = 90 + (int)(stars[i].s * 55);
    canvas.drawPixel((int)stars[i].x, (int)stars[i].y, canvas.color565(c, c, c));
  }

  for (int i = 0; i < SW_EN_N; i++) {
    if (!sen[i].on) continue;
    int x = (int)sen[i].x, y = (int)sen[i].y;
    if (sen[i].type == 0) {
      canvas.fillTriangle(x - 7, y - 6, x + 7, y - 6, x, y + 7, RED);
      canvas.fillCircle(x, y - 2, 2, YELLOW);
    } else if (sen[i].type == 1) {
      canvas.fillCircle(x, y, 7, canvas.color565(190, 60, 220));
      canvas.fillCircle(x - 3, y - 1, 2, WHITE);
      canvas.fillCircle(x + 3, y - 1, 2, WHITE);
    } else {
      uint16_t c = (sen[i].hp >= 3) ? canvas.color565(170, 170, 180)
                 : (sen[i].hp == 2) ? canvas.color565(210, 140, 60)
                                    : canvas.color565(220, 70, 40);
      canvas.fillRoundRect(x - 9, y - 7, 18, 14, 3, c);
      canvas.fillRect(x - 5, y - 2, 10, 4, BLACK);
    }
  }

  for (int i = 0; i < SW_BUL_N; i++)
    if (sbul[i].on) canvas.fillRect((int)sbul[i].x - 1, (int)sbul[i].y - 4, 3, 8, CYAN);

  if (!swDead && !(now < swInvUntil && ((now / 100) % 2))) {
    int x = (int)swX, y = SW_SHIP_Y;
    canvas.fillTriangle(x - 3, y + 8, x + 3, y + 8, x, y + 8 + random(3, 8), ORANGE);
    canvas.fillTriangle(x, y - 10, x - 9, y + 8, x + 9, y + 8, canvas.color565(80, 160, 255));
    canvas.fillCircle(x, y, 3, WHITE);
  }

  char buf[24];
  canvas.setTextSize(1);
  canvas.setTextColor(WHITE);
  canvas.setCursor(3, 3);
  snprintf(buf, sizeof(buf), "%d", swScore);
  canvas.print(buf);
  canvas.setCursor(3, 14);
  canvas.setTextColor(canvas.color565(150, 150, 150));
  snprintf(buf, sizeof(buf), "LV %d", swScore / 150 + 1);
  canvas.print(buf);
  for (int i = 0; i < swLives; i++) canvas.fillCircle(W - 8 - i * 12, 7, 4, RED);

  if (swDead) {
    canvas.fillRoundRect(8, 85, 119, 80, 6, NAVY);
    canvas.setTextDatum(middle_center);
    canvas.setTextColor(WHITE);
    canvas.setTextSize(2);
    canvas.drawString("GAME OVER", W / 2, 103);
    canvas.setTextSize(1);
    snprintf(buf, sizeof(buf), "Score: %d", swScore);
    canvas.drawString(buf, W / 2, 125);
    snprintf(buf, sizeof(buf), "Best: %d", swBest);
    canvas.drawString(buf, W / 2, 139);
    canvas.drawString("A: again   B: menu", W / 2, 154);
    canvas.setTextDatum(top_left);
  }
}

bool swUpdate() {
  uint32_t now = millis();

  for (int i = 0; i < SW_STAR_N; i++) {
    stars[i].y += stars[i].s;
    if (stars[i].y >= H) { stars[i].y = 0; stars[i].x = random(W); }
  }

  if (swDead) {
    if (now - swDeadAt > 500) {
      if (M5.BtnA.wasPressed()) swStart();
      else if (M5.BtnB.wasPressed()) return false;
    }
    swDraw();
    return true;
  }

  float ax, ay, az;
  M5.Imu.getAccel(&ax, &ay, &az);
  float tilt = TILT_SIGN * ax;
  float vx = 0;
  if (fabsf(tilt) > 0.05f) vx = constrain(tilt * TILT_GAIN, -MAX_VX, MAX_VX);
  swX = constrain(swX + vx, 10.0f, (float)(W - 10));

  if (M5.BtnA.isPressed() && now - swLastShot > 180) {
    for (int i = 0; i < SW_BUL_N; i++) {
      if (!sbul[i].on) {
        sbul[i] = { swX, (float)(SW_SHIP_Y - 12), true };
        swLastShot = now;
        M5.Speaker.tone(2000, 15);
        break;
      }
    }
  }
  for (int i = 0; i < SW_BUL_N; i++) {
    if (!sbul[i].on) continue;
    sbul[i].y -= 8;
    if (sbul[i].y < -5) sbul[i].on = false;
  }

  int level = swScore / 150 + 1;
  uint32_t interval = max(450, 1100 - level * 60);
  if (now - swLastSpawn > interval) {
    for (int i = 0; i < SW_EN_N; i++) {
      if (sen[i].on) continue;
      int r = random(100);
      int tankP = min(25, level * 4), zigP = min(35, level * 6);
      sen[i].type = (r < tankP) ? 2 : (r < tankP + zigP) ? 1 : 0;
      sen[i].hp = (sen[i].type == 2) ? 3 : 1;
      sen[i].x = random(12, W - 12);
      sen[i].y = -8;
      sen[i].vx = (sen[i].type == 1) ? ((random(2) ? 1.3f : -1.3f)) : 0;
      sen[i].on = true;
      swLastSpawn = now;
      break;
    }
  }

  float baseSpeed = min(2.6f, 0.9f + 0.12f * level);
  for (int i = 0; i < SW_EN_N; i++) {
    Enemy &e = sen[i];
    if (!e.on) continue;
    e.y += (e.type == 2) ? baseSpeed * 0.7f : baseSpeed;
    e.x += e.vx;
    if (e.x < 8 || e.x > W - 8) e.vx = -e.vx;

    for (int b = 0; b < SW_BUL_N; b++) {
      if (!sbul[b].on) continue;
      if (fabsf(sbul[b].x - e.x) < 9 && fabsf(sbul[b].y - e.y) < 9) {
        sbul[b].on = false;
        e.hp--;
        if (e.hp <= 0) {
          e.on = false;
          swScore += (e.type == 2) ? 30 : (e.type == 1) ? 15 : 10;
          M5.Speaker.tone(500, 40);
        } else {
          M5.Speaker.tone(900, 20);
        }
        break;
      }
    }
    if (!e.on) continue;

    if (now >= swInvUntil && fabsf(e.x - swX) < 13 && fabsf(e.y - SW_SHIP_Y) < 13) {
      e.on = false;
      swLoseLife();
      if (swDead) break;
      continue;
    }
    if (e.y > H) {
      e.on = false;
      swLoseLife();
      if (swDead) break;
    }
  }

  swDraw();
  return true;
}

// ======================= Beer Pour =======================
// Зажать A - пиво льется, отпустить - стоп. Налить до красной отметки.
// 5 раундов, чем точнее, тем больше очков (макс 100 за раунд)

const int BP_ROUNDS = 5;
const int BP_GX = 37, BP_GW = 61;   // стакан: x и ширина
const int BP_GB = 220, BP_GH = 110; // низ стакана и внутренняя высота

enum BpState { BP_READY, BP_POUR, BP_RESULT, BP_END };
BpState bpState = BP_READY;
float bpLevel = 0;
int   bpTarget = 60, bpRound = 1, bpScore = 0, bpPts = 0, bpBest = 0;
bool  bpSpill = false;
uint32_t bpStateAt = 0;

void bpNewRound() {
  bpLevel = 0;
  bpTarget = random(30, BP_GH - 12);
  bpSpill = false;
  bpState = BP_READY;
}

void bpStart() {
  bpBest = prefs.getInt("bp_best", 0);
  bpRound = 1;
  bpScore = 0;
  bpNewRound();
}

void bpFinishPour() {
  int diff = abs((int)bpLevel - bpTarget);
  bpPts = bpSpill ? 0 : max(0, 100 - diff * 10);
  bpScore += bpPts;
  bpState = BP_RESULT;
  bpStateAt = millis();
  M5.Speaker.tone(bpPts >= 80 ? 1800 : (bpPts > 0 ? 1000 : 200), 150);
}

void bpDraw() {
  uint16_t beer = canvas.color565(240, 170, 20);
  uint16_t foam = canvas.color565(255, 250, 230);
  canvas.fillSprite(canvas.color565(50, 30, 20));

  // кран
  canvas.fillRoundRect(W / 2 - 16, 14, 32, 18, 4, canvas.color565(170, 170, 180));
  canvas.fillRect(W / 2 - 4, 32, 8, 12, canvas.color565(120, 120, 130));

  // пиво в стакане
  int lvl = (int)bpLevel;
  if (lvl > 0) {
    int h = min(lvl, BP_GH);
    canvas.fillRect(BP_GX + 2, BP_GB - h, BP_GW - 4, h, beer);
    if (bpState != BP_POUR) canvas.fillRect(BP_GX + 2, BP_GB - h - 3, BP_GW - 4, 3, foam);
  }

  // струя
  if (bpState == BP_POUR) {
    int surf = BP_GB - min(lvl, BP_GH);
    canvas.fillRect(W / 2 - 2, 44, 4, surf - 44, beer);
    if (bpSpill) { // перелив
      canvas.fillRect(BP_GX + BP_GW - 2, BP_GB - BP_GH, 4, BP_GH, beer);
      canvas.fillRect(BP_GX - 2, BP_GB - BP_GH, 4, BP_GH, beer);
    }
  }

  // стакан
  canvas.drawRect(BP_GX, BP_GB - BP_GH, BP_GW, BP_GH + 1, WHITE);
  canvas.drawRect(BP_GX + 1, BP_GB - BP_GH + 1, BP_GW - 2, BP_GH - 1, canvas.color565(160, 160, 170));

  // отметка (скрыта в момент результата - показываем точнее)
  int ty = BP_GB - bpTarget;
  canvas.drawLine(BP_GX - 8, ty, BP_GX + BP_GW + 8, ty, RED);
  canvas.drawLine(BP_GX - 8, ty + 1, BP_GX + BP_GW + 8, ty + 1, RED);
  canvas.fillTriangle(BP_GX - 12, ty - 4, BP_GX - 12, ty + 5, BP_GX - 4, ty, RED);
  canvas.fillTriangle(BP_GX + BP_GW + 12, ty - 4, BP_GX + BP_GW + 12, ty + 5, BP_GX + BP_GW + 4, ty, RED);

  // верхняя панель
  char buf[32];
  canvas.setTextDatum(top_left);
  canvas.setTextSize(1);
  canvas.setTextColor(WHITE);
  canvas.setCursor(3, 3);
  canvas.printf("Round %d/%d", min(bpRound, BP_ROUNDS), BP_ROUNDS);
  canvas.setCursor(3, 14);
  canvas.printf("Score %d", bpScore);

  canvas.setTextDatum(middle_center);
  if (bpState == BP_READY) {
    canvas.setTextSize(1);
    canvas.setTextColor(YELLOW);
    canvas.drawString("Hold A to pour", W / 2, 70);
  }
  if (bpState == BP_RESULT) {
    int diff = abs((int)bpLevel - bpTarget);
    canvas.setTextSize(2);
    if (bpSpill) { canvas.setTextColor(RED); canvas.drawString("SPILLED!", W / 2, 60); }
    else if (diff <= 1) { canvas.setTextColor(GREEN); canvas.drawString("PERFECT!", W / 2, 60); }
    else if (diff <= 5) { canvas.setTextColor(YELLOW); canvas.drawString("Good", W / 2, 60); }
    else { canvas.setTextColor(canvas.color565(200, 200, 200)); canvas.drawString(bpLevel < bpTarget ? "Too low" : "Too much", W / 2, 60); }
    canvas.setTextSize(1);
    canvas.setTextColor(WHITE);
    snprintf(buf, sizeof(buf), "+%d   (A: next)", bpPts);
    canvas.drawString(buf, W / 2, 84);
  }
  if (bpState == BP_END) {
    canvas.fillRoundRect(8, 70, 119, 80, 6, NAVY);
    canvas.setTextColor(WHITE);
    canvas.setTextSize(2);
    canvas.drawString("FINISH", W / 2, 88);
    canvas.setTextSize(1);
    snprintf(buf, sizeof(buf), "Score: %d / %d", bpScore, BP_ROUNDS * 100);
    canvas.drawString(buf, W / 2, 110);
    snprintf(buf, sizeof(buf), "Best: %d", bpBest);
    canvas.drawString(buf, W / 2, 124);
    canvas.drawString("A: again   B: menu", W / 2, 140);
  }
  canvas.setTextDatum(top_left);
}

bool bpUpdate() {
  uint32_t now = millis();

  if (bpState == BP_READY) {
    if (M5.BtnA.wasPressed()) bpState = BP_POUR;
  }
  else if (bpState == BP_POUR) {
    if (M5.BtnA.isPressed()) {
      bpLevel += 1.0f + random(0, 6) / 10.0f;   // скорость налива (чуть плавает)
      if (bpLevel >= BP_GH) {                   // перелил
        bpLevel = BP_GH;ф
        bpSpill = true;
        bpFinishPour();
      }
    } else {
      bpFinishPour();
    }
  }
  else if (bpState == BP_RESULT) {
    if (now - bpStateAt > 300 && M5.BtnA.wasPressed()) {
      if (bpRound >= BP_ROUNDS) {
        if (bpScore > bpBest) { bpBest = bpScore; prefs.putInt("bp_best", bpBest); }
        bpState = BP_END;
        bpStateAt = now;
      } else {
        bpRound++;
        bpNewRound();
      }
    }
  }
  else if (bpState == BP_END) {
    if (now - bpStateAt > 500) {
      if (M5.BtnA.wasPressed()) bpStart();
      else if (M5.BtnB.wasPressed()) return false;
    }
  }

  bpDraw();
  return true;
}

// ======================= Меню игр =======================
struct Game {
  const char* name;
  void (*start)();
  bool (*update)();
};

Game games[] = {
  { "Doodle Jump", djStart,   djUpdate },
  { "Slots",       slotStart, slotUpdate },
  { "Flappy Bird", fbStart,   fbUpdate },
  { "Space Wars",  swStart,   swUpdate },
  { "Beer Pour",   bpStart,   bpUpdate }, 
};
const int GAME_N = sizeof(games) / sizeof(games[0]);

int menuSel = 0;
int current = -1;

void drawBattery(int x, int y) {
  static uint32_t lastRead = 0;
  static int level = -1;
  static bool charging = false;

  if (lastRead == 0 || millis() - lastRead > 2000) {
    lastRead = millis();
    level = M5.Power.getBatteryLevel();
    charging = (M5.Power.isCharging() == M5.Power.is_charging);
  }

  uint16_t col = (level > 50) ? GREEN : (level > 20) ? YELLOW : RED;
  canvas.drawRect(x, y, 26, 12, WHITE);
  canvas.fillRect(x + 26, y + 3, 2, 6, WHITE);
  if (level > 0) canvas.fillRect(x + 2, y + 2, (22 * min(level, 100)) / 100, 8, col);

  if (charging) {
    canvas.fillTriangle(x + 15, y + 1, x + 9, y + 7, x + 14, y + 7, WHITE);
    canvas.fillTriangle(x + 12, y + 5, x + 17, y + 5, x + 11, y + 11, WHITE);
  }

  canvas.setTextSize(1);
  canvas.setTextColor(WHITE);
  canvas.setCursor(x + 33, y + 2);
  if (level >= 0) canvas.printf("%d%%", level);
  else            canvas.print("--%");

  if (charging) {
    canvas.setTextColor(GREEN);
    canvas.setCursor(x + 68, y + 2);
    canvas.print("charging");
  }
}

void menuUpdate() {
  if (M5.BtnA.wasPressed()) {
    menuSel = (menuSel + 1) % GAME_N;
    M5.Speaker.tone(1200, 30);
  }
  if (M5.BtnB.wasPressed()) {
    current = menuSel;
    games[current].start();
    return;
  }

  canvas.fillSprite(BLACK);
  canvas.setTextWrap(false);
  canvas.setTextColor(YELLOW);
  canvas.setTextSize(2);
  canvas.setCursor(4, 6);
  canvas.print("GAMES");

  drawBattery(4, 30);

  canvas.setFont(&fonts::FreeSansBold9pt7b);
  canvas.setTextSize(1);
  canvas.setTextDatum(middle_left);
  for (int i = 0; i < GAME_N; i++) {
    int y = 56 + i * 28;
    if (i == menuSel) {
      canvas.fillRoundRect(2, y - 4, W - 4, 24, 4, canvas.color565(40, 90, 200));
      canvas.setTextColor(WHITE);
    } else {
      canvas.setTextColor(canvas.color565(160, 160, 160));
    }
    canvas.drawString(games[i].name, 8, y + 8);
  }
  canvas.setFont(&fonts::Font0);
  canvas.setTextDatum(top_left);

  canvas.setTextSize(1);
  canvas.setTextColor(canvas.color565(120, 120, 120));
  canvas.setCursor(6, 205);
  canvas.print("A: next    B: start");
  canvas.setCursor(6, 220);
  canvas.print("In game: A+B = menu");
}

// ======================= Arduino =======================
void setup() {
  auto cfg = M5.config();
  M5.begin(cfg);
  M5.Display.setRotation(0);
  M5.Speaker.setVolume(120);
  canvas.createSprite(W, H);

  prefs.begin("games", false);
  djBest = prefs.getInt("dj_best", 0);
}

void loop() {
  static uint32_t last = 0, bothSince = 0;
  if (millis() - last < FRAME_MS) { delay(1); return; }
  last = millis();

  M5.update();

  if (M5.BtnA.isPressed() && M5.BtnB.isPressed()) {
    if (!bothSince) bothSince = millis();
    if (current >= 0 && millis() - bothSince > 700) { current = -1; bothSince = 0; }
  } else {
    bothSince = 0;
  }

  if (current < 0) menuUpdate();
  else if (!games[current].update()) current = -1;

  canvas.pushSprite(0, 0);
}
