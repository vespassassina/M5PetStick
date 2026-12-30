#pragma once
#include <cstddef>
#include <cstdint>
// AgentChan, the brain: what it is told, what it says, read with care. No device code here.
struct Brain {  // stored as it is, apart from Settings: a change of layout needs a new version
  uint8_t version = 1, tls = 0;
  uint16_t port = 80;
  char host[64] = {}, token[68] = {};  // token: empty until paired
};
constexpr size_t MAIL = 512;       // a longer message is cut
constexpr int COLS = 18, LINES = 6;  // of a page of mail
bool valid(const Brain &b);
bool parse_brain(const char *text, Brain &b);          // "192.168.1.5:8080", "https://brain.lan/"; forgets the token
bool brain_url(const Brain &b, char *out, size_t cap);  // the other way, as short as it goes
bool desk_code(const char *text, char out[10]);        // "abcd efgh" -> "ABCD-EFGH"
// A server's answer on the network, "petstick!1 <port> <code>", from the address it came from.
bool found_reply(const char *p, size_t len, const char *host, Brain &b, char code[10]);
bool pair_reply(const char *json, size_t len, Brain &b);
enum class Frame : uint8_t { Other, Ping, Text, Visit };
struct Mail { char id[48], text[MAIL]; };
struct Box { uint8_t version = 1, n = 0; char text[4][MAIL] = {}; };  // unread, oldest first; stored as it is
bool valid(const Box &b);
void put_mail(Box &b, const char *text, bool reading = false);  // full: the oldest goes, but not the one he reads
void pop_mail(Box &b);
Frame read_frame(const char *p, size_t len, Mail &m, bool cut = false);  // cut: the message was longer than len
int event_json(int moment, long ago, char *out, size_t cap);
int back_off(int seconds);                             // the next wait: 1, 2, 4 .. 30
int pages(const char *text);
bool line(const char *text, int page, int row, char out[COLS + 1]);  // false: no such line
