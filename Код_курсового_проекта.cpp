#include "raylib.h"
#include <cmath>

using namespace std;

const int N = 5000;
const int M = 8;

struct Mashina {
    float massa = 1150.0f;
    float inerciya = 1750.0f;
    float doPereda = 1.2f;
    float doZada = 1.3f;
    float koleya = 1.6f;
    float vysota = 0.44f;
    float bokPloshad = 3.8f;
    float zhestPered = 52000.0f;
    float zhestZad = 28000.0f;
    float trenie = 1.15f;

    float x = 350.0f;
    float y = 180.0f;
    float ugol = 0.0f;

    float vVpered = 0.0f;
    float vBok = 0.0f;
    float vPovorota = 0.0f;
    float aVpered = 0.0f;

    float rul = 0.0f;
    float gaz = 0.0f;
    float tormoz = 0.0f;

    bool zadniy = false;
    bool zanos = false;
    bool polniyPrivod = false;
};

struct Sled {
    Vector2 t1;
    Vector2 t2;
    float alfa;
};

Sled sledy[N];
int kSledov = 0;

Vector2 pZadL = { 0, 0 };
Vector2 pZadP = { 0, 0 };
Vector2 pPeredL = { 0, 0 };
Vector2 pPeredP = { 0, 0 };
bool estTochki = false;

Vector2 trassa[M] = {
    { 200, 200 },
    { 550, 150 },
    { 900, 200 },
    { 950, 450 },
    { 850, 600 },
    { 550, 620 },
    { 200, 550 },
    { 150, 350 }
};

void dobavitSled(Vector2 a, Vector2 b, float al) {
    if (kSledov >= N) {
        for (int i = 0; i < kSledov - 200; i++) {
            sledy[i] = sledy[i + 200];
        }
        kSledov -= 200;
    }
    sledy[kSledov].t1 = a;
    sledy[kSledov].t2 = b;
    sledy[kSledov].alfa = al;
    kSledov++;
}

void risovatTrassu() {
    float w = 140.0f;

    for (int i = 0; i < M; i++) {
        int next = (i + 1) % M;
        DrawLineEx(trassa[i], trassa[next], w + 16.0f, RED);
    }
    for (int i = 0; i < M; i++) {
        int next = (i + 1) % M;
        DrawLineEx(trassa[i], trassa[next], w + 8.0f, WHITE);
    }
    for (int i = 0; i < M; i++) {
        int next = (i + 1) % M;
        DrawLineEx(trassa[i], trassa[next], w, Color{ 50, 50, 55, 255 });
        DrawCircleV(trassa[i], w / 2.0f, Color{ 50, 50, 55, 255 });
    }
    for (int i = 0; i < M; i++) {
        int next = (i + 1) % M;
        DrawLineEx(trassa[i], trassa[next], 2.0f, Color{ 180, 180, 180, 120 });
    }
}

void upravlenie(Mashina& m, float dt) {
    if (IsKeyPressed(KEY_ONE)) {
        m.polniyPrivod = !m.polniyPrivod;
    }

    if (IsKeyDown(KEY_W)) {
        if (m.zadniy && m.vVpered < -0.1f) {
            m.gaz = 0.0f;
            m.tormoz = 1.0f;
        }
        else {
            m.zadniy = false;
            m.gaz = 1.0f;
            m.tormoz = 0.0f;
        }
    }
    else if (IsKeyDown(KEY_S)) {
        if (!m.zadniy && m.vVpered > 0.1f) {
            m.gaz = 0.0f;
            m.tormoz = 1.0f;
        }
        else {
            m.zadniy = true;
            m.gaz = 1.0f;
            m.tormoz = 0.0f;
        }
    }
    else {
        m.gaz = 0.0f;
        m.tormoz = 0.0f;
    }

    float maksRul = 0.5f;
    if (IsKeyDown(KEY_A)) {
        m.rul -= 2.3f * dt;
        if (m.rul < -maksRul) m.rul = -maksRul;
    }
    else if (IsKeyDown(KEY_D)) {
        m.rul += 2.3f * dt;
        if (m.rul > maksRul) m.rul = maksRul;
    }
    else {
        if (m.rul > 0.02f) m.rul -= 3.2f * dt;
        else if (m.rul < -0.02f) m.rul += 3.2f * dt;
        else m.rul = 0.0f;
    }
}

