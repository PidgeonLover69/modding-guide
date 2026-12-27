// tests.cpp: tests for the parts of the examples that are only arithmetic and text: key names,
// the settings file, the menu, the camera that follows, the flight model, the name hash, the
// saved places and the steering of a follower. A last test checks that the chapters still show
// the example files as they are. They need no game and no Windows. README.md in this folder says
// how to run them.
// Part of the modding guide examples. MIT License, see LICENSE in the root of this repository.
#include <math.h>
#include <stdio.h>
#include <string.h>

#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>

#include "../05-camera/follow.h"
#include "../08-fly/flight.h"
#include "../10-places/places.h"
#include "../11-follow/steer.h"
#include "../common/hash.h"
#include "../common/ini.h"
#include "../common/keys.h"
#include "../common/menu_model.h"
#include "../common/settings.h"

static int g_failed = 0, g_checked = 0;

#define CHECK(c)                                                         \
    do {                                                                 \
        ++g_checked;                                                     \
        if (!(c)) {                                                      \
            ++g_failed;                                                  \
            printf("FAILED %s:%d: %s\n", __FILE__, __LINE__, #c);        \
        }                                                                \
    } while (0)

static bool near(float a, float b, float within) { return fabsf(a - b) <= within; }

static void keyNames() {
    CHECK(keys::keyFromName("F7") == 0x76);
    CHECK(keys::keyFromName("page up") == keys::kPageUp);
    CHECK(keys::keyFromName("PageDown") == keys::kPageDown);
    CHECK(keys::keyFromName(" Num 5 ") == keys::kNum0 + 5);
    CHECK(keys::keyFromName("k") == 'K');
    CHECK(keys::keyFromName("none") == 0);
    CHECK(keys::keyFromName("F99") == -1);
    CHECK(keys::keyFromName("") == -1);
    CHECK(strcmp(keys::keyName(keys::kHome), "Home") == 0);
    CHECK(strcmp(keys::keyName(0x07), "") == 0);

    CHECK(keys::padFromName("LB + D-pad up") == (keys::kLB | keys::kDpadUp));
    CHECK(keys::padFromName("lb+dpadup") == (keys::kLB | keys::kDpadUp));
    CHECK(keys::padFromName("LS + RS") == (keys::kLS | keys::kRS));
    CHECK(keys::padFromName("None") == 0);
    CHECK(keys::padFromName("LB + Q") == -1);
    CHECK(keys::padFromName("LB +") == -1);
    char text[64];
    CHECK(strcmp(keys::padName(keys::kLB | keys::kDpadUp, text, sizeof text), "LB + D-pad up") == 0);
    CHECK(strcmp(keys::padName(0, text, sizeof text), "none") == 0);
    CHECK(strlen(keys::padName(0xFFFF, text, 8)) == 7);  // cut to fit, still ends with 0
    CHECK(keys::padFromName(keys::padName(keys::kRB | keys::kY, text, sizeof text)) == (keys::kRB | keys::kY));

    CHECK(keys::keyProblem(keys::kInsert) != nullptr);
    CHECK(keys::keyProblem('W') != nullptr);
    CHECK(keys::keyProblem(keys::kHome) == nullptr);
    CHECK(keys::padProblem(keys::kLB) != nullptr);
    CHECK(keys::padProblem(keys::kLB | keys::kMenu) != nullptr);
    CHECK(keys::padProblem(keys::kLB | keys::kDpadUp) == nullptr);
}

static void iniLines() {
    const char text[] = "\xEF\xBB\xBF; a comment\r\n"
                        "[section]\r\n"
                        "  Size =  0.5  \r\n"
                        "\r\n"
                        "no equals sign here\r\n"
                        "= no name\n"
                        "text = a = b\n"
                        "last=1";
    ini::Reader r(text, sizeof text - 1);
    ini::Line line;
    int settingsSeen = 0, junk = 0;
    while (r.next(&line)) {
        if (line.setting) {
            ++settingsSeen;
            if (line.number == 3) CHECK(strcmp(line.name, "Size") == 0 && strcmp(line.value, "0.5") == 0);
            if (line.number == 7) CHECK(strcmp(line.name, "text") == 0 && strcmp(line.value, "a = b") == 0);
            if (line.number == 8) CHECK(strcmp(line.name, "last") == 0 && strcmp(line.value, "1") == 0);
        }
        if (line.junk) ++junk;
    }
    CHECK(settingsSeen == 3);
    CHECK(junk == 2);
    CHECK(line.number == 8);

    float v = -1;
    bool clamped = false;
    CHECK(ini::number("120", 0, 100, &v, &clamped) && v == 100 && clamped);
    CHECK(ini::number("-3.5", -10, 10, &v, &clamped) && v == -3.5f && !clamped);
    CHECK(ini::number("80 %", 0, 100, &v) && v == 80);
    CHECK(!ini::number("12abc", 0, 100, &v) && v == 80);
    CHECK(!ini::number("", 0, 100, &v));
    CHECK(!ini::number("nan", 0, 100, &v));
    CHECK(!ini::number("inf", 0, 100, &v));
    bool f = false;
    CHECK(ini::flag("YES", &f) && f);
    CHECK(ini::flag("0", &f) && !f);
    CHECK(!ini::flag("maybe", &f));
    uint32_t c = 0;
    CHECK(ini::colour("FFD080FF", &c) && c == 0xFFD080FFu);
    CHECK(ini::colour("0x102040c0", &c) && c == 0x102040C0u);
    CHECK(!ini::colour("FFF", &c));
    CHECK(!ini::colour("FFFFFFFFF", &c));
    CHECK(!ini::colour("GGFFFFFF", &c));
}

struct Demo {
    bool show = true;
    float size = 0.022f;
    char text[16] = "normal";
    uint32_t colour = 0xFFFFFFFF;
    int key = keys::kPause;
    int pad = keys::kLS | keys::kRS;
};

static int describe(Demo* d, settings::Item* items) {
    const settings::Item list[] = {
        {"show", settings::Type::Flag, &d->show, 0, 1, 0, "Show it."},
        {"size", settings::Type::Number, &d->size, 0.01f, 0.05f, 0, "Size."},
        {"text", settings::Type::Text, d->text, 0, 0, int(sizeof d->text), "Text."},
        {"colour", settings::Type::Colour, &d->colour, 0, 0, 0, "Colour."},
        {"key", settings::Type::Key, &d->key, 0, 0, 0, "Key."},
        {"pad", settings::Type::Pad, &d->pad, 0, 0, 0, "Buttons."},
    };
    for (int i = 0; i < 6; ++i) items[i] = list[i];
    return 6;
}

static void settingsFile() {
    // A file with good lines, a bad number, an unknown name, a key that is refused, junk.
    const char text[] = "show = 0\n"
                        "size = big\n"
                        "speed = 3\n"
                        "text = a long text that is far too long for its place\n"
                        "colour = 80FF80FF\n"
                        "key = Insert\n"
                        "pad = LB + D-pad up\n"
                        "what is this\n";
    Demo d;
    settings::Item items[6];
    const int n = describe(&d, items);
    const settings::Result r = settings::read(text, sizeof text - 1, items, n);
    CHECK(r.any);
    CHECK(r.bad == 4);  // size, speed, key, the junk line
    CHECK(strstr(r.first, "line 2") != nullptr);
    CHECK(strstr(r.first, "size stays 0.022") != nullptr);
    CHECK(strstr(r.all, "line 8") != nullptr);
    CHECK(!d.show);
    CHECK(d.size == 0.022f);                    // kept its normal value
    CHECK(strcmp(d.text, "a long text tha") == 0);  // cut to its 16 places
    CHECK(d.colour == 0x80FF80FFu);
    CHECK(d.key == keys::kPause);               // Insert was refused
    CHECK(d.pad == (keys::kLB | keys::kDpadUp));

    // What write() makes, read() reads back to the same values.
    char out[2048];
    const char* heading[] = {"Demo heading"};
    const size_t len = settings::write(out, sizeof out, heading, 1, items, n);
    CHECK(len > 0);
    CHECK(strstr(out, "; Demo heading\r\n") == out);
    CHECK(strstr(out, "pad = LB + D-pad up\r\n") != nullptr);
    CHECK(strstr(out, "colour = 80FF80FF\r\n") != nullptr);
    Demo again;
    settings::Item items2[6];
    describe(&again, items2);
    const settings::Result r2 = settings::read(out, len, items2, n);
    CHECK(r2.bad == 0);
    CHECK(again.show == d.show && again.size == d.size && strcmp(again.text, d.text) == 0);
    CHECK(again.colour == d.colour && again.key == d.key && again.pad == d.pad);
    CHECK(settings::write(out, 40, heading, 1, items, n) == 0);  // too small: 0, never half a file

    // Many bad lines: all of them counted, the first 10 listed, nothing overflows.
    char many[4000] = "";
    for (int i = 0; i < 40; ++i) memcpy(many + i * 8, "nothing\n", 8);
    Demo d3;
    settings::Item items3[6];
    describe(&d3, items3);
    const settings::Result r3 = settings::read(many, strlen(many), items3, n);
    CHECK(r3.bad == 40 && !r3.any);
    CHECK(strstr(r3.all, "line 10") != nullptr && strstr(r3.all, "line 11") == nullptr);
}

static void menuModel() {
    const char* const names[] = {"one", "two", "three"};
    menu::Row rows[] = {
        {"Act", menu::Kind::Action, 0, 0, 1, 1, nullptr},
        {"Toggle", menu::Kind::Toggle, 0, 0, 1, 1, nullptr},
        {"Number", menu::Kind::Number, 5, 0, 10, 5, nullptr},
        {"Choice", menu::Kind::Choice, 0, 0, 2, 1, names},
    };
    menu::Model m(rows, 4);
    CHECK(m.press(menu::Press::Down).event == menu::Event::None);  // closed: nothing
    m.open = true;
    menu::Answer a = m.press(menu::Press::Up);  // goes round to the last row
    CHECK(a.event == menu::Event::Moved && m.at == 3 && a.row == 3);
    a = m.press(menu::Press::Left);  // the choice goes round too
    CHECK(a.event == menu::Event::Changed && rows[3].value == 2);
    a = m.press(menu::Press::Use);
    CHECK(a.event == menu::Event::Changed && rows[3].value == 0);
    m.press(menu::Press::Down);
    CHECK(m.at == 0);
    a = m.press(menu::Press::Use);
    CHECK(a.event == menu::Event::Used && a.row == 0);
    CHECK(m.press(menu::Press::Right).event == menu::Event::None);  // an action has no value
    m.press(menu::Press::Down);
    a = m.press(menu::Press::Right);
    CHECK(a.event == menu::Event::Changed && rows[1].value == 1);
    m.press(menu::Press::Down);
    CHECK(m.press(menu::Press::Right).event == menu::Event::Changed && rows[2].value == 10);
    CHECK(m.press(menu::Press::Right).event == menu::Event::None && rows[2].value == 10);  // stops at the end
    m.press(menu::Press::Left), m.press(menu::Press::Left), m.press(menu::Press::Left);
    CHECK(rows[2].value == 0);
    char text[16];
    CHECK(strcmp(m.valueText(1, text, sizeof text), "On") == 0);
    CHECK(strcmp(m.valueText(2, text, sizeof text), "0") == 0);
    CHECK(strcmp(m.valueText(3, text, sizeof text), "one") == 0);
    CHECK(strcmp(m.valueText(0, text, sizeof text), "") == 0);
    a = m.press(menu::Press::Back);
    CHECK(a.event == menu::Event::Closed && !m.open);

    // Held keys: one press at once, then after 0.4 s one every 0.1 s.
    menu::Repeat r;
    int presses = 0;
    for (int frame = 0; frame <= 60; ++frame) presses += r.update(true, frame / 60.0) ? 1 : 0;  // one second
    CHECK(presses == 1 + 6 + 1);  // at 0, then 0.4, 0.5, ..., 0.9, and 1.0
    CHECK(!r.update(false, 1.1));
    CHECK(r.update(true, 1.2));  // a new press counts at once
    menu::Repeat slow;
    slow.update(true, 0);
    CHECK(slow.update(true, 5.0) && !slow.update(true, 5.01));  // after a long pause: one, not a burst
}

static void followCamera() {
    CHECK(near(follow::wrap(3 * follow::kPi), follow::kPi, 1e-4f) || near(follow::wrap(3 * follow::kPi), -follow::kPi, 1e-4f));
    CHECK(near(follow::wrap(-0.5f), -0.5f, 1e-6f));
    CHECK(follow::wrap(NAN) == 0);
    // Easing goes the short way round: from just left of south to just right of it.
    const float e = follow::ease(follow::kPi - 0.1f, -follow::kPi + 0.1f, 1.0f, 1.0f);
    CHECK(fabsf(e) > follow::kPi - 0.11f);
    CHECK(near(follow::ease(0, 1, 1.0f, 1.0f), 0.5f, 1e-3f));  // one half-life: half the way
    CHECK(near(follow::ease(0, 1, 0, 1.0f), 1, 1e-6f));
    follow::Vec t;
    t.x = 10, t.y = 20, t.z = 5;
    const follow::View v = follow::behind(t, 0, 5, 2, 0.5f);  // facing north: the camera is south of it
    CHECK(near(v.at.x, 10, 1e-4f) && near(v.at.y, 15, 1e-4f) && near(v.at.z, 7, 1e-4f));
    CHECK(v.pitch < 0);            // it looks down
    CHECK(near(v.yaw, 0, 1e-4f));  // and north
    const follow::View w = follow::behind(t, follow::kPi / 2, 5, 2, 0.5f);  // facing west: the camera is east
    CHECK(near(w.at.x, 15, 1e-4f) && near(w.at.y, 20, 1e-3f) && near(w.yaw, follow::kPi / 2, 1e-4f));
}

static void flightModel() {
    fly::Tune tune;
    fly::Vec start;
    start.z = 10;
    fly::State s = fly::takeOff(start, 0);
    CHECK(s.flying);
    const float dt = 1.0f / 60;
    fly::Input none;
    for (int i = 0; i < 300; ++i) fly::step(&s, none, tune, dt, 9, true);  // 5 s, nothing pressed
    CHECK(s.flying);
    CHECK(s.at.z > 12 && s.at.z < 17);  // the hop, then it holds its height
    const float held = s.at.z;
    for (int i = 0; i < 60; ++i) fly::step(&s, none, tune, dt, 9, true);
    CHECK(near(s.at.z, held, 0.01f));

    fly::Input forward;
    forward.throttle = 1;
    for (int i = 0; i < 600; ++i) fly::step(&s, forward, tune, dt, 0, true);
    CHECK(s.speed <= tune.topSpeed && s.speed > 30);
    CHECK(s.at.y > 100 && near(s.at.x, 0, 0.01f));  // heading 0 is north, +y

    fly::Input right;
    right.turn = 1;
    const float before = s.heading;
    fly::step(&s, right, tune, dt, 0, true);
    CHECK(s.heading < before);  // right makes the heading smaller

    // Without hover and slow, it sinks; with speed, it holds its height.
    fly::Tune noHover = tune;
    noHover.hover = false;
    fly::State slow = fly::takeOff(start, 0);
    slow.rising = 0;
    slow.climb = 0;
    for (int i = 0; i < 60; ++i) fly::step(&slow, none, noHover, dt, -100, true);
    CHECK(slow.at.z < 10 - 2);
    fly::State fast = slow;
    fast.speed = noHover.topSpeed;
    fast.climb = 0;
    const float z0 = fast.at.z;
    for (int i = 0; i < 60; ++i) fly::step(&fast, none, noHover, dt, -100, true);
    CHECK(near(fast.at.z, z0, 0.5f));

    // Down to the ground, slow: it lands and stays on the ground's height.
    fly::State down = fly::takeOff(start, 0);
    fly::Input sink;
    sink.climb = -1;
    for (int i = 0; i < 600 && down.flying; ++i) fly::step(&down, sink, tune, dt, 9, true);
    CHECK(!down.flying);
    CHECK(near(down.at.z, 9 + tune.feet, 0.01f));
    // Over unknown ground it cannot land, and it may go lower.
    fly::State unknown = fly::takeOff(start, 0);
    for (int i = 0; i < 600; ++i) fly::step(&unknown, sink, tune, dt, 0, false);
    CHECK(unknown.flying && unknown.at.z < 0);

    // Bad input never makes bad numbers, and a long frame moves it only a little.
    fly::State odd = fly::takeOff(start, NAN);
    fly::Input bad;
    bad.turn = NAN, bad.throttle = INFINITY, bad.climb = -INFINITY;
    fly::step(&odd, bad, tune, 5.0f, NAN, true);
    CHECK(isfinite(odd.at.x) && isfinite(odd.at.y) && isfinite(odd.at.z) && isfinite(odd.heading));
    CHECK(fabsf(odd.at.z - 10) < 2);
    fly::State same = odd;
    fly::step(&odd, none, tune, -1, 0, true);
    fly::step(&odd, none, tune, NAN, 0, true);
    CHECK(odd.at.z == same.at.z && odd.speed == same.speed);
}

static void nameHash() {
    // Dragon Mode writes this camera kind as the number 0x019286A9; ViceHook's code as its name.
    CHECK(joaat("DEFAULT_SCRIPTED_CAMERA") == 0x019286A9u);
    CHECK(joaat("default_scripted_camera") == joaat("DEFAULT_SCRIPTED_CAMERA"));
    CHECK(joaat("") == 0);
}

static void savedPlaces() {
    float v[4];
    CHECK(places::fourNumbers("120.5, -340.25, 21, 1.5708", v) && v[0] == 120.5f && v[1] == -340.25f && v[3] == 1.5708f);
    CHECK(places::fourNumbers("1,2,3,4", v));
    CHECK(!places::fourNumbers("1, 2, 3", v));
    CHECK(!places::fourNumbers("1, 2, 3, 4, 5", v));
    CHECK(!places::fourNumbers("1, 2, x, 4", v));
    CHECK(!places::fourNumbers("1, 2, nan, 4", v));

    places::Place list[3];
    snprintf(list[0].name, sizeof list[0].name, "Beach");
    list[0].x = 1.5f, list[0].y = -2.25f, list[0].z = 3, list[0].heading = -1.5708f;
    snprintf(list[1].name, sizeof list[1].name, "Place 2");
    list[1].x = 100000, list[1].y = 0, list[1].z = -5, list[1].heading = 3.1416f;
    char text[1024];
    const size_t n = places::write(text, sizeof text, list, 2);
    CHECK(n > 0 && n < sizeof text);
    places::Place back[places::kMost];
    int bad = -1;
    CHECK(places::read(text, n, back, places::kMost, &bad) == 2 && bad == 0);
    CHECK(strcmp(back[0].name, "Beach") == 0 && back[0].x == 1.5f && back[0].y == -2.25f && near(back[0].heading, -1.5708f, 1e-4f));
    CHECK(strcmp(back[1].name, "Place 2") == 0 && back[1].x == 100000 && back[1].z == -5);
    CHECK(places::write(text, 40, list, 2) == 0);  // too small: nothing half written

    // A file the player changed: a renamed place, a broken line, junk, too many places.
    const char edited[] = "; mine\r\nHome = 1, 2, 3, 0\r\nbroken = 1, 2\r\njunk\r\n"
                          "a=0,0,0,0\nb=0,0,0,0\nc=0,0,0,0\nd=0,0,0,0\ne=0,0,0,0\nf=0,0,0,0\ng=0,0,0,0\nh=0,0,0,0\ni=0,0,0,0\nj=0,0,0,0\n";
    const int count = places::read(edited, sizeof edited - 1, back, places::kMost, &bad);
    CHECK(count == places::kMost);
    CHECK(strcmp(back[0].name, "Home") == 0 && back[0].z == 3);
    CHECK(bad == 3);  // broken, junk, and the eleventh place
}

static void steering() {
    steer::Tune t;
    steer::Vec player;  // at 0, 0, facing north
    // From 60 m south, the follower goes north at top speed.
    steer::Vec me;
    me.y = -60;
    steer::Answer a = steer::step(me, 0, player, t, 1.0f / 60);
    CHECK(near(a.distance, 60, 1e-3f));
    CHECK(near(a.vx, 0, 1e-4f) && a.vy > 0);
    CHECK(near(a.vx * a.vx + a.vy * a.vy, t.topSpeed * t.topSpeed, 0.01f));  // far: top speed
    // Left alone it comes to rest about `gap` metres away, and never closer.
    for (int i = 0; i < 1200; ++i) me.y += steer::step(me, 0, player, t, 1.0f / 60).vy / 60;
    CHECK(me.y <= -t.gap && near(me.y, -t.gap, 0.05f));
    // Closer than that it stands still, on every side.
    me.y = 7;
    a = steer::step(me, 0, player, t, 1.0f / 60);
    CHECK(a.vx == 0 && a.vy == 0);
    // It turns toward where it goes, but not faster than turnRate.
    me.x = -30, me.y = 0;  // west of the player: it must go east, heading -pi/2
    a = steer::step(me, 0, player, t, 0.05f);
    CHECK(a.vx > 0 && near(a.vy, 0, 1e-3f));
    CHECK(near(a.heading, -t.turnRate * 0.05f, 1e-4f));
    float heading = 0;
    for (int i = 0; i < 200; ++i) heading = steer::step(me, heading, player, t, 0.05f).heading;
    CHECK(near(heading, -steer::kPi / 2, 1e-3f));
    // The point behind someone facing west (heading pi/2) is east of them.
    const steer::Vec b = steer::behind(player, steer::kPi / 2, 8);
    CHECK(near(b.x, 8, 1e-4f) && near(b.y, 0, 1e-3f));
    // Bad numbers make no bad answers.
    steer::Vec odd;
    odd.x = NAN;
    a = steer::step(odd, NAN, player, t, 1.0f / 60);
    CHECK(isfinite(a.vx) && isfinite(a.vy) && isfinite(a.heading));
    // Two ticks at the same moment: the speed stays, the heading waits.
    a = steer::step(me, 0, player, t, 0);
    CHECK(a.vx > 0 && a.heading == 0);
}

// The chapters show some example files whole ("This is `examples/...`, the whole file:"). This
// checks that each such listing is still the file as it is, so text and code cannot drift apart.
static std::string readText(const std::filesystem::path& file) {
    std::ifstream in(file, std::ios::binary);
    std::stringstream all;
    all << in.rdbuf();
    std::string text = all.str(), out;
    for (char c : text) if (c != '\r') out += c;
    return out;
}

static void chaptersShowTheFiles() {
    const std::filesystem::path docs = "../../docs";
    int listings = 0;
    std::error_code error;
    for (const auto& entry : std::filesystem::directory_iterator(docs, error)) {
        if (entry.path().extension() != ".md") continue;
        const std::string text = readText(entry.path());
        const std::string start = "This is `examples/";
        for (size_t at = text.find(start); at != std::string::npos; at = text.find(start, at + 1)) {
            const size_t nameEnd = text.find('`', at + start.size());
            if (nameEnd == std::string::npos || text.compare(nameEnd, 17, "`, the whole file") != 0) continue;
            const std::string name = text.substr(at + start.size(), nameEnd - at - start.size());
            const size_t open = text.find("```cpp\n", nameEnd);
            const size_t close = open == std::string::npos ? open : text.find("\n```\n", open);
            const std::string shown = close == std::string::npos ? "" : text.substr(open + 7, close - open - 6);
            const std::string file = readText(std::filesystem::path("..") / name);
            ++listings;
            if (shown != file) printf("  %s shows examples/%s, but not as the file is now\n", entry.path().filename().string().c_str(), name.c_str());
            CHECK(!file.empty() && shown == file);
        }
    }
    if (listings == 0) printf("  no listings found: run the tests in examples/tests\n");
    CHECK(listings >= 2);
}

int main() {
    keyNames();
    iniLines();
    settingsFile();
    menuModel();
    followCamera();
    flightModel();
    nameHash();
    savedPlaces();
    steering();
    chaptersShowTheFiles();
    printf("%d checks, %d failed\n", g_checked, g_failed);
    return g_failed ? 1 : 0;
}
