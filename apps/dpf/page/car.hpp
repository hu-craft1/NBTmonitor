// SPDX-License-Identifier: GPL-3.0-only
// what BMW's vehicle data says about the car: its lights and what is open on it
#ifndef APPS_DPF_PAGE_CAR_HPP
#define APPS_DPF_PAGE_CAR_HPP
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

namespace dpf_page {
class Car {
public:
    enum { lamps, headlamps, doors_feed, trunk, lid, indicator, feeds, log_lines = 80 };
    // one flash, lit in its first half; an "on" this soon after an "off" is the car reporting each flash.
    // the picture takes up what the car says late_ms later: drawn at once it ran opposite to the lamps
    enum { indicator_lines = 40, flash_ms = 700, pair_ms = 900, late_ms = 350 };
    Car() : lamps_(false), headlamps_(false), boot_(false), hood_(false), doors_(0), turns_(0), shown_(0), flashes_(0),
            logged_(0), on_ms_(0), off_ms_(0), follows_(false), changed_(false), pending_(false) {
        memset(last_, 0, sizeof last_);
    }

    bool lights() const { return lamps_ || headlamps_; }
    bool boot() const { return boot_; }
    bool hood() const { return hood_; }
    // bit 0 front left, the driver's in a left hand drive car, 1 front right, 2 rear left, 3 rear right
    unsigned doors() const { return doors_; }
    // bit 0 the left indicators, bit 1 the right ones, both with the hazard lights: those switched on
    unsigned turns() const { return turns_; }
    // those lit now: until the car says off where it reports each flash, else timed from the switch on
    unsigned lit(uint64_t ms) const {
        if (ms < on_ms_ || (off_ms_ && ms >= off_ms_)) return 0;
        const uint64_t on = ms - on_ms_;
        return (follows_ && on < flash_ms) || on % flash_ms < flash_ms / 2 ? shown_ : 0;
    }
    // milliseconds to the next change of lit(), 0 once the picture has stopped flashing
    unsigned due_ms(uint64_t ms) const {
        if (!shown_ || (off_ms_ && ms >= off_ms_)) return 0;
        if (ms < on_ms_) return unsigned(on_ms_ - ms);
        const uint64_t on = ms - on_ms_;
        const unsigned half = flash_ms / 2;
        unsigned next = follows_ && on < flash_ms ? unsigned(flash_ms - on) : half - unsigned(on % half);
        if (off_ms_ && off_ms_ - ms < next) next = unsigned(off_ms_ - ms);
        return next;
    }
    // whether the indicators changed with the last message, told once
    bool changed() {
        const bool was = changed_;
        changed_ = false;
        return was;
    }

    void deliver(unsigned feed, const char* text, uint64_t ms = 0) {
        if (!text || feed >= feeds) return;
        if (feed == lamps) lamps_ = field(text, "\"parking\":") == 1 || field(text, "\"brights\":") == 1;
        if (feed == headlamps) headlamps_ = field(text, "\"headlights\":") == 1;
        if (feed == doors_feed)
            doors_ = open(text, "\"driver\":", 1) | open(text, "\"passenger\":", 2) |
                     open(text, "\"driverRear\":", 4) | open(text, "\"passengerRear\":", 8);
        if (feed == trunk) boot_ = field(text, "\"trunk\":") == 1;
        if (feed == lid) hood_ = field(text, "\"lid\":") == 1;
        if (feed == indicator) flash(field(text, "\"turnSignal\":"), ms);
        note(feed, text);
    }

    // a changed text once, for the page's log; zero when there is none
    const char* report() {
        if (!pending_) return 0;
        pending_ = false;
        return line_;
    }

private:
    // taken as 1 left, 2 right, 3 or more both; the first "on" starts the flashing
    void flash(int value, uint64_t ms) {
        const unsigned sides = value <= 0 ? 0u : value < 3 ? unsigned(value) : 3u;
        if (sides && !turns_) {
            follows_ = off_ms_ && ms + late_ms < off_ms_ + pair_ms;
            on_ms_ = ms + late_ms;
            off_ms_ = 0;
        }
        if (sides) shown_ = sides;
        if (!sides && turns_) off_ms_ = ms + late_ms;
        if (sides != turns_) changed_ = true;
        turns_ = sides;
    }
    static int field(const char* text, const char* key) {
        const char* at = strstr(text, key);
        return at ? atoi(at + strlen(key)) : -1;
    }
    static unsigned open(const char* text, const char* key, unsigned bit) { return field(text, key) == 1 ? bit : 0; }
    void note(unsigned feed, const char* text) {
        if (logged_ >= log_lines || !strncmp(last_[feed], text, sizeof last_[feed] - 1)) return;
        if (feed == indicator && flashes_++ >= indicator_lines) return;
        snprintf(last_[feed], sizeof last_[feed], "%s", text);
        snprintf(line_, sizeof line_, "car %.120s", text);
        pending_ = true;
        ++logged_;
    }
    bool lamps_, headlamps_, boot_, hood_;
    unsigned doors_, turns_, shown_, flashes_, logged_;
    uint64_t on_ms_, off_ms_;
    bool follows_, changed_, pending_;
    char last_[feeds][96], line_[128];
};
}
#endif
