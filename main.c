// main.c - Batalha Elemental GBA com Personagens Articulados e Animados (240x160)
#include <stdint.h>
#include <stdlib.h>

#define REG_DISPCNT  (*(volatile uint16_t*)0x04000000)
#define REG_VCOUNT   (*(volatile uint16_t*)0x04000006)
#define REG_KEYINPUT (*(volatile uint16_t*)0x04000130)
#define VRAM         ((volatile uint16_t*)0x06000000)

#define MODE_3 0x0003
#define BG2_EN 0x0400

#define KEY_A      0x0001
#define KEY_B      0x0002
#define KEY_SELECT 0x0004
#define KEY_START  0x0008
#define KEY_RIGHT  0x0010
#define KEY_LEFT   0x0020
#define KEY_UP     0x0040
#define KEY_DOWN   0x0080

#define RGB15(r,g,b) ((r) | ((g)<<5) | ((b)<<10))

const uint16_t ELEM_PRIMARY[5] = {
    RGB15(20, 12, 5),  // 0: Terra
    RGB15(8, 26, 18),  // 1: Vento
    RGB15(30, 8, 4),   // 2: Fogo
    RGB15(5, 16, 30),  // 3: Agua
    RGB15(31, 29, 5)   // 4: Raio
};

const uint16_t ELEM_ACCENT[5] = {
    RGB15(28, 22, 10), // Terra claro
    RGB15(20, 31, 26), // Vento claro
    RGB15(31, 22, 4),  // Fogo claro
    RGB15(16, 26, 31), // Agua claro
    RGB15(31, 31, 22)  // Raio claro
};

const uint16_t MAP_BG[4] = {
    RGB15(8, 6, 3),    // Vale Rochoso
    RGB15(4, 10, 8),   // Pico dos Ventos
    RGB15(12, 3, 2),   // Cratera Vulcanica
    RGB15(2, 6, 12)    // Templo Submerso
};

typedef struct {
    int id;
    int elem;
    int maxHp;
    int atk;
} CharData;

typedef struct {
    int active;
    int owner;
    int x, y;
    int vx, vy;
    int dmg;
    uint16_t color;
    uint16_t core;
} Projectile;

typedef struct {
    int active;
    int x, y;
    int vx, vy;
    int life;
    uint16_t color;
} Particle;

CharData chars[20];
Projectile projs[4];
Particle parts[24];

uint16_t prevKeys = 0x03FF;
uint16_t currKeys = 0x03FF;
int frameCount = 0;

void vsync() {
    while (REG_VCOUNT >= 160);
    while (REG_VCOUNT < 160);
    frameCount++;
}

void drawRect(int x, int y, int w, int h, uint16_t color) {
    if (x < 0) { w += x; x = 0; }
    if (y < 0) { h += y; y = 0; }
    if (x + w > 240) w = 240 - x;
    if (y + h > 160) h = 160 - y;
    for (int j = 0; j < h; j++) {
        for (int i = 0; i < w; i++) {
            VRAM[(y + j) * 240 + (x + i)] = color;
        }
    }
}

void clearScreen(uint16_t color) {
    for (int i = 0; i < 240 * 160; i++) VRAM[i] = color;
}

int keyPressed(uint16_t key) {
    return !(currKeys & key) && (prevKeys & key);
}

void spawnParticles(int x, int y, uint16_t color, int count) {
    int spawned = 0;
    for (int i = 0; i < 24 && spawned < count; i++) {
        if (!parts[i].active) {
            parts[i].active = 1;
            parts[i].x = x;
            parts[i].y = y;
            parts[i].vx = ((i % 5) - 2) * 2;
            parts[i].vy = ((i % 3) - 1) * 2 - 1;
            parts[i].life = 14;
            parts[i].color = color;
            spawned++;
        }
    }
}

void updateParticles() {
    for (int i = 0; i < 24; i++) {
        if (!parts[i].active) continue;
        parts[i].x += parts[i].vx;
        parts[i].y += parts[i].vy;
        parts[i].life--;
        drawRect(parts[i].x, parts[i].y, 3, 3, parts[i].color);
        if (parts[i].life <= 0) parts[i].active = 0;
    }
}

