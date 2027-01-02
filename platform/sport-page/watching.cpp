// SPDX-License-Identifier: GPL-3.0-only
// a step of the screen's watch on the page's own thread, its popup and the engine's speed it goes by
#include "platform/sport-page/page.hpp"
#include "platform/sport-page/cds.hpp"
#include "platform/sport-page/launch.hpp"

#ifndef SPORT_WATCH_MS
#define SPORT_WATCH_MS 500
#define SPORT_WATCH_FIRST_MS 30000
#endif

namespace sport_page {
namespace {
const int running_rpm = 400;
}

Watching::Watching(Page& page) : page_(page), popup_(page), clock_(due, this), listening_(false), rpm_(0) {}

void Watching::start() {
    if (page_.screen_.watches()) clock_.arm(SPORT_WATCH_FIRST_MS, 0);
}

void Watching::chosen() {
    if (page_.screen_.watches()) clock_.arm(SPORT_WATCH_MS, 0);
}

// on the clock's thread. the step arms the next one; a post the wall clock stranded is followed by another
void Watching::due(void* context, unsigned) {
    Watching& watching = *static_cast<Watching*>(context);
    watching.clock_.arm(10 * SPORT_WATCH_MS, 0);
    watching.page_.post(&watching, 0);
}

void Watching::run() {
    pthread_mutex_lock(&page_.lock_);
    const bool closing = page_.closing_;
    pthread_mutex_unlock(&page_.lock_);
    if (closing) return;
    listen();
    const uint64_t now = page_runtime::now_ms();
    bool start = false;
    pthread_mutex_lock(&page_.lock_);
    const bool shown = page_.shown_ && page_.started_;
    const Message* message = page_.screen_.watch(now, shown, rpm_ >= running_rpm, start);
    if (start) page_.startProgram(page_.screen_.program(), now);
    pthread_mutex_unlock(&page_.lock_);
    show(message);
    if (popup_.step(now)) note("popup not seen, asked for again");
    clock_.arm(SPORT_WATCH_MS, 0);
}

// one that still runs sees the page's demand by itself; beside: a request needs one of its own
void Page::startProgram(const char* program, uint64_t now, bool beside) {
    if (!program || (!beside && alive(program_.pid))) return;
    program_.pid = launch(program);
    program_.started(now);
    if (program_.pid < 1) note("app program unavailable");
}

void Watching::show(const Message* message) {
    if (!message) return;
    note("popup asked for");
    popup_.open(message->title, message->lines, message->button);
}

// without the engine's speed nothing is looked at: a car that stands switched off is left alone
void Watching::listen() {
    if (listening_) return;
    listening_ = true;
    bmw::BasicString<char> name("engine.RPMSpeed");
    bmw::CdsDelegate handler = {this, hear};
    pthread_mutex_lock(&page_.cds_lock_);
    page_.cdsAddPropertyChangedEventHandler(name, 1000, handler);
    pthread_mutex_unlock(&page_.cds_lock_);
}

bool Watching::hear(void* context, const bmw::BasicString<unsigned short>& value) {
    Watching& watching = *static_cast<Watching*>(context);
    char text[160];
    const bool complete = cds::ascii(value.data(), text, sizeof text);
    Sample said[5] = {};
    const bool understood = cds::accept(rpm, complete ? text : 0, said, page_runtime::now_ms());
    pthread_mutex_lock(&watching.page_.lock_);
    if (understood) watching.rpm_ = said[rpm].stamp ? said[rpm].value : 0;
    pthread_mutex_unlock(&watching.page_.lock_);
    return true;
}
}
