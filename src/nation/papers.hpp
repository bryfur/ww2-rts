// What the economy has to be asked of him: a few times a year, and only where the answers lead to something else (docs/depth.md, "The desk").
// Each question has a sender, a day until which it lies there, and a standing answer: what the staff does without one, which changes nothing.
// Never about forced labour, plunder or persecution: those are nobody's choice here.
#pragma once
#include "nation/nation.hpp"

namespace nation {
struct Question {
    enum Kind : uint8_t { Steel, Purse, Autumn, Programme, Service, Trains, Levy, Reserves, Hands, Tanks, Cities, Wings, kQuestions } kind = Steel;
    int code = 0;                                               // which one: once answered it does not come again
    std::string from, title, text;
    int came = 0, due = 0;                                      // days
    struct Answer { std::string word, price; std::vector<std::pair<std::string, int64_t>> keys; int until = 0; std::vector<Echo> echoes = {}; };       // decisions it makes, and the day until which they hold against history's
    std::vector<Answer> answers;                                // the first one stands
};
// Those that lie open today, without text; then one of them in full. Its prices come from the economy run on for half a year under each answer: some 0.2 s.
std::vector<Question> open(const Economy& e);
// An answer that would change nothing one can see is left out; a question with one answer is none, and is not put.
void write(Question& q, const Economy& e, const Demand& daily);
void answer(Economy& e, const Question& q, int which);
// The quiet months of a war (winter.cpp): two or three of these a month, for whoever keeps books, and only where the works as they stand give a reason to ask.
// Whoever has something to lose by an answer reads it before he signs; some months later Economy::echoes() says what came of it.
std::vector<Question> winter(const Economy& e);
void writeWinter(Question& q, const Economy& e, const Demand& daily);
std::string echoTitle(int code);                                // "What came of it, the railway in January:"
std::string echoWords(const Data& d, const Echo& k);            // "In March: 71,000 t of shells a month. Without your word the staff had reckoned with 64,000."
}  // namespace nation