void drawFighter(int baseX, int baseY, int dir, int elem, int skin, int stateAnim, int tick) {
    int breathe = ((tick / 15) % 2 == 0) ? 0 : 1;
    int offsetX = 0;
    if (stateAnim == 1) offsetX = dir * 6;
    if (stateAnim == 3) offsetX = -dir * 5;

    int x = baseX + offsetX;
    int y = baseY + breathe;

    uint16_t bodyCol = ELEM_PRIMARY[elem];
    uint16_t accCol  = ELEM_ACCENT[elem];
    uint16_t skinCol = RGB15(30, 23, 18);
    uint16_t auraCol = (skin == 1) ? RGB15(31, 26, 4) : ((skin == 2) ? RGB15(14, 4, 22) : accCol);

    if (skin > 0 || stateAnim == 1) {
        int pulse = (tick / 6) % 2;
        drawRect(x - 11 - pulse, y - 30 - pulse, 22 + pulse * 2, 34 + pulse, auraCol);
    }

    drawRect(baseX - 9, baseY + 3, 18, 3, RGB15(2, 2, 3));

    int step = (stateAnim == 1) ? 3 : ((tick / 20) % 2);
    drawRect(x - 6 - step, y - 9, 4, 11 - breathe, RGB15(5, 5, 8));
    drawRect(x + 2 + step, y - 9, 4, 11 - breathe, RGB15(5, 5, 8));

    drawRect(x - 6, y - 21, 12, 13, bodyCol);
    drawRect(x - 3, y - 19, 6, 8, accCol);

    drawRect(x - 5, y - 30, 10, 9, skinCol);
    drawRect(x - 6, y - 32, 12, 4, bodyCol);
    drawRect(x - (dir == 1 ? 6 : -3), y - 31, 3, 5, accCol);
    int eyeX = (dir == 1) ? (x + 2) : (x - 4);
    drawRect(eyeX, y - 27, 2, 2, accCol);

    if (stateAnim == 1) {
        int armX = (dir == 1) ? (x + 6) : (x - 15);
        drawRect(armX, y - 19, 9, 4, skinCol);
        drawRect(armX + (dir == 1 ? 7 : -3), y - 21, 6, 6, accCol);
    } else if (stateAnim == 2) {
        int guardX = (dir == 1) ? (x + 4) : (x - 8);
        drawRect(guardX, y - 22, 4, 11, accCol);
    } else {
        drawRect(x - 9, y - 19 + breathe, 3, 8, skinCol);
        drawRect(x + 6, y - 19 - breathe, 3, 8, skinCol);
    }
}

void initChars() {
    for (int i = 0; i < 20; i++) {
        chars[i].id = i;
        chars[i].elem = i % 5;
        chars[i].maxHp = 80 + (i * 2);
        chars[i].atk = 12 + (i % 5) * 3;
    }
}