void fizika(Mashina& m, float dt) {
    float g = 9.81f;
    float ves = m.massa * g;
    float baza = m.doPereda + m.doZada;

    // perenos vesa pri razgone i tormozhenii
    float perenos = (m.massa * m.aVpered * m.vysota) / baza;
    float nagruzkaP = ves * (m.doZada / baza) - perenos;
    float nagruzkaZ = ves * (m.doPereda / baza) + perenos;
    if (nagruzkaP < 150.0f) nagruzkaP = 150.0f;
    if (nagruzkaZ < 150.0f) nagruzkaZ = 150.0f;

    float vBezop = abs(m.vVpered);
    if (vBezop < 1.5f) vBezop = 1.5f;

    float vBokP = m.vBok + m.doPereda * m.vPovorota;
    float vBokZ = m.vBok - m.doZada * m.vPovorota;

    float uvodP = atan2(vBokP, vBezop) - m.rul;
    float uvodZ = atan2(vBokZ, vBezop);

    float zhestP = m.polniyPrivod ? 58000.0f : 55000.0f;
    float zhestZ = m.polniyPrivod ? 36000.0f : 32000.0f;

    float bokSilaP = -zhestP * uvodP;
    float bokSilaZ = -zhestZ * uvodZ;

    float znakTyagi = 1.0f;
    if (m.zadniy) znakTyagi = -1.0f;

    float znakTorm = 0.0f;
    if (m.vVpered > 0.05f) znakTorm = 1.0f;
    else if (m.vVpered < -0.05f) znakTorm = -1.0f;

    float tyagaObshaya = m.gaz * 11200.0f * znakTyagi;
    float tyagaZ = 0.0f;
    float tyagaP = -m.tormoz * 4000.0f * znakTorm;

    // raznaya logika privoda: na AWD tyaga na obe osi, na RWD zad ukhodit v zanos myagche
    if (m.polniyPrivod) {
        tyagaZ = tyagaObshaya * 0.52f - m.tormoz * 7000.0f * znakTorm;
        tyagaP += tyagaObshaya * 0.48f;
        if (m.gaz > 0.5f && abs(m.vVpered) > 2.2f && abs(m.rul) > 0.25f) {
            bokSilaZ *= 0.62f;
        }
    }
    else {
        tyagaZ = tyagaObshaya - m.tormoz * 7000.0f * znakTorm;
        if (m.gaz > 0.35f && abs(m.vVpered) > 1.6f && abs(m.rul) > 0.15f) {
            bokSilaZ *= 0.52f;
        }
    }

    float trenieTek = m.polniyPrivod ? 1.25f : 1.18f;
    float maksZ = trenieTek * nagruzkaZ;
    float maksP = trenieTek * nagruzkaP;

    // krug treniya dlya zadney osi
    float polnayaZ = sqrt(tyagaZ * tyagaZ + bokSilaZ * bokSilaZ);
    if (polnayaZ > maksZ) {
        float k = maksZ / polnayaZ;
        tyagaZ *= k;
        bokSilaZ *= k;
    }

    // krug treniya dlya peredney osi
    float polnayaP = sqrt(tyagaP * tyagaP + bokSilaP * bokSilaP);
    if (polnayaP > maksP) {
        float kP = maksP / polnayaP;
        tyagaP *= kP;
        bokSilaP *= kP;
    }

    if (m.polniyPrivod) {
        m.zanos = (polnayaZ >= maksZ * 0.9f) || (abs(vBokZ) > 1.45f && abs(m.vVpered) > 2.2f);
    }
    else {
        m.zanos = (polnayaZ >= maksZ * 0.85f) || (abs(vBokZ) > 1.05f && abs(m.vVpered) > 2.0f);
    }

    // vozduh i kachenie
    float soprVpered = -0.5f * 0.3f * 2.0f * 1.2f * m.vVpered * abs(m.vVpered);
    float soprBok = -0.5f * 0.85f * m.bokPloshad * 1.2f * m.vBok * abs(m.vBok);
    float kachenie = -15.0f * m.vVpered;

    float silaPX = tyagaP * cos(m.rul) - bokSilaP * sin(m.rul);
    float silaPY = tyagaP * sin(m.rul) + bokSilaP * cos(m.rul);

    float sumX = silaPX + tyagaZ + soprVpered + kachenie;
    float sumY = silaPY + bokSilaZ + soprBok;
    float dempfPov = m.polniyPrivod ? 480.0f : 340.0f;
    float moment = m.doPereda * silaPY - m.doZada * bokSilaZ - m.vPovorota * dempfPov;

    float aVp = sumX / m.massa + m.vBok * m.vPovorota;
    m.aVpered = aVp;
    float aBk = sumY / m.massa - m.vVpered * m.vPovorota;
    float aPov = moment / m.inerciya;

    m.vVpered += aVp * dt;
    m.vBok += aBk * dt;
    m.vPovorota += aPov * dt;

    float gashenieBok = m.polniyPrivod ? 1.25f : 0.55f;
    float gasheniePov = m.polniyPrivod ? 1.45f : 0.85f;
    m.vBok *= (1.0f - gashenieBok * dt);
    m.vPovorota *= (1.0f - gasheniePov * dt);

    float msht = 15.0f;
    float vx = (m.vVpered * cos(m.ugol) - m.vBok * sin(m.ugol)) * msht;
    float vy = (m.vVpered * sin(m.ugol) + m.vBok * cos(m.ugol)) * msht;

    m.x += vx * dt;
    m.y += vy * dt;
    m.ugol += m.vPovorota * dt;

    // koordinaty 4 koles dlya sledov
    float cs = cos(m.ugol);
    float sn = sin(m.ugol);
    float dP = m.doPereda * msht;
    float dZ = m.doZada * msht;
    float pol = (m.koleya * 0.5f) * msht;

    float vpravoX = -sn;
    float vpravoY = cs;

    float osPX = m.x + cs * dP;
    float osPY = m.y + sn * dP;
    float osZX = m.x - cs * dZ;
    float osZY = m.y - sn * dZ;

    Vector2 tZadL = { osZX - vpravoX * pol, osZY - vpravoY * pol };
    Vector2 tZadP = { osZX + vpravoX * pol, osZY + vpravoY * pol };
    Vector2 tPeredL = { osPX - vpravoX * pol, osPY - vpravoY * pol };
    Vector2 tPeredP = { osPX + vpravoX * pol, osPY + vpravoY * pol };

    if (estTochki && m.zanos) {
        float yarkZ = abs(vBokZ) / 2.0f;
        if (yarkZ < 0.45f) yarkZ = 0.45f;
        if (yarkZ > 0.9f) yarkZ = 0.9f;
        dobavitSled(pZadL, tZadL, yarkZ);
        dobavitSled(pZadP, tZadP, yarkZ);

        float yarkP = (abs(vBokP) + abs(m.rul) * 2.0f) / 2.8f;
        if (yarkP < 0.4f) yarkP = 0.4f;
        if (yarkP > 0.85f) yarkP = 0.85f;
        dobavitSled(pPeredL, tPeredL, yarkP);
        dobavitSled(pPeredP, tPeredP, yarkP);
    }

    pZadL = tZadL;
    pZadP = tZadP;
    pPeredL = tPeredL;
    pPeredP = tPeredP;
    estTochki = true;
}

