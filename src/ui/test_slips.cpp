// Slips on the table (slips.hpp): who stops the clock and who may start it, what outlives what, and what Return signs.
#include "saying.hpp"
#include "slips.hpp"
#include "states/phrase.hpp"
#include <cstdio>
#include <string>
using ui::Slips;

static int failures = 0;
static void check(bool ok, const char* what) { printf("%s  %s\n", ok ? "ok  " : "FAIL", what), failures += !ok; }
enum { Garrison, Group, Question };

struct Play {
    Slips slips;
    bool paused = false, papers = true, tool = false, modal = false, about = true;
    std::vector<int> hand{1, 2};
    double minute = 100;
    int frame = 0, gone = 0;
    Slips::Table t() { return {paused, papers, hand, minute, tool, modal}; }
    void lay(int which) { slips.lay({.which = which, .his = which != Question, .hand = hand, .about = [this] { return about; }, .gone = [this] { ++gone; }}, t()); }
    void picture() { if (!paused) minute += 1; slips.tend(t()), ++frame; for (int w : {Garrison, Group, Question}) if (papers && (w != Question || hand.empty())) slips.shows(w, frame); }
};

int main() {
    { Play p; p.lay(Group); p.picture(); check(p.paused && p.slips.signs(Group, p.frame), "a slip stops the clock, and Return signs it when it has been seen"); p.slips.close(Group, p.t()); check(!p.paused && p.gone == 1, "dropped, the clock runs on"); }
    { Play p; p.paused = true, p.lay(Group), p.picture(), p.slips.close(Group, p.t()); check(p.paused, "he had stopped it himself: it stays so"); }
    { Play p; p.lay(Group), p.picture(), p.paused = false, p.picture(), p.picture(), p.paused = true, p.picture(), p.slips.close(Group, p.t()); check(p.paused, "205, 293: he lets it run and stops it again, or a war stops it: the slip starts nothing"); }
    { Play p; p.lay(Group), p.picture(), p.minute += 30, p.slips.close(Group, p.t()); check(p.paused, "the same within one picture: time has gone by"); }
    { Play p; p.lay(Garrison), p.picture(), p.hand = {7}, p.slips.tend(p.t()); check(!p.slips.has(Garrison) && !p.slips.signs(Garrison, p.frame) && !p.paused, "192: others in hand: it goes, and Return does not sign it"); }
    { Play p; p.lay(Group), p.picture(), p.papers = false, p.slips.tend(p.t()); check(!p.slips.has(Group) && !p.paused, "295: the papers put away: it goes too"); }
    { Play p; p.papers = false, p.lay(Group); check(p.papers && !p.slips.signs(Group, p.frame), "laid with the papers away, it brings them back; and it is not signed before it has been seen"); p.picture(); check(p.slips.signs(Group, p.frame), "seen, it is"); }
    { Play p; p.lay(Group), p.picture(), p.tool = true, p.slips.tend(p.t()); check(!p.slips.has(Group), "299: a tool in hand: he has something else in mind"); }
    { Play p; p.lay(Garrison), p.picture(), p.lay(Group); check(p.gone == 1 && !p.slips.has(Garrison) && p.paused, "300: a second slip for his hand takes the place of the first"); p.picture(), p.slips.close(Group, p.t()); check(!p.paused, "and lets the clock run that the first had stopped"); }
    { Play p; p.hand.clear(), p.lay(Question), p.picture(), p.hand = {3}, p.picture(); check(p.slips.has(Question) && !p.slips.his(), "a question waits below while he has somebody in hand"); p.lay(Group), p.picture(), p.slips.close(Group, p.t()); check(p.paused && p.slips.has(Question), "the slip on it goes, and the question still holds the clock"); p.slips.close(Question, p.t()); check(!p.paused, "answered, it runs on"); }
    { Play p; p.hand.clear(), p.lay(Question), p.hand = {3}, p.lay(Group), p.slips.close(Question, p.t()); check(p.paused, "a question answered below a slip starts no clock under it"); p.slips.close(Group, p.t()); check(!p.paused, "that one does when it goes"); }
    { Play p; p.lay(Group), p.about = false, p.slips.tend(p.t()); check(!p.slips.has(Group), "what it was about is no more: it goes"); }
    { Play p; p.lay(Group), p.modal = true, p.slips.close(Group, p.t()); check(p.paused, "nothing runs under a page"); }
    { Play p; p.lay(Group), p.slips.clear(); check(p.gone == 1 && p.paused, "another war: all of them go, and the clock is that war's"); }
    // What waits comes in the evening, all of it together.
    using ui::Evening;
    { Evening e; check(!e.due(9, 12, 0) && !e.due(9, 19, 0) && e.due(9, 20, 0), "an army that asks at nine is heard at eight in the evening"); check(!e.due(21, 23, 0) && !e.due(21, 43, 0) && e.due(21, 44, 0), "and one that asks at nine in the evening the evening after"); }
    { Evening e; e.came(100); check(!e.due(9, 20, 110) && e.due(9, 23, 100 + Evening::kBreath), "a day in ten seconds: he has some time between two of them"); check(e.due(9, 9 + Evening::kLongest, 101), "but nobody waits longer than so many hours of the war"); e.anew(); check(e.due(9, 20, 0), "another war: nothing has come yet"); }
    { Play p; p.paused = true; p.slips.lay({.which = Question, .ran = true}, p.t()); p.picture(), p.slips.close(Question, p.t()); check(!p.paused, "news stopped the clock and brought the question: when it is answered the clock goes on"); }
    // Said shorter, and rightly.
    using ui::plain, ui::shares;
    check(plain("10th Army is held up 24 km from south-west of Modlin: no nearer") == "10th Army is held up 24 km from a point south-west of Modlin: no nearer", "from a point south-west of Modlin");
    check(plain("3rd Army has reached south-west of Warszawa, two days later") == "3rd Army has reached a point south-west of Warszawa, two days later", "reached a point");
    check(plain("held up before Warszawa. It comes from north by rail, from South Tyrol, before Easter of 1940") == "held up before Warszawa. It comes from north by rail, from South Tyrol, before Easter of 1940", "names stay names");
    check(plain("A German ship of 2100 tons is taken; 900 tons, 1,200 tons and 12100 tons more") == "A German ship of 2,100 tons is taken; 900 tons, 1,200 tons and 12,100 tons more", "tons by thousands");
    check(ui::orderBrief("Strike the enemy's works within 120 km of Essen, by night, with 25 % kept back.") == "Strike the enemy's works near Essen, by night, with 25 % kept back." && ui::orderBrief("Strike the enemy's works near Essen, by night, with 25 % kept back.") == "Strike the enemy's works near Essen, by night.", "an order said shorter");
    check(shares("Tank factories: 25 % less for three years. Steel for tanks: 25 % less for three years. Gun factories: 20 % less for three years. Lorry factories: 20 % less for three years. Steel for guns: 20 % less for three years.") == "25 % less for three years: tank factories and steel for tanks. 20 % less for three years: gun factories, lorry factories and steel for guns.", "shares of the same measure are told together");
    check(shares("Slower, and without orders for ours. Poland raises its divisions 12 % more slowly for three years. Gun factories: 15 % more for two years.") == "Slower, and without orders for ours. Poland raises its divisions 12 % more slowly for three years. 15 % more for two years: gun factories.", "and the rest stays as it was");
    // Reasons that the program joins (src/states/phrase.hpp).
    check(phrase::reasons({"it gave Poland its word", "it no longer trusts Germany"}) == "it gave Poland its word and no longer trusts Germany" && phrase::reasons({"its generals think Germany too strong", "it is held back by another war"}) == "its generals think Germany too strong, and it is held back by another war", "two reasons in one breath");
    check(phrase::theirs("it gave Poland its word") == "they gave Poland their word" && phrase::theirs("its friends are pressing it to give way") == "their friends are pressing them to give way" && phrase::plural(" is manning its border") == " are manning their borders", "what one does, said of several");
    // The country he leads is "we": what it does, why, and what a table says of it.
    check(phrase::ours(" drops its claim for now: ") == " drop our claim for now: " && phrase::ours(" marches into ") == " march into " && phrase::ours(" has not made up its mind") == " have not made up our mind" && phrase::verb(" refuses to grant terms") == " refuse to grant terms", "what we do");
    check(phrase::our("it gave Poland its word") == "we gave Poland our word" && phrase::our("its friends are pressing it to give way") == "our friends are pressing us to give way" && phrase::our("it has the word of its friends") == "we have the word of our friends", "why we do it");
    check(phrase::toUs("Britain guarantees Poland", "Britain") == "We guarantee Poland" && phrase::toUs("France and Britain promise to defend each other", "Britain") == "We and France promise to defend each other" && phrase::toUs("France and Britain promise to defend each other", "France") == "We and Britain promise to defend each other"
        && phrase::toUs("Italy declares war on France and Britain", "France") == "Italy declares war on us and Britain" && phrase::toUs("Germany's army", "Germany") == "Germany's army", "a table read by the country it names");
    check(shares("Done on 16 April 1936.") == "Done on 16 April 1936.", "nothing to say shorter");
    printf("%s\n", failures ? "FAILED" : "all right");
    return failures != 0;
}