int main() {
    REG_DISPCNT = MODE_3 | BG2_EN;
    initChars();

    int state = 0;
    int mode = 0;
    int stage = 1;
    int coins = 100;
    int skin = 0;

    int p1Idx = 0, p2Idx = 1, mapIdx = 0;
    int p1Hp = 100, p2Hp = 100, p1Sp = 0;
    int p1Shield = 0, p1Dodge = 0, p2Shield = 0;
    int p1Anim = 0, p2Anim = 0, hurtTimer = 0;
    int phase = 0;
    int selMove = 0;
    int aimY = 95;
    int timer = 0;

    while (1) {
        vsync();
        prevKeys = currKeys;
        currKeys = REG_KEYINPUT;

        if (state == 0) {
            clearScreen(RGB15(3, 4, 8));
            drawRect(30, 15, 180, 18, RGB15(28, 18, 4));
            drawFighter(70, 115, 1, (frameCount / 90) % 5, 1, 0, frameCount);
            drawFighter(170, 115, -1, ((frameCount / 90) + 2) % 5, 0, 0, frameCount + 10);

            drawRect(95, 55, 50, 12, RGB15(6, 20, 10));
            drawRect(95, 75, 50, 12, RGB15(22, 6, 6));
            drawRect(95, 95, 50, 12, RGB15(12, 8, 24));
            drawRect(10, 148, (coins > 220 ? 220 : coins), 5, RGB15(31, 28, 0));

            if (keyPressed(KEY_A)) { mode = 0; state = 1; }
            if (keyPressed(KEY_START)) { mode = 1; stage = 1; state = 1; }
            if (keyPressed(KEY_SELECT)) { state = 3; }

        } else if (state == 1) {
            clearScreen(MAP_BG[mapIdx]);
            for (int i = 0; i < 20; i++) {
                int gx = 20 + (i % 10) * 20;
                int gy = 14 + (i / 10) * 20;
                if (i == p1Idx) drawRect(gx - 2, gy - 2, 18, 18, RGB15(31, 31, 31));
                drawRect(gx, gy, 14, 14, ELEM_PRIMARY[chars[i].elem]);
            }
            drawFighter(120, 125, 1, chars[p1Idx].elem, skin, 0, frameCount);

            if (keyPressed(KEY_RIGHT)) p1Idx = (p1Idx + 1) % 20;
            if (keyPressed(KEY_LEFT))  p1Idx = (p1Idx + 19) % 20;
            if (keyPressed(KEY_UP) || keyPressed(KEY_DOWN)) mapIdx = (mapIdx + 1) % 4;
            if (keyPressed(KEY_B)) state = 0;
            if (keyPressed(KEY_A)) {
                p2Idx = (p1Idx + 3 + stage) % 20;
                p1Hp = chars[p1Idx].maxHp;
                p2Hp = chars[p2Idx].maxHp;
                p1Sp = 0;
                for (int i = 0; i < 4; i++) projs[i].active = 0;
                phase = 3;
                timer = 60;
                state = 2;
            }

        } else if (state == 3) {
            clearScreen(RGB15(6, 3, 10));
            drawFighter(120, 110, 1, chars[p1Idx].elem, skin, 1, frameCount);
            drawRect(10, 148, (coins > 220 ? 220 : coins), 5, RGB15(31, 28, 0));

            if (keyPressed(KEY_RIGHT)) skin = (skin + 1) % 3;
            if (keyPressed(KEY_A) && skin > 0 && coins >= 50) coins -= 50;
            if (keyPressed(KEY_B)) state = 0;

        } else if (state == 2) {
            clearScreen(MAP_BG[mapIdx]);
            drawRect(0, 118, 240, 42, RGB15(4, 4, 5));

            drawRect(10, 10, p1Hp, 7, RGB15(4, 28, 4));
            drawRect(10, 19, p1Sp, 4, RGB15(31, 28, 0));
            drawRect(230 - p2Hp, 10, p2Hp, 7, RGB15(28, 4, 4));

            if (hurtTimer > 0) {
                hurtTimer--;
                if (hurtTimer == 0) { p1Anim = 0; p2Anim = 0; }
            }

            int dodgeOffset = p1Dodge ? -14 : 0;
            drawFighter(42, 115 + dodgeOffset, 1, chars[p1Idx].elem, skin, p1Shield ? 2 : p1Anim, frameCount);
            drawFighter(198, 115, -1, chars[p2Idx].elem, 0, p2Shield ? 2 : p2Anim, frameCount + 8);

            if (p1Shield) drawRect(56, 80, 3, 36, RGB15(10, 26, 31));
            if (p2Shield) drawRect(181, 80, 3, 36, RGB15(10, 26, 31));

            updateParticles();

            if (phase == 3) {
                drawRect(0, 55, 240, 46, RGB15(0, 0, 0));
                drawFighter(85, 95, 1, chars[p1Idx].elem, skin, 1, frameCount);
                drawFighter(155, 95, -1, chars[p2Idx].elem, 0, 1, frameCount);
                if (--timer <= 0) phase = 0;

            } else if (phase == 0) {
                p1Anim = 0; p2Anim = 0;
                drawRect(36, 138, 34, 12, selMove == 0 ? RGB15(31,31,31) : RGB15(10,25,10));
                drawRect(78, 138, 34, 12, selMove == 1 ? RGB15(31,31,31) : RGB15(31,25,0));
                drawRect(120, 138, 34, 12, selMove == 2 ? RGB15(31,31,31) : RGB15(5,15,30));
                drawRect(162, 138, 34, 12, selMove == 3 ? RGB15(31,31,31) : RGB15(20,10,25));

                if (keyPressed(KEY_RIGHT)) selMove = (selMove + 1) % 4;
                if (keyPressed(KEY_LEFT))  selMove = (selMove + 3) % 4;
                if (keyPressed(KEY_A)) {
                    if (selMove == 0) { phase = 1; aimY = 98; }
                    else {
                        int bonus = (chars[p1Idx].elem == mapIdx) ? 6 : 0;
                        if (selMove == 1) {
int dmg = (p1Sp >= 80) ? (chars[p1Idx].atk * 2 + bonus) : (chars[p1Idx].atk + bonus);
if (p1Sp >= 80) p1Sp = 0;
projs[0] = (Projectile){1, 1, 56, 96, 4, 0, dmg, RGB15(31,26,0), RGB15(31,31,31)};
p1Anim = 1;
} else if (selMove == 2) p1Shield = 1;
else if (selMove == 3) p1Dodge = 1;
if ((p2Hp < 30) && (p1Sp >= 80)) p2Shield = 1;
else {
projs[1] = (Projectile){1, 2, 180, 96, -4, 0, chars[p2Idx].atk, ELEM_PRIMARY[chars[p2Idx].elem], ELEM_ACCENT[chars[p2Idx].elem]};
p2Anim = 1;
}
phase = 2;
}
}
} else if (phase == 1) {
drawRect(194, aimY - 4, 8, 8, RGB15(31, 0, 0));
if (keyPressed(KEY_UP) && aimY > 45) aimY -= 12;
if (keyPressed(KEY_DOWN) && aimY < 115) aimY += 12;
if (keyPressed(KEY_A)) {
int bonus = (chars[p1Idx].elem == mapIdx) ? 6 : 0;
int vy = (aimY - 98) / 20;
projs[0] = (Projectile){1, 1, 56, 96, 4, vy, chars[p1Idx].atk + bonus, ELEM_PRIMARY[chars[p1Idx].elem], ELEM_ACCENT[chars[p1Idx].elem]};
projs[1] = (Projectile){1, 2, 180, 96, -4, 0, chars[p2Idx].atk, ELEM_PRIMARY[chars[p2Idx].elem], ELEM_ACCENT[chars[p2Idx].elem]};
p1Anim = 1;
p2Anim = 1;
phase = 2;
}
} else if (phase == 2) {
int anyActive = 0;
for (int i = 0; i < 2; i++) {
if (!projs[i].active) continue;
anyActive = 1;
projs[i].x += projs[i].vx;
projs[i].y += projs[i].vy;
drawRect(projs[i].x - 1, projs[i].y - 1, 10, 10, projs[i].color);
drawRect(projs[i].x + 2, projs[i].y + 2, 4, 4, projs[i].core);
if (frameCount % 2 == 0) spawnParticles(projs[i].x + 4, projs[i].y + 4, projs[i].core, 1);
if (projs[0].active && projs[1].active &&
abs(projs[0].x - projs[1].x) < 10 && abs(projs[0].y - projs[1].y) < 10) {
spawnParticles(projs[0].x, projs[0].y, RGB15(31, 31, 31), 10);
projs[0].active = 0;
projs[1].active = 0;
}
if (projs[i].active && projs[i].owner == 1 && projs[i].x >= 188) {
if (abs(projs[i].y - 98) < 22) {
int dmg = p2Shield ? (projs[i].dmg / 3) : projs[i].dmg;
p2Hp -= dmg;
p1Sp = (p1Sp + 30 > 100) ? 100 : p1Sp + 30;
p2Anim = 3; hurtTimer = 15;
spawnParticles(198, 98, projs[i].core, 8);
}
projs[i].active = 0;
} else if (projs[i].active && projs[i].owner == 2 && projs[i].x <= 48) {
if (!p1Dodge) {
int dmg = p1Shield ? (projs[i].dmg / 3) : projs[i].dmg;
p1Hp -= dmg;
p1Anim = 3; hurtTimer = 15;
spawnParticles(42, 98, projs[i].core, 8);
}
projs[i].active = 0;
}
}
if (!anyActive && hurtTimer == 0) {
p1Shield = 0; p1Dodge = 0; p2Shield = 0;
if (p2Hp <= 0) {
coins += 30;
if (mode == 1 && stage < 5) {
stage++;
p2Idx = (p2Idx + 3) % 20;
p1Hp = chars[p1Idx].maxHp;
p2Hp = chars[p2Idx].maxHp;
phase = 3; timer = 50;
} else state = 0;
} else if (p1Hp <= 0) {
state = 0;
} else {
phase = 0;
}
}
}
}
}
return 0;
}