const char* peredacha(const Mashina& m) {
    if (m.zadniy) return "R";
    float kmh = m.vVpered * 3.6f;
    if (abs(kmh) < 1.0f) return "N";
    if (kmh < 45.0f) return "1";
    if (kmh < 75.0f) return "2";
    if (kmh < 110.0f) return "3";
    if (kmh < 145.0f) return "4";
    return "5";
}

void risovat(const Mashina& m) {
    BeginDrawing();
    ClearBackground(Color{ 35, 95, 45, 255 });
    risovatTrassu();

    for (int i = 0; i < kSledov; i++) {
        unsigned char al = (unsigned char)(sledy[i].alfa * 255.0f);
        DrawLineEx(sledy[i].t1, sledy[i].t2, 4.0f, Color{ 15, 15, 15, al });
    }

    Rectangle kuzov = { m.x, m.y, 60.0f, 30.0f };
    Vector2 centr = { 30.0f, 15.0f };
    DrawRectanglePro(kuzov, centr, m.ugol * 57.2958f, Color{ 30, 110, 210, 255 });

    float nosX = m.x + cos(m.ugol) * 26.0f;
    float nosY = m.y + sin(m.ugol) * 26.0f;
    DrawCircle((int)nosX, (int)nosY, 4.0f, RED);

    float vx = m.vVpered * cos(m.ugol) - m.vBok * sin(m.ugol);
    float vy = m.vVpered * sin(m.ugol) + m.vBok * cos(m.ugol);
    DrawLineEx(Vector2{ m.x, m.y }, Vector2{ m.x + vx * 1.5f, m.y + vy * 1.5f }, 2.5f, GREEN);

    DrawText("W - gaz, S - tormoz / zadniy, A/D - rul, 1 - privod", 20, 20, 18, LIGHTGRAY);
    DrawText(TextFormat("Skorost: %.1f km/h", m.vVpered * 3.6f), 20, 50, 20, WHITE);
    DrawText(TextFormat("Bokovaya: %.2f m/s", m.vBok), 20, 75, 20, WHITE);
    DrawText(TextFormat("Povorot: %.2f rad/s", m.vPovorota), 20, 100, 20, WHITE);
    DrawText(TextFormat("Privod: %s", m.polniyPrivod ? "AWD (4x4)" : "RWD (zadniy)"), 20, 125, 20, SKYBLUE);
    DrawText(TextFormat("Rezhim: %s", m.zanos ? "ZANOS" : "NORMA"), 20, 150, 20, m.zanos ? ORANGE : GREEN);

    DrawRectangle(20, GetScreenHeight() - 95, 75, 75, Color{ 30, 30, 30, 200 });
    DrawRectangleLines(20, GetScreenHeight() - 95, 75, 75, DARKGRAY);
    DrawText("GEAR", 38, GetScreenHeight() - 90, 12, GRAY);
    DrawText(peredacha(m), 45, GetScreenHeight() - 75, 48, m.zadniy ? RED : YELLOW);

    EndDrawing();
}

int main() {
    InitWindow(1280, 720, "2D Car Physics");
    SetTargetFPS(60);

    Mashina m;

    while (!WindowShouldClose()) {
        float dt = GetFrameTime();
        upravlenie(m, dt);
        fizika(m, dt);
        risovat(m);
    }

    CloseWindow();
    return 0;
}