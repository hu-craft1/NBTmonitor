// SPDX-License-Identifier: GPL-3.0-only
// a visit to the page: its start, what stops it and leaving it
#include "platform/sport-page/page.hpp"

namespace sport_page {
void Page::fail(const char* reason) {
    reportSilence();
    failed_ = true;
    shown_ = false;
    ++faults_;
    note(reason);
    clearRequests();
}

void Page::leave() {
    clearRequests();
    if (!failed_) reportSilence();
    for (unsigned i = 0; i < routeCount_; ++i) routes_[i].poll.blur();
    visitPending_ = started_ = false;
    finishDrawing();
}

void Page::finishDrawing() {
    if (!trial_ || imagePending_) return;
    endDrawing(install_, false);
    trial_ = false;
}

void Page::startVisit(uint64_t now) {
    blankTries_ = 0;
    if (!shown_ && !hasImage_) return;
    const Owner who = drawn_ ? ours : owner(install_);
    if (who == unknown || (!drawn_ && who == ours && !beginDrawing())) {
        if (++guardTries_ < 3) {
            visitPending_ = true;
        } else {
            // without the guard no model may change, so the last images stay until the next visit
            fail("display guard unavailable");
        }
        return;
    }
    trial_ = !drawn_ && who == ours;
    started_ = true;
    titled_ = 0;
    written_ = icon_ = 0;
    screen_.enter();
    entered_ = now;
    memset(samples_, 0, sizeof samples_);
    for (unsigned i = 0; i < routeCount_; ++i) {
        routes_[i].poll.refresh();
        routes_[i].received_ms = 0;
    }
    clearRequests();
    firstQuery_ = firstShown_ = readerAsked_ = 0;
    seen_ = permission_.mask = readerStarts_ = refused_ = 0;
}
}
